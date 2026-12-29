@AGENTS.md

# This branch: termux-dev

Development on the tablet itself, in Termux. This section stays on `termux-dev`: start pull request branches from `upstream/main`
and bring over only the change. `origin` is our fork, `upstream` is everettjf/PocketNT.

## Build and install

"Our app" is **PocketNT Light**, `com.pocketnt.app.test`: a debug build, so `run-as` reaches its files. `com.pocketnt.app` is the
official release, signed with the maintainer's key. The scripts are in `~/PocketNT-build`, outside the repo; the ones in `scripts/`
want an NDK that Termux lacks.

1. `~/PocketNT-build/kernel.sh` builds the kernel. It links our own `crtbegin_static.c`: with Termux's `crtbegin_dynamic.o` the kernel
   links, but C++ globals are never made and it crashes at the start.
2. `~/PocketNT-build/build.sh` makes `PocketNT-Light.apk` from our Java code and kernel; the other native parts come from the official
   APK. After merging a new upstream release, download that APK and change its name in the script.
3. `adb install -r` keeps Windows and its data, and ends the running Windows. Connecting is in the skill `tablet-adb`.
   Boox freezes the app after each install ("Activity class does not exist"): `adb shell pm enable com.pocketnt.app.test`.

After a kernel change, run `cmd.exe /c ver` with it before installing.

## Test and debug

Without the app and without touching the screen: `~/PocketNT-build/headless.sh` (its first lines list the commands). `push KERNEL`, `run
SECONDS PROGRAM ARG..` in the background, then `still OUT.png` for the screen once it rests, `click X Y OUT.png` for a click and what comes of
it, `log OUT`, `stop`. A kernel builds in 25 s for one file. `XENV='POCKETNT_…=…'` passes the kernel's switches.

- **A Windows of its own**: `ROOT=NAME` is a Windows of its own, made by `headless.sh root`; without it, the app's. One Windows per root: close
  the app first. A new root links to the app's files, so a file that Windows writes to must be a copy in it.
- **Memory**: one Windows at a time, `stop` after each run, and agents take turns. Three left over made Android end Termux with this session
  (`dumpsys activity exit-info com.termux` says LOW_MEMORY). `run` refuses under 2.5 GB.
- **Graphics**: `GPU=1` draws with the tablet's GPU as the app does; without it WARP does, and faults of Adreno's driver do not show.
  `gpu.sh` builds that process, `driver.sh` our DLLs for Windows; `drivers DIR` and `gpu FILE` send them, `BIN=NAME` keeps them apart.
- **Long runs**: `termux-wake-lock` first, or the tablet sleeps with its screen off; `termux-wake-unlock` at the end. Android empties `code_cache`
  when storage runs low: `push` again.
- **Network**: Android cuts it for an app that is not on the screen, and every name fails with code 3. For the test app, some minutes:
  `adb shell cmd deviceidle tempwhitelist -d 3600000 com.pocketnt.app.test`; repeat it before each run.
- **Space**: look at `df` first. `-vv` or a loop of faults writes 1 GB a minute: `XENV=POCKETNT_LOG_LIMIT=50000000`, which `-vv` ignores.
- **From a big program to a small one**: find the call that fails, then write 30 lines that make only that call, for ARM64 and x64
  (`zig c++ -target aarch64-windows-gnu`), send them with `put` and run `C:\t\X.exe`. It answers in 2 s instead of 60, and becomes the test.
- **What does Windows expect?** CONTRIBUTING.md's clean room counts, so look from the outside: print the words behind each argument, write a
  program that sets one property to a known value and see what arrives, try both possible answers. An HRESULT of 0x80070001 is our own 1 coming
  back: some win32k services return an error with 0 for success, others 1 for success. Note for each fact how it was seen: the pull request needs it.

In the app itself, start a program with `am start -S -n com.pocketnt.app.test/com.pocketnt.app.MainActivity --es run "'C:\...'"` and look
with `screencap`.

- **A blank or wrong part of a window**: `tools/wins.cpp` lists the windows with their rectangles. What is inside, a modern program describes as a
  tree of visuals: `tools/dcomp-dump.py COPY_OF_dcomp.cpp` makes a kernel write that tree, and each texture, to files. A type of 2000 or more that
  the enum there does not name is one we do not draw.
- **Windows' newer interfaces (WinRT) in a small program**, without headers: `python3 -I tools/re/winmd.py FILE.winmd NAME` lists the GUID and the
  methods of one; a method's place in the vtable is 6 + its position.
- **Hard links**: Android refuses `link()` and `FICLONE` in an app's folder, so each further name of a file is a copy and takes its room.
- **Tests**: `~/PocketNT-build/guest.sh` runs `tests/guest`; `scripts/test_device.sh` needs a root of its own that is not here. Show that a
  new test fails without the fix: keep the kernel from before.
- **Which program is a process?** `~/PocketNT-build/tools/who.sh`, through `run-as`, prints the command line of each.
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

## Pull requests

- **Text**: the problem as a user sees it, then headed one-line bullets for cause and change, then **Tested on** with what was not
  tested. Show Oleks the full text first. #290 is the model.
- **Branch**: `git worktree add -b NAME DIR upstream/main`, then apply `git diff upstream/main -- kernel tests` there. Push to `origin`.
- **Screenshots**: Oleks' newest in `~/storage/pictures/Screenshots`. Commit them to the branch `pr-assets` of `origin` and link them by
  commit on raw.githubusercontent.com.
- **Before opening**: install the exact code of the pull request and go through what the user does, from the start. For a clean install,
  move the program's folders out of `rootfs` instead of deleting them.

## Open work (2026-12-29)

- **#302**, Office: branch `office-click-to-run` in `~/PocketNT-302`. Word, Excel and PowerPoint show documents in Microsoft's viewer mode. Office
  has two looks, and each draws in its own way: test both. How each fact about Windows was seen: `~/PocketNT-build/office/evidence.md`.
- #290 (MetaTrader) and #306 (Telegram Desktop) are in 0.2.6. Not tested: a trading account, a Telegram login.
- **x86 Telegram crashed once** in 49 starts, in the app with the GPU, on our build: c000001d, x86 code of `combase.dll` run as ARM64. 40 starts
  without the app and the GPU, half of them without the changes of #290, had none. If it comes back, keep the log.
