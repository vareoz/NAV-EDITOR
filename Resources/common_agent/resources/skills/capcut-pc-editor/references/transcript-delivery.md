# Source manuscript attachment

For a first workspace speech rough-cut product or a requested source manuscript,
keep each original file's full-file `generate_asr` words JSON unchanged. Its
`utterances[].words[]` contains original-file `start/end` seconds, not the edited
timeline clock. SRT/ASS are optional other outputs, not needed in this index.

This product edits spoken delivery/content itself (for example talking-head,
interview or lecture cleanup/condensation), or delivers a requested manuscript.
ASR used to understand a narrative/scene/action edit or protect dialogue cuts
does not make it a manuscript product: deliver that rough cut as `clip` without
`transcript-index`. `speech-cues --source-index sources.json` remains available
for its word-boundary checks without creating a transcript `.draft`.

Use one ASR call per unique original source, reuse an already-proven matching
result, and submit independent missing sources together with distinct output
names. Do not concatenate/transcode audio or run ASR after cuts just for delivery.
Never attach mixed/timeline/window ASR under an original-file key. The command
checks files and word structure, but cannot infer provenance from transcript text;
the caller must use the actual ASR input/output pair. Do not overwrite result files.

Write a small `sources.json` object from those actual pairs:

```json
{"/abs/original-A.mp4":"/session/A.words.json","/abs/original-B.mp4":"/session/B.words.json"}
```

For a new product, use this map for speech planning, then reuse it for delivery.
Do not create a `.draft` just to supply `--source-index`.
Use `speech-plan --source-index /session/sources.json --intent silence-only` or
`speech-cues --source-index /session/sources.json` for semantic decisions. On a
later turn the delivered `.draft` is accepted as the index too. Current source
ranges, order and constant speed are mapped locally; no new ASR is needed merely
because the timeline was edited. Cue manifests/decisions are revision-bound and
must be regenerated after edits. Do not modify the original words or the delivered
envelope. Source-index input does not change the global --draft editing target.

After editing/verification, generate and deliver one envelope:

```bash
capcut-pc-editor --draft shadow:x9k2 transcript-index \
  --from /session/sources.json --out /session/product.draft --name "口播粗剪"
```

```json
{"draft_id":"x9k2","name":"口播粗剪","type":"transcript","transcript":{"sources":{"/abs/original-A.mp4":"/session/A.words.json","/abs/original-B.mp4":"/session/B.words.json"},"source_duration":{"/abs/original-A.mp4":{"start":0,"end":86.366667},"/abs/original-B.mp4":{"start":0,"end":120}}}}
```

`transcript.source_duration` uses the same original-path keys as `sources`; each
value is `{"start":0,"end":86.366667}`, not a scalar duration. Both endpoints are
numeric **seconds on the original-file clock**, with coverage `[start,end)`.
It describes ASR coverage, not the retained timeline range or playback length.
This full-file writer probes each unique original media file once and fills
`start=0`, `end=original file duration`, including silence, automatically.
Do not use a clip's trimmed/retimed length or the last word's end; do not measure
it separately or hand-fill it. An unavailable/nonpositive duration stops publication.
Existing speech-index readers still accept older envelopes, including those
without this field or with the previous scalar metadata; new writers emit only
the start/end object. Do not rewrite already-delivered products.
Partial/window ASR ingestion is still not implemented by this writer. A future
window must supply its actual source-clock endpoints and correctly mapped words;
disjoint windows need separate ranges, not one bounding interval that claims
unrecognised gaps. Do not relabel a window as full-file coverage.

Pass the returned `data.path` directly to `agent_result_delivery`. This `.draft`
is already the complete delivery envelope: keep `transcript.sources` and
`transcript.source_duration`, and never handwrite a second identity-only file.
If a complete envelope was already generated earlier in this run for the same
workspace and unchanged source/ASR associations, reuse that file after final
verification; ordinary timeline cuts or constant-speed changes do not invalidate
its original-source references. A genuinely new version still needs its own
workspace ID and the verified `source_draft_id` described below.
No ASR copy, registration,
audio conversion or retained-range snapshot is needed. Original-file
words survive timeline moves, splits, trims and speed changes unchanged; the
client must read the current native draft for those mappings and retained lengths.
A filesystem move/replacement requires a new verified source association, not a
guess from a matching basename. These references do not implement restoration,
live synchronization, word alignment after nonlinear speed, or client UI support.

Keep referenced files in the session's persistent storage. Ordinary in-place
follow-ups do not rewrite/deliver again. For an explicitly requested new version,
use the new workspace as the command target and pass the verified source's bare
native ID with `--source-draft-id`, per [delivery lifecycle](draft-delivery.md):

```bash
capcut-pc-editor --draft shadow:n7p3 transcript-index \
  --from /session/sources.json --out /session/version.draft --name "口播新版本" \
  --source-draft-id x9k2
```

The writer checks that the source workspace is accessible without creating or
editing it, then writes top-level `source_draft_id` with the complete transcript.
It refuses empty/main/self references and does not overwrite an existing file.
Omit the flag for a first product; do not guess a parent from matching media.
No manual JSON patch is needed, and delivery `extra_json` is not a substitute.
Main-timeline editing does not create a workspace or trigger this delivery chain.
