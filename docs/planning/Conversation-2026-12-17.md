# Conversation log — 2026-12-17

## Project folder path changed
- User: "we moved the project dir so some thinks may need changing the old one is like: /home/mboot/share-local/DEV/github.com/maarten-boot/mini-daw && claude --resume 050d57eb-…" (typo: "thinks" → "things").
- Old path `/net/192.168.122.1/home/mboot/share-local/DEV/github.com/maarten-boot/mini-daw`, new `/home/mboot/share-local/DEV/github.com/maarten-boot/mini-daw`. The repository has no absolute paths; nothing changed in it. Claude Code's session transcripts and memory were copied to the new project folder under `~/.claude/projects/` so `claude --resume` finds them.

## Todo from the Brisbane session
- The Brisbane project's session (on the user's request) asked for a todo: script / remote command `param <track> <id> <value>` to set a plugin parameter as host automation, plus `params <track>` and a state path. Added to Plan.md as **P38** (todo, no implementation now).
- Brisbane's scripts expect `../mini-daw/build/src/mini-daw` beside the brisbane repo: both repos are still siblings under `…/maarten-boot/`, so that path still works (the binary there is from 2026-11-27).

## P38: param / params
- User: "pushed" (d985113; run 50014867291 started). Releases: 2 (1.3.0, 1.2.2), so no cleanup warning.
- User: "start P38".
- Design: the host's values live in `Vst3Instrument` (cleared by a state / preset, a program, unload, and per ID by the plugin's own edit) and go to the offline instance of Export audio / Render after the saved state. Why: the export renders from the saved state with a second instance, so a change the live processor never heard (no audio device, or a plugin like CrumarBitOne whose private block overrides its parameters) would be lost otherwise.
- The state holds a track's `params` only for an expect / wait-for path `tracks.N.params...`, not in `state` / `/api/state` (a plugin can have thousands); `params <track>` lists them.
- Script / remote: `param <track> <ID or "title"> <0..1>` (digits not in quotes = ID; a title shared by two parameters is refused with their IDs), `params <track>`.
- Spec v0.87 SPEC-RUN-04; Tests T-RUN-08; version 1.4.0; CHANGELOG `## 1.4.0 — unreleased`; README example.
- Tested: Linux ctest 291/291 (new script case `param`: the export after `param 1 gain 0.25` has half the peak of the one before, audio device "(none)"); remote by hand. Not tested here: MinGW / Wine (CI builds Windows), macOS (CI).

## Build folder for Brisbane
- User: "yes rebuild build so brisbane can use it". The old `build/` was configured under `/net/192.168.122.1/...` (CMake refused it); configured again from scratch with Ninja, `-j2`; `build/src/mini-daw` is 1.4.0 (`daa410a`). The old folder (546 MB) was removed. Brisbane runs ASan tests with that binary from about 11:30: do not rebuild `build/` while they run (Brisbane's request).

## Crosscheck #32
- User: "do the crosscheck". `Crosscheck-2026-12-17.md`: CC1–CC9, none high. The two that matter: CC1 (a render applies at most 32 host values per 512-frame block, so with more than 32 values the first notes miss some) and CC3 (a plugin's late `performEdit` echo can drop a host value from the render). Waiting for the user's choice of which to fix.

## Handover (state at the end of 2026-12-17)
- **Where it stopped:** P38 written and committed (`daa410a`, version 1.4.0, not pushed by the time of writing); crosscheck #32 written, its fixes not started.
- **Next:** the user picks CC1–CC9 to fix (suggested: CC1 + CC2 together, CC3, CC6, CC7, CC8; CC4 and CC5 can wait). Then push, check CI (Windows MSVC, macOS, Linux), and the Brisbane scripts as T-RUN-08 M. The CHANGELOG has `## 1.4.0 — unreleased`.
- **How to test:** scratch build `/tmp/claude-1000/s/546795398803/scratchpad/build` (Ninja Release); `DISPLAY=:77 ctest -j2` (start `Xvfb :77 -screen 0 1150x750x24 -noreset &` first if `xdpyinfo -display :77` fails); P38 alone: `minidaw_tests "[T-RUN-08]"` and `ctest -R 'script param' -V` (prints the peak ratio).
- **Files to read first:** `Crosscheck-2026-12-17.md`, `src/core/src/instrument.cpp` (`automateParameter`, `process`: the `pc[32]` read), `src/core/src/render.cpp` (`start`), `src/app/main.cpp` (`cmd == "param"`, `scriptState`).
- **Gotchas:** `./build` is used by the Brisbane project (`../mini-daw/build/src/mini-daw`); rebuild it only when Brisbane is not running tests, with `-j2`. The project path is now `/home/mboot/share-local/...` (was `/net/192.168.122.1/home/mboot/...`).
