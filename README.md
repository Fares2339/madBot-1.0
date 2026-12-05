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

├── gui/

│   ├── madbot_gui.py

│   └── engine.py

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



## Desktop GUI (Python)



`gui/madbot_gui.py` is a graphical front end for the same engine. It runs on Windows, macOS and Linux and needs only Python 3.9+ with Tkinter (included with the python.org installers).



```bash
python3 gui/madbot_gui.py
```



On Windows, use `py gui\madbot_gui.py`.



- **Windows:** uses the bundled `dosbox/DOSBox.exe`.

- **macOS / Linux:** install DOSBox 0.74-3 (from dosbox.com, or your distribution's `dosbox` package). The GUI finds it in `/Applications` or on `PATH`, or you can pick it with **Locate DOSBox…**. You can also set the `MADBOT_DOSBOX` environment variable to the DOSBox executable.



The GUI uses the same folders as `RUN_MADBOT.BAT`:

- `testing/input` for input files

- `testing/archives/ARC` and `testing/archives/ZIP` for archives

- `testing/results` for extracted files

`ARC.EXE` runs inside DOSBox in the background, and its output appears in the **Engine output** panel. ZIP archives are listed with Python's `zipfile` module, because `ARC.EXE` has no ZIP list command. This also checks that each ZIP the engine creates is valid.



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

