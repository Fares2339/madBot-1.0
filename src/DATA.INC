
magic       DB 'ARC1'
magicBuf    DB 4 DUP(0)

cmdBuf      DB 130 DUP(0)
tokCnt      DW 0
inTok       DB 0
tokPtr      DW MAXTOK DUP(0)

hArc        DW 0
hIn         DW 0
hOut        DW 0

curTok      DW 0
curName     DW 0
curNameLen  DW 0
fileLen     DW 0
dataLen     DW 0
dataPtr     DW 0
crcLo       DW 0
crcHi       DW 0
rleStart    DW 0
rleMax      DW 0
padW        DW 0
okCount     DW 0
badCount    DW 0
totOrgLo    DW 0
totOrgHi    DW 0
totCmpLo    DW 0
totCmpHi    DW 0
tmpH        DB 0
tmpM        DB 0
tmpS        DB 0

eName       DB 13 DUP(0)
eMethod     DB 0
eOrgLo      DW 0
eOrgHi      DW 0
eCmpLo      DW 0
eCmpHi      DW 0
eCrcLo      DW 0
eCrcHi      DW 0
dupCount    DW 0
dupName     DB 16*13 DUP(0)
dupBuf      DB 13 DUP(0)

zLoc        LABEL BYTE
zlSig       DB 'P','K',3,4
zlVer       DW 20
zlFlag      DW 0
zlMeth      DW 0
zlTime      DW 0
zlDate      DW 0
zlCrcLo     DW 0
zlCrcHi     DW 0
zlCSzLo     DW 0
zlCSzHi     DW 0
zlUSzLo     DW 0
zlUSzHi     DW 0
zlNLen      DW 0
zlXLen      DW 0

zCen        LABEL BYTE
zcSig       DB 'P','K',1,2
zcMade      DW 20
zcNeed      DW 20
zcFlag      DW 0
zcMeth      DW 0
zcTime      DW 0
zcDate      DW 0
zcCrcLo     DW 0
zcCrcHi     DW 0
zcCSzLo     DW 0
zcCSzHi     DW 0
zcUSzLo     DW 0
zcUSzHi     DW 0
zcNLen      DW 0
zcXLen      DW 0
zcCLen      DW 0
zcDisk      DW 0
zcIAtt      DW 0
zcEAttLo    DW 0
zcEAttHi    DW 0
zcOffLo     DW 0
zcOffHi     DW 0

zEnd        LABEL BYTE
zeSig       DB 'P','K',5,6
zeDisk      DW 0
zeCDisk     DW 0
zeNum1      DW 0
zeNum2      DW 0
zeSizeLo    DW 0
zeSizeHi    DW 0
zeOffLo     DW 0
zeOffHi     DW 0
zeCLen      DW 0

zCount      DW 0
zIdx        DW 0
zOffLo      DW 0
zOffHi      DW 0
zCdLo       DW 0
zCdHi       DW 0
zTime       DW 0
zDate       DW 0
recPtr      DW 0
zTab        DB 16*ZREC DUP(0)

msgBanner   DB 'mad8ot 1.0 - tiny archiver in 8086 assembly',13,10,'$'
msgUsage    DB 'Usage:',13,10
            DB '  ARC A archive file1 [file2 ...]   add files',13,10
            DB '  ARC L archive                     list files',13,10
            DB '  ARC X archive                     extract files',13,10
            DB '  ARC Z zipfile file1 [file2 ...]   make a real .ZIP',13,10,'$'
msgIoErr    DB 'DOS error: $'
msgErr2     DB 'File not found.$'
msgErr3     DB 'Path not found.$'
msgErr4     DB 'Too many open files.$'
msgErr5     DB 'Access denied.$'
msgErr6     DB 'Invalid file handle.$'
msgErr8     DB 'Not enough memory.$'
msgErr12    DB 'Invalid access code.$'
msgErr15    DB 'Invalid drive.$'
msgErr19    DB 'Write protected.$'
msgErr21    DB 'Drive not ready.$'
msgErr23    DB 'Data error.$'
msgErr112   DB 'Disk full.$'
msgErrUnknown DB 'Unknown error. Code: $'
msgNotArc   DB 'This is not an ARC1 archive.',13,10,'$'
msgBad      DB 'The archive is damaged.',13,10,'$'
msgCantOpen DB 'Cannot open: $'
msgDuplicate DB 'Duplicate file skipped: $'
msgZipEmpty DB 'No valid files. ZIP archive removed.',13,10,'$'
msgArcExists DB 'Archive already exists, not overwritten.',13,10,'$'
msgTooBig   DB 'File too big (max 18000 bytes), skipped: $'
msgListHdr  DB 'NAME          METHOD     ORIGINAL    PACKED  RATIO  CRC32',13,10,'$'
msgStored   DB 'stored $'
msgRle      DB 'rle    $'
msgNoRatio  DB '  - $'
msgOk       DB '  OK',13,10,'$'
msgCrcBad   DB '  CRC ERROR - file not written',13,10,'$'
msgFiles    DB ' file(s), original $'
msgPacked   DB ', packed $'
msgBytes    DB ' bytes',13,10,'$'
msgExtr     DB 'Extracting $'
msgFileExists DB 'File already exists, skipped: $'
msgBadCnt   DB 'Files with errors: $'

        .DATA?

inBuf       DB MAXFILE DUP(?)
outBuf      DB MAXFILE*2 DUP(?)

        .CODE

