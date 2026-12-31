.section .text
.globl __savef29
.globl __restf29
__savef29:
 stfd f29,-24(r1)
 stfd f30,-16(r1)
 stfd f31,-8(r1)
 blr
__restf29:
 lfd f29,-24(r1)
 lfd f30,-16(r1)
 lfd f31,-8(r1)
 blr
