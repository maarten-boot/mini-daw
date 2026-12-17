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

## Crosscheck #32 fixes
- User: "yes fix CC1, CC2, CC3, CC6, CC7, CC8".
- CC1/CC2: `flushParameters()` (VST3 parameter flush, at most 32 changes per process call) before a render's first block; CC3: an echo of the host's value keeps it; CC6: queue space checked before the controller changes; CC7: values without texts for `tracks.N.params`, remote test covers `params` / `param`; CC8: README.
- Test synth: hook "Echo test" (ID 8) and 40 hidden "Spare" parameters (IDs 100–139, one title, also the ambiguous-title case of the script).
- Linux ctest 291/291; the new render test fails without the flush. Version stays 1.4.0. `./build` not rebuilt (Brisbane's ASan run).

## Push, CI, build for Brisbane
- User: "pushed, rebuild build for brisbane". CI run 50043123181 (`9a32060`): all jobs passed (Windows, macOS, Linux, licence, deb-install ×3).
- `./build` rebuilt with `-j2`: `build/src/mini-daw` is 1.4.0, `9a32060` (with the crosscheck #32 fixes).

## CC4: generation number
- User: "fix CC4 with a generation number", then "ok, commit when tests pass".
- Each queued parameter change carries `Impl::generation`; `setState` (also a preset) raises it before the plugin gets the state, `selectProgram` before queueing its program change; `process` and `flushParameters` skip older changes. A refused state drops them too.
- Test in T-RUN-08: fails without the fix (0.30 / 0.40 instead of 0.50). Linux ctest 291/291. Version stays 1.4.0 (unreleased). Spec v0.89.

## Crosscheck #33
- User: "keep CC5 as is, do the crosscheck". `Crosscheck-2026-12-17b.md`: CC1–CC5, all low. The one that matters: CC1 (the program's generation raise is not needed, the queue is in order, and it drops queued edits of other parameters); CC2 (raise only after an accepted state). Waiting for the user's choice.

## Crosscheck #33 fixes
- User: "yes fix CC1, CC2, CC4" (CC3, CC5 accepted).
- CC1: no generation raise for a program; CC2: raised only after the plugin accepted the state; CC4: test synth's first Spare turns the right channel down, T-RUN-08 checks a Spare edit kept over a program and a Gain kept over a refused state (both fail with `879a37d`). Spec v0.90. Linux ctest 291/291.

## Brisbane result (T-RUN-08 M)
- Message from the Brisbane session: `param` / `params` work with `879a37d`; `minidaw-vst3.sh` sets every parameter through `param` and checks the render changes: 39/39 instruments pass; Minimoog identical to a state edit; a BitOne bug (host values before its first block ignored) fixed on Brisbane's side; nothing for mini-daw to fix. JUCE plugins list 2048+ "MIDI CC ch|cc" proxy parameters (Brisbane skips them by name). Recorded in Tests.md as T-RUN-08 M pass.

## Release 1.4.0 prepared
- User: "pushed now" (CI run 50077896377 on `d20e65d`), then "prepare release 1.4.0".
- Crosscheck #34 first (rule: crosscheck before a release; `Crosscheck-2026-12-17c.md`): one low finding, README did not say when `param` values are dropped, the 512 limit, what a project keeps, long `params` lists (JUCE "MIDI CC"); fixed with a paragraph.
- CHANGELOG `## 1.4.0 — 2026-12-17`, README status 1.4.0 and steps P2–P38, Spec v0.91, Plan. `tools/release_notes.py v1.4.0` builds the notes.
- Release steps (Plan P33): commit, push, CI green; `git tag v1.4.0 && git push origin v1.4.0`; check the draft and publish; `dist/` from that run.

## Release 1.4.0
- Push of `db4b806`: run 50079079188, the macOS job cancelled (no macOS runner free: "not acquired by Runner", capacity); Claude's token cannot rerun jobs; the user reran it: green.
- User tagged `v1.4.0` (on `db4b806`). Release run 50118663646 all green; the job made the draft (Claude's token cannot see drafts: the user checks and publishes it).
- `dist/` emptied and filled from run 50118663646: Linux .deb + program, Windows setup / exe / com; `dist/TESTS.txt` for 1.4.0 (param with the editor open, params on a JUCE plugin, Windows quick check).

- User: "published, cleanup executed". Checked: 1.4.0 Latest with 6 files; releases 1.4.0 and 1.3.0 only (release 1.2.2 deleted, tag `v1.2.2` kept); no artifacts older than 14 days left.

## P39: Timeline zoom kept
- User: "the reinstall always starts with the default zoom factor for the autorecord timeline, best make the zoomfactor remembered" (the "autorecord timeline" = the Timeline tab; "zoomfactor" = zoom factor). The zoom was never saved, so every start (not only a reinstall) had 4.
- `[timeline] zoom` in config.ini, saved when the slider is let go; parsed without the locale (`parseDecimal`), written with one decimal. Spec v0.92 SPEC-PLAY-07; Tests T-PLAY-23; version 1.5.0; CHANGELOG `## 1.5.0 — unreleased`; README.
- Tested: Linux ctest 292/292; GUI on Xvfb: 20.0 read, a drag wrote 2.1 at once.

## 1.5.0 build in dist/
- User: "pushed, put the 1.5.0 build in dist". CI run 50159999790 (`4b5b1fb`) all green. `dist/` emptied and filled from that run (Linux .deb + program, Windows setup / exe / com); `dist/TESTS.txt`: T-PLAY-23 M (zoom after a restart and a reinstall), and the still open 1.4.0 checks (T-RUN-08 M with the editor open, `params` on a JUCE plugin).

## Handover (state at the end of 2026-12-17)
- **Where it stopped:** P38, crosscheck #32 fixes CC1–CC4, CC6–CC8 pushed; `./build` (Brisbane's binary) is `d20e65d`. Crosscheck #34 and release 1.4.0 pushed; tag `v1.4.0`; release run 50118663646 green; **1.4.0 published** (6 files); release 1.2.2 and old artifacts removed by the user; `dist/` holds the 1.4.0 builds.
- **Next:** the user's tests in `dist/TESTS.txt` (1.5.0 build of `4b5b1fb`, CI run 50159999790; P39 pushed, 1.5.0 unreleased) (param with the editor open, params on a JUCE plugin, Windows quick check); record results in Tests.md. No open decisions (CC5 of #32 kept, CC3 / CC5 of #33 accepted). The CHANGELOG has `## 1.4.0 — 2026-12-17`.
- **How to test:** scratch build `/tmp/claude-1000/s/535518444578/scratchpad/build` (Ninja Release); `DISPLAY=:77 ctest -j2` (start `Xvfb :77 -screen 0 1150x750x24 -noreset &` first if `xdpyinfo -display :77` fails); P38 alone: `minidaw_tests "[T-RUN-08]"`, `ctest -R 'script param|T-RUN-07' -V`.
- **Files to read first:** `Crosscheck-2026-12-17.md`, `src/core/src/instrument.cpp` (`automateParameter`, `flushParameters`, `Impl::addParam`), `src/core/src/render.cpp`, `src/app/main.cpp` (`cmd == "param"`, `scriptState`), `tests/vst3_testsynth/testsynth.cpp` (hooks 8, 100–139).
- **Gotchas:** `./build` is used by the Brisbane project (`../mini-daw/build/src/mini-daw`); rebuild it only when Brisbane is not running tests, with `-j2`. The project path is now `/home/mboot/share-local/...` (was `/net/192.168.122.1/home/mboot/...`). The test synth now has 48 parameters (the script case expects that number); its first Spare (ID 100) turns the right channel down.
