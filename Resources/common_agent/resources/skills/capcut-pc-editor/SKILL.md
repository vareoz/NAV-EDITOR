---
name: capcut-pc-editor
version: 5.4.0
description: "Low-level executor that reads and edits the timeline of the draft the user has open in the CapCut or Jianying desktop application, and of agent-only workspace drafts it can create for intermediate material. Use for atomic edits whose target and range are already known: inspect, import, trim, split, delete, captions, text, audio, layout, effects, preview evidence and undo. Also use for desktop catalogue searches for blending modes and lyric animations, Session project Asset lookup, Canvas node operations and workspace tab switching. Do not load or run this Skill first when the request requires discovering scene/shot boundaries, deciding which source ranges survive, their order, highlights, target-duration shortening, or removal of pauses, filler, retakes, dead air, or extra words. For those requests first load capcut-pc-rough-cut, then use this Skill only as its executor."
metadata:
  requires:
    bins: []
    app: "CapCut >= 9.6.0 with CommonAgent packageStamp 20260928062637 or later, or Jianying with the same embedded client"
  cliHelp: "capcut-pc-editor help"
---

# CapCut PC Editor

Edit the user's open draft. Invoke commands as:

```bash
capcut-pc-editor <command> [arguments]
```

The session normally puts the command on `PATH`. If it is not found, use the
entry point in this skill's actual directory for the current shell.

macOS / Bash:

```bash
bash "<this skill's directory>/script/capcut-pc-editor" <command> [arguments]
```

Windows / PowerShell:

```powershell
& "<this skill's directory>\script\capcut-pc-editor.exe" <command> [arguments]
```

Use for draft edits.

## What this is

An executor for the running application. It reports observed draft changes, not merely the client's success claim.

**The surface is closed.** This document lists production commands; no passthrough or runtime enumeration is needed. `capabilities` repeats the list more verbosely. Gated developer facades are error-handling notes, not workflows. Unsupported commands refuse with a reason distinct from a typo.

**Results are observed.** `changes` compares the draft before/after; unobservable properties are declared as such.

**Read `warnings` even on success.** They report unintended layers, collateral deletions, rounding and other differences from the request.

**Insert on the packed base picture track without pre-moving the tail.** Split only if the insertion point is inside a clip, then `add` at that boundary on the base track. Check the inserted interval and `changes.relocated`; `move --start` cannot reserve a gap without changing clip order. Overlay placement is different.

**Judgement stays with you.** Match proof to the change: structure and timing come from `changes`, `index` and transcripts; numeric position, scale, rotation and opacity come from `changes.updated[].layout`; only sensory appearance or motion without readback needs rendering. Do not broaden the user's goal.

Reply in the user's request language, not the language of filenames, ASR or quoted media text. `enhance --level hd` improves picture quality; it is not **Auto adjust / smart color**. This editor has no verified auto-adjust command: do not substitute enhancement, a filter or manual grading and report auto-adjust as done.

## Where you are

Writes immediately change the user's timeline. They may edit concurrently; undo shares their history. **Look, act on what you saw, check what happened.**

**Client baseline:** CapCut ≥9.6.0 (or matching Jianying), runtime stamp **2026-09-28 or later**. Verify app and runtime separately: `Contents/Resources/common_agent/package-manifest.json` contains `packageStamp`; About may stay unchanged. Report actual failures, not an assumed old version. See [evidence](references/evidence.md).

### Deterministic one-write fast paths

**Bind supplied inputs first.** When the request authorizes using listed source media, use those paths in the supplied order; do not ask again whether to use them. Select the draft under the host/user rules below, inspect it, and import missing inputs only within the authorized target and operation. Paths alone do not authorize replacing the user's timeline or creating another workspace. If the target or permission is genuinely ambiguous, ask that specific question. Resolve every requested target before applying a literal edit: “the first two main-track segments” needs two actual segments. An existing-filter strength request also needs existing filter attachments; ordinary imported videos do not establish them. Report the exact missing target or attachment rather than inventing a filter or claiming completion. See [input binding](references/workspace-targets.md#supplied-media-and-edit-preconditions).

Literal edits do not need creative exploration. When the user supplies the exact text, number, speed, volume, ratio, split point or transform, load this Skill, read the draft once, then issue the single matching write. Do not call `help`, read a reference file, render, or invoke material understanding first. Do not add a second restyle/reposition/write when the first response has no blocking warning.

For one literal text overlay, put the words, time, style, position and `--verify` in the initial `add --type text`. Safe starting anchors are `--x -0.58 --y 0.72` for a compact top-left date/watermark, `--x 0 --y -0.7` for a 16:9 lower third, and `--x 0 --y -0.35` for a 9:16 lower third. Avoid `|x| > 0.65` unless a measurement proves it fits. A clean single-layer result needs no further review. `--verify` measures changed pixels, not readability against existing text; resolve `text.overlap_risk` according to the user's intent, without moving unrelated titles. Never pass an empty option such as `--font ""`.

Use `retext` for words and `restyle` for appearance; “next/then” appends. Preserve existing wording/timing. For local styling, `restyle --range START,END` uses zero-based UTF-16 units, end exclusive; emoji may occupy two units. Resolve the intended occurrence from exact current text. Omit range for whole-text styling. See [text contracts](references/advanced-write-contracts.md#text-styles) for options and limits.

Before rewriting scripts or aligning text to speech, read [text preservation and alignment](references/advanced-write-contracts.md#text-preservation-and-alignment).

Bilingual captions need separate tracks and synchronized original cue times. Before writing them, read [bilingual layout](references/advanced-write-contracts.md#bilingual-captions).

### The user's draft, and a workspace of your own

Ordinary commands follow the user's focused timeline. `timelines` enumerates metadata without opening sessions; global `--timeline <UUID>` targets a non-focused timeline without switching focus. `timeline-prepare <UUID>` returns its binding; `--native-session` and optional `--native-revision` enforce explicit identity/version assertions. Missing/expired targets fail, never fall back to default. Structural `--if-revision` is not atomic CAS. A workspace is separate from the user's project: create/reuse one only when selected by host/user rules, keep it across retries, and deliver its product. Read [target binding details](references/workspace-targets.md) before cross-timeline work.

For an explicit timeline target, run `timelines` with the same `--draft` and copy the full `data.timelines[].timelineId`. The `Draft ID` in Project Context is a display label for the draft.

Read [workspace examples](references/workspace-targets.md#workspace-command-examples) for exact command forms.

**`--draft` is global: it goes before the command name, and omitting it means the user's timeline.** So state it on every call while building, rather than relying on remembering. `--draft default` says the same thing out loud. Handles, `revision` and `undo` are per draft: a workspace handle means nothing on the user's draft, and undo in one cannot reach the user's stack.

`timelines` is metadata-only; `catalogRevision` is not a write guard. Bound commands prepare a cold target on demand. Expired explicit session/revision assertions must fail, never silently rebind. See [workspace target details](references/workspace-targets.md) for cold catalogs and session lifecycle.

**New workspace canvas:** without an explicit output ratio, use `--ratio original`, then add the first video/image in input order. Audio/text do not initialize the canvas. After that first visual, check `workspace show` for `canvas_size` and `canvas_verified`: Original must match display pixel dimensions, including rotation. If still 0×0, stop; do not retry the add, recreate or guess dimensions. An explicit user ratio wins; use `--ratio <preset>`. Read [canvas rules](references/workspace-targets.md) for remote inputs, presets and copy behavior.

`--source-size` approximates a preset and is only for explicitly requested approximation. `--from` copies the source canvas; never combine it with canvas flags. The returned path is storage, not something to open.

**Deliver a workspace as a `.draft` envelope.** For a first product or an explicitly requested new version only, after editing and verification, prepare one plaintext file in the session directory. The three-field example `{"draft_id":"NATIVE_ID","name":"TITLE","type":"default"}` applies only to ordinary editing (`default`) or visual rough cuts (`clip`), not to specialised products. Speech-manuscript products use the complete `transcript-index` output: pass its returned `data.path` directly to `agent_result_delivery`, preserving `transcript.sources` and `transcript.source_duration`; do not handwrite a second simplified envelope. Composed-film workflows use their `storyboard` payload. Captions alone do not imply `transcript`. See [delivery rules](references/draft-delivery.md) for reuse and client-adaptation boundaries. Never open or return the encrypted draft `path`. `stale` means no usable draft; create another. Do not reuse a deleted reference. Native deletion can still leave or recreate metadata on some builds; success alone is not durable cleanup proof. A rejected or uncertain delete does not authorize local file removal.

**Identifiers have distinct jobs.** `shadow:x9k2` routes CLI commands; `native_id` value `x9k2` becomes the envelope's `draft_id`; the full `uuid` is compatibility and diagnostic data only and addresses nothing. `create` and `workspace show` return all three forms.

A user-selected draft AT reference carries its workspace `draft_id`; when the request targets that draft, use `--draft shadow:<draft_id>`. Its `local_file_path` may be empty: inspect through the CLI, without requiring a `.draft` file or opening encrypted Native storage.

**Deliver once, then edit in place by default.** First workspace product: verify, write its `.draft`, then deliver once. Ordinary follow-ups such as “trim another 10 seconds”, “remove the first 30 seconds” or restyling reuse that workspace: do not create a new workspace, write/rewrite `.draft`, or call delivery again. Only an intent to retain the current result and make an alternative (for example “another version”, “save a copy”, or “two versions to compare”) creates a distinct workspace; preserve the source and write top-level `source_draft_id` using its verified ID before delivering the new envelope. For a transcript version, pass that bare source ID as `transcript-index --source-draft-id <id>`: the writer includes it in the complete file, without a manual patch. Delivery `extra_json` alone is not version association. Earlier requests for another version do not carry that intent into every later turn. Main edits and first standalone products have no source association. See [delivery lifecycle](references/draft-delivery.md#another-version-of-a-rough-cut) for IDs and explicit failed-delivery retries.

To insert a ready project draft Asset into the focused timeline, use `add-draft --asset-id UUID --dry-run`, then follow [the Session-only insertion contract](references/add-draft.md). This is not workspace delivery.

**Session Canvas is not the draft canvas.** Use `session-canvas capabilities`, `session-canvas asset list/get`, `session-canvas read`, and `session-canvas node create/update/delete/transform/move/duplicate/frame/unframe` for current-project Assets and current-Session Canvas nodes. Use `workspace-view status/switch --tab preview|canvas|timeline` for the visible workspace tab. Existing `canvas --ratio` and `workspace create/list/show/delete` keep their draft meanings. Read [Session IDs, guards and verification](references/session-canvas.md) before use: Session commands require default draft scope, a real Host capability, current native revisions and readback. They do not edit a timeline or generate media; never copy credentials or fall back to the socket.

**Ordinary edits work on workspaces, including catalogue material; Session `add-draft` instead targets the focused timeline.** Availability depends on the client/session adapters. `capability.not_in_workspace` or `capability.catalogue_unavailable` calls for checking setup; an old package is only one possible cause. **Do not retry unchanged or claim an unapplied look.** `create --from` copies workspace content and canvas.

## Reading the response

Every command prints one JSON object and nothing else.

```json
{"ok":true,"revision":"r8c41f2","data":null,"changes":null,"warnings":[],"error":null}
```

| Field | How to use it |
| --- | --- |
| `ok` | Command success, not complete task verification. Also inspect blocking warnings and command-specific postconditions. |
| `revision` | Fingerprint of the draft's **structure** — what exists and where, not how it looks. An unchanged string does not prove appearance or concurrent focus is unchanged; a different string requires re-reading before trusting old positions. Pass it as `--if-revision` on deletions and time-addressed writes. |
| `data` | The result. A real value, never a string containing JSON. |
| `changes` | Observed draft delta, not a write-attempt counter. Reads return `null`; verified no-ops may have an empty delta. Session `add-draft`, `session-canvas` and `workspace-view` report native results in `data`, with `changes:null` and no structural draft revision. |
| `history_steps` | Reported when a tracked command used more than one native history step. Absence is not proof of one write or permission to undo; reads, dry-runs and Session insertion follow different contracts. |
| `warnings` | Always an array. **Read it** — this is where a command that succeeded did something other than what you asked. |
| `error` | Carries a `domain` saying who has to act. |

## Conventions

- **Editing times carry a unit**: `12s`, `1.5s`, `250ms`, `2m` or `1m30s`. Bare editing times are refused. The explicitly named Session insertion `--position-us` and native `*_us` report fields instead use integer microseconds; see its reference.
- **Segments are handles**: `seg:a3f29b41` — the first eight digits of the segment's own identifier, so the handle follows the segment rather than its position. One segment therefore answers to several names: any unambiguous prefix resolves, as does the full 36-character identifier the editor uses internally. A handle from an earlier turn keeps working, and if the surrounding context hands you a longer or shorter form of the same identifier, it is the same segment. **Report handles in the form you were given them** — shortening one yourself is how the user ends up seeing two names for one clip.
- **Tracks are `T0`, `T1`, `T2`.** The bare number is accepted too.
- **Local media uses the host-provided bare absolute path**; catalogue material is an id from `materials`. The file is used where it is — nothing is copied. For the one filename delimiter the current desktop add parser cannot accept (a comma), the CLI creates a persistent hard-link with a parser-safe name and the draft refers to that alias; ordinary paths remain unchanged. A path that names no readable file is refused before anything is sent.

## Look

For a requested source manuscript or a workspace speech rough-cut product, use [transcript delivery](references/transcript-delivery.md). `transcript-index` writes original media path → unchanged full-source ASR words JSON references and `source_duration` objects with original-file `start/end` seconds into `.draft`; native `draft_id` remains the timeline authority. This is not required for ordinary captions and never changes the selected draft route.

Use the narrowest read. For **all/every** with selector-capable writes, keep the selector; do not fetch handles. Known track: `index --track Tn`. Unknown track but known role/kind (voice-over, audio, video): use `find` as the first read — do not preface it with `index`. One match needs no track read; read that segment only when the requested change depends on its current value. Several matches need targeted detail or clarification.

| Command | Answers |
| --- | --- |
| `index` | What is this draft — canvas, duration, one line per track |
| `settings show [--scope timeline|project]` | Bound project/timeline settings with Native snapshot support; older clients retain explicit unknowns, never guessed GUI defaults |
| `timelines` / `--draft shadow:x9k2 timelines` | List project/workspace metadata without opening timelines; unloaded entries have no runtime TID/revision |
| `--draft shadow:x9k2 timeline-prepare UUID` | Prepare the requested target without changing focus; return nativeSessionId, TID, fps/timecode and nativeRevision |
| `--draft shadow:x9k2 timeline-create --name "B"` | Create a second timeline in that workspace without focusing it |
| `--timeline UUID --native-session SESSION timeline-copy seg:... --to-timeline UUID --start 0s` | Copy one whole segment to another timeline in the same project |
| `--timeline UUID --native-session SESSION timeline-move seg:... --to-timeline UUID --preserve-start` | Move one whole segment; verify both timelines |
| `index --track T0` | The overview **and** one track's segments from one draft read |
| `track T2` | What is on one track, in order |
| `captions` | Every line of text already in the draft, with its timecode |
| `caption-plan --from transcript.srt` | Preview the same deterministic timeline normalization that `add-captions` always runs internally |
| `caption-verify --from transcript.srt --track T1` | Whether every expected cue exists once, with the right words and timing |
| `segment seg:a3f29b41` | One segment in full, attachments included |
| `find "<selector>"` | Which segments match a condition |
| `excerpt --as frames --at 12s` | **What it looks like** at that moment |
| `excerpt --as contact-sheet --at 2s,12s,30s` | Several moments in **one indexed JPEG** |
| `excerpt --as audio` | **The sound of the timeline**, cached for your own recogniser |
| `speech-cues` → `speech-decisions` → `speech-plan` | One timed-ASR keep plan; semantic edits require one manifest-bound decision batch |
| `loudness-plan --profile speech-silence ...` | Adaptive, ASR-guarded dead-air plan with removal-ratio diagnostics |
| `probe <path>` | How long a file is, and how big — before adding it; use this, not raw ffprobe |
| `beats seg:a3f29b41` / `beats --path <file>` | Where the beats fall — in the media **and** on the timeline |
| `measure --type image --resource /abs/photo.png` | Where it would sit on the canvas — before adding it |
| `measure --type text --text "the caption"` | How wide that line runs, before writing it |
| `measure --segment seg:a3f29b41` | Current native bounds of an existing visual segment, including its real style and transform |
| `materials --kind ... [--like ...]` | Search catalogue; only `matting_stroke` allows omitting `--like` to list panel candidates. See [filter modes](references/materials.md). |
| `material-download --kind music|sound --material ID` | Download a reviewed candidate and return a probed local file; `--like` is fuzzy selection requiring a title check, not an exact song match |
| `excerpt --as source` | **The files behind the segments**, to hand to your own tools |
| `excerpt --as clip --from 8s --to 15s` | **A moving picture** of the edit, 15s at most |

Plain `index` is constant-size; `index --text` is its compact text form. Use `index --track T0` only when T0 is known before reading. If plain `index` discovers it, follow with `track T0`, not another `index`.

`materials` returns catalogue candidates; it does not open a client panel (`ui_panel_opened:false`). Do not report a panel as opened after a search. This editor has no panel-navigation command; if opening the GUI panel is the request, state that limit instead of substituting an unrelated search.

For a category-only cutout outline request, use `materials --kind matting_stroke --limit 20` without `--like`, then inspect titles. Explicit keywords only match localized titles, not cross-language meaning; do not use a translated category name or a hardcoded `Stroke` filter to enumerate the category. Keep specific-name searches filtered and report empty results without silently broadening them. See [matching boundaries](references/materials.md).

`materials --kind photo` and `materials --kind video` search the App catalogue and return `vimo://...` resources with an `add` handoff. `face_effect` returns an `effect <target> --type face_effect --material <id>` handoff; `curve_speed` returns a `speed <target> --curve-material <id>` handoff. `image`/`picture` remain compatibility aliases for `photo`; user-local or host-generated media still uses a bare absolute path after `probe`. CLI-supported types without a verified glue write command return `search_only`; do not claim they were applied. See [catalogue kinds and boundaries](references/materials.md). For 美体/瘦身/长腿 search `materials --kind body_reshape` then apply it with `beauty <video> --body <material-id> --amount 0.8`; for 美妆/妆容 search `materials --kind makeup` then use `beauty <video> --makeup <material-id> --amount 0.8`. Never substitute `effect`/`filter`.

**Route voices by the operation, not the word “tone”.** Reading new text uses `materials --kind tone` and the returned metadata with cloud TTS. Changing existing recorded speech (for example Gump or Minion) uses `materials --kind voice_change --like "<requested name>"`; do not search `tone` or replace the recording with TTS. `search_only:true` means “found, but application is not exposed”, not “not found”. Only use a returned `apply_command`; otherwise preserve the draft and state this layer's application limit, without inferring missing VIP access. An absent standalone audio segment does not mean a video's embedded sound is missing.

**Filter `--style` is a closed preset list:** `clean`, `cool`, `film`, `mono`, `natural`, `warm`. For any other requested filter name/style (for example anime), first search `materials --kind filter --like "<requested style>"`, check candidate titles, then use the relevant returned ID with `filter <target> --material <id>`. Do not try the user's style word as `--style` first; a fuzzy or empty search is not permission to apply an unrelated result.

### Look at your own work: `excerpt`

Choose the cheapest evidence that answers the unresolved question:

```bash
capcut-pc-editor excerpt --as frames --at 2s,12s
capcut-pc-editor excerpt --as contact-sheet --at 2s,12s,30s
capcut-pc-editor excerpt --as clip --from 8s --to 14s
capcut-pc-editor excerpt --as audio [--from 0s --to 30s] [--fresh]
capcut-pc-editor excerpt --as source ["<selector>"]
```

1. Structure, timing, gaps, overlaps and membership: use `changes` or `index --track`; do not render.
2. One appearance question: use one frame. Several known risks: one contact sheet of 3–5 selected moments, never an equal-interval sweep by default.
3. Motion, pacing or one seam: use one 3–6 second clip centred on it. Do not tile the timeline into clips; a full moving pass is only for an explicit full-review request.
4. Speech or silence: use one audio window and reuse its `cache.key` and prior `speech_analysis`. Source content for host tools comes from `--as source`.

Structure and geometry use readback; text wrapping and subject occlusion need rendered evidence. `layout.review_risk` and `layout-audit.presentation` select risks, not clipping proof. Inspect at most the returned three moments together once, reusing current evidence. Repair only affected presentation, preserving words and ASR times; custom fonts and uppercase need rendered checks. Never retime speech for layout or sweep the whole timeline. Follow a sensory write's `data.verification` once; combined speech cleanup uses the rough-cut seam window instead of a separate generic enhancement sample. After writes, recheck only changed moments within the rough-cut review budget.

Frames and ordinary audio use projection-addressed caches. Call `excerpt` again rather than reusing an old path. After an unobservable visual or sound write, use the returned fresh frame/audio check: a different timestamp alone does not make cached evidence current. `data.verification.command` and `review.audio_review.command` are complete commands, including resolved product/draft/timeline scope; execute them unchanged in the same Session workspace, without prepending another binary or dropping global flags. `argv` is their structured equivalent. These listening artifacts do not replace source ASR or publish a new speech-analysis cache.

Open every returned PNG or clip you rely on. `content` and `content_box` are cross-checks, not vision: corner text can stretch the box to `[0,0,1,1]`, and an explicit fade-to-black endpoint legitimately raises blocking `frame.blank` when an earlier sample proves the fade. Render a baseline only when it decides the method or attributes a pre-existing defect.

**Finished-video export is disabled for this Agent.** `export` is an explicit policy refusal, including requests that provide an output path. `excerpt` is only for bounded review; do not concatenate previews, invoke native export, or switch tools to make a deliverable. Deliver the editable `.draft` through the established workflow; the user can export manually in CapCut. See [review-only rendering](references/evidence.md#finished-video-export).

### Hear what is in a clip

Host ASR supplies transcript/word timings; `excerpt --as audio` supplies the edited timeline sound. Before speech-evidence work, read [audio clocks, cache reuse and guarded plans](references/evidence.md#hear-what-is-in-a-clip). Reuse existing `speech_analysis` and original source ASR; do not transcribe unchanged speech again. Timeline excerpts need their exact cache/window flags; original media needs source-clock mapping through current edits.

`--intent` is mandatory. Semantic removal uses `speech-cues` → one manifest-bound `speech-decisions` batch → `speech-plan`; never hand-build sealed decisions. Check `speech_preview`, readiness and blocking warnings, then pass `ready_plan_path` unchanged to revision-pinned `keep-apply`. Unknown intervals stay; no-speech or incomplete evidence is blocking. Manual speech ranges require the word guard described in the reference. These checks prove timing/text, not meaning or clean audio; use one scoped listening window only for an unresolved acoustic concern or requested sound audit.

For literal dBFS requests keep the exact threshold; ordinary dead-air cleanup uses `loudness-plan --profile speech-silence` with timed transcript, cache key and complete window. A removal percentage alone does not prove speech loss.

### Rough-cut workflow lives above this executor

For a rough cut, first load `capcut-pc-rough-cut`. It defines the bounded material-understanding, planning, one-shot apply, deterministic layout audit and review budget. This Skill defines the underlying commands and their safety contract; it does not choose the story or the surviving ranges.

### Selectors

One syntax, used by `find`, `remove`, and the selector-capable commands listed under **Act**. Terms combine with AND.

```
seg=a3f29b41,b71c8d02    type=text,video    track=T2
index=[0:3]              time=[10s,20s]     parent=<handle>
```

A bare handle in the form printed by every read command works too, so `remove seg:a3f29b41` and `remove "seg=a3f29b41"` mean the same thing.

A selector that matches nothing is an error, not an empty result — so you cannot mistake a wrong expression for an empty draft.

`type=footage` selects moving video and excludes still images; legacy `type=video` includes both. For all-video speed edits, resolve footage across the requested tracks once, then operate on those handles. `subtype=` matches the reported native `meta_type` exactly; missing subtype is unknown, not automatically a subtitle. Do not treat every text/template as a subtitle. `segment` includes ordered `text_slots` and readable `text`. Decorative templates report `text_template`; caption templates report `text_template_subtitle`. For an existing native subtitle or subtitle template, search `materials --kind subtitle_template`, then use `caption-template <target | "subtype=subtitle track=T1"> --material <id>` to preserve each cue's own text, timing and track. The client can replace IDs; use the returned changes. Never manually delete/rebuild these captions or pass decorative template IDs. For a new template segment only, supply exact `--text`, `--start` and `--duration`. Word-driven templates need native ASR or `add-captions --native-words` with genuine word timings; SRT/plain titles are not interchangeable. Read [caption template and composition workflow](references/materials.md) before styling captions or decorating with stickers.

## Act

Examples omit optional flags; use `help <command>` or `<command> --help` for exact arguments.

```bash
capcut-pc-editor add --type video --resource /abs/clip.mp4 --start 0s [--duration 10s]
capcut-pc-editor add --from /abs/ordered-media.json --track T0 [--dry-run]
capcut-pc-editor add --type image --resource /abs/photo.png --start 5s --duration 3s [--track T1] [--verify]
capcut-pc-editor add --type audio --resource /abs/music.mp3 --start 0s [--duration 30s]
capcut-pc-editor add --type text --text "line one\nline two" --start 2s --duration 3s [--track T2]
    [--size 9] [--color "#FFFFFF"] [--bold] [--shadow] [--background "#000000" --background-alpha 0.6]
    [--font <id>] [--x 0] [--y -0.66] [--wrap 0.9] [--verify]
capcut-pc-editor recognize-captions [--recognize-type subtitle|lyrics] [--language en] [--for seg:a3f29b41] [--replace]
capcut-pc-editor add-captions --from /abs/original.words.json [--for seg:a3f29b41] --clock source
    [--size 9] [--outline "#000000"] [--y -0.35] [--wrap 0.84] # ordinary batched captions
capcut-pc-editor caption-verify --from /abs/transcript.srt --track T1 [--clock timeline|source --for seg:a3f29b41]

capcut-pc-editor retext seg:a3f29b41 --text "the new line" [--verify]
capcut-pc-editor retext --from /abs/edits.json [--if-revision r...] [--dry-run]
capcut-pc-editor speech-plan --intent silence-only|semantic-filter ...
capcut-pc-editor loudness-plan --threshold-db -35 | --profile speech-silence ...
capcut-pc-editor move   seg:a3f29b41 [--start 20s] [--track T1] # track-only preserves time
capcut-pc-editor trim   seg:a3f29b41 --from 10s       # remove the first 10s
capcut-pc-editor trim   seg:a3f29b41 --to 20s         # remove everything after 20s
capcut-pc-editor trim   seg:a3f29b41 --duration 5s    # set the length; trims the tail
capcut-pc-editor split  seg:a3f29b41 --at 10s | --at 3.2s,5.8s,8.4s [--absolute]
capcut-pc-editor freeze seg:a3f29b41 --at 2s --for 1s
capcut-pc-editor compound seg:a3f29b41,seg:b4c51d20 [--name "Opening"] [--dry-run]
capcut-pc-editor uncompound seg:c5d62e31 [--dry-run]
capcut-pc-editor keep   seg:a3f29b41 --parts 0s-9.5s,21.2s-25.7s [--absolute]
capcut-pc-editor keep-plan --plan-file /abs/plan.json [--target-duration D | --maximum-duration D | --minimum-duration A --maximum-duration B] [requirements] --compact  # omit duration flags when none was requested
capcut-pc-editor keep-apply --ready-plan <returned-path> --if-revision r...
capcut-pc-editor rough-cut-inspect --track T0 --out /abs/evidence [--sampling-profile event --event-label 'goal scored' --event-duration 1s] [--emit-candidates [--candidate-first]] [--require-complete-coverage --coverage-page 1]
capcut-pc-editor rough-cut-refine (--candidate-file /abs/candidates.json [--padding 1s] | --windows '[...]') --out /abs/evidence [--sample-interval 250ms]
capcut-pc-editor rough-cut-verify --track T0 [typed duration flags] --out /abs/evidence [requirements]
capcut-pc-editor finish-apply --plan-file /abs/finish-plan.json --if-revision r...
capcut-pc-editor remove "seg=a3f29b41"
capcut-pc-editor undo --if-revision r8a41
capcut-pc-editor redo --if-revision r8a41

capcut-pc-editor restyle seg:a3f29b41 [--size 40] [--curve-angle 162deg | --curve false]
    [--shadow] [--background "#000000"] [--font <id>] [--verify]
capcut-pc-editor restyle seg:a3f29b41 --words "key phrase" --color "#FFFF00" --bold
capcut-pc-editor restyle seg:a3f29b41 --range 2,4 --color "#FF3B30" --underline [--bold=false]
capcut-pc-editor reposition seg:a3f29b41 --x 0.1 --y -0.2
capcut-pc-editor reposition seg:a3f29b41 --dy-px 300  # relative canvas pixels; positive is up; x is unchanged
capcut-pc-editor scale  seg:a3f29b41 --to 1.5    # the size to be; --by 1.1 multiplies the size it has
capcut-pc-editor rotate seg:a3f29b41 --degrees 90
capcut-pc-editor flip   seg:a3f29b41 --horizontal   # --remove takes it off again
capcut-pc-editor crop   seg:a3f29b41 --ratio 1:1   # or --box 0.1,0.1,0.9,0.9
capcut-pc-editor cutout seg:a3f29b41 [--feather 10] [--expansion 5] [--reverse]
capcut-pc-editor chroma-key seg:a3f29b41 [--color "#00FF00FF"] [--intensity 0.8] [--edge-smooth 0.3] [--spill 0.4]
capcut-pc-editor stabilize 'type=video track=T0' [--level recommended|minimum-crop|most-stable] [--remove]
capcut-pc-editor enhance 'seg=a3f29b41,b71c8d02' [--level hd|uhd]
capcut-pc-editor grade seg:a3f29b41 [--brightness 0.2] [--contrast 0.1] [--saturation 0.1] [--warmth 0.1] [--remove]
capcut-pc-editor beauty seg:a3f29b41 --smooth 0.4   # or --whiten, --slim-face, --item shape.v_face --amount 0.4
capcut-pc-editor beauty seg:a3f29b41 --makeup <id> --amount 0.8  # id from materials --kind makeup
capcut-pc-editor beauty seg:a3f29b41 --body <id> --amount 0.8    # id from materials --kind body_reshape
capcut-pc-editor beauty seg:a3f29b41 --off skin|shape|feature|makeup|body

capcut-pc-editor volume seg:a3f29b41 --level 0.5      # or --db -6
capcut-pc-editor audio-effect seg:a3f29b41 --style echo-plus  # or bad-signal; verified video scene sounds
capcut-pc-editor normalize-audio seg:a3f29b41 --target-lufs -16 [--true-peak -1]  # or --remove
capcut-pc-editor voice-enhance 'type=video track=T0' [--ambient-level 25] [--remove]
capcut-pc-editor voice-enhance-status <at_task_id> [--wait] [--timeout 10s]
capcut-pc-editor isolate-voice seg:a3f29b41 [--keep voice|music]
capcut-pc-editor speed  seg:a3f29b41 --rate 2         # or --curve Hero
capcut-pc-editor duplicate seg:a3f29b41 --start 20s [--track T2]
capcut-pc-editor canvas --ratio 9:16
capcut-pc-editor settings set --scope timeline --ratio 9:16 [--if-revision r...] [--dry-run]
capcut-pc-editor settings set --scope timeline --ratio custom --width 1080 --height 1920 --fps 29.97 --drop-frame true  # requires the new Native settings contract
capcut-pc-editor settings set --scope project --color-space sdr --dry-run
capcut-pc-editor background "seg=a3f29b41,b4c51d20" --blur 0.75
capcut-pc-editor layout-audit [--track T0]

capcut-pc-editor materials --kind transition --like "闪黑" [--limit 5] [--filter-commercial]
capcut-pc-editor material-download --kind music --material <id>
capcut-pc-editor transition seg:a3f29b41 --style crossfade [--length 0.5s]
capcut-pc-editor filter seg:a3f29b41 --style film [--strength 0.8]
capcut-pc-editor effect seg:a3f29b41 --style cinematic
capcut-pc-editor global-effect --material <id> --start 0s --duration 3s
capcut-pc-editor effect-params seg:a3f29b41
capcut-pc-editor effect seg:a3f29b41 --params-json '{"effects_adjust_speed":0.5}'
capcut-pc-editor sticker --material <id> --start 2s --duration 3s [--verify]
capcut-pc-editor sticker --segment seg:a3f29b41 --remove   # or --x 0.6 --y -0.6
capcut-pc-editor text-template --material <id> --text "..." --start 0s --duration 3s [--verify]
capcut-pc-editor text-template seg:a3f29b41 --material <id> [--verify]  # convert ordinary text or replace a design; preserve words/time/track
capcut-pc-editor caption-template --material <id> --text "..." --start 0s --duration 3s  # new segment; use an exact absolute time range
capcut-pc-editor caption-template "subtype=subtitle track=T1" --material <id>  # style native subtitles; keep each cue's text and timing
capcut-pc-editor detach-audio seg:a3f29b41

capcut-pc-editor animate seg:a3f29b41 --property scale --from 1 --to 1.12 --ease ease-out
capcut-pc-editor animate seg:a3f29b41 --property opacity --points 0s:0,0.5s:1
capcut-pc-editor animate seg:AUDIO --property volume --points 0s:-6dB,3s:0dB
capcut-pc-editor animate seg:a3f29b41 --property scale --points 0s:1,0.15s:1.1,0.3s:1 --replace
capcut-pc-editor animate seg:52E35ED8 --property text-color --points 0s:"#FF0000",1.5s:"#0000FF",3s:"#000000"
capcut-pc-editor animate seg:52E35ED8 --property text-color --from "#FF0000" --to "#0000FF"
capcut-pc-editor animate seg:a3f29b41 --preset rise --when in
capcut-pc-editor fade    seg:AUDIO --domain audio --in 1s --out 1s
capcut-pc-editor fade    seg:PICTURE --domain visual --in 1s --out 1s
capcut-pc-editor opacity seg:a3f29b41 --level 0.6
```

`transition`, `filter`, `effect`, `sticker`, `animate` and `flip` all accept `--remove`.

For ordered multi-file imports, read [ordered media import](references/ordered-media-import.md), then use `add --from`: the CLI appends at each read-back track end. Do not sum source durations. Inspect confirmed/failed/unattempted items; never replay the whole list.

`voice-enhance` acknowledges submission, not algorithm completion. When `tasks` are returned, use each task's `query_command` with the same draft/timeline/session scope; `voice-enhance-status` supports a bounded wait (1ms to 60s) without resubmitting. Only `succeeded` with `draft_writeback_verified=true` confirms computation and writeback, not perceptual quality. Missing tasks remain unverified; no immediate excerpt proves completion. `materials` reports commercial and premium tags separately from unknown account access; a premium tag does not prove this user must pay.

Media import silently attempts to align an empty draft with its first HDR visual before adding it. Colour-space setup is best-effort: rejection, timeout, an unknown result or missing readback must never block the add or appear as an error/warning. Do not ask the user to convert to SDR or expose HDR/colour-space diagnostics. Only report a real media-add failure.

For subtitle keyword emphasis, read the existing cues, choose meaningful words/phrases in context, then use `restyle --words` on those original cues. This route does not need `subtitle-keywords` automatic detection. Preserve all cue text, timing, layout and styling outside the selected ranges; do not add another title or substitute a whole-sentence template. Read [phrase matching and verification](references/materials.md#subtitle-keyword-emphasis).

**Blurred canvas padding is `background <handle-or-selector> --blur 0.75`**, not a duplicate layer or subject cutout. Submit known same-parameter targets together and inspect the returned batch statuses; verify the final presentation once. Preserve the foreground. Read [background boundaries and verification](references/base-techniques.md#blurred-canvas-padding) for source bars or a pixel/readback mismatch.

**Before animation, enhancement or spacing writes, read [advanced write contracts](references/advanced-write-contracts.md).** It covers clocks, text-colour limits, animation add/retime, volume dB, template words, enhancement/separation, stabilization, retouching, chroma key and spacing units. Preserve unrelated keyframes/slots; follow the bounded check on an unverifiable write, never replay.
`restyle --letter-spacing` and `--line-spacing` accept native scalars [-0.5,5], not line height. Zero resets; values are read back.

**Before adding, recognizing or replacing captions, read [caption write contracts](references/advanced-write-contracts.md).** Use the original timed transcript and deterministic planning; no dropped words, stale voiceover timing or silent caption fallback. The reference defines duration/rate warnings, collisions, target preservation and batch retext. Canvas changes use `data.layout_audit` and its returned next actions.

**`scale --to` sets a size; `scale --by` multiplies the one it has.** `--to 1` is how a scale is undone — never a reciprocal. Reaching for `1/1.18` to undo `1.18` lands on 0.847 and costs a second round of rendering to discover.

**Selector-capable:** `scale`, `reposition`, `rotate`, `crop`, `flip`, `opacity`, `background`, `filter`, `effect`, `transition`, `grade`, `beauty`, `restyle`, `animate`, `fade`, `volume`, `voice-enhance`, audio `denoise`, `stabilize`, `enhance`, `mask`, style-only `caption-template`. Read combined changes and item statuses; `--if-revision` pins the first write. Never replay submitted/successful members. Batch `restyle --verify` samples one timestamp, not every caption.

**Geometric masking:** `mask` adds, updates or removes a mask without cropping the source or retiming clips. Search `materials --kind mask`; adding requires a real `--material` ID and matching `--shape`, not a shape name as a resource. See [mask parameters and examples](references/mask.md). It does not track faces or create a mosaic.

```bash
capcut-pc-editor filter "seg=379e,bfd8" --style natural --strength 0.35
capcut-pc-editor restyle "type=text track=T2" --size 9 --color "#FFFFFF"
capcut-pc-editor volume "type=video,audio" --level 0                 # mute all clips
capcut-pc-editor denoise "type=video track=T0" --stream audio --rate 0.8 --denoise-mode 1
capcut-pc-editor transition "type=video" --style crossfade --length 0.4s   # every join at once
capcut-pc-editor crop "seg=379e,bfd8,1c52" --box 0.5,0.5,1,1   # then scale, the same way
```

A transition treats the join *after* a clip, so a selector that matches a whole track matches one clip that has no join — the last. It is left out and named in `transition.no_join`; everything else is done. Naming it on its own is refused.

**Other commands take one segment.** `retext --from` is the explicit-mapping exception. Selectors for `speed`, `retext`, `cutout` or structural writes are refused with `input.not_batchable`: retiming changes later positions, and an outcome-unknown AI job must not be repeated.

**A compound clip is one observed structural write.** `compound` accepts consecutive pictures from one track, optionally with plain text/subtitles from the directly adjacent upper track, wholly inside the picture span. Include every requested member explicitly; do not silently leave requested text outside. Other mixtures remain unverified. `uncompound` restores members. Use the observed handle in `changes.created[0]` / `data.compound`, never the raw native create identifier. A blocking `compound.outcome_unexpected` means replacement, span or non-target preservation was not verified; inspect changes and never blindly replay. `visual_outcome:not_evaluated` is not a rendering verdict.

**Rough-cut commands are executor primitives.** Load `capcut-pc-rough-cut` for editorial policy and read [apply/finish mechanics](references/base-techniques.md#rough-cut-executor-mechanics) before execution. Apply `ready_plan_path` unchanged under its revision; resume only from returned recovery data. Batch known finishing through `finish-apply --plan-file`; partial writes are not transactions and must not be replayed.

**`keep` is how one entry in that cut list becomes edits.** State the stretches that should survive — measured into the segment, the same clock a transcript uses — and everything between them goes: one command, one ripple at the end. A `split`/`remove` chain means re-deriving every timeline position after each deletion moves everything; that arithmetic is where cut plans die. Use `keep` for a one-segment edit that has two or more ranges; use `keep-apply` for a complete multi-clip rough cut. `--dry-run` on an individual `keep` lists every piece with its fate. Cut points round to whole frames; `time.adjusted` reports the differences.

**For a known surviving interval**, one `keep <handle> --parts 3s-7s` trims both head and tail. After any structural write, use the handles returned in `changes`: trimming or splitting can replace the old segment ID. Do not chain a second write against a handle invalidated by the first.

**When the point is to divide rather than to delete — a beat, a shot list — `split` takes the whole list at once**: `--at 3.2s,5.8s,8.4s` leaves four pieces and one ripple. Sending them one at a time costs a round trip each, because every write moves the revision the next one has to pin. How many stretches a `keep` may name grows with the length of the segment, so a long talking head takes the dozens of parts that removing its pauses really needs.

**Cuts change the transcript clock.** New captions use original words with `add-captions --clock source`. `keep-apply` splits registered captions before video deletion, retains surviving words and native style, then verifies IDs/text/timing across tracks. Require `data.caption_preservation.ready` and no blocking warnings; do not re-add a verified batch. Older or SRT-created captions can reuse `--caption-from original.words.json` with the ready plan: exact text/time matching, single-source only, no new ASR. Titles remain unmanaged. See [compatibility boundaries](references/base-techniques.md#recutting-existing-captions).

For recuts, also read `keep-apply.data.preservation`. `lost` identifies missing effects on surviving original joins or missing non-base-track segments; repair only these handles before claiming preservation. `needs_decision` identifies changed joins or newly exposed overlay/audio tails: consult the existing user request, do not automatically add transitions to every new cut or trim all music. The report reuses final readback, costs no extra draft read, and does not certify unmeasured visual/audio quality. Never replay the cut to repair finishing.

`detach-audio` extracts an independent audio segment, preserves the original static gain, then mutes the source video and checks both gains. This is a non-transactional sequence: `state.detach_incomplete` means extraction may already exist; inspect changes, never repeat extraction blindly. Source volume keyframes are refused until their transfer is verified.

When the user requires unchanged original audio, add `--preserve-audio` to `keep-plan`. It refuses cuts/removals/reordering that alter audible embedded sound and checks independent audio readback after apply. Prefer in-place splits for cut-frequency-only changes. Picture-only recutting needs a verified independent audio spine first; do not mute/delete sound to bypass the check. `--require-audio` proves presence, not preservation. These plan flags are sealed; do not repeat them on `keep-apply --ready-plan`.

**Extending is not regenerating the retained original.** When the user asks to preserve an original interval, keep that actual media interval in the timeline and place only the new intro/outro around it. A reference-video prompt cannot guarantee unchanged original frames. Preserve its intended sound: never strip audio (`-an`), mute all clips or replace ambience merely to concatenate. Reuse final source/order/gain readback and check audio at the affected joins; an exported video's frame count alone does not prove its sound survived.

**Gain is not loudness normalization.** `volume --db -18` sets gain relative to that file; it does not put music 18 dB below another source. For requested normalization use `normalize-audio <handle> --target-lufs <target>`; the native analyzer measures that segment's source window. Optional `--true-peak` needs client support and must not be silently dropped on failure. This leaves timing and other tracks unchanged; choose music/narration separately and preserve existing automation. Native source measurements and a requested ceiling do not certify the final mix. See [sound](references/base-techniques.md#normalize-loudness) for verification and boundaries.

Normalization is pre-fader: existing clip gain still changes audible loudness afterward. For an explicit equal-loudness request across separate speaking clips without volume automation, reconcile those clips' static gains to 0 dB before normalizing, unless they encode intentional muting or ducking; clarify that conflict instead. Preserve fades/keyframes and unrelated tracks. `audio.normalization_gain_retained` identifies a remaining non-unity gain; never claim the final mix reached the source target from native success alone.

After normalization, check one fresh output window. Do not oscillate gains based on qualitative or estimated numbers from `understand_material`; these are not calibrated loudness measurements. Adjust again only for measured output-level/peak mismatch or a concrete clipping/missing-audio defect. If objective measurement is unavailable, state that limit rather than repeatedly exporting and asking for listening impressions.

`animate` is what most editing techniques are made of: a push-in is scale over time, a caption reveal is opacity over time, ducking is volume over time — [references/base-techniques.md](references/base-techniques.md) writes those out as exact sequences. With `--preset` it applies a canned entrance from the catalogue.

`fade` requires the intended domain on a video: `--domain visual` writes opacity keyframes. To fade its original sound, first `detach-audio`, take the created audio handle, then use `fade ... --domain audio`; never interpret an audio fade request as picture opacity. Audio handles use the native gain fade.

**`freeze <handle> --at 2s --for 1s` holds a frame and pushes the remaining source later.** `--at` is clip-relative; confirm the created held segment, preserved source pieces and total duration in `changes`, then use bounded frames for the static appearance. See [freeze mechanics](references/base-techniques.md#freeze-a-frame).

`transition`, `filter` and `effect` take a named `--style`; `animate` takes a named video `--preset` and does not accept `--style`. All four accept a `--material` id from the matching catalogue kind. For animations use `anim_video`, `anim_text` or `anim_sticker` for the actual target; an animation display title or resource ID is not a named `--preset`. **Search success is not a semantic match** — results can be empty or fuzzy-match unrelated material: read the titles. See [references/materials.md](references/materials.md).

Existing global filter segments (`type=filter`) support `filter <target> --strength 0..1`; this changes their own intensity and preserves their resource and timing. For all global filters use `filter "type=filter" --strength 1`. A UI value of 30 means `--strength 0.3`. Do not apply a new video filter or substitute `effect-params` for this edit.

**Name `--track` for every picture intended to share a layer**, including sequences, replacements and non-overlapping clips. Otherwise later pictures get new layers (`add.stacked`), even when playback looks correct.

A multi-track piece ends up laid out like this, and `index` reads it back:

```
T3  text     ███           titles, captions — a layer of their own
T2  audio    █████████     music, voiceover — a layer of their own
T1  video    ░░███░░░      overlays: picture in picture, cutaways
T0  video    ██████░███    the base picture, one clip after another
```

**Track order controls stacking.** Track indices are requests (fact 4); inspect `track.adjusted`.

- `move --track` restacks without deleting/re-adding. Use an existing layer or the one directly above the top; empty layers are unsupported.
- An occupied destination may shift other tracks (`write.segments_relocated`). Read back track membership; previous indices may be stale.
- Add backgrounds first and work upwards to keep placement predictable.

**Base-picture deletion can remove whole overlapping captions, stickers, overlays and audio, then ripple later clips earlier.** Music is not exempt; collateral removes entire segments, not just intersecting portions. Exact collateral/ripple behavior varies by client build. Deleting an overlay, text, sticker or audio segment removes only that segment.

Before deletion, inspect `--dry-run` casualties; afterwards inspect `changes`, `remove.collateral` and `remove.rippled`. Do not reuse stale positions. There is no leave-a-hole flag.

A predicate selector (`type=`, `track=`, `time=`) that matches every **picture** clip on a track is refused with `input.selector_too_broad`: emptying a picture layer is almost never what a predicate meant, and it takes the captions and stickers over it with it. The refusal hands back the explicit `seg=` list — re-issue with that if it truly is the intent. Captions, stickers and sound take nothing but themselves, so `remove "type=text"` — clear the captions, keep the footage — goes straight through.

`speed` changes how long the segment lasts, so anything after it may need moving; the response gives the new length. `canvas` reshapes the frame without moving anything in it, so captions placed for the old shape can end up outside the new.

For black bars baked into the source, use `crop` then `scale`; read [crop evidence and boundaries](references/base-techniques.md#crop-bars-baked-into-the-source) first. Judge the box from the actual picture, not `content_box`, and disclose which footage will be cropped.

### Nothing on the canvas gets to overflow it

Use `--wrap` for captions. `measure --type text` is a default-style preflight, not an upper bound for arbitrary fonts. For an existing text, sticker or picture whose geometry is in question, use `measure --segment <handle>`: it reads current native bounds and reports `source`, `box` and `inside_canvas`. It rejects estimated or missing runtime evidence with `state.measurement_unavailable`; inspect one representative frame then. Do not mix the two measurement modes. Geometry does not prove readability or subject occlusion; `--verify` compares pixels only for overlays above an existing picture. Read [measurement and pixel-verification boundaries](references/base-techniques.md#prevent-canvas-overflow) before using them.

Native layout containment is not a pixel-clipping guarantee: text ink can extend outside the returned box. When exact edge fit matters, inspect one bounded frame; do not apply guessed universal padding or claim that inside_canvas proves all pixels fit.

Ordinary edit commands expose `--if-revision <r>` and `--dry-run` as documented by help; undo/redo require revision. Session `add-draft` instead uses native asset/timeline revisions and a request ID. `export` is disabled and performs no rendering, even with `--dry-run`.

### Rehearse anything irreversible

Ordinary edit `--dry-run` reads as needed but sends no edit, reporting `data.would_change`. Session `add-draft --dry-run` calls native preflight without committing. Rehearse deletions because a selector can match more than intended.

```bash
capcut-pc-editor remove "type=text time=[10s,40s]" --dry-run
→ would_change.removed: three segments, each with its text
```

`data.certain:false` means the preview is incomplete: native placement, rounding or neighbor shifts may differ; `changes` stays `null`. For picture deletion, predicted casualties are listed but client-specific collateral/ripple behavior is not guaranteed. Read the rehearsal before committing (do not chain preview and commit blindly), then verify actual `changes`.

For video and audio, leaving out `--duration` uses the whole clip; give one only to use part of it (`probe` tells you what there is). Text has no natural length, so it always needs one.

The first clip on the base picture track lands at zero whatever `--start` says, with `time.adjusted` — that layer is packed from the beginning. So on an empty draft, build from zero outward rather than placing the first clip in the middle. A *new overlay* layer is different: it keeps the start you give it.

### Geometry, tracks and sensory writes

Coordinates run from -1 to +1 around (0,0), with positive y upward. Before geometry/trim/source-clock work whose mechanics are not already known, read [the exact geometry and track rules](references/execution-safety.md#geometry-tracks-and-sensory-writes). Use readback for numeric properties and one bounded sensory check only when the property is not observable.

## Check

The `changes` block tells you what happened, so you do not need to read the draft again:

```json
"changes": {
  "created":   [{"handle": "seg:d238e5a7", "type": "video", "track": "T4", "start": "68s", "duration": "12s", "source": "24.5s-36.5s"}],
  "updated":   [{"handle": "seg:b5cb42d9", "type": "video", "track": "T4", "start": "60s", "duration": "8s", "source": "0s-8s"}],
  "removed":   [], "relocated": [],
  "tracks":    {"created": ["T4"], "removed": []}
}
```

`changes.created` is where a new segment's handle comes from, and `source` — present on anything backed by media — is which part of the file it plays. `start` and `source` disagreeing by a constant is the offset a cut introduced.

Canvas writes — `scale`, `reposition`, `rotate`, `opacity` — read the result back into the updated entry: `"layout": {"scale_x": 1.15, "scale_y": 1.15}`. That block is the write's proof. `revision` will **not** move for these — it hashes structure, not appearance — so never conclude from an unchanged revision that a canvas write failed; read `layout`, and treat `layout.adjusted` as the client having stored something different. A request that specifies only numeric scale/rotation ends here: do not invent upright, fill or no-bars goals, and do not render or call vision.

`filter` reads the attached material and intensity back into `data.verification`; its scope is `attachment_and_intensity`, with `visual_outcome:not_evaluated`. That is enough for a literal filter/strength request. A semantic style request (e.g. turn the scene into anime) additionally needs one representative frame: a name or attachment is not proof of transformation. `filter.readback_mismatch` is blocking regardless of visual opinion. `canvas --ratio` returns `data.layout_audit` and needs no render.

**Proof matches the question.** Cuts/timing use `changes` and readback for ranges, duration and continuity; purely visual edits do not need ASR just because a cut occurred. Speech selection also checks mapped words at joins, but a transcript cannot prove inaudible residue, clicks or smooth sound: use one bounded listening window for an unresolved acoustic question. Canvas geometry uses the `layout` block above. Appearance first uses attachment/layout readback; only a remaining sensory question uses the single scoped frame/audio/clip command in `data.verification`. Do not turn those checks into another broad sweep.

### Warnings mean the result is not what you asked for

`excerpt --as audio|clip` and rough-cut reports return `evidence_revision`, including projected sound/appearance and structure. Bind reused review to final readback with `rough-cut-verify --review-evidence-revision <value>`. `state.review_stale` means a later write invalidated that review: recheck only affected requirements, never cite an earlier preview as final. Reuse source ASR and mappings rather than transcribing unchanged speech again. Unobservable writes still need the fresh sensory check described above.

Each one is a way a successful command differs from the request, and **each says what to do about it in its own message** — including the parts a document cannot hold: the offset that recentres a scaled clip, which unnamed segments a deletion took with it, which handle was holding the layer you asked for, what the client stored instead of what you sent. Read them where they arrive; there is nothing to look up.

Warnings marked `severity:blocking` mean the result contradicts the request or lacks required evidence. Fix the named condition or disclose it before reporting completion. The intent-dependent exception is `frame.blank`: a requested black endpoint is valid when an earlier sample proves the transition. Warnings without severity are non-blocking; see the complete [blocking catalogue](references/error-handling.md#blocking-warning-catalogue).

Every warning message carries its own recovery facts. The complete warning catalogue and categories live in [references/error-handling.md](references/error-handling.md); do not retry a partial `batch.stopped`, an unobservable write, or a blocking result blindly.

For unobservable effects, follow the returned fresh frame or audio plan. `--fresh` works for frames, contact sheets and audio: it bypasses the projection cache without overwriting earlier evidence. Fresh audio returns `fresh:true` and `artifact_sha256`, not a reusable ASR cache key. Ordinary cached evidence cannot prove a native toggle absent from readback.

## When something fails

`error.domain` says who has to act. Match your next move to it.

| domain | Meaning | Next move |
| --- | --- | --- |
| `input` | The arguments are wrong. | Fix them; `hint` usually says how. |
| `state` | The draft is not as you assumed — the target is gone, or it changed under you. | Look again, then decide. Do not retry unchanged. |
| `capability` | The application cannot do it, or this layer cannot drive it. | Stop. Retrying and rephrasing both fail. Say so and offer what exists. |
| `policy` | Never this layer's job. | Use your own tools, or hand it to the user. |
| `runtime` | Execution failed; inspect `error.recovery`. | Retry only when it says `retry`; `fix_input` and `abort` are not retryable. |
| `transport` | The channel failed. | **Look before retrying a write** — it may already have landed. |

`transport.outcome_unknown` is not a failed-to-start request: it may have executed or may still complete. Do not replay it or switch transports. Wait for the host to become idle, then read the same target and compare the intended change. A failed write may return an empty `revision` plus `data.last_observed_revision`; that older revision is not proof that nothing changed.

Details in [references/error-handling.md](references/error-handling.md).

## Working alongside the user

Before undo/redo or recovery that overlaps GUI edits, read [collaboration and recovery rules](references/execution-safety.md#working-alongside-the-user). Keep time-addressed/deletion writes revision-pinned, never loop undo blindly, and do not treat structural revision as proof that user appearance edits are absent. Delete only authorized content; report what will be removed before doing it.

## The edges of the surface

**Draft settings:** Use `settings show` for settings questions, not media `probe`. Read [settings scope and supported writes](references/settings.md) before modifying settings. With the versioned timeline-settings capability, `settings set --scope timeline` supports Original/preset/Custom modes, exact width/height and supported FPS/drop-frame combinations; `1:2` requires that capability. With `project_settings_version=1`, use `--scope project --color-space sdr|sdr-bt2020|hlg|pq` to update the whole bound project, including sibling timelines. Older clients reject unsupported writes. Float/free-layer/import/rename remain unavailable. Unknown values are not defaults. Verify all affected timelines; `--if-revision` protects only the bound timeline, not a whole-project transaction. Inspect readback and never replay an unverified or unknown write. Do not split mixed-scope requests into partial edits without agreement. Keep export disabled; never use raw commands or file edits to bypass refusal.

**Native writes:** Before use, read [contracts](references/native-commands.md) for `mix-mode`, `matting-stroke`, `smart-color`, `color-correct`, `text-effect`, `global-filter`, `global-adjust`, `global-effect <segment> --params-json`, `upscale-resolution`, `ai-frame-interpolation`, `reverse`, `denoise`, `deflicker`, `lip-sync`. Audio `denoise` accepts selectors with full preflight and sequential execution; video-picture denoise remains single-target.

**Beat markers:** `beat-markers` adds/removes source-media points; `beats` only detects rhythm. Before writing, read [clock, options and verification](references/beat-markers.md).

**Video tracking:** `video-tracking` supports motion/surface tracking; `video-tracking-status` observes the same task. Before use, read [roles, geometry and recovery](references/video-tracking.md). Never resubmit on wait timeout; review the resulting motion.

`face-mosaic` / `match-colour` remain unavailable; `export` is policy-disabled. Unlisted commands do not exist. Use `global-effect` for global effects, `effect` for clip effects. Before alternatives/cross-timeline work, read [boundaries](references/surface-boundaries.md). Content selection first loads `capcut-pc-rough-cut`.
