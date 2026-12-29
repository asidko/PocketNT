@AGENTS.md

# This branch: termux-dev

Development on the tablet itself, in Termux. This section stays on `termux-dev`: start pull request branches from `upstream/main`
and bring over only the change. `origin` is our fork, `upstream` is everettjf/PocketNT.

## Working from an Android device

- **One manager**: one session talks with the user. The others work and report to it, questions included. If the user types into the window
  of one of them, it answers in a line and passes on their exact words.
- **Workers get a deadline** and one next step each, and tests run beside each other where memory allows. `~/PocketNT-build/tools/watch.py` in a Monitor
  tells of a step over 3 minutes and of a worker that rests: put the sessions' files into its `W` first.
- **A worker that is stuck**: every step has a `timeout` of 2 minutes, or runs in the background with a log. When one takes over 3, read its command
  and look with `ps` at what it waits for. If nothing works there any more, end that process, not the worker, and tell it why and what comes next.
- **A fault we find, we fix**, without asking first. The user decides on deleting their files and on a force-push.
- **Every text that goes out in the user's name**, a comment as much as a pull request, waits for their yes to exactly that text. Ask for it by itself: a
  "yes" to two questions at once counts for neither.
- **The screen is the user's**: test without the app on it, and say so before it has to come up. The finished result they want to see, once, before the
  pull request: its exact build installed, the programs it is about open, PocketNT in front and left there.

## Build and install

"Our app" is **PocketNT Light**, `com.pocketnt.app.test`: a debug build, so `run-as` reaches its files. `com.pocketnt.app` is the
official release, signed with the maintainer's key. The scripts are in `~/PocketNT-build`, outside the repo; the ones in `scripts/`
want an NDK that Termux lacks.

1. `~/PocketNT-build/kernel.sh` builds the kernel. It links our own `crtbegin_static.c`: with Termux's `crtbegin_dynamic.o` the kernel
   links, but C++ globals are never made and it crashes at the start. `kernel.sh DIR` takes another worktree, and `JOBS=2`
   leaves room for another session's Windows.
2. `~/PocketNT-build/build.sh` makes `PocketNT-Light.apk` from our Java code and kernel; the other native parts come from the official
   APK. After merging a new upstream release, download that APK and change its name in the script. `build.sh DIR NAME` takes another worktree.
   It takes our own shell, DLLs and GPU process if they are built, and prints "own" for each: after a change in `shell/`, run
   `scripts/build_shell.sh` first, for the others see "Graphics" below.
3. `adb install -r` keeps Windows and its data, and ends the running Windows. Connecting is in the skill `tablet-adb`.
   Boox freezes the app after each install ("Activity class does not exist"): `adb shell pm enable com.pocketnt.app.test`.

After a kernel change, run `cmd.exe /c ver` with it before installing.

## Test and debug

Without the app and without touching the screen: `~/PocketNT-build/headless.sh` (its first lines list the commands). `push KERNEL`, `run
SECONDS PROGRAM ARG..` in the background, then `still OUT.png` for the screen once it rests, `click X Y OUT.png` for a click and what comes of
it, `log OUT`, `stop`. A kernel builds in 25 s for one file. `XENV='POCKETNT_…=…'` passes the kernel's switches.

- **A Windows of its own**: `ROOT=NAME` is a Windows of its own, made by `headless.sh root`. One Windows per root. A new root links to the app's
  files, so a file that Windows writes to must be a copy in it. Set `ROOT` and `BIN` in every single call, as variables do not outlive it: a `stop`
  without `ROOT` closes the app and its Windows, whoever works in it. While `office-alone` is there, such calls need `OFFICE=1`.
- **One owner per root**: before you delete or stop one, look right then whether something runs in it, also if you made it. Another session may use it.
- **The screen's real size**: `SIZE=2560x1600`. The default is 1280x800, and faults of Adreno's driver depend on the size of a picture.
- **Memory**: `stop` after each run. Three Windows left over made Android end Termux with every session in it (`dumpsys activity exit-info
  com.termux` says LOW_MEMORY). `run` refuses under 2.5 GB. Beside another session's Windows, start one small job at a time, with over 4.5 GB
  available (`free -m`), its own `ROOT` and `BIN`, and builds with `nice` and `-j2`.
- **The tablet for one session alone**, for timing, an installation or the app: `touch $TMPDIR/office-alone`, and remove it after. While it is there,
  every other session stops its Windows and waits.
- **Graphics**: `GPU=1` draws with the tablet's GPU as the app does; without it WARP does, and faults of Adreno's driver do not show.
  `gpu.sh` builds that process, `driver.sh` our DLLs for Windows; `drivers DIR` and `gpu FILE` send them, `BIN=NAME` keeps them apart.
- **Waiting for a script**: by its PID or a line in its log. `pgrep -f NAME` finds the waiting shell itself, so it never ends.
- **Long runs**: `termux-wake-lock` first, or the tablet sleeps with its screen off; `termux-wake-unlock` at the end. Android empties `code_cache`
  when storage runs low: `push` again.
- **Network**: Android cuts it for an app that is not on the screen: every name fails with code 3, every connection times out. `run` keeps it open
  to its end. By hand, `adb shell cmd deviceidle tempwhitelist -d 300000 com.pocketnt.app.test` gives 5 minutes, the most that Android allows.
- **Space**: look at `df` first. `roots/NAME.images` is a cache of 1 to 4 GB that the kernel makes again: delete it when the root's runs are over.
  `-vv` or a loop of faults writes 1 GB a minute: `XENV=POCKETNT_LOG_LIMIT=50000000`, which `-vv` ignores.
- **From a big program to a small one**: find the call that fails, then write 30 lines that make only that call, for ARM64 and x64
  (`zig c++ -target aarch64-windows-gnu`), send them with `put` and run `C:\t\X.exe`. It answers in 2 s instead of 60, and becomes the test.
- **What does Windows expect?** CONTRIBUTING.md's clean room counts, so look from the outside: print the words behind each argument, write a
  program that sets one property to a known value and see what arrives, try both possible answers. An HRESULT of 0x80070001 is our own 1 coming
  back: some win32k services return an error with 0 for success, others 1 for success. Note for each fact how it was seen: the pull request needs it.

In the app itself, start a program with this line in a script that `adb shell sh` runs, and look with `screencap`. Tabs separate the arguments, and a
quote mark inside becomes part of the file's name:
`am start -S -n com.pocketnt.app.test/com.pocketnt.app.MainActivity --es run "$(printf 'pntshell.exe\trun\tC:\\t\\X.cmd')"`

- **A blank or wrong part of a window**: `tools/wins.cpp` lists the windows with their rectangles. What is inside, a modern program describes as a
  tree of visuals: `tools/dcomp-dump.py COPY_OF_dcomp.cpp` makes a kernel write that tree, and each texture, to files. A type of 2000 or more that
  the enum there does not name is one we do not draw.
- **Windows' newer interfaces (WinRT) in a small program**, without headers: `python3 -I tools/re/winmd.py FILE.winmd NAME` lists the GUID and the
  methods of one; a method's place in the vtable is 6 + its position.
- **Hard links**: Android refuses `link()` and `FICLONE` in an app's folder, so each further name of a file is a copy and takes its room.
- **Fail here without our changes, too**: `keystore`, `managed32`, `prefer32`, `signed`; for x86 `threads` and `packet`; until #467 is in, `fibers`,
  `codedata` and now and then `x64`. Run anything else that differs some 25 times with upstream's kernel before you call it known.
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

- **What goes in one**: a finished solution for the user. Split work only where each part alone is one; otherwise it is a single pull request,
  however large.
- **Text**: about 70 words, as a developer writes it: what a user sees, the cause with its exact error, the change, what was run on which device.
  Only what was done, no list of what was not. Neutral, without "I" and "my".
  `~/PocketNT-build/send/msi.md` is the model. Show the user the full text first, one at a time; if
  they do not like it, three options. `~/PocketNT-build/tools/send.sh` opens the pull request with it.
- **Branch**: `git worktree add -b NAME DIR upstream/main`, then apply `git diff upstream/main -- kernel tests` there. Push to `origin`.
  Upstream takes in 50 to 250 commits a day: `git fetch upstream` and rebase before the final build, so that what was tested is what is sent.
  Read what is new before starting, too: upstream may have fixed the same. An open pull request that conflicts gets `upstream/main` merged into its
  branch, is tested again and pushed, without force.
- **Screenshots**: every pull request has some, with the word Before or After above each, or just one where that makes no sense, cut to what matters
  (`~/PocketNT-build/tools/crop.py`). A console has a window only if the desktop starts it: `run` a script with `wscript.exe` that starts
  `pntshell.exe`, waits 6 s and then starts the program. The user's newest are in `~/storage/pictures/Screenshots`. `send.sh` puts them on the branch
  `pr-assets` of `origin` and links them by commit.
- **Squash**: a pull request goes out as one commit, so squash the branch before its first push. One that is already open stays as it is
  up to 5 commits; with more, ask the user, as squashing needs a force-push.
- **Order**: `/simplify` over the change, then the final build and the last round of tests, then the pull request.
- **After opening**: watch its checks. A red one is ours to fix, also if the fault is upstream's: read the job's log and find the cause before a
  second run.
- **Issues**: `Fixes #N` at the end of the text, if the change solves all of the issue. Otherwise a comment of about 20 words, if the issue's log
  shows our fault. The tablet's name there is "Legion Tab 2023 (Snapdragon 8+ Gen 1)". Link the exact installer that was tested.
- **Commit address**: GitHub's noreply one. `git log -1 --format='%ae %ce'` before the first push.
- **Before opening**: install the exact code of the pull request and go through what the user does, from the start. For a clean install,
  move the program's folders out of `rootfs` instead of deleting them.

## Open work (2026-12-29)

Open: #459 (files move between C: and D:), #460 (icons next to the clock, and the processor's counters), #462 (installers made with Inno Setup),
#465 (32-bit programs that crash at random), #466 (our taskbar after WinRust has closed), #467 (crashes on Linux 5.10) and #470 (`.msi` files
from 32-bit programs). Next, one pull request each, in this order:

- **#302**, Office: `office-302`, `~/PocketNT-302b`. Word, Excel and PowerPoint show documents in Microsoft's viewer mode. Office has two looks, and
  each draws in its own way: test both. How each fact about Windows was seen: `~/PocketNT-build/office/evidence.md`. What the kernel evaluates of the
  scrolling's bindings looks doubled with `tracker.cpp`, but Excel's row numbers need it. The clean installation works. Left: the demo, the text.
- **Hard links without copies**: `hard-links`, `~/PocketNT-links`. A mistake loses files. Left: the runs in Windows, 25 of `hardlinks`, the runs with
  kills, and Android 10, which we do not have.

A setting that starts another desktop instead of ours is kept for later: `taskbar-choice`, `~/PocketNT-taskbar`.

Seen, not fixed: uninstalling WinRust leaves an error box, "Windows cannot access the specified device", with upstream's shell, too.

#290 (MetaTrader) and #306 (Telegram Desktop) are in 0.2.6. Not tested: a trading account, a Telegram login.
