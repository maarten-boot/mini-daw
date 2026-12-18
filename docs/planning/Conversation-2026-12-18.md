# Conversation log — 2026-12-18

## Test results (1.5.0 build of `4b5b1fb`)
- User: "pushed ; tests done;" → asked for the results. "1: yes" (T-PLAY-23 M: the zoom stays after a restart and a reinstall), Linux.
- User asked what `params` is ("not a visible item on mini-daw"): explained it is a script / remote-control command, with an example script.
- User ran `./dist/linux/mini-daw --script ./test.txt` with LMW-Synth (JUCE): 8 command(s), 0 failed; `params` 2519 parameters (2080 "MIDI CC") in 0.02 s; `param` set "VCF 1 Env" to 0.25; "yes the knob moved". T-RUN-08 M recorded as pass.
- `test.txt` / `test.report.txt` lie untracked in the repository root (the user's files; not committed).

## Handover (state at 2026-12-18)
- **Where it stopped:** P39 (Timeline zoom kept, version 1.5.0, unreleased) pushed, CI green (run 50159999790); `dist/` holds that build; its tests (T-PLAY-23 M, T-RUN-08 M) passed on Linux. Released: 1.4.0 (1.3.0 kept; 1.2.2 removed).
- **Next:** nothing open. Release 1.5.0 when the user wants it (crosscheck #35 first: P39 since #34). Windows: the quick install check of 1.4.0 / 1.5.0 not reported.
- **How to test:** scratch build `/tmp/claude-1000/s/535518444578/scratchpad/build` (Ninja Release, may be gone after a reboot); `DISPLAY=:77 ctest -j2` (start `Xvfb :77 -screen 0 1150x750x24 -noreset &` if `xdpyinfo -display :77` fails). 292 tests.
- **Files to read first:** `Crosscheck-2026-12-17c.md` (last crosscheck), Plan rows P38 / P39, `src/core/src/config.cpp` (`[timeline] zoom`), `src/core/src/instrument.cpp` (host automation).
- **Gotchas:** `./build` is used by the Brisbane project (`../mini-daw/build/src/mini-daw`, now `d20e65d`, 1.4.0); rebuild it only when Brisbane is not running tests, with `-j2`. Claude's token cannot rerun CI jobs, see draft releases or delete releases: the user does those. A macOS job may be cancelled for lack of runners: rerun it.
