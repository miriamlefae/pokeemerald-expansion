#include "global.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/global.h"
#include "constants/maps.h"
#include "constants/player_change.h"
#include "constants/trainers.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "event_scripts.h"
#include "field_player_avatar.h"
#include "field_screen_effect.h"
#include "fieldmap.h"
#include "gba/defines.h"
#include "gba/isagbprint.h"
#include "global.fieldmap.h"
#include "load_save.h"
#include "main.h"
#include "overworld.h"
#include "player_change.h"
#include "pokemon.h"
#include "random.h"
#include "string_util.h"
#include "script.h"
    
//TODO: Spawn other player on warp

static const u16 sEmeraldPlayerAvatarGfxIds[] = {
    [PLAYER_AVATAR_STATE_NORMAL]     = OBJ_EVENT_GFX_MAY_NORMAL,
    [PLAYER_AVATAR_STATE_MACH_BIKE]  = OBJ_EVENT_GFX_MAY_MACH_BIKE,
    [PLAYER_AVATAR_STATE_ACRO_BIKE]  = OBJ_EVENT_GFX_MAY_ACRO_BIKE,
    [PLAYER_AVATAR_STATE_SURFING]    = OBJ_EVENT_GFX_MAY_SURFING,
    [PLAYER_AVATAR_STATE_UNDERWATER] = OBJ_EVENT_GFX_MAY_UNDERWATER,
    [PLAYER_AVATAR_STATE_FIELD_MOVE] = OBJ_EVENT_GFX_MAY_FIELD_MOVE,
    [PLAYER_AVATAR_STATE_FISHING]    = OBJ_EVENT_GFX_MAY_FISHING,
    [PLAYER_AVATAR_STATE_WATERING]   = OBJ_EVENT_GFX_MAY_WATERING,
    [PLAYER_AVATAR_STATE_VSSEEKER]   = OBJ_EVENT_GFX_MAY_FIELD_MOVE,
};

static const u16 sFRLGPlayerAvatarGfxIds[] = {
    [PLAYER_AVATAR_STATE_NORMAL]     = OBJ_EVENT_GFX_GREEN_NORMAL,
    [PLAYER_AVATAR_STATE_MACH_BIKE]  = OBJ_EVENT_GFX_GREEN_BIKE,
    [PLAYER_AVATAR_STATE_ACRO_BIKE]  = OBJ_EVENT_GFX_GREEN_BIKE,
    [PLAYER_AVATAR_STATE_SURFING]    = OBJ_EVENT_GFX_GREEN_SURF,
    [PLAYER_AVATAR_STATE_UNDERWATER] = OBJ_EVENT_GFX_GREEN_SURF,
    [PLAYER_AVATAR_STATE_FIELD_MOVE] = OBJ_EVENT_GFX_GREEN_FIELD_MOVE,
    [PLAYER_AVATAR_STATE_FISHING]    = OBJ_EVENT_GFX_GREEN_FISH,
    [PLAYER_AVATAR_STATE_WATERING]   = OBJ_EVENT_GFX_GREEN_FIELD_MOVE,
    [PLAYER_AVATAR_STATE_VSSEEKER]   = OBJ_EVENT_GFX_GREEN_VS_SEEKER,
};


static const u16 sRedPLayerAvatarGfx[] = {
    [PLAYER_AVATAR_STATE_NORMAL]     = OBJ_EVENT_GFX_RED_NORMAL,
    [PLAYER_AVATAR_STATE_MACH_BIKE]  = OBJ_EVENT_GFX_RED_BIKE,
    [PLAYER_AVATAR_STATE_ACRO_BIKE]  = OBJ_EVENT_GFX_RED_BIKE,
    [PLAYER_AVATAR_STATE_SURFING]    = OBJ_EVENT_GFX_RED_SURF,
    [PLAYER_AVATAR_STATE_UNDERWATER] = OBJ_EVENT_GFX_RED_SURF,
    [PLAYER_AVATAR_STATE_FIELD_MOVE] = OBJ_EVENT_GFX_RED_FIELD_MOVE,
    [PLAYER_AVATAR_STATE_FISHING]    = OBJ_EVENT_GFX_RED_FISH,
    [PLAYER_AVATAR_STATE_WATERING]   = OBJ_EVENT_GFX_RED_FIELD_MOVE,
    [PLAYER_AVATAR_STATE_VSSEEKER]   = OBJ_EVENT_GFX_RED_VS_SEEKER,
};

const struct Player gPlayers[PLAYER_COUNT] = {
    [PLAYER_1] = {
        .name = COMPOUND_STRING("LEAF"),
        .gender = FEMALE,
        .gfxIds = sFRLGPlayerAvatarGfxIds,
        .facilityClass = FACILITY_CLASS_LEAF
    },
    [PLAYER_2] = {
        .name = COMPOUND_STRING("MAY"),
        .gender = FEMALE,
        .gfxIds = sEmeraldPlayerAvatarGfxIds,
        .facilityClass = FACILITY_CLASS_MAY
    },
    [PLAYER_3] = {
        .name = COMPOUND_STRING("RED"),
        .gender = MALE,
        .gfxIds = sRedPLayerAvatarGfx,
        .facilityClass = FACILITY_CLASS_RED,
    }
};

extern const u8* AltPlayer_ScriptPtrs[];
extern const u8* AltPlayer_ScriptPtrsEnd[];

// Static Functions
static void ResetPlayerAvatar(void);
static void SavePlayerPosition(void);
static void SetPlayer(u32 index);

static void SetPlayer(u32 index)
{
    SavePlayerPosition();
    gSaveBlock1Ptr->player = index;
    struct WarpData* warp = &gSaveBlock1Ptr->playerPositions[gSaveBlock1Ptr->player];
    SetWarpDestination(warp->mapGroup, warp->mapNum, WARP_ID_NONE, warp->x, warp->y);
    StringCopy_PlayerName(gSaveBlock2Ptr->playerName, gPlayers[gSaveBlock1Ptr->player].name);
    ZeroPlayerPartyMons();
    LoadPlayerParty();
    DoWarp();
}

void CyclePlayers(void)
{
    SetPlayer((gSaveBlock1Ptr->player + 1) % PLAYER_COUNT);
}

bool8 ScrCmd_setplayer(struct ScriptContext *ctx)
{
    u32 index = ScriptReadByte(ctx);
    SetPlayer(index);
    return FALSE;
}

bool8 ScrCmd_setplayerposition(struct ScriptContext *ctx)
{
    u32 index = ScriptReadByte(ctx);
    u32 mapGroup = ScriptReadByte(ctx);
    u32 mapNum = ScriptReadByte(ctx);
    u32 warpId = ScriptReadByte(ctx);
    s16 x = VarGet(ScriptReadHalfword(ctx));
    s16 y = VarGet(ScriptReadHalfword(ctx));

    struct WarpData w = {
        .mapGroup = mapGroup,
        .mapNum = mapNum,
        .warpId = warpId,
        .x = x, .y = y
    };

    SetPlayerPosition(index, &w);
    return FALSE;
}

static void SavePlayerPosition(void)
{
    u32 player = gSaveBlock1Ptr->player;

    struct WarpData w = {
        .warpId = gSaveBlock1Ptr->location.warpId,
        .mapGroup = gSaveBlock1Ptr->location.mapGroup,
        .mapNum = gSaveBlock1Ptr->location.mapNum,
        .x = gSaveBlock1Ptr->pos.x,
        .y = gSaveBlock1Ptr->pos.y};

    gSaveBlock1Ptr->playerPositions[player] = w;
}

static void UNUSED ResetPlayerAvatar()
{
    u16 x, y;
    GetCameraFocusCoords(&x, &y);
    u8 direction = GetPlayerFacingDirection();
    struct ObjectEvent* playerObj = &gObjectEvents[gPlayerAvatar.objectEventId];
    RemoveObjectEvent(playerObj);
    ClearPlayerAvatarInfo();
    InitPlayerAvatar(x, y, direction, gSaveBlock2Ptr->playerGender);
}

void TrySpawnOtherPlayers(void)
{
    for (u32 i = 0; i < PLAYER_COUNT; i++)
    {
        if (i == gSaveBlock1Ptr->player)
            continue;

        if (gSaveBlock1Ptr->location.mapGroup != gSaveBlock1Ptr->playerPositions[i].mapGroup 
            || gSaveBlock1Ptr->location.mapNum != gSaveBlock1Ptr->playerPositions[i].mapNum)
            continue;


    struct ObjectEventTemplate template =
    {
        .localId = LOCALID_PLAYERS_START + i,
        .graphicsId = gPlayers[i].gfxIds[PLAYER_AVATAR_STATE_NORMAL],
        .flagId = 0,
        .x = gSaveBlock1Ptr->playerPositions[i].x,
        .y = gSaveBlock1Ptr->playerPositions[i].y,
        .elevation = ELEVATION_DEFAULT,
        .movementType = MOVEMENT_TYPE_LOOK_AROUND,
    };

    SpawnSpecialObjectEvent(&template);

    }
}

const u8* GetAltPlayerScriptPtr(enum PlayerId p)
{
    u32 index = RandomUniform(RNG_NONE, 0, 1);

    if (AltPlayer_ScriptPtrs + index < AltPlayer_ScriptPtrsEnd)
        return AltPlayer_ScriptPtrs[index];
    else
    {
     errorf();
     return NULL;
    }
}

