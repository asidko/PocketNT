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

The quickest loop needs no APK: build the kernel (25 s for one file), `llvm-strip --strip-debug` it, copy it to the app's `code_cache`
through `/data/local/tmp`, and run the program with it:

`adb shell "run-as com.pocketnt.app.test sh -s KERNEL" < script`, where the script does
`cd files; export TMPDIR=$PWD/../cache POCKETNT_GPU=0 POCKETNT_LOGTIME=1 POCKETNT_SCREEN=$PWD/../cache/screen.bmp; timeout 60 KERNEL --root rootfs --log ../cache/x.log -v 'C:\...'`

One Windows per root: close the app first. In the app itself, start a program with
`am start -S -n com.pocketnt.app.test/com.pocketnt.app.MainActivity --es run "'C:\...'"` and look with `screencap`.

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

## Open work (2026-12-28)

- **#290**, MetaTrader: open, all checks passed. Trading account and live prices not tested.
- **Branch `numa-node`**, from `upstream/main`: Telegram Desktop starts (#200). ARM64 and x64 open; ARM64 reaches the login. Left: run
  `answers` on it, agree the text (3 options), open the pull request.
- **x86 Telegram crashed once**, in the app: c000001d, x86 code of `combase.dll` run as ARM64. 7 later starts were fine. Start it 20 times with
  the kernel of `numa-node` and with ours (`~/PocketNT-build/tools/many.sh`): if only ours crashes, look at `run_unaligned_atomic` for
  32-bit programs (`g_wow`) and fix it in #290.
