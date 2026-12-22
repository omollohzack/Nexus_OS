; Nexus OS - boot sector
; Lordgrim Labs
;
; The BIOS loads us at 0x7C00 and jumps here
; in 16-bit real mode. Our job is small:
; set up segments, print a message, load
; the kernel from disk, hand over control.

[org 0x7c00]
[bits 16]

start:
cli
xor ax, ax
mov ds, ax
mov es, ax
mov ss, ax
mov sp, 0x7c00
sti

mov [boot_drive], dl

mov si, msg_boot
call print_string

mov ax, 0x1000
mov es, ax
xor bx, bx
mov byte [sectors_left], 48
mov byte [cur_sector], 2
mov byte [cur_head], 0
mov byte [cur_track], 0
load_loop:
mov ah, 0x02
mov al, 1
mov ch, [cur_track]
mov cl, [cur_sector]
mov dh, [cur_head]
mov dl, [boot_drive]
int 0x13
jc disk_error
add bx, 512
inc byte [cur_sector]
cmp byte [cur_sector], 19
jne load_next
mov byte [cur_sector], 1
inc byte [cur_head]
cmp byte [cur_head], 2
jne load_next
mov byte [cur_head], 0
inc byte [cur_track]
load_next:
dec byte [sectors_left]
jnz load_loop

mov si, msg_kernel
call print_string
jmp 0x1000:0x0000

disk_error:
mov si, msg_error
call print_string
jmp hang

hang:
cli
hlt
jmp hang
print_string:
pusha
.loop:
lodsb
test al, al
jz .done
mov ah, 0x0e
mov bh, 0
int 0x10
jmp .loop
.done:
popa
ret

boot_drive: db 0
sectors_left: db 0
cur_sector: db 0
cur_head: db 0
cur_track: db 0
msg_boot: db "Nexus OS booting...", 13, 10, 0
msg_kernel: db "Kernel loaded.", 13, 10, 0
msg_error: db "Disk error.", 13, 10, 0

times 510 - ($ - $$) db 0
dw 0xaa55

