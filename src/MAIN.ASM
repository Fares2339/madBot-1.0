MAIN    PROC FAR
        MOV AX,@data
        MOV DS,AX

        MOV SI,81H
        MOV DI,OFFSET cmdBuf
        MOV CL,ES:[80H]
        XOR CH,CH
        CMP CX,0
        JE  M_NOTAIL
M_COPY:
        MOV AL,ES:[SI]
        MOV [DI],AL
        INC SI
        INC DI
        LOOP M_COPY
M_NOTAIL:
        MOV BYTE PTR [DI],0

        PUSH DS
        POP ES
        CLD

        MOV DX,OFFSET msgBanner
        CALL PrintStr
        CALL Tokenize

        CMP tokCnt,0
        JE  M_USAGE
        MOV SI,tokPtr
        MOV AL,[SI]
        AND AL,0DFH
        CMP AL,'A'
        JNE M_TRY_L
        CALL CmdAdd
        JMP M_EXIT
M_TRY_L:
        CMP AL,'L'
        JNE M_TRY_X
        CALL CmdList
        JMP M_EXIT
M_TRY_X:
        CMP AL,'X'
        JNE M_TRY_Z
        CALL CmdExtract
        JMP M_EXIT
M_TRY_Z:
        CMP AL,'Z'
        JNE M_USAGE
        CALL CmdZip
        JMP M_EXIT
M_USAGE:
        MOV DX,OFFSET msgUsage
        CALL PrintStr
M_EXIT:
        MOV AX,4C00H
        INT 21H
MAIN    ENDP

