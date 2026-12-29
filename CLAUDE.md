@AGENTS.md

# This branch: termux-dev

Development on the tablet itself, in Termux. This section stays on `termux-dev`: start pull request branches from `upstream/main`
and bring over only the change. `origin` is our fork, `upstream` is everettjf/PocketNT.

## Working from an Android device

- **One manager**: one session talks with the user. The others work and report to it, questions included. If the user types into the window
  of one of them, it answers in a line and passes on their exact words.
- **Workers get a deadline** and one next step each, and tests run beside each other where memory allows. `~/PocketNT-build/tools/watch-workers.py
  NAME=TRANSCRIPT..` in a Monitor tells of a step over 3 minutes and of a worker that rests; one that waits for its turn is not stuck.
- **How many**: 3 or 4 at a time, and one finished before the next begins: the tablet is the limit, not the workers. One worktree and one `ROOT` each;
  helpers only read the owner's worktree.
- **Turns on the tablet**: every Windows through `~/PocketNT-build/tools/slot.sh run SCRIPT` (up to four, in order, each with 4.5 GB free), builds with
  `slot.sh build`, measurements of time or load with `slot.sh alone`. The script stops its Windows at its end. Each turn
  queues anew: one script with thirty tests, not thirty turns. `adb install` and `am start -S` of our app end every worker's Windows: only within `alone`.
- **A second pair of eyes**: before the user sees a finished change, another worker reads the diff and repeats the proof with a root of its own. It goes back until
  nothing stops it.
- **A worker that is stuck**: every step has a `timeout` of 2 minutes, or runs in the background with a log. When one takes over 3, read its command
  and look with `ps` at what it waits for. If nothing works there any more, end that process, not the worker, and tell it why and what comes next.
- **A fault we find, we fix**, without asking first. The user decides on deleting their files and on a force-push.
- **Texts in the user's name**: those of pull requests go out in their usual style without asking (their word of 2026-12-29), once tests, `/simplify` and
  the review are through, and they get the link. A comment in an issue waits for their yes to exactly that text.
- **Is it still broken?** `git fetch upstream` and read the new titles before a diagnosis goes into its second half hour, and again before the final build: Task
  Manager's 0 % was mended there while a worker looked for its cause for two hours.
- **Ready goes out**: what is reviewed is sent; what is found beside it goes on a branch `NAME-2`. A branch that is out is not amended or moved.
- **Only what is proven**: a line that the fault does not need, with weaker evidence, leaves the commit. A number in a text is checked by looking at the
  pictures or lines behind it: "8 torn frames" were strips that the test program painted late.
- **The screen is the user's**: test without the app on it, and say so before it has to come up. The finished result they want to see, once, before the
  pull request: its exact build installed, the programs it is about open, PocketNT in front and left there.

## Build and install

"Our app" is **PocketNT Light**, `com.pocketnt.app.test`: a debug build, so `run-as` reaches its files. `com.pocketnt.app` is the
user's daily one: a build of `main` from GitHub's CI, signed with our `debug.keystore`. Update it with `apksigner sign` and `adb install -r`;
never uninstall it without asking, that deletes its Windows. The scripts are in `~/PocketNT-build`, outside the repo; the ones in `scripts/`
want an NDK that Termux lacks. `kernel.sh` compiles through `ccache`, shared by all worktrees: a second one on the same base takes most files from it.

1. `~/PocketNT-build/kernel.sh` builds the kernel. It links our own `crtbegin_static.c`: with Termux's `crtbegin_dynamic.o` the kernel
   links, but C++ globals are never made and it crashes at the start. `kernel.sh DIR` takes another worktree, and `JOBS=2`
   leaves room for another session's Windows.
2. `~/PocketNT-build/build.sh` makes `PocketNT-Light.apk` from our Java code and kernel; the other native parts come from the official
   APK. After merging a new upstream release, download that APK and change its name in the script. `build.sh DIR NAME` takes another worktree.
   It takes our own shell, DLLs and GPU process if they are built, and prints "own" for each: after a change in `shell/`, run
   `scripts/build_shell.sh` first, for the others see "Graphics" below.
3. `adb install -r` keeps Windows and its data, and ends the running Windows. `tools/adb-wait.sh` finds the port of wireless debugging, connects
   and prints the serial; `getprop service.adb.tls.port` can be empty although it is on.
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

- **Fail here without our changes, too**: `keystore`, `managed32`, `prefer32`, `signed`; for x86 `threads` and `packet`; until #467 is in, `fibers`,
  `codedata` and now and then `x64`. Run anything else that differs some 25 times with upstream's kernel before you call it known.
- **A test that draws** needs a picture that is not symmetric, in several depths and directions: one colour everywhere hid an upside-down one.
- **Tests**: `~/PocketNT-build/guest.sh` runs `tests/guest`; `scripts/test_device.sh` needs a root of its own that is not here. Show that a
  new test fails without the fix: keep the kernel from before.
- **A hang, a crash, a wrong picture, Office, WinRT**: look into `docs/termux-debugging.md` first.
- **Which program is a process?** `~/PocketNT-build/tools/who.sh`, through `run-as`, prints the command line of each.

## Pull requests

- **What goes in one**: a finished solution for the user. Split work only where each part alone is one; otherwise it is a single pull request,
  however large.
- **Text**: about 70 words, as a developer writes it: what a user sees, the cause with its exact error, the change, what was run on which device.
  Only what was done, no list of what was not. Neutral, without "I" and "my".
  `~/PocketNT-build/send/msi.md` is the model. The user picks the plain, short style every time: `hungbar.md` beside it is their
  choice. `bash ~/PocketNT-build/tools/send.sh BRANCH TEXT PLACE=PICTURE..` opens the pull request and compares the text online.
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
- **Order**: `/simplify` over the final change, again if a review added code, then the final build and the last round of tests, then the pull request.
- **After opening**: watch its checks. A red one is ours to fix, also if the fault is upstream's: read the job's log and find the cause before a
  second run.
- **Issues**: `Fixes #N` at the end of the text, if the change solves all of the issue. Otherwise a comment of about 20 words, if the issue's log
  shows our fault. The tablet's name there is "Legion Tab 2023 (Snapdragon 8+ Gen 1)". Link the exact installer that was tested.
- **Commit address**: GitHub's noreply one. `git log -1 --format='%ae %ce'` before the first push.
- **Before opening**: install the exact code of the pull request and go through what the user does, from the start. For a clean install,
  move the program's folders out of `rootfs` instead of deleting them.

## Open work

Not kept here, as it changes daily: `gh pr list -R everettjf/PocketNT --author asidko`, `git worktree list`, and the drafts, notes and reviews in
`~/PocketNT-build/send`. A setting that starts another desktop instead of ours is kept for later: `taskbar-choice`, `~/PocketNT-taskbar`.
