RleEncode PROC
        MOV rleStart,DI
RE_LOOP:
        CMP CX,0
        JE  RE_DONE
        MOV AL,[SI]
        MOV DX,1
RE_SCAN:
        CMP DX,CX
        JAE RE_EMIT
        CMP DX,255
        JAE RE_EMIT
        MOV BX,DX
        CMP AL,[SI+BX]
        JNE RE_EMIT
        INC DX
        JMP RE_SCAN
RE_EMIT:
        MOV [DI],DL
        MOV [DI+1],AL
        ADD DI,2
        ADD SI,DX
        SUB CX,DX
        JMP RE_LOOP
RE_DONE:
        MOV AX,DI
        SUB AX,rleStart
        RET
RleEncode ENDP

RleDecode PROC
        MOV rleStart,DI
RD_LOOP:
        CMP CX,2
        JB  RD_FIN
        MOV BL,[SI]
        MOV AL,[SI+1]
        ADD SI,2
        SUB CX,2
        XOR BH,BH
        OR  BX,BX
        JZ  RD_ERR
        MOV DX,DI
        SUB DX,rleStart
        ADD DX,BX
        CMP DX,rleMax
        JA  RD_ERR
        PUSH CX
        MOV CX,BX
        REP STOSB
        POP CX
        JMP RD_LOOP
RD_FIN:
        CMP CX,0
        JNE RD_ERR
        MOV AX,DI
        SUB AX,rleStart
        CLC
        RET
RD_ERR:
        STC
        RET
RleDecode ENDP

