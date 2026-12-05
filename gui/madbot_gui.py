"""madBot 1.0 - desktop GUI.

A Tkinter front end for the 8086 archive engine (src/ARC.EXE). It does
what src/RUN_MADBOT.BAT does, in a window that works on Windows, macOS and
Linux.

    python3 gui/madbot_gui.py
"""

from __future__ import annotations

import os
import queue
import shutil
import subprocess
import sys
import threading
import time
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, font, messagebox, ttk

sys.path.insert(0, str(Path(__file__).resolve().parent))
import engine  # noqa: E402

APP_TITLE = f"madBot {engine.VERSION} – Archive Manager"


def open_in_file_manager(path: Path) -> None:
    path.mkdir(parents=True, exist_ok=True)
    if sys.platform == "win32":
        os.startfile(path)  # type: ignore[attr-defined]
    elif sys.platform == "darwin":
        subprocess.Popen(["open", str(path)])
    else:
        subprocess.Popen(["xdg-open", str(path)])


def human_size(n: int) -> str:
    return f"{n} B" if n < 1024 else f"{n / 1024:.1f} KB"


def rel(path: Path) -> str:
    try:
        return str(path.relative_to(engine.PROJECT))
    except ValueError:
        return str(path)


class MadBotApp(ttk.Frame):
    def __init__(self, root: tk.Tk):
        super().__init__(root, padding=10)
        self.root = root
        self.engine = engine.Engine()
        self.jobs: queue.Queue = queue.Queue()
        self.busy = False
        self.action_widgets: list[tk.Widget] = []

        engine.ensure_dirs()
        self._build_menu()
        self._build_ui()
        self.grid(sticky="nsew")
        root.columnconfigure(0, weight=1)
        root.rowconfigure(0, weight=1)

        self.refresh()
        self._update_dosbox_label()
        self._log_intro()
        self.root.after(100, self._poll_jobs)

    # ------------------------------------------------------------------ UI

    def _build_menu(self) -> None:
        menubar = tk.Menu(self.root)
        mod = "Command" if sys.platform == "darwin" else "Control"
        acc = "Cmd" if sys.platform == "darwin" else "Ctrl"

        file_menu = tk.Menu(menubar, tearoff=False)
        file_menu.add_command(label="Import Files…", accelerator=f"{acc}+O", command=self.import_files)
        file_menu.add_command(label="Refresh", accelerator=f"{acc}+R", command=self.refresh)
        file_menu.add_separator()
        file_menu.add_command(label="Open Input Folder", command=lambda: open_in_file_manager(engine.INPUT_DIR))
        file_menu.add_command(label="Open Archives Folder", command=lambda: open_in_file_manager(engine.ARC_DIR.parent))
        file_menu.add_command(label="Open Results Folder", command=lambda: open_in_file_manager(engine.RESULTS_DIR))
        file_menu.add_separator()
        file_menu.add_command(label="Locate DOSBox…", command=self.locate_dosbox)
        if sys.platform != "darwin":
            file_menu.add_separator()
            file_menu.add_command(label="Exit", command=self.root.destroy)
        menubar.add_cascade(label="File", menu=file_menu)

        help_menu = tk.Menu(menubar, tearoff=False)
        help_menu.add_command(label="About madBot", command=self.show_about)
        menubar.add_cascade(label="Help", menu=help_menu)
        self.root.config(menu=menubar)

        self.root.bind_all(f"<{mod}-o>", lambda e: self.import_files())
        self.root.bind_all(f"<{mod}-r>", lambda e: self.refresh())

    def _build_ui(self) -> None:
        self.columnconfigure(0, weight=1)
        self.rowconfigure(1, weight=1)

        # Header ------------------------------------------------------------
        header = ttk.Frame(self)
        header.grid(row=0, column=0, sticky="ew", pady=(0, 8))
        header.columnconfigure(1, weight=1)
        title_font = font.nametofont("TkDefaultFont").copy()
        title_font.configure(size=title_font.cget("size") + 6, weight="bold")
        ttk.Label(header, text="madBot", font=title_font).grid(row=0, column=0, sticky="w")
        ttk.Label(
            header,
            text=f"  v{engine.VERSION}  ·  8086 assembly archiver running in DOSBox",
            foreground="gray",
        ).grid(row=0, column=1, sticky="w")
        self.dosbox_label = ttk.Label(header, foreground="gray")
        self.dosbox_label.grid(row=0, column=2, sticky="e", padx=(0, 6))
        ttk.Button(header, text="Locate DOSBox…", command=self.locate_dosbox).grid(row=0, column=3)

        body = ttk.PanedWindow(self, orient="vertical")
        body.grid(row=1, column=0, sticky="nsew")

        top = ttk.PanedWindow(body, orient="horizontal")
        bottom = ttk.PanedWindow(body, orient="horizontal")
        body.add(top, weight=3)
        body.add(bottom, weight=2)

        top.add(self._build_input_pane(top), weight=1)
        top.add(self._build_archive_pane(top), weight=1)
        bottom.add(self._build_contents_pane(bottom), weight=3)
        bottom.add(self._build_log_pane(bottom), weight=2)

        # Status bar ----------------------------------------------------------
        status = ttk.Frame(self)
        status.grid(row=2, column=0, sticky="ew", pady=(8, 0))
        status.columnconfigure(0, weight=1)
        self.status_var = tk.StringVar(value="Ready.")
        ttk.Label(status, textvariable=self.status_var).grid(row=0, column=0, sticky="w")
        self.progress = ttk.Progressbar(status, mode="indeterminate", length=160)
        self.progress.grid(row=0, column=1, sticky="e")
        self.progress.grid_remove()  # shown only while a job runs

    def _build_input_pane(self, parent) -> ttk.Frame:
        frame = ttk.Labelframe(parent, text="  1 · Input files  (testing/input)  ", padding=8)
        frame.columnconfigure(0, weight=1)
        frame.rowconfigure(0, weight=1)

        self.input_tree = ttk.Treeview(
            frame, columns=("size", "status"), selectmode="extended", height=8
        )
        self.input_tree.heading("#0", text="File", anchor="w")
        self.input_tree.heading("size", text="Size", anchor="e")
        self.input_tree.heading("status", text="Status", anchor="w")
        self.input_tree.column("#0", width=170, stretch=True)
        self.input_tree.column("size", width=70, anchor="e", stretch=False)
        self.input_tree.column("status", width=150, stretch=False)
        self.input_tree.tag_configure("bad", foreground="gray")
        self.input_tree.grid(row=0, column=0, sticky="nsew")
        sb = ttk.Scrollbar(frame, orient="vertical", command=self.input_tree.yview)
        sb.grid(row=0, column=1, sticky="ns")
        self.input_tree.configure(yscrollcommand=sb.set)
        self.input_tree.bind("<<TreeviewSelect>>", self._on_input_select)

        row = ttk.Frame(frame)
        row.grid(row=1, column=0, columnspan=2, sticky="ew", pady=(6, 0))
        ttk.Button(row, text="Import…", command=self.import_files).pack(side="left")
        ttk.Button(row, text="Select All", command=self.select_all_inputs).pack(side="left", padx=4)
        ttk.Button(row, text="Open Folder", command=lambda: open_in_file_manager(engine.INPUT_DIR)).pack(side="left")
        self.selection_var = tk.StringVar(value="No files selected")
        ttk.Label(row, textvariable=self.selection_var, foreground="gray").pack(side="right")

        create = ttk.Frame(frame)
        create.grid(row=2, column=0, columnspan=2, sticky="ew", pady=(10, 0))
        ttk.Label(create, text="New archive name:").pack(side="left")
        self.name_var = tk.StringVar()
        vcmd = (self.register(lambda s: len(s) <= 12), "%P")
        name_entry = ttk.Entry(create, textvariable=self.name_var, width=12, validate="key", validatecommand=vcmd)
        name_entry.pack(side="left", padx=(6, 8))
        name_entry.bind("<Return>", lambda e: self.create_archive("ARC"))
        b1 = ttk.Button(create, text="Create .ARC", command=lambda: self.create_archive("ARC"))
        b2 = ttk.Button(create, text="Create .ZIP", command=lambda: self.create_archive("ZIP"))
        b1.pack(side="left")
        b2.pack(side="left", padx=(4, 0))
        self.action_widgets += [b1, b2]
        ttk.Label(
            frame,
            text="Up to 8 letters, digits or _ · DOS 8.3 file names · max 18,000 bytes per file",
            foreground="gray",
        ).grid(row=3, column=0, columnspan=2, sticky="w", pady=(4, 0))
        return frame

    def _build_archive_pane(self, parent) -> ttk.Frame:
        frame = ttk.Labelframe(parent, text="  2 · Archives  (testing/archives)  ", padding=8)
        frame.columnconfigure(0, weight=1)
        frame.rowconfigure(0, weight=1)

        self.archive_tree = ttk.Treeview(
            frame, columns=("type", "size", "modified"), selectmode="browse", height=8
        )
        self.archive_tree.heading("#0", text="Archive", anchor="w")
        self.archive_tree.heading("type", text="Type", anchor="w")
        self.archive_tree.heading("size", text="Size", anchor="e")
        self.archive_tree.heading("modified", text="Modified", anchor="w")
        self.archive_tree.column("#0", width=140, stretch=True)
        self.archive_tree.column("type", width=50, stretch=False)
        self.archive_tree.column("size", width=70, anchor="e", stretch=False)
        self.archive_tree.column("modified", width=130, stretch=False)
        self.archive_tree.grid(row=0, column=0, sticky="nsew")
        sb = ttk.Scrollbar(frame, orient="vertical", command=self.archive_tree.yview)
        sb.grid(row=0, column=1, sticky="ns")
        self.archive_tree.configure(yscrollcommand=sb.set)
        self.archive_tree.bind("<Double-1>", lambda e: self.list_archive())
        self.archive_tree.bind("<Return>", lambda e: self.list_archive())
        self.archive_tree.bind("<<TreeviewSelect>>", lambda e: self._update_buttons())

        row = ttk.Frame(frame)
        row.grid(row=1, column=0, columnspan=2, sticky="ew", pady=(6, 0))
        self.list_btn = ttk.Button(row, text="List Contents", command=self.list_archive)
        self.extract_btn = ttk.Button(row, text="Extract to Results", command=self.extract_archive)
        self.list_btn.pack(side="left")
        self.extract_btn.pack(side="left", padx=4)
        ttk.Button(row, text="Open Results", command=lambda: open_in_file_manager(engine.RESULTS_DIR)).pack(side="left")
        self.action_widgets += [self.list_btn, self.extract_btn]
        ttk.Label(
            frame,
            text="Double-click an archive to list it · ZIPs are listed with Python's zipfile",
            foreground="gray",
        ).grid(row=2, column=0, columnspan=2, sticky="w", pady=(4, 0))
        return frame

    def _build_contents_pane(self, parent) -> ttk.Frame:
        self.contents_frame = ttk.Labelframe(parent, text="  Archive contents  ", padding=8)
        frame = self.contents_frame
        frame.columnconfigure(0, weight=1)
        frame.rowconfigure(0, weight=1)
        cols = ("method", "original", "packed", "ratio", "crc")
        self.contents_tree = ttk.Treeview(frame, columns=cols, selectmode="none", height=6)
        self.contents_tree.heading("#0", text="Name", anchor="w")
        self.contents_tree.column("#0", width=140, stretch=True)
        for col, text, width, anchor in (
            ("method", "Method", 70, "w"),
            ("original", "Original", 80, "e"),
            ("packed", "Packed", 80, "e"),
            ("ratio", "Ratio", 60, "e"),
            ("crc", "CRC32", 90, "w"),
        ):
            self.contents_tree.heading(col, text=text, anchor=anchor)
            self.contents_tree.column(col, width=width, anchor=anchor, stretch=False)
        self.contents_tree.grid(row=0, column=0, sticky="nsew")
        sb = ttk.Scrollbar(frame, orient="vertical", command=self.contents_tree.yview)
        sb.grid(row=0, column=1, sticky="ns")
        self.contents_tree.configure(yscrollcommand=sb.set)
        self.contents_summary = tk.StringVar(value="List an archive to see what's inside.")
        ttk.Label(frame, textvariable=self.contents_summary, foreground="gray").grid(
            row=1, column=0, columnspan=2, sticky="w", pady=(4, 0)
        )
        return frame

    def _build_log_pane(self, parent) -> ttk.Frame:
        frame = ttk.Labelframe(parent, text="  Engine output  ", padding=8)
        frame.columnconfigure(0, weight=1)
        frame.rowconfigure(0, weight=1)
        mono = font.nametofont("TkFixedFont")
        self.log = tk.Text(frame, height=8, width=60, wrap="none", font=mono, state="disabled",
                           borderwidth=0, highlightthickness=0, padx=6, pady=4)
        self.log.grid(row=0, column=0, sticky="nsew")
        sb = ttk.Scrollbar(frame, orient="vertical", command=self.log.yview)
        sb.grid(row=0, column=1, sticky="ns")
        self.log.configure(yscrollcommand=sb.set)
        bold = mono.copy()
        bold.configure(weight="bold")
        self.log.tag_configure("cmd", foreground="#3b82f6", font=bold)
        self.log.tag_configure("err", foreground="#dc2626")
        self.log.tag_configure("warn", foreground="#d97706")
        self.log.tag_configure("ok", foreground="#16a34a")
        self.log.tag_configure("dim", foreground="gray")
        ttk.Button(frame, text="Clear", command=self.clear_log).grid(row=1, column=0, sticky="e", pady=(4, 0))
        return frame

    # ------------------------------------------------------------ helpers

    def _log(self, text: str, tag: str | None = None) -> None:
        self.log.configure(state="normal")
        self.log.insert("end", text, tag or ())
        self.log.see("end")
        self.log.configure(state="disabled")

    def _log_output(self, output: str) -> None:
        for line in output.splitlines():
            tag = None
            if any(m in line for m in engine.ERROR_MARKERS):
                tag = "err"
            elif any(m in line for m in engine.WARNING_MARKERS):
                tag = "warn"
            elif line.strip() == "OK" or line.endswith("CRC check: OK"):
                tag = "ok"
            elif line.startswith("mad8ot"):
                tag = "dim"
            self._log(line + "\n", tag)

    def clear_log(self) -> None:
        self.log.configure(state="normal")
        self.log.delete("1.0", "end")
        self.log.configure(state="disabled")

    def _log_intro(self) -> None:
        self._log(f"madBot {engine.VERSION} GUI ready.\n", "dim")
        self._log(f"Project: {engine.PROJECT}\n", "dim")
        if not self.engine.dosbox:
            self._log("DOSBox was not found. Install it or use 'Locate DOSBox…'.\n", "err")

    def _update_dosbox_label(self) -> None:
        if self.engine.dosbox:
            exe = Path(self.engine.dosbox)
            app = next((p for p in exe.parents if p.suffix == ".app"), None)
            self.dosbox_label.configure(text=f"DOSBox: {(app or exe).name} ✓", foreground="gray")
        else:
            self.dosbox_label.configure(text="DOSBox not found", foreground="#dc2626")
        self._update_buttons()

    def _update_buttons(self) -> None:
        archive = self.selected_archive()
        ready = not self.busy and bool(self.engine.dosbox)
        for w in self.action_widgets:
            w.state(["!disabled"] if ready else ["disabled"])
        if archive is None:
            self.list_btn.state(["disabled"])
            self.extract_btn.state(["disabled"])
        else:
            if archive.suffix.upper() == ".ZIP" and not self.busy:
                self.list_btn.state(["!disabled"])  # ZIP listing doesn't need DOSBox
            if archive.suffix.upper() != ".ARC":
                self.extract_btn.state(["disabled"])

    def _on_input_select(self, _event=None) -> None:
        n = len(self.selected_inputs())
        self.selection_var.set(f"{n} file{'s' if n != 1 else ''} selected" if n else "No files selected")

    def selected_inputs(self) -> list[Path]:
        return [Path(iid) for iid in self.input_tree.selection()]

    def selected_archive(self) -> Path | None:
        sel = self.archive_tree.selection()
        return Path(sel[0]) if sel else None

    def select_all_inputs(self) -> None:
        good = [iid for iid in self.input_tree.get_children() if "bad" not in self.input_tree.item(iid, "tags")]
        self.input_tree.selection_set(good)

    def refresh(self, select_archive: Path | None = None) -> None:
        keep_inputs = set(self.input_tree.selection())
        keep_archive = str(select_archive) if select_archive else (
            self.archive_tree.selection()[0] if self.archive_tree.selection() else None
        )

        self.input_tree.delete(*self.input_tree.get_children())
        for p in engine.list_input_files():
            problem = engine.input_file_problem(p)
            self.input_tree.insert(
                "", "end", iid=str(p), text=p.name,
                values=(human_size(p.stat().st_size), f"⚠ {problem}" if problem else "ready"),
                tags=("bad",) if problem else (),
            )
        self.input_tree.selection_set([i for i in keep_inputs if self.input_tree.exists(i)])

        self.archive_tree.delete(*self.archive_tree.get_children())
        for p in engine.list_archives():
            st = p.stat()
            self.archive_tree.insert(
                "", "end", iid=str(p), text=p.name,
                values=(p.suffix[1:].upper(), human_size(st.st_size),
                        time.strftime("%Y-%m-%d %H:%M", time.localtime(st.st_mtime))),
            )
        if keep_archive and self.archive_tree.exists(keep_archive):
            self.archive_tree.selection_set(keep_archive)
            self.archive_tree.see(keep_archive)
        self._on_input_select()
        self._update_buttons()

    # ------------------------------------------------------------ background jobs

    def _start(self, label: str, work, done) -> None:
        """Run work() on a thread so the window stays responsive."""
        self.busy = True
        self._update_buttons()
        self.status_var.set(label)
        self.progress.grid()
        self.progress.start(12)

        def runner():
            try:
                self.jobs.put((done, work(), None))
            except Exception as exc:  # reported in the UI thread
                self.jobs.put((done, None, exc))

        threading.Thread(target=runner, daemon=True).start()

    def _poll_jobs(self) -> None:
        try:
            while True:
                done, result, exc = self.jobs.get_nowait()
                self.busy = False
                self.progress.stop()
                self.progress.grid_remove()
                self._update_buttons()
                done(result, exc)
        except queue.Empty:
            pass
        self.root.after(100, self._poll_jobs)

    def _report(self, result: engine.Result | None, exc: Exception | None, what: str) -> bool:
        """Log a finished job. Returns True if it succeeded."""
        if exc is not None:
            msg = str(exc) if isinstance(exc, engine.EngineError) else f"{type(exc).__name__}: {exc}"
            self._log(f"✗ {msg}\n\n", "err")
            self.status_var.set(f"{what} failed.")
            messagebox.showerror(APP_TITLE, msg, parent=self.root)
            return False
        self._log_output(result.output)
        if result.has_errors:
            self.status_var.set(f"{what} finished with errors – see Engine output.")
        elif result.has_warnings:
            self.status_var.set(f"{what} finished with warnings – see Engine output.")
        else:
            self.status_var.set(f"{what} finished.")
        return not result.has_errors

    def _show_entries(self, title: str, result: engine.Result) -> None:
        self.contents_frame.configure(text=f"  Contents of {title}  ")
        self.contents_tree.delete(*self.contents_tree.get_children())
        for e in result.entries:
            self.contents_tree.insert(
                "", "end", text=e.name,
                values=(e.method, f"{e.original:,}", f"{e.packed:,}", e.ratio, e.crc),
            )
        total_o = sum(e.original for e in result.entries)
        total_p = sum(e.packed for e in result.entries)
        n = len(result.entries)
        self.contents_summary.set(
            f"{n} file{'s' if n != 1 else ''} · {total_o:,} bytes original · {total_p:,} bytes packed"
            if n else "No entries found."
        )

    # ------------------------------------------------------------ actions

    def _command_line(self, text: str) -> None:
        self._log(f"> {text}\n", "cmd")

    def create_archive(self, kind: str, replace: bool = False) -> None:
        if self.busy:
            return
        name = engine.strip_archive_ext(self.name_var.get())
        problem = engine.archive_name_problem(name)
        if problem:
            messagebox.showwarning(APP_TITLE, problem, parent=self.root)
            return
        files = self.selected_inputs()
        if not files:
            messagebox.showwarning(APP_TITLE, "Select one or more input files first.", parent=self.root)
            return
        bad = [f"{f.name}: {engine.input_file_problem(f)}" for f in files if engine.input_file_problem(f)]
        if bad:
            messagebox.showwarning(
                APP_TITLE, "ARC.EXE can't use these files:\n\n" + "\n".join(bad), parent=self.root
            )
            return

        archive = f"{name.upper()}.{kind}"
        target = (engine.ARC_DIR if kind == "ARC" else engine.ZIP_DIR) / archive
        if target.exists() and not replace:
            if not messagebox.askyesno(
                APP_TITLE,
                f"{archive} already exists and the engine won't overwrite it.\n\n"
                "Replace it with a new archive?",
                icon="warning", parent=self.root,
            ):
                return
            replace = True

        letter = "A" if kind == "ARC" else "Z"
        self._command_line(f"ARC {letter} {archive} " + " ".join(f.name.upper() for f in files))

        def done(result, exc):
            if self._report(result, exc, f"Create {archive}"):
                if result.saved:
                    self._log(f"Saved {rel(result.saved[0])}\n\n", "ok")
                    self.refresh(select_archive=result.saved[0])
                    self._show_entries(archive, result)
                else:
                    self._log("No archive was produced.\n\n", "warn")
            else:
                self._log("\n")

        self._start(
            f"Creating {archive} in DOSBox…",
            lambda: self.engine.create(kind, name, files, replace=replace),
            done,
        )

    def list_archive(self) -> None:
        archive = self.selected_archive()
        if self.busy or archive is None:
            return
        is_zip = archive.suffix.upper() == ".ZIP"
        if not is_zip and not self.engine.dosbox:
            self.locate_dosbox()
            return
        self._command_line(f"ARC L {archive.name}" if not is_zip else f"list {archive.name}  (Python zipfile)")

        def done(result, exc):
            self._report(result, exc, f"List {archive.name}")
            self._log("\n")
            if result is not None:
                self._show_entries(archive.name, result)

        self._start(f"Listing {archive.name}…", lambda: self.engine.list(archive), done)

    def extract_archive(self) -> None:
        archive = self.selected_archive()
        if self.busy or archive is None or archive.suffix.upper() != ".ARC":
            return
        self._command_line(f"ARC X {archive.name}")

        def done(result, exc):
            ok = self._report(result, exc, f"Extract {archive.name}")
            if result is not None:
                if result.saved:
                    self._log(f"Copied {len(result.saved)} file(s) to {rel(engine.RESULTS_DIR)}:\n", "ok")
                    for p in result.saved:
                        note = "  (replaced older copy)" if p in result.replaced else ""
                        self._log(f"  {p.name}{note}\n", "ok")
                elif ok:
                    self._log("No files were extracted.\n", "warn")
            self._log("\n")

        self._start(f"Extracting {archive.name} in DOSBox…", lambda: self.engine.extract(archive), done)

    def import_files(self) -> None:
        paths = filedialog.askopenfilenames(
            parent=self.root, title="Import text files into testing/input",
            filetypes=[("Text files", "*.txt *.TXT"), ("All files", "*")],
        )
        if not paths:
            return
        engine.INPUT_DIR.mkdir(parents=True, exist_ok=True)
        imported, skipped = [], []
        for raw in paths:
            src = Path(raw)
            dest = engine.INPUT_DIR / src.name.upper()
            if src.suffix.upper() != ".TXT":
                skipped.append(f"{src.name}: only .TXT files are used")
                continue
            problem = engine.input_file_problem(src)
            if problem:
                skipped.append(f"{src.name}: {problem}")
                continue
            if src.resolve() == dest.resolve():
                continue
            if dest.exists() and not messagebox.askyesno(
                APP_TITLE, f"{dest.name} is already in testing/input. Replace it?", parent=self.root
            ):
                continue
            shutil.copy2(src, dest)
            imported.append(dest)
        self.refresh()
        if imported:
            self.input_tree.selection_set([str(p) for p in imported])
            self._log(f"Imported {len(imported)} file(s) into {rel(engine.INPUT_DIR)}.\n\n", "ok")
        if skipped:
            messagebox.showwarning(
                APP_TITLE,
                "Some files were not imported (the engine needs DOS 8.3 names "
                f"and files up to {engine.MAX_FILE_SIZE:,} bytes):\n\n" + "\n".join(skipped),
                parent=self.root,
            )

    def locate_dosbox(self) -> None:
        if sys.platform == "win32":
            types = [("DOSBox", "DOSBox.exe dosbox*.exe"), ("Programs", "*.exe")]
        else:
            types = [("All files", "*")]
        start = "/Applications" if sys.platform == "darwin" else str(engine.PROJECT)
        path = filedialog.askopenfilename(parent=self.root, title="Locate DOSBox", initialdir=start, filetypes=types)
        if not path:
            return
        exe = engine.resolve_dosbox(path)
        if not exe:
            messagebox.showerror(APP_TITLE, f"That doesn't look like a DOSBox program:\n{path}", parent=self.root)
            return
        self.engine.dosbox = exe
        self._update_dosbox_label()
        self._log(f"Using DOSBox: {exe}\n\n", "dim")

    def show_about(self) -> None:
        messagebox.showinfo(
            "About madBot",
            f"madBot Archive Manager {engine.VERSION}\n\n"
            "A lightweight archiver written in 8086 assembly.\n\n"
            "• Create ARC archives (stored / RLE)\n"
            "• List and extract ARC archives\n"
            "• Create ZIP archives (stored method)\n"
            "• CRC32 integrity checking\n\n"
            "This GUI runs src/ARC.EXE inside DOSBox, the same way "
            "RUN_MADBOT.BAT does.",
            parent=self.root,
        )


def main() -> None:
    root = tk.Tk()
    root.title(APP_TITLE)
    root.geometry("1040x700")
    root.minsize(820, 540)
    if sys.platform.startswith("linux"):
        ttk.Style(root).theme_use("clam")
    MadBotApp(root)
    root.mainloop()


if __name__ == "__main__":
    main()
