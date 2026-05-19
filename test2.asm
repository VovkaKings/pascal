.MODEL SMALL
.STACK 100h
.DATA

READ_INT MACRO
    mov ah, 01h
    int 21h
    sub al, '0'
    cbw
ENDM

WRITE_INT MACRO
    push ax
    add al, '0'
    mov dl, al
    mov ah, 02h
    int 21h
    pop ax
ENDM

var_a DW ?
var_b DW ?
var_c DW ?

.CODE

main:
    mov ax, @data
    mov ds, ax

mov ax, 10
    mov var_a, ax
mov ax, 3
    mov var_b, ax
mov ax, var_a
push ax
mov ax, var_b
push ax
mov ax, 2
pop bx
imul bx

pop bx
add ax, bx

    mov var_c, ax
mov ax, var_c
    WRITE_INT

    mov ax, 4C00h
    int 21h
END main
