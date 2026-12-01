# madBot 1.0 – Archive Manager

**A Lightweight 8086 Assembly Archiving Utility**

## 1. Project Overview

madBot is a command-line archiving utility developed using 8086 Assembly Language.

The project provides basic file archiving operations, including creating archives, listing their contents, extracting files, and creating ZIP archives.

The application runs in a DOS environment using DOSBox, with a Windows Batch interface for easier interaction.

## 2. Features

- **Create ARC Archives:** Add files to an ARC archive.
- **List Archive Contents:** Display information about files stored in an archive.
- **Extract Archives:** Extract files from existing ARC archives.
- **Create ZIP Archives:** Generate ZIP archives using the Stored method.
- **RLE Compression:** Support for Run-Length Encoding compression.
- **CRC32 Checksum:** Integrity checking using CRC32.
- **Interactive Interface:** Easy-to-use menu through Windows Batch.
- **File Selection:** Select available TXT files using numbered options.

## 3. Technologies Used

| Technology | Purpose |
|---|---|
| 8086 Assembly | Core archiving engine |
| DOSBox | DOS execution environment |
| Windows Batch | Graphical-style command-line interface |
| ARC Format | Main archive format |
| ZIP Format | ZIP archive creation |

## 4. System Requirements

- Windows operating system.
- DOSBox 0.74-3.
- ARC.EXE executable.
- RUN_MADBOT.BAT launcher.

## 5. How to Run

1. Make sure DOSBox is installed.
2. Place the project files inside:

   `D:\asm\arc_split\src`

3. Make sure `ARC.EXE` exists in the project directory.
4. Run `RUN_MADBOT.BAT`.
5. Select an operation from the main menu.

## 6. Available Operations

| Option | Operation | Description |
|---|---|---|
| 1 | Add Files to ARC | Create an ARC archive |
| 2 | List Archive Contents | Display archive information |
| 3 | Extract Archive | Extract archived files |
| 4 | Create ZIP Archive | Create a ZIP archive |
| 5 | Show Available Files | Display available TXT files |
| 6 | About madBot | Display project information |
| 0 | Exit | Close the application |

## 7. Command-Line Usage

The archive engine supports the following commands:

### Create an ARC archive

`ARC A TEST.ARC FILE1.TXT`

### List archive contents

`ARC L TEST.ARC`

### Extract an ARC archive

`ARC X TEST.ARC`

### Create a ZIP archive

`ARC Z TEST.ZIP FILE1.TXT`

## 8. Important Notes

- Archive names should follow the DOS 8.3 naming convention.
- The Batch interface automatically adds the appropriate archive extension.
- The ZIP creation mode uses Stored entries without compression.
- The ARC engine supports RLE compression.
- Existing archive files are not overwritten.
- Existing extracted files may be skipped to avoid overwriting them.
- The Batch interface currently displays available TXT files for selection.

## 9. Project Information

**Project Name:** madBot Archive Manager  
**Version:** 1.0  
**Programming Language:** 8086 Assembly  
**Execution Environment:** DOSBox  
**Interface:** Windows Batch  

---

**madBot 1.0 – Simple, Lightweight, and Efficient Archiving.**