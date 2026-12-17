# Crosscheck #34 — 2026-12-17 (before release 1.4.0)

Scope: everything since crosscheck #33 (`22ad64e`, its fixes CC1, CC2, CC4; `d20e65d`, the Brisbane result), and P38 as a whole against the release-wide docs: README, CHANGELOG, `--help`, man page (`res/linux/mini-daw.1.in`), Terms tab, the beginners' tutorial, version in `CMakeLists.txt`.

How it was done: Claude read `git diff 879a37d 22ad64e -- src` and the docs listed; release notes checked with `tools/release_notes.py v1.4.0`.

Tests: Linux ctest 291/291 at `22ad64e`; T-RUN-08 M passed in the Brisbane scripts (39/39 instruments, at `879a37d`). CI on `d20e65d`: run 50077896377.

| Area | Verdict |
|------|---------|
| Code (`22ad64e`) | ✅ the generation is raised only after an accepted state, never by a program; the refused state returns before it; comments name CC1–CC3 |
| `--help` | ✅ `param`, `params`, the `tracks.<track>.params.<ID>` path |
| Man page | ✅ refers to `--help` for the commands; nothing per command |
| Terms tab / tutorial | ✅ "Script file" points to `--help`; the tutorial has no scripts (T-UI-35 unchanged) |
| CHANGELOG | ✅ `## 1.4.0` with P38; release notes build from it |
| README | ⚠️ the example shows `param`, but not when its values are dropped, the 512 limit, that a project keeps only the plugin's own state, nor that `params` can be very long (JUCE "MIDI CC" parameters, Brisbane's note) **CC1** |
| Version | ✅ `CMakeLists.txt` 1.4.0 since P38 |

## Findings

| # | Severity | Finding | Suggested fix |
|---|----------|---------|---------------|
| CC1 | low | README: what happens to `param` values is only in the Spec. | One paragraph after the README example. |

## Actions

CC1 fixed with the release preparation (a README paragraph; user 2026-12-17: "prepare release 1.4.0").
