# Evidence and rendered review

Read this when an edit cannot be proved from `changes`, `index`, stored layout or an attachment readback. The default is the cheapest bounded artifact that answers one unresolved question.

## Evidence forms

| `excerpt --as` | Shows | Use it for |
| --- | --- | --- |
| `frames` | Composited still pictures | One known appearance question |
| `contact-sheet` | Chosen moments in one indexed JPEG | Three to five known visual risks |
| `clip` | Moving composite with sound, at most 15s | One seam, transition or pacing question |
| `audio` | Timeline sound for the requested window | Speech, silence, loudness or voice processing |
| `source` | Original file paths | Passing source media to host tools |

`clip` and `audio` render the current edit, not the original source. Both were verified on macOS with the repaired runtime. If a particular build returns `capability.not_available`, report that limitation: stills cannot verify motion, and `source` audio cannot verify the edited mix.

Frames accept `--at`, or `--from`, `--to` and `--every`; `--name` labels an inspection round and `--out` selects its directory. A moving check should be a 3–6 second window centred on the uncertain event. Do not tile a timeline into adjacent clips. A full moving review is one pass and only when explicitly asked.

`frames`, `contact-sheet` and `clip` show the edit as the preview shows it: text, overlays and effects are composited. `source` instead answers what files sit behind segments and renders nothing.

Timestamp frames also render text, text-template and sticker segments on a plain canvas without underlying video. Audio-only and empty windows remain non-visual. Duration, target-binding and blank-frame checks still apply.

`clip` keeps its inspection caps while requesting H.264 hardware encoding explicitly; the audio-only path does not inherit video codec flags. A successful render is not an independently probed codec assertion.

## Cache discipline

Audio excerpts return `cache`; frames return `cache_key` and `cache_hit`; sets and sheets aggregate hits and misses. The key combines the requested window with an evidence fingerprint of structure, layout, appearance and audible properties. Always call `excerpt` again and let it decide whether evidence can be reused; never rely on an old path yourself.

A write hidden from draft reads may leave the projection fingerprint unchanged. After `write.unverifiable`, use the returned fresh frame/audio command; `--fresh` supports frames, contact sheets and audio, not clip/source. It invokes the native renderer without reading or publishing the projection cache and retains a separate immutable artifact. Fresh audio returns `fresh:true` and `artifact_sha256`, with no `cache` or `speech_analysis`; do not fabricate an ASR cache key from it. Ordinary source ASR and cached audio planning remain unchanged. Never repeat a write because its projection or cached evidence is unchanged. Non-main timeline frames have a separate [target-binding limit](workspace-targets.md); `--fresh` does not bypass that guard.

Returned `data.verification.command` and `review.audio_review.command` are complete `capcut-pc-editor` commands. Their `argv` and `scope` carry the resolved product, draft, and explicit timeline/native-session when bound. Execute them unchanged in this Session workspace; do not add a second binary prefix or silently fall back to the focused main draft. No extra native lookup is performed to build this advice, and a pre-write native revision is not carried forward.

Reuse cached audio and existing `speech_analysis` rather than submitting the same bytes for ASR/VAD again.

Audio/clip excerpts and rough-cut reports expose `evidence_revision`. Final `rough-cut-verify --review-evidence-revision <value>` rejects a stale review before rendering; `--fill-cover` can also invalidate it during correction. This fingerprint is stronger than structural `revision` but covers only observable properties. After correction, update affected evidence only; do not cite pre-correction audio/preview as final.

## Hear what is in a clip

**Speech recognition is the host workflow; the sound is ours to hand over.** Use host ASR when you need transcript/word-timing artifacts for editing; the native `recognize-captions` command can write automatic subtitles for a complete draft or segment. What you cannot get anywhere else is the audio of the *edit*:

```bash
capcut-pc-editor excerpt --as audio                 # the requested timeline sound, without a fixed duration cap
capcut-pc-editor excerpt --as audio --from 0s --to 30s
```

The returned `from/to` are timeline positions; a transcript of the extracted file starts at zero, so use the matching window flags to add `from` exactly once. Original source files (`excerpt --as source`) instead need source-clock mapping after cuts.

The response carries `cache.key`, `cache.hit` and a stable SHA-256. Use the audio at `path` as the recogniser input and copy that exact `cache.key` into its analysis. If `speech_analysis.available:true`, reuse `speech_analysis.path` instead of running ASR or VAD again. Its `source_ids`, `coverage_from`, `coverage_to`, `transcript_path` and `coverage_token` identify the closed evidence window; never broaden or transcribe it again.

SRT, ASS/SSA and timed JSON go directly into one plan. Timeline excerpts need their exact cache/window flags. A full track with one unique source can reuse `--clock source --from <original transcript>`. For multiple sources use `--source-index <sources.json|product.draft>`: the existing original-path → words-path map is projected through current cuts, order, repeated uses and constant speed. It implies source clock; do not combine it with --from/--for or cache/window flags. This describes source recordings, not replacement voices or the audible mix. Reuse source ASR after ordinary cuts or speed edits; regenerate only stale cue manifests/decisions.

Read [speech examples](base-techniques.md#speech-command-examples) for exact command forms.

`--intent` is mandatory; ASR proves timing, not semantic deletion. Use one `speech-cues` → `speech-decisions --remove-file -` with a quoted heredoc (or an existing file) → one semantic plan using the returned `decision_path`. This avoids a separate file-writing tool. Never edit the manifest or hand-build sealed decisions. Require `cue_binding_verified=true`, `semantic_no_effect=false`, `apply_ready=true`; add `--remove-silence` only when requested. Use `speech-decisions --schema` if fields are unclear. Shell-safe examples and mapped source clocks are in [speech-driven cut plans](#speech-driven-cut-plans).

Bound speech plans and guarded keep plans return `speech_preview`, including opening/ending, removed text and joined phrases. Check it before apply; executability is not editorial approval. For omitted context use its `detail_path` once, not repeated word-view lookups. After a plain speech cut, one `speech-cues --review` returns current structure, text at joins and remaining candidates from one snapshot, without rendering or audio calls. Reuse keep-apply readback for plan/actual agreement. These checks do not certify meaning or sound. Only an unresolved acoustic concern or requested sound audit needs `--review --audio-review`, which returns a scoped listening-window command. Keep the explicit draft target. `frame_alignment.review_edges` alone is not audible-defect proof; do not guess FPS, widen all cuts or treat absent caption text as clean audio.

Read SRT for meaning, then batch selected words and retained neighbours from `cue_view_path`: two headers, one cue per line, unchanged IDs, timeline milliseconds and JSON-quoted text. Avoid overlapping page reads or full-manifest dumps. Commands still take `cue_manifest_path`. After cuts, remap the same original words; old cue IDs/times are stale.

Then read `ready`, `apply_ready`, `coverage_complete`, `removed_ratio`, `unknown_interval_count` and the warnings, and when `apply_ready:true` pass `ready_plan_path` unchanged to `keep-apply --ready-plan <path> --if-revision <revision>` — never `keep-plan` on top of it, and never a retyped `normalized_plan_json`. Unknown intervals are kept, not quietly dropped; `speech-plan.incomplete` and `speech-plan.no_speech` are blocking. [speech-driven cut plans](#speech-driven-cut-plans) has the rest: how the four window flags combine, what a bound decisions file must contain, which fields to check before applying, and the one boundary rounding this tolerates. Read it before a semantic filter — every rule there was written after a way of getting this wrong.

For a literal dBFS request, use exactly the user's threshold; do not substitute ASR or guess from waveform appearance. For ordinary speech dead-air cleanup, use `loudness-plan --profile speech-silence` with the current timed transcript, audio cache key and complete window, and read `ready`, `removed_ratio`, protected-speech counts and every blocking warning before using the plan — a removal percentage alone does not prove speech loss.

Do it, for anything with speech. Retakes are the clearest case: three attempts at a sentence look, frame by frame, like continuous talking; only the transcript shows there are three, and which to keep. And a seam inside a word is invisible in every frame you could render — the transcript is the only place it shows.

For manually selected speech ranges, bind existing word evidence at `keep-plan --speech-cues <cue_manifest_path> --speech-policy boundaries`; whole words may be removed, partial words are rejected after frame normalization. For acoustic breath/silence candidates use `--speech-policy preserve`: recognized words cannot be deleted as non-speech. This checks timing, not breath identity or complete thoughts. A blocked candidate is not permission to omit the guard or rewrite ASR. Bound `speech-plan` automatically carries its boundary check into the ready plan. See [evidence checks](#reading-visual-evidence).

## Speech-driven cut plans

SKILL.md states the shape of this workflow and the two rules that cannot be bent: `--intent` is mandatory, and a semantic removal goes through `speech-cues` and one `speech-decisions` call. What follows is the detail behind it.

Legacy host analysis JSON remains accepted: `{"windows":[{"audio_cache_key":"...","from":"0s","to":"30s","intervals":[{"from":"1.2s","to":"8.4s","kind":"speech","confidence":0.98}]}]}`. Intervals are offsets inside each cached audio window. Prefer original timed artifacts over having the Agent reconstruct this JSON. Removal kinds accept hyphen/space aliases such as `off-topic`, but cue identity and timing remain exact. Prefer stdin through a quoted heredoc, or an existing selection file, so contractions such as `I'm` cannot corrupt shell quoting.

**Submit selections without a separate file-writing tool.** `--remove-file -` reads one JSON array from stdin (at most 16 MiB, the same limit as file input). The quoted delimiter below prevents shell expansion; normal JSON escaping still applies. The ids and times are illustrative: use actual mapped cue values. For large/prepared batches keep `--remove-file /abs/selections.json`. `--remove` remains available for shell-safe callers, but do not place arbitrary transcript text inside single-quoted inline JSON.

```bash
capcut-pc-editor speech-decisions --cue-manifest <returned-path> --remove-file - --out "$PWD/semantic-decisions.json" <<'DECISIONS'
[{"cue_id":"w1:c2","expected_text":"um","expected_from_ms":5000,"removal_kind":"filler"}]
DECISIONS
```

The CLI writes the sealed file itself; use its returned `decision_path` in `speech-plan`. If the input shape is unclear, `speech-decisions --schema` returns fields, canonical removal kinds and an example without reading the draft or stdin. It is not a mandatory step on every run. `reason`, `fate` and `action` are not selection fields. Text/time binding, stale evidence, duplicate cues and existing sealed-file checks are unchanged.

**Binding a decision to a word.** `speech-cues` reads individually timed words and binds the manifest to a revision and a track. Select exact `cue_id`, `expected_text` and mapped timeline `expected_from_ms` from `cue_view_path`, with a `removal_kind` (`filler`, `extra_word`, retake, repetition, breath, off-topic). Do not copy raw source ASR times into a remapped selection: cuts, order, repeated uses and speed can change them. `speech-decisions` resolves that one batch, fills end times and seals a bound v2 file. Never edit the manifest or hand-build sealed decisions. Require all selections to resolve, then `cue_binding_verified=true`, `semantic_no_effect=false` and `apply_ready=true`. A new follow-up edit remaps the unchanged original words to a fresh manifest before binding its new batch; it is not a replay of the old decision file. Hand-numbered v1 remains compatibility only.

The machine manifest stores cues under `windows[].cues[]`, not a top-level `cues`. Each cue uses `cue_id`, `expected_text`, `expected_from_ms` and `expected_to_ms` (mapped timeline milliseconds), not raw ASR `text/start/end`. `speech-cues` also returns `cue_view_path`, a TSV reading copy: two header lines identify the manifest/revision/clock and columns; each following line has the exact cue ID, mapped start/end and JSON-quoted text. Tabs/newlines inside the text are escaped, so one cue stays on one physical line. Read the original SRT for meaning, then page/search the relevant cue context in this view; `Read limit` is a line count, not a cue count for the single-line JSON. Pass the original `cue_manifest_path` to all binding/planning commands; the view is not evidence authority and changing it cannot change a sealed decision. After edits, remap the unchanged original words to obtain a fresh manifest/view before selecting a follow-up deletion. `cue_read_hint`, `cue_example` and `speech-decisions --schema` explain these roles; the example is not a removal recommendation. No new ASR, automatic deletion or quality gate is added.

**Several windows, one plan.** Repeat the complete four-flag tuple — `--from`, `--audio-cache-key`, `--window-from`, `--window-to` — once per window in a single `speech-plan` call, and it combines them into one ready plan. Never apply one full plan per window, and never hand-merge transcript JSON.

**Original-source transcripts.** A single source uses `--clock source --from <original-timed-transcript>`. Multiple sources use `speech-plan --source-index <sources.json|product.draft> --intent silence-only` or `speech-cues --source-index <sources.json|product.draft>`. The map has original absolute media paths as keys and full-source words JSON paths as values; a transcript `.draft` carries the same map under `transcript.sources`. No draft is selected by the index: keep the current global --draft target. Each surviving range maps by its own source in/out and playback duration, preserving reordered/repeated uses. Source/index/transcript bytes and draft evidence bind the manifest; edited media or changed timelines invalidate old decisions. Rebuild the manifest, not unchanged ASR. Missing current-source evidence is refused before any write; unused source entries do not require re-recognition. Do not combine index input with --from/--for or cache/window flags. This does not prove the rendered mix or replacement voice; nonlinear/reverse and explicit-window work retains the timeline-audio contract. An empty mapped transcript is refused, not interpreted as silence.

Complete keep plans share a 1000-item and 4MiB ready-artifact limit across planning/apply. Do not truncate a plan, switch from a ready artifact to an array, or pick only multipart items after a rejection; all current base-track items remain required.

**What a window protects.** With an explicit window, the plan preserves every base-track range outside it and applies speech and silence decisions only inside it. To discard a side as well, add `--drop-before-window` or `--drop-after-window` so the deletion is part of the same ready plan.

**Explicit trim and source-clock recovery.** With an existing full-source transcript, apply only the requested trim through a verified keep plan first, then generate a fresh source-clock speech plan on the retained track using the unchanged transcript. Do not pass cache/window flags to `--clock source`, relabel the transcript as timeline-window evidence, or invent a cache key after a refusal. Named timestamped events do not authorise dropping later content; remap their original source-time anchors after edits. An actual audible-mix window uses its real exported audio cache key and window-local transcript with `--clock timeline`.

**Before applying.** Treat `removed_ratio` as diagnostic evidence, not a safety threshold — a percentage does not prove speech was lost or kept. A successful `speech-plan` records the validated analysis beside the audio cache and returns `source_ids`, `audio_cache_keys`, `transcript_path` and `coverage_token`, which is how the next identical `excerpt --as audio` comes back advertising it. Speech planning itself performs no ASR or VAD; native `recognize-captions` is a separate complete-segment/draft writer, not this evidence workflow. The cache avoids analysing unchanged evidence twice.

**The one rounding this tolerates.** Recognisers commonly end a final cue a few milliseconds past the decoded audio edge. `--boundary-tolerance` clamps that bounded drift and nothing else (50ms by default), reports `boundary_clamp_count` and `speech_plan.boundary_clamped`, and still refuses a larger mismatch. Do not edit the SRT or misstate `--window-to` to force a 19ms difference through.

**Bound semantic removal edges.** `speech-plan` uses the actual target frame rate to expand selected removal ranges only into wordless space. Whole-segment removals use existing native edges and do not query FPS; an interior removal edge still requires the real timebase and stops before writes when it is unavailable. It protects surviving speech, unknown intervals and unanalysed windows; no fixed extra 100ms is removed. `frame_alignment.adjusted_edges` counts safe adjustments, while `review_edges` and `speech_plan.frame_boundary_review` identify edges left unchanged to protect neighbouring speech. Ready still means executable, not audibly clean. Manual `keep-plan` ranges and silence-only planning retain their existing contracts.

**Silence on its own.** For a literal dBFS request use exactly the user's threshold; do not substitute ASR or read a waveform picture. For ordinary dead-air cleanup, `loudness-plan --profile speech-silence` with the current timed transcript, audio cache key and complete window derives a conservative per-source threshold and keeps every below-threshold interval that overlaps an ASR cue.

## Reading visual evidence

`rough-cut-verify` distinguishes canvas ratio from foreground fill. `layout_ready` reports the observed deterministic fill/rotation check; `layout_required` is true only for explicit `--fill-cover`. Without that request, fill concerns remain visible advisory `visual_risks` and do not alone make `verification.ready` false. Requested canvas/duration/continuity and other requirements still block. Neither readiness nor full fill proves subject integrity; review composition rather than cropping to clear warnings.

**Chronological order.** For a requested capture-date order, `rough-cut-inspect --order-by capture-time` reads local media timestamp tags with ffprobe, deduplicated by source and cached by path/size/mtime. Ordinary inspect does not run this probe. `capture_time.field/kind` exposes provenance: QuickTime capture tags take precedence, while `creation_time` may be an encoding/export date. Missing timezone, missing metadata or unavailable ffprobe remains unknown; file timestamps and `filename_time_hint` do not silently replace it. `chronology_key` is now emitted only for usable media metadata, not a filename guess. `chronology.suggested_order` is evidence for assigning explicit numeric plan `order`, not an automatic draft edit; equal metadata times retain the existing order. Use `rough-cut-verify --order-by capture-time` to check the same metadata ordering. It proves order against those records, not camera-clock accuracy or story-event chronology. ffprobe is resolved from `CAPCUT_PC_EDITOR_FFPROBE`, PATH, then standard macOS Homebrew locations (GUI hosts may have a reduced PATH); nothing is installed automatically. An unavailable reader is not evidence of absent timestamps. Unsupported media stays unresolved rather than being renamed or transcoded.

**Manually chosen speech ranges.** `keep-plan --speech-cues <cue_manifest_path> --speech-policy preserve` rejects deletion of recognized words (breath/silence candidates); `boundaries` permits whole-word deletion but rejects cuts through words. Source/timeline remapping is done by `speech-cues`. Checks use final frame-normalized parts, with at most half-frame/25ms tolerance capped to a quarter of a word. Split plans obtain actual target FPS through timeline-prepare when missing; a failed timebase check stops before writes. Pure whole-segment keeps/removals need no extra FPS query. No guessed source FPS, automatic word-boundary snapping or fixed deletion-percentage gate. Edited segments need full mapped evidence. The ready plan seals manifest identity/policy and apply rechecks transcript bytes before editing. Bound `speech-plan` automatically carries `boundaries`. This does not prove audible breaths or complete thoughts.

**Speech cleanup review.** After the final plain speech cut, `speech-cues --source-index <same map or transcript.draft> --review` remaps original words and returns one lightweight check: `review.structure` uses the same 1ms continuity tolerance and reports duration, gaps/overlaps and trailing segments; `review.text` shows opening/ending, joins and possible repeated phrases. Reuse keep-apply readback for plan/actual agreement; explicit duration, layout or finishing requirements still need their own checks. Existing gap/filler/repeated-word candidates remain bounded at 12 examples per category. This does not recognise/render audio, decide deletions, certify silence/breaths or approve meaning/sound. No audio command is returned by default. Keep the explicit draft target; stale evidence checks remain unchanged.

**Before apply.** Bound `speech-plan` and `keep-plan --speech-cues ...` include `speech_preview`, even with `--compact`. It follows the planned piece order and shows opening/ending, up to eight joins (phrase-repeat candidates first), and four largest removed cue blocks. `detail_path` contains the complete retained text, joins and removed text for one targeted read if the response is truncated. Bounds on removed cue blocks do not prove every intervening silent frame is deleted. Text/phrase matches are evidence, not automatic semantic approval or deletion. These previews reuse loaded words/draft and add no IPC, ASR or media generation.

The initial `speech-cues` call without `--review` returns compact `selection_hints` with the same existing lexical filler and repeated-word candidates, capped at 12 examples each. Real cue IDs/text locate one context lookup in the timed cue view and one decision batch before applying, without duplicating time fields. They are not semantic repetition detection or automatic deletion. This is computed from the already-mapped words; it adds no native read, recognition, rendering or audio request. The full `review` payload remains opt-in for final verification.

Only when listening is needed, add `--audio-review` to `--review`. For an adjacent picture join, `review.audio_review` then selects one bounded timeline-audio window, prioritising repeated-phrase and residual-cue joins. The flag only returns advice; it does not render audio. Its scoped command requests fresh audio so a cleanup/enhancement review cannot reuse a pre-enhancement mix. Use this sample instead of the generic first-segment enhancement sample, not in addition to it. If no acoustic check was performed, report structural/text verification only, not clean-speech or smooth-sound success.

For `voice-enhance`, submission provides no final-audio review command. First query every returned task in its original draft/timeline/session scope until computation and draft writeback are verified. Unsupported or untracked targets remain unverified; do not sample immediate original audio as proof of enhancement. After verified completion, compare the same bounded source/edit window; for multiple segments include a join when useful. Task success alone does not prove perceptual quality, and importing into another draft may trigger a new computation requiring its own verification.

On a word-guard failure, `keep-plan.data.word_conflicts` reports all detected conflict counts and up to 64 unsafe words with neighbouring cue endpoints in one response. Repair the reported endpoints together rather than fixing only the first error. If `truncated=true`, read `diagnostics_path` for the complete conflict list; existing source/timeline coordinates and protection thresholds are unchanged. Apply failures point to the same diagnostics artifact. Successful plans do not return a retained-text or seam preview. No ASR, semantic approval or automatic snapping is performed.

**Original audio.** `keep-plan --preserve-audio` protects embedded soundtrack content/order/timing; unknown gain is not assumed silent. Apply also compares independent audio source/timeline/attributes/children against its starting readback. It does not create an audio spine, repair a partial write, or make native edits atomic. After partial apply/resume, explicitly reread protected audio. Prefer in-place splits for cut-frequency-only changes; `--require-audio` checks presence only: eligible independent audio or a video source with native audio-stream metadata and positive constant gain. `audio_count` retains its independent-node meaning; `audio_evidence` distinguishes embedded, absent, muted and unknown cases. Only this explicit requirement probes missing source metadata, using native `media probe` and a path/size/mtime cache, stopping when presence is established. Missing metadata is unknown, not proof of silence; no ASR or ffprobe is added. This does not verify speech, non-silent samples, music identity or unchanged final mix.

Open every returned PNG, sheet or clip used as proof. Rendering without looking does not verify anything. `frame.outside_workspace` means the output may be outside the reader's accessible files.

`content` is the fraction of pixels brighter than black. `content_box` is the bounding box of those pixels as `[left,top,right,bottom]`. They are cross-checks, not substitutes for sight: a watermark or caption can expand `content_box` to the whole canvas while the picture occupies only a corner. Read `content` first.

`frame.blank` is blocking unless black is the requested result. For a fade to black, verify an earlier intermediate tone, then accept the black endpoint.

Render a baseline only when it selects the method or attributes a defect: for example, distinguishing a uniform screen from a natural background or proving that damage was already in the source. A supported operation with a known target does not need a vision model to decide whether to run; execute once and follow its bounded verification.

## Keep review bounded

`rough-cut-refine --focus-rect left,top,right,bottom` enlarges a normalized region of the original full frame in the evidence sheet only, before automatic black-bar removal. Use it for unreadable local detail after a full overview. Verify the region includes the relevant controls/subject before using it to claim an event is absent. Frame/timeline coordinates and draft pixels are unchanged; the response records `focus_rect`. It reuses frame cache entries and cannot prove actions outside the chosen region. Visual-change candidate manifests are non-exhaustive localization hints, not a semantic recall guarantee.

When continuous video already establishes the activity and usable range, do not add frames merely to obtain a refinement token. A concrete unresolved cut point can use `excerpt --as contact-sheet --at` on the timeline clock; intervening states may need local refine. Endpoint stills do not provide complete refinement coverage for a whole interval: retain the existing token coverage checks, and never drop blocked evidence to pass. Final stills check presentation, not motion or rhythm; they cannot overturn confirmed continuous evidence merely because a sampled pose looks stationary. A real contradiction needs appropriate local evidence, not a new broad source search.

- Do not render structure, duration, continuity, attachment presence or stored geometry; use deterministic data.
- Batch appearance changes, then inspect representative changed moments once.
- Recheck only a repaired timestamp, not the whole edit.
- Stop on `capability.not_yet`; reviewing the unchanged draft adds no evidence.
- Let `capcut-pc-rough-cut` own rough-cut inspection and verification. Do not add an independent excerpt sweep.

The application is occupied while rendering. Do not use full-quality finished exports for routine inspection; keep the bounded excerpt path.

## Finished video export

Finished-video `export` is disabled by product policy. Old calls return `policy.elsewhere` with recovery `abort` before resolving a draft or starting a native job; passing an output path, range, timeline binding or extra flags does not enable it. There is no full-quality rendering exception or staging-file workflow in this skill.

Keep `excerpt` for the Agent's own review: clips remain at most 15s, width 480, height at most 960 and 12fps; frames/contact sheets and audio inspection retain their existing limits. These are evidence, not finished products. Do not stitch excerpts, call native export or use another tool to bypass the disabled capability. Deliver the editable `.draft` through its existing contract; the user can export manually in CapCut. Disabling this Agent command does not disable the client's own UI export or the internal rendering needed for review.
