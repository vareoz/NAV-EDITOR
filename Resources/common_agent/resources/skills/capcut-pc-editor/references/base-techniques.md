# Base editing techniques, written as commands

Not the technique — you already know what a jump cut is — but **the exact commands that produce one here, the numbers that make it read, and the specific way each one goes wrong.**

**"Base" is a ceiling.** Every entry is an operation an ordinary CapCut or Jianying user performs constantly. Anything that is a *genre* rather than an operation — a beat-matched music edit, a product pitch, a channel's fixed opening — is built on top of this file by a skill of its own, in plain text, naming these entries; putting one here starts a list with no end.

Two more things are absent by design. **Mechanism** — layers, handles, units, what is observable, what warns — is in SKILL.md. **Taste** — whether a shot has outstayed its welcome — is the user's, and no number here settles it.

**These names are a contract.** A skill whose whole text reads "cut the retakes, caption every sentence, duck the music under the voice" is naming three entries below and nothing else, so change a sequence when the surface changes, but do not rename or drop an entry without checking who is standing on it.

---

## Cutting

Global source selection, target-duration planning, multi-clip `keep-plan` / `keep-apply` orchestration and bounded rough-cut review live in `capcut-pc-rough-cut`. This file keeps only reusable editing operations.

### Rough-cut executor mechanics

Visual refinement and complete-event evidence may carry a native timeline identity. When an implicit `--draft` read has a different evidence fingerprint, `keep-plan` and `keep-apply` resolve that target once and reread before the existing evidence/ready-plan checks. Matching legacy evidence and plans without visual tokens keep their original read path. An explicit `--timeline` remains pinned. Real draft/session changes, incomplete coverage and out-of-window selections still fail; do not remove evidence to clear a stale error.

`rough-cut-refine` saves complete returned tokens to `plan_evidence_path` before printing its report. Pass that path to `keep-plan --refinement-evidence-file` with the selected ranges instead of copying tokens from potentially truncated stdout. The file adds matching original tokens, preserves inline evidence, and does not relax revision or full-range coverage checks. The ready plan seals those tokens; `keep-apply --ready-plan` needs no evidence-file flag.

Use `rough-cut-refine --compact` to return the windows, images, coverage and sampling summary without repeating large tiles/segments/token arrays. `report_path` retains the complete original response; read `data.tiles` there only if an exact per-tile mapping is needed. `plan_evidence_path` remains the direct planning handoff. Omitting `--compact` preserves the original output contract.

Load `capcut-pc-rough-cut` for policy. Event inspection accepts named brief actions, not container labels. Page all/every scans until their evidence path is ready; attach refinement tokens only to dependent ranges. Apply `ready_plan_path` unchanged under its revision. Ordered plans require unique contiguous `order`; resume a partial once with `--resume <data.completed.resume_file>` and its revision. Do not reconstruct the ID list; legacy tokens are only a fallback when the recovery file could not be saved.

Batch two or more known media/text/audio writes through `finish-apply --plan-file`; put muted cutaways in one `media` array, never an add/index/volume loop. Inline `--plan` is only for small JSON, never a filepath. If the finishing field contract is not already known, read `finish-apply --schema` once before authoring it: `transition`/`grade` are singular objects; `audio[]` uses `db` or `level`, not `volume`. Preserve unsupported requested properties for their dedicated command, never silently drop them. The guarded batch is not transactional; `finish_apply.partial` lists landed work. `rough-cut-verify` checks the whole draft, 1ms continuity, layout and explicit requirements. Cache hits save rendering, not evidence coverage.

Each finishing plan allows at most 64 `media`, 32 `texts` and 8 `audio` entries; `finish-apply --schema` exposes these as `maxItems`. A larger plan is rejected before any draft read or write. Keep every requested entry and its timing, track, gain and fades when dividing work into bounded plans; do not merge simultaneous audio layers or drop entries merely to fit the limit. After each submission use its returned revision for the next one. On `finish_apply.partial`, inspect landed operations and resume only missing work rather than replaying the whole plan.

Two or more ordinary `texts` use native batches for creation/content, grouped shared styles/wrap and per-item positions. `data.operations` retains input order and each actual handle; native track or time adjustments remain explicit. This is not caption normalization or a transaction: a failed stage may leave temporary text or unfinished styles, so repair the returned handles instead of adding them again. Font/outline are still outside this plan; apply a shared `restyle` to the returned handles rather than reverting to individual adds just to set a font. Render representative layouts; structural success does not establish all text is readable.

A separate plan with multiple `animations` entries all using `property:"text-color"` batches their keyframe writes. Each entry keeps its own target, segment-relative `points` or `from`/`to`, and easing. This colours whole plain-text objects, not timed rich-text ranges. Other animation modes keep their existing execution path. Use rendered event states to verify colour and timing; unknown or partial batches must not be replayed.

### Tighten a talking head (the one that matters most)

The single most valuable thing you can do to raw speech, and the reason `excerpt --as audio` exists. Raw takes contain retakes and dead air, and the words are the only way to find them: three attempts at a sentence look, frame by frame, exactly like someone talking continuously.

```bash
excerpt --as audio                         # the timeline's sound, on the timeline's clock
```

The rough-cut Skill owns semantic selection. Prefer matching original-source transcripts rather than rendering/transcribing the edit again. Timeline audio is for an actual mix, replacement voice or evidence that cannot use the source-clock route. Keep its `cache.key` with a once-recognized result and reuse `speech_analysis` when matching; do not re-ASR unchanged source speech. Word timing checks do not prove that pauses are silent or a repeated phrase is disposable.

For one source use `--clock source --from <original transcript>`; for multiple original sources use `--source-index <sources.json|product.draft>` with the original-path → words-path map. Both map through actual surviving ranges, order, repeated uses and constant speed. Multiple sources alone are not a reason to render mixed audio. The authoritative clock/binding details live in [evidence.md](evidence.md#speech-driven-cut-plans).

For pause/non-speaking cleanup, pass `--intent silence-only` with the host ASR/VAD intervals or the recogniser's SRT, ASS or timed word JSON directly with the cached audio key. The command validates that the cached windows cover the requested authorised window, keeps uncertain intervals, adds boundary padding, joins short gaps, and returns one ready plan. For several excerpts, repeat each complete `--from/--audio-cache-key/--window-from/--window-to` tuple in the same command; never hand-merge JSON or apply one plan per window. Apply its immutable `ready_plan_path` directly with `keep-apply --ready-plan`; never re-run `keep-plan` or translate intervals into individual split/remove calls.

For filler, extra-word (`removal_kind: extra_word`), retake, false-start, repetition or breath removal, raw ASR is the timed ledger, not the decision. Run `speech-cues` with the appropriate source/index or cached-window input. Select confirmed removals from its mapped `cue_view_path`, then bind them in one batch; do not edit the machine manifest:

```bash
speech-decisions --cue-manifest <returned-path> \
  --remove-file - --out "$PWD/semantic-decisions.json" <<'DECISIONS'
[{"cue_id":"w1:c2","expected_text":"um","expected_from_ms":5000,"removal_kind":"filler"}]
DECISIONS
```

Call `speech-plan --cue-manifest <returned-path> --intent semantic-filter --decisions <returned decision_path> --compact`. Use actual cue IDs, exact text and mapped timeline milliseconds, not the illustrative values above or raw ASR starts. Unlisted cues stay; adjacent removed cues can join their short internal gap, reported by `semantic_joined_gap_count/duration`, not VAD. Add `--remove-silence` to this same plan only when appropriate to the request. Apply the immutable `ready_plan_path` once; do not replay a successful batch. New user follow-ups first remap the same original words to a fresh manifest. See [evidence.md](evidence.md#speech-driven-cut-plans) for the complete selection/sealing contract.

For a bare clip, say what survives in one command. Once captions exist, use `keep-plan` / `keep-apply` instead: standalone `keep` does not preserve their word alignment.

```bash
keep seg:a3f29b41 --parts 0s-9.4s,25.3s-48.9s,53.1s-69s --dry-run   # rehearse
keep seg:a3f29b41 --parts 0s-9.4s,25.3s-48.9s,53.1s-69s
```

`--parts` are measured **into the segment** on its playback clock. At unchanged 1x speed, a trimmed source time subtracts `source.start`; after speed changes that subtraction alone is wrong. Prefer mapped cues/ready plans rather than reconstructing speech cuts by hand. Do not use a chain of `split`/`remove`: each deletion moves later positions.

The current execution capacity is 120 kept parts per segment, independent of source duration. A capacity error is not a unit diagnosis: preserve the intended removals and report the limit, rather than merging across deleted content or dropping semantic decisions to make the plan pass.

One asymmetry to know: picture tracks close the deleted gaps (the ripple); **audio tracks do not** — the pieces stay where they were and the cut becomes silence. `keep` warns with `keep.gap_left` and lists the holes; `move` the later pieces earlier if they should join.

A cut between two halves of the same shot is a **jump cut**: the framing is identical either side, which is what makes it read as deliberate rather than as damage. Do not reframe between the halves.

**Verify speech with timed words and, when unresolved, sound.** Mapped words check boundary protection; pictures cannot prove speech continuity, and transcript absence cannot prove inaudible residue or a click-free join. Use one returned fresh audio-review window for the remaining acoustic question, preserving its target scope. Pure visual/timing edits use structural readback and relevant visual evidence, not mandatory ASR.

For cuts meant to land on music, `beats` provides measured beat positions; use its `on_timeline` clock as described under **Cut on the beat**. An absent rhythm result is not permission to invent beats or substitute speech boundaries for the requested musical timing.

### After a cut, the transcript's clock is no longer the timeline's

`keep` removes stretches and the picture closes up, so a sentence the transcript puts at 57s may now play at 23.5s. **Anything timed from the transcript — every caption, every `add --start` — has to be remapped before it is written**, and the error grows with each earlier deletion rather than announcing itself.

Reuse the mapper: `speech-cues`/`speech-plan` accept source transcripts or a source index; `add-captions --clock source` maps an original transcript through its surviving pieces (bind `--for` to a matching source when multiple sources are present). The following offset table explains only unchanged 1x, single-source playback, not a required hand-written workflow:

| piece | source | timeline | offset |
| --- | --- | --- | --- |
| 1 | 0s–8.5s | 0s–8.5s | 0 |
| 2 | 24.5s–39.5s | 8.5s–23.5s | −16.0s |
| 3 | 56.8s–60.1s | 23.5s–26.8s | −33.3s |

At 1x the offset is `start` minus the source beginning, so source time `t` inside that piece plays at `t + offset`. Constant speed needs the source/playback duration ratio too; repeated or reordered source uses each map separately. Use the existing source mapper and keep original transcripts unchanged rather than applying this simple offset after those edits.

Two consequences worth stating separately, because both have shipped as finished work:

- A transcript line that falls in a **deleted** stretch has no timeline position at all. It is speech that was cut. It gets no caption — and if it was a line that mattered, the cut list was wrong, not the caption.
- The last surviving piece ends the video. If it ends mid-thought, the piece after it was cut and should not have been. Read the transcript past the final join before calling the cut done.

### Fix the framing before you cut, not after

Canvas properties — `crop`, `scale`, `rotate`, `opacity` — belong on the segment **before** `keep` or `split` runs. The pieces a cut leaves behind inherit what was already set, so one crop and one scale cover the whole take:

```bash
crop  seg:a3f29b41 --box 0.5,0.5,1,1     # the bars are baked into the source
scale seg:a3f29b41 --to 2                # fill the frame with what is left
keep  seg:a3f29b41 --parts 0s-10s,23.5s-36s,49.5s-53s
```

The other order works and costs five times as much: after the cut there are five segments, each needing the identical box. They can be done in one call each — both commands take a selector — but the framing has not changed, so there was never a reason to say it five times.

### Cutaway (B-roll over a talking head)

A shot laid *over* the base picture while the speaker keeps talking underneath. Because only the picture is replaced, name the layer and leave the base audio alone:

```bash
finish-apply --plan '{"media":[
  {"type":"video","resource":"/abs/a.mp4","start":"12s","duration":"3s","track":"T1","muted":true},
  {"type":"video","resource":"/abs/b.mp4","start":"18s","duration":"3s","track":"T1","muted":true}
]}' --if-revision r...
```

One plan preflights every local file, adds all cutaways, and mutes their source audio without a model-driven `index`/`add` loop. Search by reusable story chapters and consume multiple results from each query; cadence is not a reason to search once per placement.

An overlay layer holds gaps and keeps the start you ask for, so cutaways can be scattered along one layer as far apart as the edit needs. Overlap may create another layer. Check the actual track in the response; `move --track` can restack an existing clip, so do not delete and recreate it merely to correct its layer.

---

## Captions and titles

<a id="native-recognition"></a>
### When nobody has a transcript

For automatic subtitles over a complete draft or complete media segment, use `recognize-captions --language en [--for <handle>]`. It waits and counts actual created captions; a tested 360s source produced subtitles through the end, though native time boundaries may drift by a frame. Existing text blocks the operation unless replacement was explicitly requested and `--replace` is given. Review actual captions, not just the native summary count.

`captions_created` / `captions_removed` describe this call's observed changes. `caption_count` and `caption_tracks` describe all text currently in the draft, including a preserved title; they are not a recognizer-owned cue count. `replaced` echoes the requested mode, not a promise that IDs changed. Native ASR timing is approximate, not word-alignment evidence.

For word-timed editing, partial-window transcription, or a transcript artifact to reuse after cuts, use the host recogniser and feed original timed words to `add-captions`. Native caption writing does not replace that evidence workflow. A known language is preferable to auto; auto is reported literally, not as detected language.

The 2026-09-16 host's native recognizer requires the active user draft. A shadow call can return `state.native_target_not_active`; this is a real rejection, not an empty successful recognition. Keep the selected shadow target and use the host ASR → `add-captions` workflow or report the limit. Do not switch to the user's timeline or replay unchanged. Ordinary supplied-caption creation remains available on shadow drafts.

### Caption a whole track of speech

**Write the complete timed transcript once.** `add-captions` always runs the same
deterministic timeline normalizer before its first write, creates the entire
table in one native batch, applies the shared presentation settings, and
finishes with one structural verification of the created batch:

```bash
add-captions --from /abs/original-transcript.words.json --for seg:a3f29b41 --clock source \
    --size 9 --outline "#000000" --y -0.35 --wrap 0.84
```

This is the default for ordinary captions, including words-JSON input after a cut. Readable subtitles, accurate alignment and a dynamic title do not require `--native-words`. Only an explicit need to persist native per-word data selects that mode: read [caption-words.md](caption-words.md) and pass original words JSON directly, not a normalized SRT. Native word storage uses slower per-cue creation and has separate readback/template limits.

Do not put extra plan/verify calls around a clean, verified `add-captions`.
`caption-plan` remains a read-only preview of `structural_issues`,
`readability_warnings` and normalized SRT. Independently audit after a
partial/unknown write, suspected old-caption conflicts, subsequent timeline
edits, or an explicit audit request. `caption-verify` accepts original timed
words as well as SRT/ASS. With complete, current caption bindings, it preserves
their grouping only after matching every supplied word and timestamp; otherwise
it normalizes expected cues using the writer's rules. `expected_grouping` reports
`preserved_bindings` or `normalized_transcript`. Do not rewrite the transcript
to match normal cut splitting. After a recut use source-clock evidence, not a
stale timeline-clock SRT. Missing/stale bindings never substitute actual text
for the independent transcript, and structural checks still apply.

Both entry points allow 50ms of start/duration rounding when matching cues.
This tolerance does not allow actual overlaps, cut crossings or programme overflow.

The shared verification core checks only the created IDs inside `add-captions`,
but all text on the selected track in `caption-verify`. Internal success is
`data.caption_verification.ready` plus no blocking warnings, not a claim about
every text track. `caption_verification.tracks` lists this batch's actual tracks;
native placement may legitimately split it around a title. A verified batch
does not need consolidation or a single-track audit pretending to cover every
caption. When only restacking an existing caption, use `move <handle> --track Tn`
without `--start` to preserve its speech time; never reset all cues to zero.
Before writing, exact text/time duplicate candidates anywhere
and overlaps on an explicitly targeted track are refused. The final readback
also checks conflicts on the actual destination tracks. Other-track titles
and non-overlapping captions are preserved; the client cannot reliably label
text as a title versus an earlier recognition. Inspect conflicts, audit the
caption-only track, then repair only proved missing/wrong cues. Never delete
unrelated text or replay the full file to recover a partial write.

After a word-level speech cut, pass the same `words.json` used for the cut, not
its coarse SRT. This preserves words that survive between deleted words inside
one recognizer phrase. `--clock source` means the input times are positions in
the media: the normalizer maps them through every retained source range and
each segment's actual playback duration, including 2x/3x speed. A moment that
was cut away is omitted, never moved onto neighbouring speech. `--clock
timeline` means ASR already ran on the final playback audio and its times are
used directly.

For an SRT/ASS input, preserve the recognizer's sentence boundary and exact
times unless a T0 picture cut, programme end or two-line layout limit forces a
split or clamp. For timed words, group lightly at utterance punctuation,
pauses, picture cuts and the two-line width. Every retained word enters exactly
one output cue. Neither path lengthens a cue, borrows a pause, backfills the
tail, merges across ASR sentences or moves later captions to meet a reading
speed target.

Missing or duplicated text, overlap, a picture-cut crossing, programme
overflow, non-positive time and an impossible two-line layout are structural
errors and block the write. Short duration, high characters per second and
deliberate fast playback are `readability_warnings`; they do not make
`ready:false` and must never trigger retiming. Start and duration are quantised
independently at write time; the internal verifier tolerates harmless
frame-rounding. A rendered frame proves style and placement, never that every
expected cue exists.

A caption list is not discovered by writing one line and seeing what happens:
that is how captions end up a sentence behind the audio, and how a timing
collision gets found six writes in instead of before the one batch.

When the captions already exist and only their words change, map every handle to its new text in one JSON file and use `retext --from`. It validates the complete mapping before the first write and reports any partial native batch; do not loop over `retext` in the shell.

For bilingual captions, use two synchronized language transcripts on separate tracks, not two languages concatenated in one cue. Allow for both lanes' wrapped height and sample one dense common timestamp; distinct anchors alone do not prove they cannot collide. Start with the smaller two-lane settings in SKILL.md rather than applying the monolingual size twice.

The numbers below are monolingual presentation guidance. They may be reported as warnings,
but never justify moving otherwise correct speech timing:

| | Value |
| --- | --- |
| One line on screen | Prefer **0.85s to 7s** |
| Lines at once | **2 maximum**, `\n` between them |
| Characters per line | **≤ 16 Chinese** (18 at a push), ≤ 42 Latin |
| Reading speed | Prefer **≤ 9 Chinese characters per second** (≤ 17 Latin) |
| Font size | **8 to 10** — the default 15 is far too large |
| Outline | always: `--outline "#000000"` is what keeps text legible over moving pictures |

A very long line may be split for the two-line layout limit, but timing still
comes from the first and last included word. Do not split or merge merely to
reach a preferred duration or reading-speed number.

One command per line, with the style and the position in it. Adding the words first and styling them afterwards costs two writes and makes `--verify` measure a caption in a state that will never be on screen:

```bash
add --type text --text "排放真的不达标，那召回加上罚款" --start 0.14s --duration 4.1s \
    --track T1 --size 9 --bold --color "#FFFFFF" --outline "#000000" \
    --x 0 --y -0.35 --wrap 0.84 --verify
```

For a text resource entrance, use `animate --material <matching-text-animation-id> --when in --length 0.25s`. Video preset IDs are not text animation IDs. A new, explicitly requested opacity fade can use `fade --domain visual`; it does not replace an existing resource animation.

### Prevent canvas overflow

A line of text has no natural width limit: long enough and it runs off both edges, renders success, and only a viewer notices. Three tools close that gap, one per moment you can catch it:

- **Before writing** — `measure` says where a resource would land without rendering anything: `data.box` is `[left, top, right, bottom]` in canvas fractions, 0–1 being on screen. `measure --type text --text "the caption"` needs no resource, since the words are what is measured, and it counts `\n`. **Its text box is the box at the default size**, so a caption intended for `--size 8` measures as if it were 15 — this is a default-style measurement, not a bound for a different font, weight, outline or wrapping.
- **Existing segment** — `measure --segment <handle>` queries the current native element by identity, with its actual style/transform. `box` is still `[left, top, right, bottom]` in canvas fractions; offscreen coordinates are not clamped. `source` identifies runtime geometry, not a resource-size estimate. `inside_canvas=false` and `layout.offscreen` describe geometric overflow, not necessarily a bad edit (for example, an intentional entrance). `state.measurement_unavailable` means the native result lacks trustworthy current bounds; use one representative frame, not an estimated substitute. This is not a readability, face-occlusion or animated-frame guarantee. Do not combine `--segment` with preflight `--type/--resource/--material/--text` options.
- **While writing** — give every caption a `--wrap <fraction>`: `--wrap 0.9` folds the line at 90% of the canvas width instead of letting it run off. Pictures, stickers and text-templates measure themselves as they are added, and the box arrives in `changes.created[].layout.box_*` for the position and scale the segment really ended up with; `layout.offscreen` and `layout.covers_canvas` fire when the numbers look wrong.
- **After writing** — `--verify` renders the moment before and after and diffs the pixels, so `layout.box_*` is the true rendered extent, font, outline and shadow included, and `text.clipped` fires if it touches an edge.

The engine's box is worth acting on and not worth trusting blindly, which is why `layout.offscreen` hands you the frame command rather than settling it; when both readings exist and disagree, `layout.pixels_differ` says so and `box_*` reports the pixels, because they are what the viewer sees. The next section compares the two measurements and what an update's diff covers.

**`--verify` only works on something laid over a picture that is already there.** A pixel difference is the new element only when that element sits on top: a clip which *becomes* the picture makes the whole frame the difference, and one inserted into the packed base layer shifts everything after it, so the same moment shows different footage before and after. It is therefore available on `add --type text`, `retext`, `restyle`, sticker addition, `text-template`, and on `add --type image|video` landing on an overlay layer. Moving/removing an existing sticker with `sticker <handle> --verify` is refused before IPC with `input.not_verifiable`; perform the intended edit without that flag, then inspect one same-target frame. Audio is refused before the write; a clip on the base picture layer is reported afterwards, because `--track` is only a hint and where a clip lands is known only then. `verify.skipped` carries the client's own reason when a render could not happen.

`reposition`, `scale` and `restyle` without `--verify` may need one representative post-batch frame for text/sticker presentation; a font size that sounds reasonable can still run off the canvas. Reuse existing evidence and the main Skill's bounded review rather than rendering after every individual write. Video-only recenter advice is not applied to text, templates or stickers scaled through native deform.

### Where a caption goes, and how to prove it

For a style request such as cinematic captions, choose typography/template, size and placement from the actual subject and canvas; default white text is not automatically a cinematic result. Use the [native caption-template workflow](materials.md) when a relevant template is available, preserving words and timing. Ask an open review question against the user's request, not "confirm this looks cinematic".

`--y` is positive upward, so captions sit at negative `y`. **How negative depends on where the video will be watched, and getting it wrong is invisible in the draft and invisible in a rendered frame** — the platform's own interface is not in the picture you render.

| Delivery | Start from | Because |
| --- | --- | --- |
| 9:16 short-form (Douyin, TikTok, Reels, Shorts) | `--y -0.35` | The app covers roughly the bottom 484px of 1920 with caption, handle and buttons, and the right ~140px with the action stack |
| 16:9, or unknown | `--y -0.7` | Standard lower third, nothing overlays it |

For short-form the check is mechanical, not visual: `--verify` returns `layout.box_bottom` as a fraction from the top of the canvas, and it must stay **at or below 0.75**. A caption at `--y -0.62` measures about 0.86 — it renders beautifully, passes every frame check, and sits under the platform's UI in the feed. Keep the same `--y` for every line in a run so the captions do not walk up and down the screen.

**Which of the two measurements to ask for.** SKILL.md has the rule; this is the comparison behind it.

| | Layout engine (`measure`, automatic boxes) | Pixels (`--verify`) |
| --- | --- | --- |
| Costs | 73ms, renders nothing | two renders, about a second |
| Answers | how the client means to arrange it | how it came out |
| When | before the write, or automatically after | after the write only |
| Blind to | font fallback, outline, shadow; for plain text, the size and the wrap width as well, so its box is an upper bound | nothing on screen |

The practical consequence is the asymmetry in the last row: a plain-text default-style box is preliminary evidence, and final styled wrapping remains a separate question — the engine measured it at the default size, so a caption written smaller may well fit after all. Pixels have no such doubt, and cost a second to say so. Because that number over-estimates most captions, plain text is the one kind never measured automatically, and it never raises `layout.offscreen` on its own.

`measure` covers `image`, `video`, `sticker` and `text-template` as well as plain text; give `text-template` a `--text` so the box fits the actual words rather than the placeholder.

On an *update* the pixel diff is the union of the old look and the new — the old words vanishing count as changed pixels too — and it is reported as `layout.changed_*` rather than `layout.box_*`. Use `measure --segment` or one rendered check for the remaining geometry question; do not delete and recreate existing text merely to measure its box.

### When the list collides with itself

SKILL.md's fourth fact has the rule: a text layer carries one line at a time, so an overlap puts the second line on a new layer above — which is how a title and a subtitle coexist, and is indistinguishable from a mistake in the response.

What that means for a caption run specifically: consecutive lines were planned *not* to overlap, so `write.track_created` or `track.adjusted` on the second one says the arithmetic is wrong. `trim` the previous line back and leave the rest alone — do not delete the run and rebuild it.

### What caption verification covers, and what it does not

Internal caption verification covers the created IDs, not every text in the draft. Before writing, an exact text/time duplicate anywhere, or overlapping text on an explicitly targeted track, returns `state.caption_conflict`; a conflict found after native placement returns blocking `captions.existing_conflict`. Inspect the named text, never assume it is disposable. Other-track titles are not unexpected captions.

An independent `caption-verify --track` audits that entire track, so choose the caption track rather than a mixed title track. Repair only the cues proved missing or wrong; never replay the complete transcript after a partial write.

<a id="replace-voiceover-with-matching-captions"></a>
### Replace voiceover with matching captions

Changing the spoken audio invalidates its old timing evidence. A translated
SRT retaining English ASR times is not aligned to new Chinese TTS. Use real
word/cue times returned for the generated file; `need_subtitle_timestamp=true`
without timestamps in the response does not establish them. If missing,
recognise/align the actual new voice once and reuse that result. This is new
audio, not redundant ASR of unchanged speech. Translation-only subtitles with
the original voice retained may keep that original clock.

Place using actual returned/read-back audio durations, not text-length guesses.
A transcript of one new audio file uses `--clock source --for <new-audio-handle>`;
never let single-source inference select the old T0 video. Several generated
files need timings mapped through their actual placements/rates, or one ASR of
the assembled voice-only playback. Final playback times use `--clock timeline`;
do not divide them by speed again. Write the complete new transcript once.

Finalize the voice's placement and any explicitly requested speed changes
before deriving captions or speech-led chapter cuts. Use the same mapped
new-audio cue boundaries for both. Never divide the requested film length
into equal/estimated script intervals, or slow an entire TTS file merely to
fill the picture. Matching total durations does not establish sentence sync.

After placement and caption writing, audit the explicit replacement handles:

```bash
caption-verify --from /abs/new-voice-timeline.words.json --track T3 \
  --voiceover 'seg=a3f29b41,b71c8d02'
# Only if these final-timeline speech windows are required to remain covered:
caption-verify --from /abs/new-voice-timeline.words.json --track T3 \
  --voiceover 'seg=a3f29b41,b71c8d02' --speech-from /abs/required-speech-timeline.srt
```

Choose one of these forms, not both. `voiceover_coverage` reuses the verifier's
single draft read; it checks selected non-muted, known-positive-volume audio
spans against expected captions and optional required speech intervals. Never
include BGM in the selector. `--speech-from` is a separate final-timeline clock,
not `--from`'s source clock: use it for explicit preserved speech windows, not
free narration or summaries. Do not automatically require every millisecond
of the original phrases when the user permits a different narration rhythm.
This extra reference catches missing required endings even if captions are
also missing there. Gaps outside declared speech/caption windows are allowed.

Require `ready:true` and no blocking warnings. Audio gaps use a fixed 50ms
rounding allowance, independent of `--time-tolerance`. Muted audio cannot
cover a window; unknown volume is reported unverified. Gap detail is bounded
to 20 intervals per check, with full counts. The picture tail after selected
audio ends is diagnostic, not a requirement for continuous speech.

This is clip-span coverage, **not detection of silent samples or word/lip
alignment**. Check a relevant short listening window when alignment is in doubt.
If a complete translation stops early, inspect the missing content and TTS
durations; do not truncate the requested text, pad silence, stretch the whole
voice or reuse old times merely to pass. Report unresolved coverage rather
than claiming a synchronized full dub. Caption grouping/writing is unchanged.

### Recutting existing captions

`add-captions` records full segment IDs, displayed text/timing and available word timestamps in the local evidence cache. A later `keep-apply` uses these bindings rather than assuming every text segment or a particular track is a subtitle. It splits crossing captions with the native split operation before deleting rejected video, preserving their styling; keeps only words whose midpoints survive the actual frame-aligned picture ranges; and verifies each surviving ID, text and shifted time. ASR evidence is not rounded with display bounds, and is saved again for subsequent cuts. A clean `data.caption_preservation.ready` needs no extra caption-model call or complete transcript rewrite.

For captions created by older versions, or from coarse SRT/ASS, reuse the existing original source-clock words:

```bash
keep-apply --ready-plan <returned-path> --if-revision <returned-revision> \
  --caption-from /abs/original-transcript.words.json
```

This optional migration requires one unambiguous base-track source and an exact full-text match within the observed caption timing. It does not recognize speech, adopt unrelated titles, repair captions already lost, or guess timings for translated/rewritten words. Unmatched text remains unmanaged; inspect any `remove.collateral` warning. Missing word evidence at an in-cue cut, stale bindings or captions outside the picture range stop rather than invent alignment. Native failures may leave completed non-destructive splits; inspect the partial record, never replay the stale plan. A final `keep_apply.captions_incomplete` warning means landed edits failed caption verification, not completion. The cache must remain available across turns; native-created captions and a new session without bindings need explicit migration. This mechanism is in `keep-apply`, not standalone `keep`, `remove`, speed changes or order-resume recovery. Uniform text style and placement were checked in the regression; per-word animated/template styling needs separate validation.

### A title is not a caption

Same command, different numbers. These are starting points for short opening titles, not limits on persistent titles or supplied copy; a plain title has no seven-second subtitle ceiling:

| | Subtitle | Title |
| --- | --- | --- |
| Size | 8 to 10 | 12 to 15 |
| `--y` on 9:16 | `-0.35` | `+0.5` (the top ~250px of 1920 is platform UI too) |
| Duration | one line per sentence, 1–7s | 2 to 4s, usually over the opening |
| Length | ≤ 16 characters a line | shorter — a title nobody can read in two seconds is not a title |

The styled titles a Jianying user reaches for are catalogue designs rather than font settings:

```bash
materials --kind text_template --like "标题"
text-template --material <id> --text "三分钟看懂" --start 0s --duration 3s
```

**A template brings its own styling, so do not `restyle` on top of it** — and `scale` is what resizes one, not `--size`. Ordinary text also accepts static [text curvature](text-curvature.md) through `restyle --curve-angle`.

For changes to an existing template, `segment` exposes `text_slots` in native slot order. Preserve these words, their timing and the selected object; template defaults and a new festive slogan are not replacements for the user's copy. Creation is not restyling. No model-driven delete/recreate loop is an acceptable fallback for an unavailable content-preserving template replacement. Ordinary subtitles and template subtitles are different native kinds; inspect `subtype`, not just the broad `text_template` label.

---

## Sound

### Mute the clip and lay music under it

The most common audio job in short-form, and it is two writes:

```bash
volume seg:a3f29b41 --level 0                                # the clip's own sound off
add --type audio --resource /abs/bgm.mp3 --start 0s
fade seg:MUS --domain audio --in 1s --out 2s
```

Muting is a property, not a deletion: `--level 1` puts it back, nothing is removed and nothing ripples. Never delete a picture clip to get rid of its sound — that takes the picture, the captions over it, and the positions of everything after it.

Nearly every piece of music needs that `fade`. Ending on a hard cut sounds like a mistake unless it lands on a beat.

### Duck music under a voice

There is no automatic ducking. Split the music where the voice starts and stops, and lower the middle:

```bash
split  seg:MUS --at 12s --absolute
split  seg:MUS2 --at 38s --absolute
volume seg:MUS2 --db -18
fade   seg:MUS2 --domain audio --in 0.5s --out 0.5s
```

The example's `--db -18` is a relative gain, not a measured speech-to-music gap or a universal mix target. Choose attenuation from the actual sources and listening/measurement evidence; quiet music can disappear after that reduction. Target only the music handle, never `type=audio` when narration must be preserved. A relative separation target is distinct from the gain needed to achieve it.

Static gain may read back on the installed client, but it is not a LUFS or True Peak measurement. Reuse that value; do not repeatedly set gain because structural revision stayed unchanged.

<a id="normalize-loudness"></a>
### Normalize loudness

This is a single-target command for an audio-bearing video or audio segment, not a selector or still-image operation. `--target-lufs` is required when enabling; it and optional `--true-peak` accept finite values from -70 to 0. `--remove` cannot be combined with either target. The returned `native_result` is preserved evidence; `final_mix_verified:false` is deliberate.

For a requested loudness target use `normalize-audio seg:AUD --target-lufs -16`
(illustrative target, not a universal default). It invokes native measured
normalization on that segment's source window, without moving clips or
modifying other tracks. `--remove` disables it; `--true-peak -1` additionally
requests a measured dBTP ceiling on clients that support it. Unsupported
analysis/ceiling remains an error, not permission to invent measured values
or fall back to a fixed gain and call it normalization.

Keep narration, music and SFX roles separate. A music-only replacement must
not normalize the preserved narration without authorization. Existing volume,
fades, speed and overlapping tracks still affect the mix. Inspect returned
native measured/applied values when available, then check one resulting mix:
use actual output-audio measurement for an explicit integrated LUFS/peak
requirement and a bounded listen for speech balance. Source detector values,
native success and gain readback do not prove final programme compliance.
If measurement is unavailable, report that exact verification gap, not zero
loudness, a fabricated LUFS result or repeated normalization.

Normalization is applied before the retained scalar volume: a source at -16 LUFS followed by a -12 dB clip gain is still about -28 LUFS, not -16. For an explicit equal-loudness request on separate speaking clips with no volume automation, reconcile their static gain to 0 dB before normalization; do not silently undo intentional mute/ducking or erase fades/keyframes. The adapter reports `retained_segment_gain` and warns on a non-unity gain but does not reset it itself.

### Keep the voice and drop the music, or the other way round

```bash
isolate-voice seg:a3f29b41 --keep voice    # or --keep music
```

One segment's sound is replaced by one side of the split. Nothing is created and nothing moves: there is no second track and no stem to place, so this does not duck music under a voice — that is `split` plus `volume` above. Reach for it when the two are welded into one recording and only one is wanted: a piece to camera with a radio on behind it, or an interview whose backing music has to come out before captions are written from it.

It runs in the cloud and takes a few seconds for a short clip. The result reads back: `data.result.verification` names the stem the segment now carries, so a successful command is proof rather than an invitation to listen twice. `isolate_voice.readback_mismatch` is the case worth knowing — the client answered success and produced no stem, which means the sound has not changed and the request has to be reported as unfinished, not retried.

Separation is lossy on material that was never clean. Speech recorded over loud music comes back with artefacts around the words, so where the goal is a transcript rather than a mix, try recognition on the original first.

### Cut on the beat

```bash
beats --path /abs/song.m4a          # before anything is placed
beats seg:MUS                       # once the music is on the timeline
```

The answer carries two lists, and the difference is the whole point. `beats` holds positions **within the media**, numbered from the head of the file whatever part of it the segment uses. `on_timeline` holds where those same points **land in the draft**, and it already accounts for the in-point, the segment's position and its playback rate — so it is the one `split`, `add` and `keep` take, and deriving it by hand from the first list is where cuts end up a fraction off the music.

```bash
beats seg:MUS                       # → on_timeline: 2.51s, 2.99s, 3.49s, ...
split seg:VID --at 2.51s --absolute
```

Three answers are ordinary rather than failures. `beats.outside_segment` counts points that fall in the parts of the media this segment does not use; they stay listed under `beats` and belong to no timeline position. `beats.none` means the analyser found no rhythm — speech, ambience and drones have none to find, so cut on sentence boundaries from a transcript instead of asking again with different arguments. `beats.truncated` means a long track produced more points than are worth carrying: the list holds the first five hundred and `count` still holds the true total, so read the count and pass `--limit` for the stretch actually being cut rather than asking again for all of them.

`--level 0` to `4` passes the client's emphasis gear through. On uniform material every gear returns the same points, so do not expect it to thin a dense list; `--limit` does that.

### Split the sound off the picture

```bash
detach-audio seg:a3f29b41
```

This extracts the audio first, preserves its source static gain, then mutes the video's original sound to avoid double playback. `detach_verification` checks the two gains, not semantic speech quality or all audio effects. Volume-keyframed sources are refused before extraction. A partial failure must be repaired on the already-created audio, not by extracting it again. Afterwards `move seg:AUD --start ...` slides it and a 0.3s `fade --domain audio` hides the room-tone change.

---

## Speed and motion

### Change the speed

```bash
speed seg:a3f29b41 --rate 2       # 2 is twice as fast, 0.5 is half
speed seg:a3f29b41 --curve Hero   # Hero, Montage, Bullet, JumpCut, FlashIn, FlashOut
```

It changes how long the segment lasts, so **everything positioned after it may need moving**; `speed.duration_changed` carries the new length. Footage and sound both have a speed; a still does not. To change a still's timeline duration, use `trim <same-image-handle> --duration <requested-length>` (for example `5s`), not `speed --duration`. This changes how long the image occupies the timeline, not its playback rate; do not repeat speed after `input.wrong_kind`.

Calibration worth having: 1.1 to 1.3 on a talking head reads as tightening, and past about 1.5 the speaker stops sounding like themselves. A process shot with no speech takes 2 to 4 happily. Below 0.5 the result stutters unless the footage was shot at a high frame rate.

### Push in, and punch in

A slow scale across a shot is the cheapest way to stop a still or a static frame feeling dead:

```bash
animate seg:a3f29b41 --property scale --from 1 --to 1.12 --ease ease-out
```

**Keep it small.** 1.05 to 1.15 over a few seconds reads as intent; 1.8 reads as a mistake. The abrupt version — a size step on a word, held — is two clips rather than an animation:

```bash
split seg:a3f29b41 --at 4s --absolute
scale seg:c8861f30 --to 1.25
```

### Replace an existing animation

For changing only an existing **resource animation's duration** without changing the look, use `animate <handle|selector> --when in|out|loop --length 1.5s` with no `--material` and no resource lookup. This is verified for **video** (`type=video`, native animation update), **plain text/subtitles** (`type=text`, native text animation set reusing the slot's current resource) and **stickers** (`type=sticker`/`image_sticker`, native generic animation update reusing the existing `sticker_animation`). Select the existing slot explicitly; a segment without that slot is refused with `state.animation_missing` before writing — the command never creates or swaps an animation. Read `attachments[].timing` for normalized, unit-bearing animation start/duration/end. The write verifies the requested duration, that the resource id is unchanged, parent clip timing and unrelated attachments from the post-write snapshot; a verified no-op is success without `write.no_effect`, and a readback mismatch remains a failure. Text templates (`type=text_template`, including subtitle templates) are intentionally not supported: their animation lives inside the material package and is not readable from the draft, so duration-only retimes cannot be certified. Adding or replacing a sticker animation with a known compatible `--material` id is supported through the native generic add path; adding template animation is not. This paragraph does not alter the property-keyframe contract below.

For revising/shortening an existing keyframe animation, use `animate --replace --property <name>` with its complete desired point set. It replaces only that property, verifies all points, and preserves other properties; uniform `scale` owns both scale axes. Plain `animate` appends. `animate --remove` without a property removes a preset slot, **not** keyframes. When changing animation type, explicitly remove only the old property being superseded. Replacement is a guarded two-write operation, not a native transaction: on partial/mismatch, inspect returned changes and that property's readback; do not append/replay blindly.

Public keyframe times stay clip-relative. Trimmed constant-speed audio gain and movie scale are mapped to their verified native source clock internally; do not add the source offset again. Other movie properties are not covered by this clock verification. A literal one-point keyframe is supported and does not require an invented zero-time anchor. Unknown mapped source clocks fail before replacing old points.

Resource animation is separate: on plain text, `animate --material <matching-id> --when in --length 0.2s` uses native text set/upsert and checks the selected resource plus preservation of text, timing and other slots. Stickers use the same public command with a known compatible material id and native generic add; omitting `--length` keeps the client's default duration, while a supplied length is a hint rather than a hard readback requirement. `--remove --when in` leaves out/loop intact; text `--when all` removes all text resource slots. Verification reports `scope=resource_and_preservation`; it is not a measured visual timing guarantee. Search sticker animations with `materials --kind anim_sticker` (verified on the 2026-09-28 client), then use the returned animation ID with `animate <sticker> --material <id> --when in|out|loop`. If the installed backend rejects this kind or returns no match, surface that result; do not invent an ID or substitute an ordinary sticker ID. Search success alone is not application or a semantic match. Template resource-animation editing remains refused because template animations are not draft-readable; keep the object rather than replacing it with a similarly named template.

<a id="animate-text-colour"></a>
### Animate text colour

Text colour is a real keyframe property — do not tell the user it is unsupported and do not split the text into coloured copies. Quote each hex value so the shell does not treat `#` as a comment:

```bash
animate seg:52E35ED8 --property text-color \
  --points 0s:"#FF0000",1.5s:"#0000FF",3s:"#000000"
# or a two-end fade across the whole segment:
animate seg:52E35ED8 --property text-color --from "#FF0000" --to "#0000FF"
```

Colours are `#RGB`/`#RRGGBB`; the adapter maps each to three normalized RGB components and writes them through the native high-level `KFTypeTextColor` channel (`draft keyframe add --keyframe-type KFTypeTextColor --points <time>:r|g|b,...`), which is why colour cannot share the scalar `--animated-property` path. Times are clip-relative. Because it is a different channel, `--replace` is refused with `input.conflicting_options`: to revise a colour animation, remove it (`animate <handle> --property text-color --remove`, native `--all`) and then add the desired set. The client never reports colour keyframes when the draft is read back, so the write returns `write.unverifiable`; the proof is a frame at each keyframe moment whose text colour matches the requested hex (red at the start, blue in the middle, black at the end). Removal is verified the same way with frames at two moments.

<a id="freezing-a-frame-is-refused-in-this-build"></a>
### Freeze a frame

Use `freeze <handle> --at 2s --for 1s`. The offset is measured into the current clip; the command accounts for its timeline start. Read `changes`: the original source is split around a new held frame, and the remaining footage shifts later. A 1s hold adds 1s without discarding the remainder. Confirm the held interval with two frames when appearance is in question. Do not substitute slowed footage and call it a freeze.

For a freeze + monochrome + sticker request, apply the look and sticker to the returned held interval, not to all footage. Choose sticker scale and anchor relative to the actual face/body/action; a default full-canvas central sticker can hide the intended freeze. Inspect the shared held moment, adjust only the sticker if it blocks the subject or captions, and preserve the original framing. Follow [sticker composition](materials.md#choosing-well); node creation alone is not a composition pass.

### Stabilize camera shake

```bash
stabilize 'type=video track=T0' --level recommended
# run the single bounded clip command returned in data.verification
```

`minimum-crop` preserves more of the frame; `most-stable` accepts more crop for steadier motion. The stabilization matrix is not readable from the draft, so check the one representative short window returned for the command. A selector is the normal form for several clips, applied in track order: do not export and review one video per segment. A successful command with `write.unverifiable` must not be repeated. Remove it with `stabilize <handle-or-selector> --remove`. When stabilization is the explicit request, do not spend a baseline frame and vision call deciding whether it is appropriate; use the returned post-write clip budget once.

<a id="retouch-a-face"></a>
### Retouch a face

```bash
beauty seg:a3f29b41 --smooth 0.4          # or --whiten, --slim-face
beauty seg:a3f29b41 --item shape.v_face --amount 0.4
beauty seg:a3f29b41 --off skin            # takes a whole category back off
```

One category per command, because that is what the application applies: softening skin and slimming a face is two calls, and asking for both at once is refused before anything is written. Beyond the three shorthands, the portable set is addressed as `--item <category>.<figure>` over the categories `skin`, `shape` and `feature`; an unknown figure is refused with the full list rather than sent.

Strength runs `0` to `1`. The application answers success to `100` and to `-1` alike, so out-of-range values are refused here instead — a silent success on a value that means nothing is worse than a refusal. A retouch does not read back from the draft, so the response carries one bounded frame check; never repeat the write because `segment` looks unchanged. Individual skin/shape/feature figures stay on `beauty`. Search a smart-beauty id, then apply it in a separate `beauty` call: `beauty <video> --body <id> --amount 0.8` for 美体/瘦身/长腿 (`body_reshape`→`auto_body`) or `beauty <video> --makeup <id> --amount 0.8` for 美妆/妆容 (`makeup`→`auto_makeup`). Both enable one category on all detected faces; `--off body|makeup` removes it. Never substitute an effect or combine either with another beauty adjustment in the same command. Both searches use the active CapCut App resource pool and its region/account context; a rejected overseas `auto_makeup` request must remain an error, never a fallback to domestic results. One-tap beauty presets (一键美颜) remain intentionally unsupported.

---

## Frame

### Blurred canvas padding

**Blurred canvas padding is `background <handle-or-selector> --blur 0.75`.** It sets selected videos' native backgrounds without copying clips, adding audio, searching for an effect, or changing foreground geometry. The amount is 0–1; 0 means an unblurred background, not removal. Group known same-parameter targets, for example `background "type=video track=T0" --blur 0.75`, and inspect item statuses without replaying successful or outcome-unknown members. Numeric readback is not a pixel verdict; use the returned final-state verification plan once. This fills exposed canvas, not black pixels baked into the source, and does not isolate a person from their real surroundings. Preserve the foreground unless the user asks for reframing; a full-canvas foreground can hide the background. Use subject separation for genuine subject/background isolation, not this command.

### Crop bars baked into the source

`crop` is the answer when the black is in the footage. A clip delivered with bars baked into its pixels — a small picture in one corner, letterboxing, a phone capture padded to fill a frame — is a full-size segment as far as the draft is concerned. Cut the bars away, then fill the canvas with what is left: `crop --box left,top,right,bottom` followed by `scale`.

**Get that box by looking at the frame, not from `content_box`.** The rendered frame's `content_box` is the bounding box of everything that is not black, and a watermark in one corner is not black, so on a picture squeezed into the bottom-right quadrant it still reads `[0.04,0.03,1,1]` — the whole canvas. Feeding that to `crop` crops nothing. Open the PNG and read the edges of the actual picture off it.

`scale` with `reposition` reaches the same place by pushing the bars off the canvas instead of cutting them off, and it is the harder way: two numbers that have to agree, neither of them checkable from the response. A session that guessed `--to 2.5` where 2.0 was right left a 3% bar down the left and along the top while cutting 24% off the right and the bottom — a frame that measures `content: 0.94` and looks nearly correct. `crop` needs one number and it is a number you can see.

Say what you are doing either way: which part of their footage to throw away is the user's call, not a detail to settle silently.

### Fill a vertical canvas with landscape footage

```bash
canvas --ratio 9:16
layout-audit
# for an explicit no-bars request, execute each risks[].next_action, then:
layout-audit
```

`canvas --ratio` returns `data.layout_audit`, and `layout-audit` reads the same report without writing: every aspect mismatch or off-centre picture, its midpoint, stored source size and scale, and an exact `next_action`. For an explicit full-frame or no-bars request, apply those cover-scale actions and rerun `layout-audit` until `ready:true`. Do not sample the timeline at intervals or ask a vision model to rediscover geometry already stored. Cropping may still need one frame to judge subject preservation; scale and layout correctness do not. Only a full-frame, upright, no-bars goal with a stored 90° or 270° rotation needs one rendered fill check — a numeric rotation the user asked for is proved by layout and must not trigger one. To make a project horizontal, change the canvas and fit or crop the footage; do not turn portrait footage sideways unless rotation is what was asked for. Expect to `reposition` after a large cover scale. When black is baked into the source pixels rather than caused by aspect mismatch, use the crop guidance above.

### Picture in picture

Add the background first to make the initial layering predictable:

```bash
add --type video --resource /abs/main.mp4    --start 0s --track T0
add --type video --resource /abs/overlay.mp4 --start 1s   # goes above
scale      seg:OVR --to 0.3
reposition seg:OVR --x 0.6 --y -0.6
excerpt --as frames --at 2s                          # then look
```

If the overlay ends up behind, use `move --track` to place it on a valid higher layer and check any reported relocations. Preserve both clips; deleting and recreating them is not required for restacking.

---

Where the numbers come from, so nobody re-litigates them: caption duration, line length and reading speed are the Netflix timed-text guides (Simplified Chinese — 16 characters a line, 9 a second, 5/6s to 7s an event, two lines); the short-form safe areas are the published 2026 UI clearances for Douyin, TikTok, Reels and Shorts on 1080×1920; 15–20 dB of speech-to-music separation is standard intelligibility practice.

### Configured media tools

For video and image inputs, `probe` preserves the FFprobe-named string fields `color_space` (matrix), `color_transfer`, `color_primaries`, and `color_range` (`tv`/`pc`). The Native fallback uses the same names and values. Unspecified or unsupported values are `unknown`, not an SDR assertion; legacy Native hosts may omit these fields. Audio has no color fields. These describe source metadata, not the draft's output color space or a complete HDR mastering/dynamic-metadata report.

Use `capcut-pc-editor probe <path>` for local or host-generated media. Its native fallback can inspect media that generic tools cannot decode, including encrypted inputs. A zero ffprobe exit code with error diagnostics is not trusted metadata and triggers that fallback. External ffprobe/ffmpeg errors alone do not prove the client cannot play the source; do not discard, retime or transcode it on that basis. If native probing also fails or conflicts with the generation tool's duration, report the unresolved evidence instead of guessing a duration.

`CAPCUT_PC_EDITOR_FFPROBE` accepts an executable command name resolved on PATH (for example `ffprobe`), or an absolute/relative file path. Use `./ffprobe` to name the current-directory file. `CAPCUT_PC_EDITOR_FFMPEG` names an executable file, including relative paths resolved from the current working directory. A missing, directory or non-executable explicit file path is rejected without substituting a namesake on PATH. File checks do not establish launch compatibility or valid media. With no FFprobe override, discovery still prefers the running application's bundled FFprobe and shares the caller's probe deadline. Loudness discovery still uses PATH then its bundled fallback.

## Speech command examples

```bash
capcut-pc-editor speech-plan --intent silence-only --from /abs/transcript.srt --audio-cache-key <key> --window-from 0s --window-to 2m --track T0 --compact
capcut-pc-editor speech-plan --intent silence-only --clock source --from /abs/original.words.json --track T0 --compact
capcut-pc-editor speech-plan --intent silence-only --source-index /abs/sources.json --track T0 --compact
capcut-pc-editor speech-cues --source-index /abs/product.draft --track T0
capcut-pc-editor speech-cues --from /abs/transcript.words.json --audio-cache-key <key> --window-from 0s --window-to 2m --track T0
capcut-pc-editor speech-decisions --cue-manifest <returned-path> --remove-file "$PWD/removal-selections.json" --out "$PWD/semantic-decisions.json"
capcut-pc-editor speech-plan --cue-manifest <returned-path> --intent semantic-filter --decisions "$PWD/semantic-decisions.json" [--remove-silence] --compact
```
