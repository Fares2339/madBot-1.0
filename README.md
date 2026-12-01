# madBot 1.0 – Archive Manager



**A Lightweight Archiving Utility Built with 8086 Assembly**



madBot is a DOS-based archiving utility developed using 8086 Assembly Language. It provides an interactive Windows Batch interface that allows users to create, inspect, and extract archives.



The project runs through a bundled DOSBox environment.



## Features



- **ARC Archive Creation:** Create ARC archives from selected TXT files.

- **Archive Listing:** Display archive contents and file information.

- **Archive Extraction:** Extract files from ARC archives.

- **ZIP Creation:** Generate ZIP archives using the Stored method.

- **RLE Support:** Run-Length Encoding functionality.

- **CRC32:** Checksum calculation.

- **Interactive Menu:** Windows Batch-based interface.

- **Portable DOSBox:** Includes DOSBox executable and required supporting DLL files.



## Technologies



| Technology | Purpose |

|---|---|

| 8086 Assembly | Core archiving engine |

| Windows Batch | User interface and workflow |

| DOSBox | DOS execution environment |

| ARC | Archive format |

| ZIP | ZIP archive format |



## Project Structure



```text

madBot/

├── README.md

├── docs/

├── dosbox/

│   ├── DOSBox.exe

│   ├── SDL.dll

│   └── SDL_net.dll

├── src/

│   ├── ARC.ASM

│   ├── ARC.EXE

│   ├── *.INC

│   └── RUN_MADBOT.BAT

└── testing/

```



## System Requirements



- Windows operating system.

- No separate DOSBox installation is intended to be required.

- The project must remain extracted in its folder structure.



## How to Run



1. Download the project ZIP file from GitHub.

2. Extract the downloaded archive.

3. Open the extracted `madBot` folder.

4. Navigate to the `src` directory.

5. Run `RUN_MADBOT.BAT`.

6. Select an operation from the main menu.



**Important:** Do not move individual files out of their original folders.



## Available Operations



| Option | Operation |

|---|---|

| 1 | Add Files to ARC |

| 2 | List Archive Contents |

| 3 | Extract Archive |

| 4 | Create ZIP Archive |

| 5 | Show Available Files |

| 6 | About madBot |

| 0 | Exit |



## Command-Line Examples



```text

ARC A TEST.ARC FILE1.TXT

ARC L TEST.ARC

ARC X TEST.ARC

ARC Z TEST.ZIP FILE1.TXT

```



## Important Notes



- Archive filenames follow the DOS 8.3 naming convention.

- ZIP creation uses the Stored method without compression.

- The application currently focuses on TXT file selection through its Batch interface.

- The project uses a DOSBox staging directory during execution.

- Portable operation has been tested after relocating the project folder on the development computer. Testing on additional Windows computers is still pending.



## Documentation



Additional technical documentation and software testing reports are available in the `docs` directory.



## Project Information



- **Project:** madBot Archive Manager

- **Version:** 1.0

- **Language:** 8086 Assembly

- **Interface:** Windows Batch

- **Environment:** DOSBox



---



**madBot 1.0 – Simple, Lightweight, and Efficient Archiving.**

