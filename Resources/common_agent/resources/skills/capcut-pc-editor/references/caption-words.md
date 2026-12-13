# Persist supplied word timings in native subtitles

Use this opt-in mode only when the task explicitly needs native subtitle `words` data, not ordinary captions, alignment, or a separate animated title. Words-JSON input does not itself select native storage: without the flag, it still uses normal batch creation. This mode requires typed subtitle creation with word timings (verified against the 2026-09-16 package); an older-client refusal is not permission to silently drop the requested timings.

```bash
capcut-pc-editor add-captions --from /abs/timeline.words.json --clock timeline --native-words
capcut-pc-editor add-captions --from /abs/original.words.json --clock source --native-words
```

Use the same original transcript and source/timeline clock as ordinary `add-captions`. A unique T0 source is inferred; for multiple sources, pass `--for` with an actual surviving handle returned by index, never an example placeholder. The normalizer maps retained words through cuts/rates, groups them and clips their retained ranges to the resulting cues. It then expresses each word relative to its subtitle start, in whole milliseconds. Layout whitespace is preserved in the concatenated text; word timing never comes from character count.

## Inputs and execution

- Only real timed-word JSON is accepted. SRT/ASS, including caption-plan's normalized SRT, has cue timing, not word timing; `input.word_granularity_required` refuses it without writing. For ordinary captions omit the flag; for explicitly requested native word storage return to the original words JSON and its source/timeline clock. Never guess word timestamps or silently drop an explicit requirement.
- The entire table is checked before the first write. Missing text-to-word matches, overlapping or unordered word ranges, and unsupported time bounds return `input.caption_words`. Do not invent or retime words to suppress a refusal.
- `--dry-run` makes no native edits. Existing text/conflict protection, source targeting, revision requirements and shared style/position/wrap flags remain in force.
- The current native word-timed add cannot be action-chained. Creation therefore submits one typed operation per normalized cue; shared presentation still uses batch patches. This can take more time/history steps than default creation.
- A failed or unobserved add stops the remaining cues, retaining the completed prefix and available changes. Do not replay the whole file or fall back to ordinary text creation after a partial result.
- The adapter rereads between cue writes and stops if target/structural revision changes. This is a guard, not an atomic lock against GUI activity; existing shared undo rules still apply.

## What a successful result proves

`data.caption_verification` checks created text, membership and display timing as before. `data.native_word_timing.submitted_cues` records accepted typed creations. **`readback_verified:false` is deliberate**: the current draft read interface does not expose native `words`, so it cannot independently prove every stored word timestamp.

This mode writes words; it does not itself apply a template or choose keyword highlights. On the updated client, `caption-template <native subtitle | selector> --material <subtitle_template-id>` styles those subtitles without rebuilding them. It verifies visible text/timing/track/resource, not stored word timestamps or visual quality. See [template workflow](materials.md). Template word animation, native word persistence and semantic keyword highlighting are three different results.

On `input.caption_words`, use the reported cue, timeline position, word index and first differing Unicode character to compare the original input. Text fragments are capped at 16 characters; do not publish the full transcript in diagnostics. Correct only a demonstrable input/normalization mismatch, then retry the failed preflight. Never manufacture timings, silently remove `--native-words`, replace subtitle highlighting with extra large callout text, or widen the selected range. If only plain captions are possible, state that the requested in-caption highlighting is still missing. The native automatic keyword service failed validation on the 2026-09-28 client; it is not a verified production workflow in this layer.

Without `--native-words`, existing batched caption creation is unchanged. Timed words saved in the local caption-preservation cache are not evidence that native subtitle `words` were written.
