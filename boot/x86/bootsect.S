; ReUnix project code; not part of original Research Unix V7.
BITS 16
ORG 0x7C00

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    ; load kernel from disk (sectors 2..N) to 0x1000:0000 (0x10000)
    mov bx, 0x1000
    mov es, bx
    xor bx, bx
    mov ah, 0x02        ; read sectors
    mov al, 32          ; sectors to read (16KB)
    mov ch, 0           ; cylinder 0
    mov cl, 2           ; sector 2
    mov dh, 0           ; head 0
    mov dl, 0x00        ; floppy A
    int 0x13
    jc disk_error

    ; enable A20
    in al, 0x92
    or al, 2
    out 0x92, al

    ; load GDT and enter protected mode
    cli
    lgdt [gdt_descriptor]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp 0x08:protected_mode

disk_error:
    mov si, err_msg
.print:
    lodsb
    or al, al
    jz .hang
    mov ah, 0x0E
    int 0x10
    jmp .print
.hang:
    hlt
    jmp .hang

BITS 32
protected_mode:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax
    mov esp, 0x90000
    call 0x10000
.hang:
    hlt
    jmp .hang

BITS 16
gdt_start:
    dq 0
    dq 0x00CF9A000000FFFF
    dq 0x00CF92000000FFFF
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

err_msg db "Disk read error", 0

times 510-($-$$) db 0
dw 0xAA55
