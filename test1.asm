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

var_x DW ?

.CODE

main:
    mov ax, @data
    mov ds, ax

mov ax, 5
    mov var_x, ax
mov ax, var_x
    WRITE_INT

    mov ax, 4C00h
    int 21h
END main
