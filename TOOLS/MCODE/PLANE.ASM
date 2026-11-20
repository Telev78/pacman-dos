bits 16
; void far plane(const u8 far* src, u16 vofs, u16 n, u16 rows, u16 sstride, u16 vstride)
; une passe de plan : lit un pixel sur 4 dans src, saute les 0 (transparent), ecrit en A000:vofs
push bp
mov bp, sp
push ds
push si
push di
cld
lds si, [bp+6]
mov ax, 0A000h
mov es, ax
mov di, [bp+10]
mov dx, [bp+14]
row:
push si
push di
mov cx, [bp+12]
px:
lodsb
add si, 3
or al, al
jz skip
stosb
loop px
jmp short done
skip:
inc di
loop px
done:
pop di
pop si
add si, [bp+16]
add di, [bp+18]
dec dx
jnz row
pop di
pop si
pop ds
pop bp
retf
