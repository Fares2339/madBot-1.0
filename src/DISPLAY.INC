PrintChar PROC
        PUSH AX
        MOV AH,02H
        INT 21H
        POP AX
        RET
PrintChar ENDP

PrintStr PROC
        PUSH AX
        MOV AH,09H
        INT 21H
        POP AX
        RET
PrintStr ENDP

PrintCRLF PROC
        PUSH DX
        MOV DL,13
        CALL PrintChar
        MOV DL,10
        CALL PrintChar
        POP DX
        RET
PrintCRLF ENDP

PrintAsciiz PROC
        PUSH DX
        PUSH SI
PA_LOOP:
        MOV DL,[SI]
        OR  DL,DL
        JZ  PA_END
        CALL PrintChar
        INC SI
        JMP PA_LOOP
PA_END:
        POP SI
        POP DX
        RET
PrintAsciiz ENDP

PrintHexWord PROC
        PUSH AX
        PUSH CX
        PUSH DX
        MOV DX,AX
        MOV CH,4
PHW_LOOP:
        MOV CL,4
        ROL DX,CL
        MOV AL,DL
        AND AL,0FH
        ADD AL,'0'
        CMP AL,'9'
        JBE PHW_OUT
        ADD AL,7
PHW_OUT:
        PUSH DX
        MOV DL,AL
        MOV AH,02H
        INT 21H
        POP DX
        DEC CH
        JNZ PHW_LOOP
        POP DX
        POP CX
        POP AX
        RET
PrintHexWord ENDP

PrintDecW PROC
        PUSH AX
        PUSH BX
        PUSH CX
        PUSH DX
        PUSH SI
        MOV padW,CX
        MOV BX,10
        XOR SI,SI
PD_LOOP:
        MOV CX,AX
        MOV AX,DX
        XOR DX,DX
        DIV BX
        XCHG AX,CX
        DIV BX
        PUSH DX
        INC SI
        MOV DX,CX
        MOV CX,AX
        OR  CX,DX
        JNZ PD_LOOP
        MOV CX,padW
        SUB CX,SI
        JBE PD_PRINT
PD_PAD:
        MOV DL,' '
        MOV AH,02H
        INT 21H
        LOOP PD_PAD
PD_PRINT:
        POP DX
        ADD DL,'0'
        MOV AH,02H
        INT 21H
        DEC SI
        JNZ PD_PRINT
        POP SI
        POP DX
        POP CX
        POP BX
        POP AX
        RET
PrintDecW ENDP

PrintRatio PROC
        PUSH AX
        PUSH BX
        PUSH CX
        PUSH DX
        MOV BX,eOrgLo
        OR  BX,BX
        JZ  PR_NONE
        MOV AX,eCmpLo
        CMP AX,BX
        JA  PR_NONE
        MOV CX,100
        MUL CX
        DIV BX
        XOR DX,DX
        MOV CX,3
        CALL PrintDecW
        MOV DL,'%'
        CALL PrintChar
        JMP PR_END
PR_NONE:
        MOV DX,OFFSET msgNoRatio
        CALL PrintStr
PR_END:
        POP DX
        POP CX
        POP BX
        POP AX
        RET
PrintRatio ENDP

PrintEntryLine PROC
        PUSH AX
        PUSH CX
        PUSH DX
        PUSH SI
        MOV SI,OFFSET eName
        MOV CX,13
PE_NAME:
        MOV DL,[SI]
        OR  DL,DL
        JZ  PE_PAD
        CALL PrintChar
        INC SI
        LOOP PE_NAME
        JMP PE_AFTER
PE_PAD:
        MOV DL,' '
        CALL PrintChar
        LOOP PE_PAD
PE_AFTER:
        MOV DL,' '
        CALL PrintChar
        CMP eMethod,0
        JNE PE_RLE
        MOV DX,OFFSET msgStored
        JMP PE_M
PE_RLE:
        MOV DX,OFFSET msgRle
PE_M:
        CALL PrintStr
        MOV AX,eOrgLo
        MOV DX,eOrgHi
        MOV CX,10
        CALL PrintDecW
        MOV AX,eCmpLo
        MOV DX,eCmpHi
        MOV CX,10
        CALL PrintDecW
        MOV DL,' '
        CALL PrintChar
        MOV DL,' '
        CALL PrintChar
        CALL PrintRatio
        MOV DL,' '
        CALL PrintChar
        MOV DL,' '
        CALL PrintChar
        MOV AX,eCrcHi
        CALL PrintHexWord
        MOV AX,eCrcLo
        CALL PrintHexWord
        CALL PrintCRLF
        POP SI
        POP DX
        POP CX
        POP AX
        RET
PrintEntryLine ENDP

PrintTotals PROC
        MOV AX,okCount
        XOR DX,DX
        XOR CX,CX
        CALL PrintDecW
        MOV DX,OFFSET msgFiles
        CALL PrintStr
        MOV AX,totOrgLo
        MOV DX,totOrgHi
        XOR CX,CX
        CALL PrintDecW
        MOV DX,OFFSET msgPacked
        CALL PrintStr
        MOV AX,totCmpLo
        MOV DX,totCmpHi
        XOR CX,CX
        CALL PrintDecW
        MOV DX,OFFSET msgBytes
        CALL PrintStr
        RET
PrintTotals ENDP

ResetTotals PROC
        XOR AX,AX
        MOV okCount,AX
        MOV badCount,AX
        MOV totOrgLo,AX
        MOV totOrgHi,AX
        MOV totCmpLo,AX
        MOV totCmpHi,AX
        RET
ResetTotals ENDP

AddTotals PROC
        MOV AX,fileLen
        ADD totOrgLo,AX
        ADC totOrgHi,0
        MOV AX,dataLen
        ADD totCmpLo,AX
        ADC totCmpHi,0
        INC okCount
        RET
AddTotals ENDP

