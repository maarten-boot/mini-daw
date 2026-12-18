# Conversation log — 2026-12-18

## Test results (1.5.0 build of `4b5b1fb`)
- User: "pushed ; tests done;" → asked for the results. "1: yes" (T-PLAY-23 M: the zoom stays after a restart and a reinstall), Linux.
- User asked what `params` is ("not a visible item on mini-daw"): explained it is a script / remote-control command, with an example script.
- User ran `./dist/linux/mini-daw --script ./test.txt` with LMW-Synth (JUCE): 8 command(s), 0 failed; `params` 2519 parameters (2080 "MIDI CC") in 0.02 s; `param` set "VCF 1 Env" to 0.25; "yes the knob moved". T-RUN-08 M recorded as pass.
- `test.txt` / `test.report.txt` lie untracked in the repository root (the user's files; not committed).

## Release 1.5.0 prepared
- User: "pushed, prepare release 1.5.0".
- Crosscheck #35 first (`Crosscheck-2026-12-18.md`): P39 against Spec, docs, saving at close; no findings.
- CHANGELOG `## 1.5.0 — 2026-12-18`, README status 1.5.0 and steps P2–P39, Spec v0.93, Plan.

## Release 1.5.0 tagged
- User: "pushed and tagged". CI on `73e5dc3` green (run 50264922313); tag `v1.5.0` = `73e5dc3`; release run 50269417367 green (linux, windows, macos, licence, 3× deb-install, release).
- `dist/` emptied and filled from the release run (Windows + Linux + .deb), `TESTS.txt`: the Windows quick check is still open.
- Draft release: the user checks and publishes it. Then 3 releases (1.5.0, 1.4.0, 1.3.0): propose removing release 1.3.0 (tag kept). No artifacts older than 14 days.

## Release 1.5.0 published
- User: "published, cleanup executed", then "published now and pushed". Release v1.5.0 published 2026-12-18 10:30 UTC with 6 assets (Linux tar.gz, .deb, Windows setup + zip, macOS dmg, SHA256SUMS.txt). Release 1.3.0 deleted by the user, tag `v1.3.0` kept. Releases now: 1.5.0, 1.4.0.

## Handover (state at 2026-12-18)
- **Where it stopped:** release 1.5.0 published (`73e5dc3`, release run 50269417367). `dist/` holds the release build. T-PLAY-23 M and T-RUN-08 M passed on Linux. Releases: 1.5.0, 1.4.0 (1.3.0 and 1.2.2 removed, tags kept).
- **Next:** no open step. Windows: the quick install check of 1.5.0 not reported (dist/TESTS.txt).
- **How to test:** scratch build `/tmp/claude-1000/s/535518444578/scratchpad/build` (Ninja Release, may be gone after a reboot); `DISPLAY=:77 ctest -j2` (start `Xvfb :77 -screen 0 1150x750x24 -noreset &` if `xdpyinfo -display :77` fails). 292 tests.
- **Files to read first:** `Crosscheck-2026-12-17c.md` (last crosscheck), Plan rows P38 / P39, `src/core/src/config.cpp` (`[timeline] zoom`), `src/core/src/instrument.cpp` (host automation).
- **Gotchas:** `./build` is used by the Brisbane project (`../mini-daw/build/src/mini-daw`, now `d20e65d`, 1.4.0); rebuild it only when Brisbane is not running tests, with `-j2`. Claude's token cannot rerun CI jobs, see draft releases or delete releases: the user does those. A macOS job may be cancelled for lack of runners: rerun it.
