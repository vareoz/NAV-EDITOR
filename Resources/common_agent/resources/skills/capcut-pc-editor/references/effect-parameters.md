# Internal effect sliders

This surface updates existing per-segment video effects. It does not create global effect tracks, alter effect time ranges, or expose MotionGraph application parameters.

```bash
capcut-pc-editor effect-params seg:abcd1234
capcut-pc-editor effect-params seg:abcd1234 --material 7624056975843691783
capcut-pc-editor effect seg:abcd1234 --material 7624056975843691783 --params-json '{"effects_adjust_speed":0.5}' --if-revision r...
capcut-pc-editor effect 'type=video track=T0' --material 7624056975843691783 --params-json @/absolute/sliders.json --if-revision r...
```

Discover first. `effect-params` lists attached resource IDs, current values and only sliders with known `engine_value_range`. `display_value_range` describes the UI scale, not the values accepted by this command. For example, an effect may show 0–100 in the UI while the engine expects 0–1: the middle is 0.5, not 50. Not every effect has intensity/speed; never copy example keys to another resource without discovery.

`--params-json` is a nonempty JSON object or `@file` (up to 1 MiB). Only absolute finite numbers are accepted. Unknown keys, unavailable ranges and out-of-range values fail before any write. Relative expressions, strings, null and nested values are not supported. Do not combine parameter updates with `--style` or `--remove`.

Without `--material`, exactly one attached effect must exist. With multiple effects specify the bare resource ID. Multiple instances of the same resource remain ambiguous and are refused. A selector preflights all selected targets and caches their metadata before starting sequential writes. Failed write/readback stops the batch; inspect successful changes rather than replaying them.

`data.effect_verification.ready` checks requested and untouched slider values, other attachments, source/timeline and layout. A mismatch returns `state.effect_readback_mismatch`; a successful IPC response is not sufficient. Structural revision may stay unchanged for parameter-only updates; use readback, not revision change, to verify. Readback proves stored values, not visual taste: render one representative changed frame, or a short clip if the slider controls motion. Do not review every target independently.
