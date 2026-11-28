#pragma once

struct Player {
    const u8* name;
    enum Gender gender;
    const u16 *gfxIds;
    u32 facilityClass;
};

extern const struct Player gPlayers[3];

void CyclePlayers(void);
