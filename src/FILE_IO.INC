
IoFatal PROC
        CMP AX,2
        JE  IO_E2
        CMP AX,3
        JE  IO_E3
        CMP AX,4
        JE  IO_E4
        CMP AX,5
        JE  IO_E5
        CMP AX,6
        JE  IO_E6
        CMP AX,8
        JE  IO_E8
        CMP AX,12
        JE  IO_E12
        CMP AX,15
        JE  IO_E15
        CMP AX,19
        JE  IO_E19
        CMP AX,21
        JE  IO_E21
        CMP AX,23
        JE  IO_E23
        CMP AX,112
        JE  IO_E112

        PUSH AX
        MOV DX,OFFSET msgErrUnknown
        CALL PrintStr
        POP AX
        CALL PrintHexWord
        JMP IO_EXIT

IO_E2:
        MOV DX,OFFSET msgErr2
        JMP IO_PRINT
IO_E3:
        MOV DX,OFFSET msgErr3
        JMP IO_PRINT
IO_E4:
        MOV DX,OFFSET msgErr4
        JMP IO_PRINT
IO_E5:
        MOV DX,OFFSET msgErr5
        JMP IO_PRINT
IO_E6:
        MOV DX,OFFSET msgErr6
        JMP IO_PRINT
IO_E8:
        MOV DX,OFFSET msgErr8
        JMP IO_PRINT
IO_E12:
        MOV DX,OFFSET msgErr12
        JMP IO_PRINT
IO_E15:
        MOV DX,OFFSET msgErr15
        JMP IO_PRINT
IO_E19:
        MOV DX,OFFSET msgErr19
        JMP IO_PRINT
IO_E21:
        MOV DX,OFFSET msgErr21
        JMP IO_PRINT
IO_E23:
        MOV DX,OFFSET msgErr23
        JMP IO_PRINT
IO_E112:
        MOV DX,OFFSET msgErr112

IO_PRINT:
        PUSH DX
        MOV DX,OFFSET msgIoErr
        CALL PrintStr
        POP DX
        CALL PrintStr

IO_EXIT:
        CALL PrintCRLF
        MOV AX,4C01H
        INT 21H
IoFatal ENDP


FatalMsg PROC
        CALL PrintStr
        MOV AX,4C01H
        INT 21H
FatalMsg ENDP


OpenRead PROC
        MOV AX,3D00H
        INT 21H
        RET
OpenRead ENDP


CreateFile PROC
        MOV AH,3CH
        XOR CX,CX
        INT 21H
        RET
CreateFile ENDP


ReadFile PROC
        MOV AH,3FH
        INT 21H
        RET
ReadFile ENDP


WriteFile PROC
        PUSH CX
        MOV AH,40H
        INT 21H
        POP CX
        JC WF_END
        CMP AX,CX
        JE WF_OK
        MOV AX,0FFH
        STC
        JMP WF_END
WF_OK:
        CLC
WF_END:
        RET
WriteFile ENDP


CloseFile PROC
        MOV AH,3EH
        INT 21H
        RET
CloseFile ENDP