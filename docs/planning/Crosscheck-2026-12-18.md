# Crosscheck #35 — 2026-12-18 (before release 1.5.0)

Scope: everything since crosscheck #34: P39 (Timeline zoom kept, `4b5b1fb`) and the docs commits after it, against Spec v0.92 (SPEC-PLAY-07), Plan, Tests, README, CHANGELOG, Terms tab, tutorial, man page.

How it was done: Claude read the P39 diff (`config.hpp`, `config.cpp`, `main.cpp`, `test_config.cpp`) and checked where the config is saved (slider let go, and at every normal close outside a script run), the defaults text, and the docs listed.

Tests: Linux ctest 292/292 at `4b5b1fb`; CI run 50159999790 all green; T-PLAY-23 M passed (user, Linux, 2026-12-18).

| Area | Verdict |
|------|---------|
| Spec ↔ code | ✅ `[timeline] zoom`, 0.5–100, default 4, one decimal, saved when the slider is let go; typed values clamped |
| Config file | ✅ parsed without the locale (`parseDecimal`: no sign, exponent or comma), written with `tenths`; an older file without the section gets it at the next save; the default text has it with a comment |
| Saving | ✅ also at a normal close (`captureSessionState` + `saveConfig`); a script run saves only what it changed (the zoom unchanged) |
| Terms tab / tutorial / man page | ✅ nothing about the zoom there before; nothing needed |
| README / CHANGELOG | ✅ Timeline line names the setting; `## 1.5.0` entry |
| Tests | ✅ T-PLAY-23 A (read, refuse, write, read back) and M |
| Version | ✅ `CMakeLists.txt` 1.5.0 since P39 |

## Findings

None.

## Actions

Release 1.5.0 prepared (user 2026-12-18: "prepare release 1.5.0").
