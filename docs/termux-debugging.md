# Finding faults on the tablet

For `termux-dev` only; how to build and run is in CLAUDE.md. Read the entry that fits the fault.

- **A blank or wrong part of a window**: `tools/wins.cpp` lists the windows with their rectangles. What is inside, a modern program describes as a
  tree of visuals: `tools/dcomp-dump.py COPY_OF_dcomp.cpp` makes a kernel write that tree, and each texture, to files. A type of 2000 or more that
  the enum there does not name is one we do not draw.
- **Windows' newer interfaces (WinRT) in a small program**, without headers: `python3 -I tools/re/winmd.py FILE.winmd NAME` lists the GUID and the
  methods of one; a method's place in the vtable is 6 + its position.
- **Hard links**: Android refuses `link()` and `FICLONE` in an app's folder, so each further name of a file is a copy and takes its room.
- **"Hangs"**: compare `utime` and `stime` in `/proc/PID/stat` with the clock first. Busy is slowness, idle is waiting. Then
  `POCKETNT_COUNT=10` for the system calls per second, and `kill -USR2 PID` for where a thread is, written to the log. High `stime` with cheap
  system calls means signals: count them by `pc` in `on_fault`. simpleperf cannot record on this tablet.
- **A check that fails**: `-vv` logs every system call, some 10 MB a second, so use `timeout` and delete the log.
  `tools/trace-end.py A.log B.log` finds where two runs part. A program may show its verdict long after the answer that caused it: compare
  every answer with Wine's `dlls/ntdll/tests`, which run on real Windows too. The `-v` log leaves out all but the last calls.
- **Misaligned access**: this processor has no LSE2, so ordered and atomic instructions of x64 code fault at odd addresses.
  `kernel/src/unaligned.cpp` replaces those that do it often. Other threads run that code meanwhile: test with several.
- **Access violation on a page that allows the access**: go by our own records (`AddressSpace`). In a process with several threads this Android
  kernel says SEGV_MAPERR for every fault, and the processor says "translation" for a guard page and for a page that nobody has touched.
- **Office** writes its own log to `AppData\Local\Temp\COMPUTER-DATE-TIME.log` (UTF-16, tabs) with the value `EnableLogging` in
  `HKCU\Software\Microsoft\Office\16.0\Common\Logging`; it names the step that failed. Windows' licence service does not run here: documents open
  with Microsoft's `SharedComputerLicensing` and the policy `ViewerMode`. The installer needs about 10 GB free.
- `[fastfail] code 7` in x64 code is often the translator giving up on an exception at a `pc` it does not know.
- MetaTrader's journals are in `AppData\Roaming\MetaQuotes\Terminal\*\logs`. "3221226505 files compiled" there is 0xC0000409, a crash.
