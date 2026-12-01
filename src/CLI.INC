Tokenize PROC
        MOV SI,OFFSET cmdBuf
        MOV tokCnt,0
        MOV inTok,0
TK_LOOP:
        MOV AL,[SI]
        CMP AL,0
        JE  TK_DONE
        CMP AL,' '
        JBE TK_DELIM
        CMP inTok,0
        JNE TK_NEXT
        MOV inTok,1
        MOV BX,tokCnt
        CMP BX,MAXTOK
        JAE TK_NEXT
        SHL BX,1
        MOV tokPtr[BX],SI
        INC tokCnt
        JMP TK_NEXT
TK_DELIM:
        MOV BYTE PTR [SI],0
        MOV inTok,0
TK_NEXT:
        INC SI
        JMP TK_LOOP
TK_DONE:
        RET
Tokenize ENDP

GetTok  PROC
        SHL BX,1
        MOV SI,tokPtr[BX]
        RET
GetTok  ENDP

