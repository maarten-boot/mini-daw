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
