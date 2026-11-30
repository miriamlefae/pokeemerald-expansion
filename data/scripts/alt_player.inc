.balign 4
AltPlayer_ScriptPtrs::
  .4byte EventScript_AltPlayer_Placeholder0
  .4byte EventScript_AltPlayer_Placeholder1
AltPlayer_ScriptPtrsEnd::

EventScript_AltPlayer_Placeholder0::
  lock
  faceplayer
  msgbox AltPlayerText_Placeholder0, MSGBOX_DEFAULT
  waitmessage
  release
  end

EventScript_AltPlayer_Placeholder1::
  lock
  faceplayer
  applymovement VAR_LAST_TALKED, Common_Movement_ExclamationMark
  waitmovement
  msgbox AltPlayerText_Placeholder1, MSGBOX_DEFAULT
  waitmessage
  release
  end

AltPlayerText_Placeholder0:
  .string "Hello!$"

AltPlayerText_Placeholder1:
  .string "Bonjour!$"

