CalcCrc PROC
        PUSH BX
        PUSH CX
        PUSH SI
        MOV AX,0FFFFH
        MOV DX,0FFFFH
        CMP CX,0
        JE  CC_DONE
CC_BYTE:
        XOR AL,[SI]
        INC SI
        MOV BL,8
CC_BIT:
        SHR DX,1
        RCR AX,1
        JNC CC_NOXOR
        XOR AX,8320H
        XOR DX,0EDB8H
CC_NOXOR:
        DEC BL
        JNZ CC_BIT
        LOOP CC_BYTE
CC_DONE:
        NOT AX
        NOT DX
        MOV crcLo,AX
        MOV crcHi,DX
        POP SI
        POP CX
        POP BX
        RET
CalcCrc ENDP

