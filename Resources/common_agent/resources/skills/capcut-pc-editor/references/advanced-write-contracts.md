# Animation, enhancement and caption write contracts

<a id="text-preservation-and-alignment"></a>
## Text preservation and alignment

Revising a script's tension or rhythm is not permission to summarize its story. Preserve its key events, motivations and ending; a short text segment's existing duration is not a requested script word limit. A readability warning is advisory, not a reason to rewrite again with missing content. If displaying the full revision needs a timing/layout change outside the request, explain that constraint and ask before changing the timeline; keep unrelated text intact.

Aligning existing text to speech is not a literal timing resize. Resolve the requested audio, reuse its timed transcript or obtain ASR, and match each text to spoken words before moving or trimming it. Do not invent timestamps or infer a uniform timing ratio from unrelated audio/video durations; proportional retiming requires a verified same-recording speed change or an explicit user-supplied transform. Preserve unmatched text and report the mismatch rather than assigning it guessed speech times. Structural readback alone does not prove speech synchronization.

## Resource effects

For a named scene sound, use `audio-effect <video> --style echo-plus|bad-signal`, or a `voice_change` catalogue result with `apply_command`. It performs one typed write and verifies target, source/timing, geometry, gain and non-target preservation. An uncertain result is not retried. Report application separately from listening quality. Do not automatically run ASR/material understanding for this resource-only request or invent an expected noise/stutter from the resource title. Subjective comparison needs an actual reference and a listening-capable tool. Independent audio and unverified voice-conversion resources remain unavailable. Auto adjust is not HD enhancement or manual grade: current explicit smart-color resource initialization still fails, so do not substitute either.

**AI subject cutout:** `cutout <handle> --expansion -10` accepts signed whole-number edge expansion (negative shrinks); `--feather` is a non-negative whole number. The native AI job is awaited once. Matting success/path does not independently verify the exact edge parameter: inspect the final subject boundary and never resubmit an outcome-unknown job. Do not confuse subject cutout with background canvas blur or chroma key.

Read the relevant paragraphs for local text styling, animation/keyframe edits, template replacement, voice enhancement, stabilization, retouching, chroma key, caption insertion or replacement.

<a id="text-styles"></a>
## Plain-text styles

Use `retext` to replace words and `restyle` to change appearance. "Next/then" appends after prior text; preserve supplied words and earlier text unless replacement is requested. `index` reports per-track `image_sources`: check the source, then extend a still when duration is unconstrained; respect movie/programme limits. Plain titles have no 7s subtitle ceiling. `add-captions` splits original timed words; never hand-rewrite speech timing for layout.

For a local style change, read the exact current text and identify the intended occurrence. Do not split or recreate the segment. `--range START,END` selects a zero-based UTF-16 half-open interval; spaces and newlines count, and supplementary characters such as many emoji occupy two units. Bounds outside the text or inside a surrogate pair fail before writing. This is an offset, not a keyword search or a time range. A range alone is not a style change.

```bash
# Text is "Today sale": style only "sale".
capcut-pc-editor restyle seg:a3f29b41 --range 6,10 --color "#FF3B30" --bold --underline
capcut-pc-editor restyle seg:a3f29b41 --range 6,10 --bold=false --underline=false
capcut-pc-editor restyle seg:a3f29b41 --range 6,10 --shadow --shadow-color "#000000" --shadow-alpha 0.5
```

Range-aware options: `--size`, `--color`, `--alpha`, `--font`, `--outline`, `--outline-width`, `--bold`, `--italic`, `--underline`, `--shadow`, and the shadow controls below. Omitted options preserve their current value. Boolean options accept `--bold` to enable or `--bold=false` to disable (likewise italic, underline and shadow); do not pass a separate `false` argument. Font uses a catalogue ID, not a family name. These options also work without a range for whole-text updates.

| Shadow option | Value |
| --- | --- |
| `--shadow-color` | `#RRGGBB` |
| `--shadow-alpha` | 0 to 1 |
| `--shadow-angle` | -180 to 180 degrees |
| `--shadow-distance` | 0 to 100 |
| `--shadow-diffuse` | 0 to 0.1666 |

Shadow detail parameters enable shadow unless `--shadow=false` is explicit. `--shadow-smoothing` is not exposed. `--wrap`, background, spacing and curve options are whole-segment options and cannot be combined with `--range`. Ranges, underline and extended shadow controls do not accept text templates; ordinary template styling retains its typed native route.

Alternatively, `--words "exact unique phrase"` selects one occurrence in a single plain-text segment and supports color, bold and italic (including explicit false). Do not combine `--words` with `--range`, underline, shadow controls or whole-segment layout options.

For selectors (including `seg=id1,id2`), the same offsets apply independently to every selected text. Every target is checked before a native write; an invalid target or range rejects the batch. Native execution is not transactional: inspect partial/unknown outcomes without replaying the batch. `--dry-run` performs the same range validation without writing.

The native range operation owns rich-text run splitting and preservation. A successful return or structural diff alone does not verify every character's appearance. Keep warnings; do not retry because revision is unchanged. `--verify` compares pixels at one timestamp, and batch verification samples one representative timestamp, not every caption or every style run.

Property keyframes use `animate --replace --property <name>`; times are clip-relative. The adapter maps trimmed audio gain and movie scale to their verified native source clock. One point is allowed for a literal keyframe request. For text resource animations, search `materials --kind anim_text --like "slide in"`, match the returned `animation_type`, then use `animate <handle> --material <id> --when in|out|loop --length 0.3s`; this replaces only that resource slot. `animate --remove --when in|out|loop` removes a slot; `--when all` removes all text resource slots. Named `--preset` values are video resources, not text/sticker resources. Never substitute another sticker or property animation for a requested resource-animation replacement. See [animation mechanics](base-techniques.md#replace-an-existing-animation).

**Text colour keyframes are supported** on text segments via `animate <handle> --property text-color`. Colours are hex (`#RGB` or `#RRGGBB`, e.g. `#F00`/`#FF0000`); quote each value so the `#` is not treated as a comment. Give either `--points 0s:"#FF0000",1.5s:"#0000FF",3s:"#000000"` or a two-end `--from "#FF0000" --to "#0000FF"` spanning the whole segment. Colour travels the native high-level `KFTypeTextColor` channel (three RGB components per point), not the scalar property channel, so `--replace` is refused (`input.conflicting_options`): remove the colour animation first with `animate <handle> --property text-color --remove`, then add the new set. The client does not report colour keyframes back from the draft, so the write is marked unverifiable — render frames at the keyframe times and compare the colours. See [animate text colour](base-techniques.md#animate-text-colour).

For resource animations there are two writes:

- **Add or set an animation**: `animate <handle> --material <id> --when in|out|loop [--length 0.3s]`, verified for video (typed add), plain text/subtitle (typed text set) and stickers (native generic animation add). For stickers the length is a hint, not a hard rule: omit it and the client keeps its default duration, give it and the write still succeeds when the client keeps a default.
- **Change only an existing animation's duration** (no resource lookup/replacement): `animate <handle|"type=video track=T1"> --when in|out|loop --length 1.5s`. This is verified for video, plain text/subtitle and stickers. The selected slot must already exist on every target, otherwise preflight fails with `state.animation_missing` — it never creates or swaps an animation — and the read-back duration must equal the requested value.

For both writes `segment` exposes `attachments[].timing.duration`; a duration-only retime returns `animation_verification.ready=true` once the read-back matches (an already-satisfied no-op included), while an add reports its read-back duration for information without enforcing it. Text templates (including subtitle templates) are not supported on either path because their animation lives inside the material package and is not draft-readable. Named `--preset` moves remain video-only (stickers/text require `--material`). Trust this readback, not unchanged structural revision; `animation_readback_mismatch` still blocks a duration-only retime.

**Volume keyframe units:** use a `dB` suffix when the user specifies decibels (`5s:0dB` means unity gain, not mute); bare values remain linear gain (`0` = mute, `1` = 0 dB). `--from/--to` accept the same suffix for volume only. To change one existing point, read the current point set and use `--replace` with only that point's value changed, retaining every other point/value and using clip-relative times. Do not replace the complete set with a single point or change the segment's static volume. `replacement_verified` verifies the supplied points, not an independently interpreted user intent.

Changing a template's style does not authorize changing its words. Read and retain its `text_slots`, times and target IDs; absent slot text is unreadable, not proof of an empty template. For an existing decorative text template, use `text-template <target> --material <id> [--text "..."]`: this single glue operation adds once, moves the new segment to the original track, verifies text/timing/resource/track, and only then removes the old segment. Do not split it into separate add/remove calls or retry after an ambiguous timeout; reread first. A successful patch or preserved ID alone does not prove that template words survived.

**Voice enhancement is not separation.** `voice-enhance` creates no stem. Both single targets and selectors return `data.items`: `submitted` means settings were accepted, not that audio computation finished; `disable_submitted` acknowledges the request to turn it off, not verified removal. `failed`, `outcome_unknown`, `not_attempted` and dry-run `previewed` remain distinct.

With a task-aware host, `data.tasks` binds each `at_` task ID to its segment and supplies scoped `query_command`/`query_argv`. Query every returned task using `voice-enhance-status <at_task_id>`; optionally use `--wait --timeout 10s` (1ms to 60s). `queued`, `running`, `ready` (awaiting draft writeback), and `applying` are pending, never Done. Only `succeeded` with `native_result.result.draft_writeback_verified=true` confirms the output file and target draft writeback. Then compare the same short audio window before/after; computation success is not proof of improved sound. Wait timeout does not cancel a task. Read/transport failures preserve the task ID: query it later, never resubmit the write. CLI cancellation is unsupported for this shared audio queue; cancel in the editor.

Older/unsupported hosts without returned tasks retain `completion.state=unverified` (or `unknown`), `status_query_supported=false`, and blocking `write.unverifiable`. In a partial batch, query only returned task IDs and keep the other targets unverified; `algorithm.partial_tracking` blocks claiming batch completion. Non-active draft sessions are not silently routed to the user's active draft; the current host observer reports `target_not_active`. A source/target change or replaced native execution terminates observation without claiming success. Importing a draft may trigger a new computation: do not reuse an old task's success for the new target. Continue independent requested work without replaying submitted items or using immediate old audio as final evidence.

`isolate-voice --keep voice|music` is separate: it reads back the retained stem and `isolate_voice.readback_mismatch` blocks completion. [Separation details](base-techniques.md#keep-the-voice-and-drop-the-music-or-the-other-way-round).

## Static text spacing

For plain text, use `restyle <handle | selector> --letter-spacing -0.1` or
`--line-spacing 0.2`. Both are the native unitless scalars in [-0.5,5]; zero
explicitly resets that value. Negative values are legal. NaN, infinity, units
and out-of-range values fail before any write. Do not use a constant animation
keyframe to perform an ordinary static spacing edit, or change font size or
position to imitate spacing. Existing animation/keyframe edits retain their own
contract.

Read each target's current `letter_spacing`/`line_spacing` before a relative
request. These scalars are not pixel counts and `--line-spacing 1.5` is not
proof of 1.5-times line height: obtain the native/UI conversion before claiming
that result. Preserve the words, track and cue times. `spacing_verification`
checks stored scalars and these invariants for every target; visual layout may
still need the existing single representative frame. Template text is outside
plain `restyle` and must not be replaced just to emulate this adjustment.

## Bilingual captions

Bilingual captions are two synchronized language streams. Write one transcript per language with the same original cue times, and add each to a separate track. Never concatenate languages in one SRT cue: normalization can turn them into sequential subtitles. Budget for four wrapped lines across both lanes, not two default-size blocks. Start smaller (e.g. size 5, y 0.05/-0.4), review one dense shared timestamp, and adjust only these tracks.

**For `beats`, cut using `on_timeline`, not source-file times.** That list accounts for in-point, position and rate. `beats.none` is valid for speech or ambience, not a failure. [Details](base-techniques.md#cut-on-the-beat).

**Stabilization is a long, visually verified write.** Use `recommended` unless the user asks to keep more frame (`minimum-crop`) or wants the steadiest result (`most-stable`). The stable matrix is not exposed through `index` or `segment`, so `write.unverifiable` means "run the one short moving-window command in `data.verification`", never "run stabilize again". For several clips use one selector command, which returns one representative plan for the batch. A long clip holds the command channel for about its analysis time, so do not submit speculative jobs beyond what was asked.

**Retouching is one adjustment per command.** The application applies one face-beauty category at a time, so softening skin and slimming a face is two `beauty` calls; asking for both at once is refused before anything is written. `--smooth`, `--whiten` and `--slim-face` cover the common request, strength `0` to `1`, and a retouch does not read back — use the one bounded frame check in the response. Individual skin/shape/feature figures stay on `beauty`. Apply a searched 美体/瘦身/长腿 id with `beauty <video> --body <material-id> --amount 0.8`; apply a searched 美妆/妆容 id with `beauty <video> --makeup <material-id> --amount 0.8`. Both search through the active CapCut App resource pool and target all detected faces (`face-mode multi`); use `--off body` or `--off makeup` to remove a category. If the overseas host rejects `auto_makeup`, surface that capability error rather than falling back to a domestic resource pool. An empty search list is a genuine `materials.none`, not a failure. One-tap beauty presets (一键美颜) remain intentionally unsupported because the upstream pool rejects their type. [The rest](base-techniques.md#retouch-a-face), including the portable item keys.

**Uniform screen removal is `chroma-key`, not `cutout`.** Green- and blue-screen footage has a known colour: use `chroma-key --color "#00FF00FF"`. AI subject cutout solves a different problem. Chroma key, `grade` and `enhance` are sensory-only writes: execute once, then use the single fresh frame in `data.verification`. For multi-clip enhancement use one selector; jobs run sequentially, with per-item status/timing and one representative review. Never replay successful items after a partial failure or loop undo over the batch; enhancement has no remove form. `capability.quality_enhance_unavailable` means the client could not fetch its algorithm resources: stop, not retry. `grade` offers tonal/sharpening correction, not upscaling.

**Canvas geometry has a deterministic gate.** Use `canvas`'s `data.layout_audit` and returned `next_action`; for explicit no-bars/full-frame goals require `layout-audit.ready`. Read [canvas fitting and rotated-source checks](base-techniques.md#fill-a-vertical-canvas-with-landscape-footage) before reframing. Stored geometry needs no visual rediscovery; subject preservation may. “Make it horizontal” means canvas plus fit/crop, not sideways footage.

**One caption write includes deterministic planning.** Run `add-captions --from <SRT/ASS or original transcript.words.json>` once. It maps source times through cuts and speed changes, splits at T0 cuts, clamps to the picture end and verifies the created structure. Default creation/style/placement stays batched. To persist supplied word timings in native subtitle objects, add `--native-words` and first read [native word timing](caption-words.md): it requires timed words, uses sequential typed creation, and does not apply templates. Preserve the original words JSON after speech cuts; never replace it with coarse SRT or re-ASR unchanged audio. A single T0 source is inferred; multiple sources need `--for`. `caption-plan` is optional debugging, not a required round trip. Never write a provisional batch and recreate it.

Short duration, high characters-per-second and deliberate fast playback are presentation warnings only. Never move, extend, backfill or merge caption timing to silence them. A blocking structural result means missing/duplicated text, overlap, a hard-cut crossing, programme overflow, non-positive time or an impossible two-line layout; report it instead of manually rewriting the file. A clean write needs no extra plan/verify. Audit with `caption-verify` after partial/unknown writes, suspected old-caption conflicts, later cuts/reordering/speed changes, or an explicit audit request. Reuse the original transcript and correct clock; verification normalizes the expected cues itself. A frame proves style, not that cue 13 exists.

**Replacing a voice replaces its timing evidence.** Before dubbing, read [voiceover timing and coverage](base-techniques.md#replace-voiceover-with-matching-captions): use the actual new voice's timestamps and final placement/rate, then audit with `caption-verify --voiceover`. Old-language timings and hand-divided scripts are not alignment. This proves coverage, not word/lip synchronisation; ordinary caption-only jobs need no voiceover audit.

Verification covers the IDs it created, not every text in the draft, and a caption that collides with text already there is reported rather than replaced — `state.caption_conflict` before the write, blocking `captions.existing_conflict` after it. [What it covers](base-techniques.md#what-caption-verification-covers-and-what-it-does-not).

**Automatic subtitles without a transcript:** `recognize-captions --language en [--for <handle>]` recognises a complete draft or one complete media segment and writes native captions. It waits for completion and reports counts from readback, not the client's possibly incorrect summary. Existing text is protected unless the user explicitly requests replacement and you pass `--replace`; do not use it to clear unrelated titles. For word-level rough cuts, bounded audio windows, transcription-only work, or an existing transcript, retain the host ASR → `add-captions` workflow. Native captions are not an original word-timing artifact.

`state.native_target_not_active` must keep the same target: use host ASR + `add-captions`, never redirect a rejected shadow job to the user's draft.

For sung lyrics, use `recognize-captions --recognize-type lyrics` instead of the default speech/subtitle mode. This writes native lyric segments; a lyric animation is a separate requested styling operation. Keep the same existing-text and target protections. Counts come from draft readback, not the client's subtitle-only count (which can be zero for a successful lyrics run). Do not silently substitute ordinary speech subtitles if the native lyrics mode fails or its created subtype cannot be verified.

For existing captions, build one explicit handle-to-text JSON mapping, run `retext --from ... --dry-run`, then submit it once. A partial native batch returns `requested`, `applied`, `remaining`, `history_steps` and `batch.stopped`; never replay the whole file. In every text command, `\n` is a line break and `\\` is a literal backslash. Read [references/base-techniques.md](base-techniques.md) before captioning for timing, readability, placement and complete command sequences.
