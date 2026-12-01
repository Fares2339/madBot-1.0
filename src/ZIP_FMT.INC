CmdZip PROC
        CMP tokCnt,3
        JAE CZ_START
        MOV DX,OFFSET msgUsage
        CALL PrintStr
        RET

CZ_START:
        CALL ResetTotals
        XOR AX,AX
        MOV zCount,AX
        MOV dupCount,AX
        MOV zOffLo,AX
        MOV zOffHi,AX
        MOV zCdLo,AX
        MOV zCdHi,AX

        CALL GetDosTime
        MOV zTime,AX
        CALL GetDosDate
        MOV zDate,AX

        MOV BX,1
        CALL GetTok
        MOV DX,SI

        PUSH DX
        MOV AX,3D00H
        INT 21H
        POP DX
        JC  CZ_NOT_EXISTS

        MOV BX,AX
        MOV AH,3EH
        INT 21H

        MOV DX,OFFSET msgArcExists
        CALL PrintStr
        RET

CZ_NOT_EXISTS:
        CMP AX,2
        JE  CZ_CREATE
        CMP AX,3
        JE  CZ_CREATE
        CALL IoFatal

CZ_CREATE:
        CALL CreateFile
        JNC CZ_CREATED
        CALL IoFatal

CZ_CREATED:
        MOV hArc,AX
        MOV curTok,2

CZ_NEXT:
        MOV AX,curTok
        CMP AX,tokCnt
        JAE CZ_CENTRAL
        MOV BX,AX
        CALL GetTok
        CALL ZipOneFile
        INC curTok
        JMP CZ_NEXT

CZ_CENTRAL:
        MOV AX,zOffLo
        MOV zeOffLo,AX
        MOV AX,zOffHi
        MOV zeOffHi,AX
        MOV zIdx,0

CZ_CLOOP:
        MOV AX,zIdx
        CMP AX,zCount
        JAE CZ_END
        CALL WriteCentralEntry
        INC zIdx
        JMP CZ_CLOOP

CZ_END:
        MOV AX,zCount
        MOV zeNum1,AX
        MOV zeNum2,AX
        MOV AX,zCdLo
        MOV zeSizeLo,AX
        MOV AX,zCdHi
        MOV zeSizeHi,AX

        MOV BX,hArc
        MOV CX,22
        MOV DX,OFFSET zEnd
        CALL WriteFile
        JNC CZ_CLOSE
        CALL IoFatal

CZ_CLOSE:
        MOV BX,hArc
        CALL CloseFile

        CMP zCount,0
        JNE CZ_PRINT

        MOV BX,1
        CALL GetTok
        MOV DX,SI
        MOV AH,41H
        INT 21H

        MOV DX,OFFSET msgZipEmpty
        CALL PrintStr
        RET

CZ_PRINT:
        CALL PrintTotals
        RET
CmdZip ENDP


ZipOneFile PROC
        CALL LoadInput
        JNC ZO_LOADED
        RET

ZO_LOADED:
        CMP zCount,14
        JB  ZO_ROOM
        RET

ZO_ROOM:
        MOV SI,OFFSET inBuf
        MOV CX,fileLen
        CALL CalcCrc

        MOV SI,curName
        CALL MakeEntryName
        CALL NameLen
        MOV curNameLen,CX

        CALL CheckDuplicate
        JC  ZO_DUPLICATE

        MOV AX,zCount
        MOV CL,5
        SHL AX,CL
        ADD AX,OFFSET zTab
        MOV recPtr,AX

        MOV SI,OFFSET eName
        MOV DI,AX
        MOV CX,13
        REP MOVSB

        MOV SI,recPtr
        MOV AX,curNameLen
        MOV [SI+Z_NLEN],AL

        MOV AX,crcLo
        MOV [SI+Z_CRC],AX
        MOV AX,crcHi
        MOV [SI+Z_CRC+2],AX

        MOV AX,fileLen
        MOV [SI+Z_SIZE],AX
        MOV WORD PTR [SI+Z_SIZE+2],0

        MOV AX,zOffLo
        MOV [SI+Z_OFF],AX
        MOV AX,zOffHi
        MOV [SI+Z_OFF+2],AX

        MOV AX,zTime
        MOV zlTime,AX
        MOV AX,zDate
        MOV zlDate,AX

        MOV AX,crcLo
        MOV zlCrcLo,AX
        MOV AX,crcHi
        MOV zlCrcHi,AX

        MOV AX,fileLen
        MOV zlCSzLo,AX
        MOV zlUSzLo,AX

        MOV AX,curNameLen
        MOV zlNLen,AX

        MOV BX,hArc
        MOV CX,30
        MOV DX,OFFSET zLoc
        CALL WriteFile
        JNC ZO_NAME
        CALL IoFatal

ZO_NAME:
        MOV BX,hArc
        MOV CX,curNameLen
        MOV DX,OFFSET eName
        CALL WriteFile
        JNC ZO_DATA
        CALL IoFatal

ZO_DATA:
        MOV CX,fileLen
        CMP CX,0
        JE  ZO_AFTER

        MOV BX,hArc
        MOV DX,OFFSET inBuf
        CALL WriteFile
        JNC ZO_AFTER
        CALL IoFatal

ZO_AFTER:
        MOV AX,30
        ADD AX,curNameLen
        ADD AX,fileLen
        ADD zOffLo,AX
        ADC zOffHi,0

        INC zCount

        MOV eMethod,0
        MOV AX,fileLen
        MOV dataLen,AX
        MOV eOrgLo,AX
        MOV eCmpLo,AX
        MOV eOrgHi,0
        MOV eCmpHi,0

        MOV AX,crcLo
        MOV eCrcLo,AX
        MOV AX,crcHi
        MOV eCrcHi,AX

        CALL PrintEntryLine
        CALL AddTotals
        CALL RegisterDuplicate
        RET

ZO_DUPLICATE:
        MOV DX,OFFSET msgDuplicate
        CALL PrintStr
        MOV DX,OFFSET eName
        CALL PrintAsciiz
        CALL PrintCRLF
        RET

ZipOneFile ENDP


WriteCentralEntry PROC
        MOV AX,zIdx
        MOV CL,5
        SHL AX,CL
        ADD AX,OFFSET zTab
        MOV recPtr,AX
        MOV SI,AX

        MOV AX,zTime
        MOV zcTime,AX
        MOV AX,zDate
        MOV zcDate,AX

        MOV AX,[SI+Z_CRC]
        MOV zcCrcLo,AX
        MOV AX,[SI+Z_CRC+2]
        MOV zcCrcHi,AX

        MOV AX,[SI+Z_SIZE]
        MOV zcCSzLo,AX
        MOV zcUSzLo,AX

        MOV AX,[SI+Z_SIZE+2]
        MOV zcCSzHi,AX
        MOV zcUSzHi,AX

        MOV AX,[SI+Z_OFF]
        MOV zcOffLo,AX
        MOV AX,[SI+Z_OFF+2]
        MOV zcOffHi,AX

        XOR AX,AX
        MOV AL,[SI+Z_NLEN]
        MOV zcNLen,AX
        MOV curNameLen,AX

        MOV BX,hArc
        MOV CX,46
        MOV DX,OFFSET zCen
        CALL WriteFile
        JNC WC_NAME
        CALL IoFatal

WC_NAME:
        MOV BX,hArc
        MOV CX,curNameLen
        MOV DX,recPtr
        CALL WriteFile
        JNC WC_SIZE
        CALL IoFatal

WC_SIZE:
        MOV AX,46
        ADD AX,curNameLen
        ADD zCdLo,AX
        ADC zCdHi,0
        RET

WriteCentralEntry ENDP