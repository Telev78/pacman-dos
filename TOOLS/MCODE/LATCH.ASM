bits 16
; void far latch(u16 dst, u16 src, u16 src_stride, u16 dst_stride, u16 wbytes, u16 h) ; tout dans A000
push bp
mov bp, sp
push ds
push si
push di
cld
mov ax, 0A000h
mov ds, ax
mov es, ax
mov di, [bp+6]
mov si, [bp+8]
mov dx, [bp+16]
row:
push si
push di
mov cx, [bp+14]
rep movsb
pop di
pop si
add si, [bp+10]
add di, [bp+12]
dec dx
jnz row
pop di
pop si
pop ds
pop bp
retf
