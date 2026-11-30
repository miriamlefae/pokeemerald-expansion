@@ Player Change

@ Sets player to given index
.macro setplayer index:req
  callnative ScrCmd_setplayer
  .byte \index
.endm

@ Sets the position of the given player
.macro setplayerposition index:req, map:req, a, b, c
  callnative ScrCmd_setplayerposition
  .byte \index
  formatwarp \map, \a, \b, \c
.endm
