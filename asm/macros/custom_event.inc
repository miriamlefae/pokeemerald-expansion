@@ Player Change

@ Sets player to given index
.macro setplayer index:req
  callnative ScrCmd_setplayer
  .byte \index
.endm
