# Crosscheck #32 — 2026-12-17 (after P38)

Scope: P38 (script / remote `param` and `params`, SPEC-RUN-04), commit `daa410a` against `8507f39`. Spec v0.87, Plan, Tests, README, CHANGELOG and the code.

How it was done:
- Claude checked Spec ↔ Plan ↔ Tests ↔ docs ↔ code, and listed its own suspicions first.
- An independent reviewer (a subagent given the diff and the requirement, not Claude's conclusions) read `git diff 8507f39 daa410a -- src tests`. It only read the code; it did not build anything.
- Claude checked each finding against the code (`instrument.cpp`, `render.cpp`, `main.cpp`).

Tests: Linux ctest 291/291 at `daa410a`; remote `params` / `param` by hand. CI has not run on `daa410a` (not pushed).

| Area | Verdict |
|------|---------|
| Spec ↔ code | ✅ commands, words, failures, the 512 limit, read back, `params` in report and remote answer, clearing rules, the state holding params only for a path.<br>⚠️ "the render hears them" does not hold for more than 32 values **CC1**, nor for values a plugin's late echo drops **CC3** |
| Audio thread | ✅ `process` has no lock, allocation or I/O; the queue is the existing SPSC ring; the map is only touched off the audio thread under the mutex |
| VST3 threading | ✅ controller calls on the GUI thread; the render instance gets its values in `start()`, before its worker starts; no mutex is held across a plugin call |
| Render order | ✅ state, then the host's values, then the first block; in a block parameters are added before notes |
| Script words | ✅ ID / title rule, quoted digits are a title, one match only, value checked by `parseScript` and again by `automateParameter` (also NaN) |
| Docs | ✅ Spec RUN-04 and RUN-02, Tests T-RUN-08 with result, Plan P38, CHANGELOG 1.4.0, README example.<br>⚠️ the README's list of what a computer with the remote token can do does not name instrument parameters **CC8**; Plan PX row lacks #32 **CC9** |
| Tests | ⚠️ the gaps listed under CC1–CC4 and CC7; remote `params` only by hand **CC7** |

## Findings

| # | Severity | Finding | Suggested fix |
|---|----------|---------|---------------|
| CC1 | medium | `Vst3Instrument::process` takes at most 32 queued changes per block (`ParamChange pc[32]`). A render with more than 32 host values applies them over several 512-frame blocks (512 values: 16 blocks, about 170 ms), so notes at the take's start sound with some values missing. Brisbane's use (a few values) is not hit; a script that sets many parameters is. Also live, but there the delay is a few blocks after a script line. | Before its first block the render flushes the queue: `process` calls with 0 frames (VST3's parameter flush) until the queue is empty, at most 64 IDs per call (CC2). Test: 100 values, the first note at frame 0 hears the last one. |
| CC2 | low | At most 64 parameter queues per block (`kMaxParams`); a change for a 65th ID in one block is dropped without a word. With the 32-per-block read today it cannot happen; the CC1 fix must keep it in mind. | The flush takes at most 64 distinct IDs per call and leaves the rest in the ring. |
| CC3 | medium | `performEdit` drops the host's value for that ID. A plugin that echoes the host's own value later (a GUI timer, or after `idle()` sets the controller again from the processor's echo) or calls `performEdit` for other parameters it ties to it, makes Export / Render forget a value the live plugin still has. | Drop it only when the edit's value differs from the host's (within 1e-6), or only between `beginEdit` / `endEdit` (now no-ops). Test with a test-synth hook that echoes. |
| CC4 | low | A `param` followed by a state / preset / program before the processor's next block: the old change is still in the ring and lands after the new state. The map is cleared, the ring is not (the GUI cannot read an SPSC ring that the audio thread reads). | A generation number in each queued change, raised by `setState` / `selectProgram`; `process` skips older ones. |
| CC5 | low | A render whose host value is refused (the plugin's parameter list changed, a parameter became read-only) fails as a whole. | Design choice (tested as "refused at start"); keep, or render without that value and put a line in the export's report. |
| CC6 | low | `automateParameter` sets the controller before the queue write; when the queue is full (audio not running, over 1024 changes) it fails but the controller keeps the new value. | Check the queue's space first, or put the old value back on failure. |
| CC7 | low | `expect` / `wait-for` on `tracks.N.params…` builds every parameter with its text (`getParamStringByValue`) every frame of a `wait-for`; slow for plugins with thousands. The automatic remote test (T-RUN-07) does not cover `params`. | Values only (`getParamNormalized`), or only the ID the path names. Add `params` / `param` to `tests/remote/run_remote.py`. |
| CC8 | low | README, remote control: "What a computer with the token can still do" does not say it can change instrument parameters. | Add it to that line. |
| CC9 | low | Plan PX row: crosscheck #32 not listed. | Add it. |

Checked and not taken over: `kCanAutomate` not required (the Spec only refuses read-only; hidden and program parameters are allowed on purpose); a program-change parameter set with `param` does not clear the other host values (it is one value like any other); titles match in any case for ASCII letters only (as `instrument` does).

## Actions

User 2026-12-17: "yes fix CC1, CC2, CC3, CC6, CC7, CC8". CC4 and CC5 stay open; CC9 was done with this file.

| # | Done |
|---|------|
| CC1 | `Vst3Instrument::flushParameters()`: process calls with no samples (VST3's parameter flush) until the queue is empty; `OfflineRenderer::run` calls it before the first block. Test: a render with 41 values (40 "Spare" parameters added to the test synth, Gain last) has the Gain in its first block; it fails without the flush (0.50 instead of 0.75); 40 changes queued and flushed at the instrument. |
| CC2 | The flush takes at most 32 changes per call (below the 64 queues); the queue code moved into `Impl::addParam`, shared by `process` and the flush. |
| CC3 | `performEdit` drops the host's value only when the edit's value differs by more than 1e-6. Test synth hook "Echo test" (ID 8) reports an edit of Gain: the same value keeps it, another drops it. |
| CC6 | `automateParameter` checks the queue's space before it sets the controller, and puts the old value back if the write still fails. |
| CC7 | `parameterValues()` (IDs and values, no texts) for `tracks.N.params`; `tests/remote/run_remote.py` covers `params`, `param` by title, read back, a value over 1 and no `params` in the state. |
| CC8 | README: a computer with the token can also change instrument parameters (`param`). |
| CC4 | User 2026-12-17: "fix CC4 with a generation number". Each queued change carries `Impl::generation`; `setState` (also a preset) raises it before the plugin gets the state, `selectProgram` before its program change is queued; `process` and `flushParameters` skip older changes. A refused state drops them too (the controller may then show a value the processor did not get). Test: 0.8 queued, then program Soft → 0.2; 0.3 queued, then a state → 0.5, also through the flush; a change after the state arrives. |

Tests: Linux ctest 291/291 (scratchpad build). Version stays 1.4.0 (not released yet).

