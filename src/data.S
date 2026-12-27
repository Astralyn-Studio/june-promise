.section .rdata,"dr"
.balign 16
.global artwork
.global artwork_end
artwork:
.incbin "build/pudong.bin"
artwork_end:
