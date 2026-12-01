
MakeEntryName PROC
        PUSH AX
        PUSH BX
        PUSH CX
        PUSH SI
        PUSH DI

        MOV BX,SI

MN_SCAN:
        MOV AL,[SI]
        OR  AL,AL
        JZ  MN_COPY
        INC SI
        CMP AL,'\'
        JE  MN_SEP
        CMP AL,':'
        JNE MN_SCAN

MN_SEP:
        MOV BX,SI
        JMP MN_SCAN

MN_COPY:
        MOV DI,OFFSET eName
        MOV CX,13
        XOR AL,AL
        REP STOSB

        MOV DI,OFFSET eName
        MOV SI,BX
        MOV CX,12

MN_CP:
        MOV AL,[SI]
        OR  AL,AL
        JZ  MN_END
        MOV [DI],AL
        INC SI
        INC DI
        LOOP MN_CP

MN_END:
        POP DI
        POP SI
        POP CX
        POP BX
        POP AX
        RET
MakeEntryName ENDP


NameLen PROC
        PUSH SI
        MOV SI,OFFSET eName
        XOR CX,CX

NL_LOOP:
        CMP BYTE PTR [SI],0
        JE  NL_END
        INC SI
        INC CX
        CMP CX,12
        JB  NL_LOOP

NL_END:
        POP SI
        RET
NameLen ENDP


GetDosTime PROC
        PUSH BX
        PUSH CX
        PUSH DX

        MOV AH,2CH
        INT 21H

        MOV tmpH,CH
        MOV tmpM,CL
        MOV tmpS,DH

        XOR AX,AX
        MOV AL,tmpH
        MOV CL,6
        SHL AX,CL

        XOR BX,BX
        MOV BL,tmpM
        ADD AX,BX

        MOV CL,5
        SHL AX,CL

        XOR BX,BX
        MOV BL,tmpS
        SHR BL,1
        ADD AX,BX

        POP DX
        POP CX
        POP BX
        RET
GetDosTime ENDP


GetDosDate PROC
        PUSH BX
        PUSH CX
        PUSH DX

        MOV AH,2AH
        INT 21H

        SUB CX,1980
        MOV AX,CX
        MOV CL,4
        SHL AX,CL

        XOR BX,BX
        MOV BL,DH
        ADD AX,BX

        MOV CL,5
        SHL AX,CL

        XOR BX,BX
        MOV BL,DL
        ADD AX,BX

        POP DX
        POP CX
        POP BX
        RET
GetDosDate ENDP


LoadInput PROC
        MOV curName,SI
        MOV DX,SI
        CALL OpenRead
        JNC LI_OPENED

        MOV DX,OFFSET msgCantOpen
        CALL PrintStr
        MOV SI,curName
        CALL PrintAsciiz
        CALL PrintCRLF
        INC badCount
        STC
        RET

LI_OPENED:
        MOV hIn,AX
        MOV BX,AX
        MOV CX,MAXFILE+1
        MOV DX,OFFSET inBuf
        CALL ReadFile
        JNC LI_READ
        CALL IoFatal

LI_READ:
        MOV fileLen,AX
        MOV BX,hIn
        CALL CloseFile

        CMP fileLen,MAXFILE
        JBE LI_OK

        MOV DX,OFFSET msgTooBig
        CALL PrintStr
        MOV SI,curName
        CALL PrintAsciiz
        CALL PrintCRLF
        INC badCount
        STC
        RET

LI_OK:
        CLC
        RET
LoadInput ENDP


CmdAdd PROC
        CMP tokCnt,3
        JAE CA_START

        MOV DX,OFFSET msgUsage
        CALL PrintStr
        RET

CA_START:
        MOV BX,1
        CALL GetTok
        MOV DX,SI
        MOV AX,3D00H
        INT 21H
        JNC CA_EXISTS

        CMP AX,2
        JE  CA_NEW
        CMP AX,3
        JE  CA_NEW
        CALL IoFatal

CA_EXISTS:
        MOV BX,AX
        CALL CloseFile

        MOV DX,OFFSET msgArcExists
        CALL PrintStr
        RET

CA_NEW:
        CALL ResetTotals
        MOV dupCount,0

        MOV BX,1
        CALL GetTok
        MOV DX,SI
        CALL CreateFile
        JNC CA_CREATED
        CALL IoFatal

CA_CREATED:
        MOV hArc,AX
        MOV BX,AX
        MOV CX,4
        MOV DX,OFFSET magic
        CALL WriteFile
        JNC CA_FILES
        CALL IoFatal

CA_FILES:
        MOV curTok,2

CA_NEXT:
        MOV AX,curTok
        CMP AX,tokCnt
        JAE CA_DONE

        MOV BX,AX
        CALL GetTok
        CALL AddOneFile

        INC curTok
        JMP CA_NEXT

CA_DONE:
        MOV BX,hArc
        CALL CloseFile
        CALL PrintTotals
        RET
CmdAdd ENDP


AddOneFile PROC
        CALL LoadInput
        JNC AO_LOADED
        RET

AO_LOADED:
        MOV SI,curName
        CALL MakeEntryName

        CALL CheckDuplicate
        JNC AO_UNIQUE

        MOV DX,OFFSET msgDuplicate
        CALL PrintStr
        MOV SI,curName
        CALL PrintAsciiz
        CALL PrintCRLF
        INC badCount
        RET

AO_UNIQUE:
        MOV SI,OFFSET inBuf
        MOV CX,fileLen
        CALL CalcCrc

        MOV SI,OFFSET inBuf
        MOV CX,fileLen
        MOV DI,OFFSET outBuf
        CALL RleEncode

        CMP AX,fileLen
        JAE AO_STORED

        MOV eMethod,1
        MOV dataLen,AX
        MOV dataPtr,OFFSET outBuf
        JMP AO_HDR

AO_STORED:
        MOV eMethod,0
        MOV AX,fileLen
        MOV dataLen,AX
        MOV dataPtr,OFFSET inBuf

AO_HDR:
        MOV AX,fileLen
        MOV eOrgLo,AX
        MOV eOrgHi,0

        MOV AX,dataLen
        MOV eCmpLo,AX
        MOV eCmpHi,0

        MOV AX,crcLo
        MOV eCrcLo,AX

        MOV AX,crcHi
        MOV eCrcHi,AX

        MOV BX,hArc
        MOV CX,26
        MOV DX,OFFSET eName
        CALL WriteFile
        JNC AO_DATA
        CALL IoFatal

AO_DATA:
        MOV CX,dataLen
        CMP CX,0
        JE  AO_NODATA

        MOV BX,hArc
        MOV DX,dataPtr
        CALL WriteFile
        JNC AO_NODATA
        CALL IoFatal

AO_NODATA:
        CALL RegisterDuplicate
        CALL PrintEntryLine
        CALL AddTotals
        RET
AddOneFile ENDP


OpenArchive PROC
        MOV BX,1
        CALL GetTok
        MOV DX,SI
        CALL OpenRead
        JNC OA_OPEN
        CALL IoFatal

OA_OPEN:
        MOV hArc,AX
        MOV BX,AX
        MOV CX,4
        MOV DX,OFFSET magicBuf
        CALL ReadFile
        JNC OA_READ
        CALL IoFatal

OA_READ:
        CMP AX,4
        JNE OA_BAD

        MOV SI,OFFSET magicBuf
        MOV DI,OFFSET magic
        MOV CX,4
        REPE CMPSB
        JNE OA_BAD
        RET

OA_BAD:
        MOV DX,OFFSET msgNotArc
        CALL FatalMsg
OpenArchive ENDP


ReadEntryHdr PROC
        MOV BX,hArc
        MOV CX,26
        MOV DX,OFFSET eName
        CALL ReadFile
        JNC REH_OK
        CALL IoFatal

REH_OK:
        RET
ReadEntryHdr ENDP


CmdList PROC
        CMP tokCnt,2
        JAE CL_START

        MOV DX,OFFSET msgUsage
        CALL PrintStr
        RET

CL_START:
        CALL ResetTotals
        CALL OpenArchive

        MOV DX,OFFSET msgListHdr
        CALL PrintStr

CL_LOOP:
        CALL ReadEntryHdr
        CMP AX,0
        JE  CL_END
        CMP AX,26
        JNE CL_DAMAGED

        CALL PrintEntryLine

        MOV AX,eOrgLo
        ADD totOrgLo,AX
        MOV AX,eOrgHi
        ADC totOrgHi,AX

        MOV AX,eCmpLo
        ADD totCmpLo,AX
        MOV AX,eCmpHi
        ADC totCmpHi,AX

        INC okCount

        MOV BX,hArc
        MOV AX,4201H
        MOV CX,eCmpHi
        MOV DX,eCmpLo
        INT 21H
        JNC CL_LOOP
        CALL IoFatal

CL_END:
        MOV BX,hArc
        CALL CloseFile
        CALL PrintTotals
        RET

CL_DAMAGED:
        MOV DX,OFFSET msgBad
        CALL FatalMsg
CmdList ENDP


CmdExtract PROC
        CMP tokCnt,2
        JAE CX_START

        MOV DX,OFFSET msgUsage
        CALL PrintStr
        RET

CX_START:
        CALL ResetTotals
        CALL OpenArchive

CX_LOOP:
        CALL ReadEntryHdr
        CMP AX,0
        JE  CX_END
        CMP AX,26
        JNE CX_DAMAGED

        CMP eOrgHi,0
        JNE CX_DAMAGED
        CMP eCmpHi,0
        JNE CX_DAMAGED
        CMP eOrgLo,MAXFILE
        JA  CX_DAMAGED
        CMP eCmpLo,MAXFILE
        JA  CX_DAMAGED
        CMP eMethod,1
        JA  CX_DAMAGED

        MOV CX,eCmpLo
        CMP CX,0
        JE  CX_HAVEDATA

        MOV BX,hArc
        MOV DX,OFFSET inBuf
        CALL ReadFile
        JNC CX_GOTDATA
        CALL IoFatal

CX_GOTDATA:
        CMP AX,eCmpLo
        JNE CX_DAMAGED

CX_HAVEDATA:
        CMP eMethod,0
        JE  CX_STORED

        MOV SI,OFFSET inBuf
        MOV CX,eCmpLo
        MOV DI,OFFSET outBuf
        MOV AX,eOrgLo
        MOV rleMax,AX
        CALL RleDecode
        JC  CX_DAMAGED

        CMP AX,eOrgLo
        JNE CX_DAMAGED

        MOV dataPtr,OFFSET outBuf
        JMP CX_CHECK

CX_STORED:
        MOV AX,eCmpLo
        CMP AX,eOrgLo
        JNE CX_DAMAGED

        MOV dataPtr,OFFSET inBuf

CX_CHECK:
        MOV SI,dataPtr
        MOV CX,eOrgLo
        CALL CalcCrc

        MOV DX,OFFSET msgExtr
        CALL PrintStr
        MOV SI,OFFSET eName
        CALL PrintAsciiz

        MOV DL,13
        CALL PrintChar
        MOV DL,10
        CALL PrintChar

        MOV AX,crcLo
        CMP AX,eCrcLo
        JNE CX_CRCBAD

        MOV AX,crcHi
        CMP AX,eCrcHi
        JNE CX_CRCBAD

        MOV DX,OFFSET eName
        MOV AX,3D00H
        INT 21H
        JC  CX_CREATE

        MOV BX,AX
        CALL CloseFile

        MOV DX,OFFSET msgFileExists
        CALL PrintStr
        MOV SI,OFFSET eName
        CALL PrintAsciiz
        CALL PrintCRLF
        INC badCount
        JMP CX_LOOP

CX_CREATE:
        CMP AX,2
        JE  CX_CREATE_NEW
        CMP AX,3
        JE  CX_CREATE_NEW
        CALL IoFatal

CX_CREATE_NEW:
        MOV DX,OFFSET eName
        CALL CreateFile
        JNC CX_CREATED
        CALL IoFatal

CX_CREATED:
        MOV hOut,AX
        MOV CX,eOrgLo
        CMP CX,0
        JE  CX_CLOSE

        MOV BX,hOut
        MOV DX,dataPtr
        CALL WriteFile
        JNC CX_CLOSE
        CALL IoFatal

CX_CLOSE:
        MOV BX,hOut
        CALL CloseFile

        MOV AX,eOrgLo
        ADD totOrgLo,AX
        ADC totOrgHi,0

        MOV AX,eCmpLo
        ADD totCmpLo,AX
        ADC totCmpHi,0

        MOV DX,OFFSET msgOk
        CALL PrintStr
        INC okCount
        JMP CX_LOOP

CX_CRCBAD:
        MOV DX,OFFSET msgCrcBad
        CALL PrintStr
        INC badCount
        JMP CX_LOOP

CX_END:
        MOV BX,hArc
        CALL CloseFile

        CALL PrintTotals

        CMP badCount,0
        JE  CX_RET

        MOV DX,OFFSET msgBadCnt
        CALL PrintStr

        MOV AX,badCount
        XOR DX,DX
        XOR CX,CX
        CALL PrintDecW
        CALL PrintCRLF

CX_RET:
        RET

CX_DAMAGED:
        MOV DX,OFFSET msgBad
        CALL FatalMsg
CmdExtract ENDP


CheckDuplicate PROC
        PUSH AX
        PUSH BX
        PUSH CX
        PUSH DX
        PUSH SI
        PUSH DI

        MOV CX,dupCount
        OR  CX,CX
        JZ  CD_NOTFOUND

        MOV BX,OFFSET dupName

CD_LOOP:
        MOV SI,BX
        MOV DI,OFFSET eName

        PUSH CX
        MOV CX,13

CD_CMP:
        MOV AL,[SI]
        MOV DL,[DI]

        CMP AL,'a'
        JB  CD_UP1
        CMP AL,'z'
        JA  CD_UP1
        SUB AL,20H

CD_UP1:
        CMP DL,'a'
        JB  CD_UP2
        CMP DL,'z'
        JA  CD_UP2
        SUB DL,20H

CD_UP2:
        CMP AL,DL
        JNE CD_NEXT

        INC SI
        INC DI
        LOOP CD_CMP

        POP CX
        JMP CD_FOUND

CD_NEXT:
        POP CX
        ADD BX,13
        LOOP CD_LOOP

CD_NOTFOUND:
        POP DI
        POP SI
        POP DX
        POP CX
        POP BX
        POP AX
        CLC
        RET

CD_FOUND:
        POP DI
        POP SI
        POP DX
        POP CX
        POP BX
        POP AX
        STC
        RET
CheckDuplicate ENDP


RegisterDuplicate PROC
        PUSH AX
        PUSH CX
        PUSH SI
        PUSH DI

        MOV AX,dupCount
        CMP AX,16
        JAE RD_DONE

        MOV DI,OFFSET dupName
        MOV CX,dupCount
        OR  CX,CX
        JZ  RD_SLOT

RD_FIND:
        ADD DI,13
        LOOP RD_FIND

RD_SLOT:
        MOV SI,OFFSET eName
        MOV CX,13
        REP MOVSB

        INC dupCount

RD_DONE:
        POP DI
        POP SI
        POP CX
        POP AX
        RET
RegisterDuplicate ENDP
