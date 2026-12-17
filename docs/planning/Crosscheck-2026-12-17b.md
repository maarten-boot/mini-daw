# Crosscheck #33 — 2026-12-17 (after the crosscheck #32 fixes)

Scope: the crosscheck #32 fixes CC1–CC3, CC6–CC8 (`9a32060`) and CC4 (`879a37d`), against `9b1b08a`. Spec v0.89, Plan, Tests, README and the code (`instrument.cpp`, `render.cpp`, `main.cpp`, the test synth, `run_remote.py`). CC5 kept as it is (user 2026-12-17: "keep CC5 as is").

How it was done: Claude read `git diff 9b1b08a 879a37d` and checked every caller of `setState`, `selectProgram`, `setParameter` / `queueParameter` and the render's order (state, then host values, then the flush). No independent reviewer this time (two small fixes).

Tests: Linux ctest 291/291 at `879a37d` (XSD skipped); the CC4 state case fails without the fix. CI on `9a32060` all green (run 50043123181); on `879a37d` run 50060186665.

| Area | Verdict |
|------|---------|
| Spec ↔ code | ✅ flush before the first block, echo keeps the host value, queue space checked first, values only for `tracks.N.params`, stale changes dropped after a state.<br>⚠️ a program also drops them, which the queue order already handles and which can lose other edits **CC1** |
| Audio thread | ✅ `process` only adds one atomic load per change; no lock, allocation or I/O. `flushParameters` runs on the render thread before its loop, never beside `process` |
| VST3 threading | ✅ `newGeneration` and `queueParameter` both under `setParamMutex`, so a change is never stamped with the old number after the raise; the render instance: state, then `automateParameter` (new number), then the flush |
| Callers | ✅ `setState` from project load (`main.cpp` 2117), presets, render start; `selectProgram` from the preset menu; `setParameter` only from tests |
| Docs | ✅ Spec RUN-04 (v0.89), Tests T-RUN-08 and results, Plan P38 / PX, crosscheck #32 actions, README token line |
| Tests | ⚠️ the program case of CC4 passes also without the fix **CC4** |

## Findings

| # | Severity | Finding | Suggested fix |
|---|----------|---------|---------------|
| CC1 | low | `selectProgram` raises the generation, but the program change is itself a queued change: the queue is in order, so older changes always reach the processor before it and the program's values win anyway (the test synth: Gain 0.8, then the program → 0.2, also without the fix). What the raise adds is a loss: an edit of another parameter (one the program does not set) still queued is dropped, while the controller shows it. Happens when no audio runs (the queue only drains at a render) or within one block. | Raise the generation only in `setState` (the state does not go through the queue); remove it from `selectProgram`; Spec RUN-04 "a state or preset", not "program". |
| CC2 | low | A refused state (`component->setState` fails) has already raised the generation: queued changes are dropped, the controller shows them, `hostParams` keeps them (the render then has them, the live processor not). | Raise only after the plugin accepted the state; the short window where a block may apply an old change after the new state is the lesser harm. Or keep and document (now in a code comment only). |
| CC3 | low | The audio thread may read an old change just before the raise and apply it in a block that runs while the plugin takes the state. Not avoidable without stopping processing; plugins guard `setState` against `process` themselves. | Accept; note in the code comment. |
| CC4 | low | Test gap: the program case in T-RUN-08 passes without the fix (see CC1). | With CC1: the test checks that an edit of another parameter queued before a program is kept (e.g. a Spare value read back through the processor's output parameters), or drop the program case. |
| CC5 | low | Dropped changes still use ring space until the processor reads them: with no audio running, a script that sets values, loads a state and sets them again can hit "too many parameter changes are waiting" earlier than the 1024 suggests. | Accept (the message names the cause); a render's flush or the audio stream empties it. |

Checked and not taken over: generation wrap-around at 2³² (compared with `==`, so only exactly 2³² raises between queue and read would matter); toController echoes of stale changes (the controller already shows the newer values after a state; an echo is only sent for changes that are applied).

## Actions

User 2026-12-17: "yes fix CC1, CC2, CC4". CC3 and CC5 accepted (CC3 noted in the code comment).

| # | Done |
|---|------|
| CC1 | `selectProgram` no longer raises the generation; Spec RUN-04: only a state or preset the plugin accepted drops waiting changes. |
| CC2 | `setState` raises the generation only after `component->setState` accepted the state. |
| CC4 | Test synth: the first Spare (ID 100) turns the right channel down (right = left × (1 − value)). T-RUN-08: a Spare edit queued before a program is kept (right 0.1 with Soft 0.2), a refused state keeps a queued Gain 0.7. Both fail with the code of `879a37d`. |

Tests: Linux ctest 291/291. Version stays 1.4.0 (not released).
