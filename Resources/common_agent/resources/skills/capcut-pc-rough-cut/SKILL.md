---
name: capcut-pc-rough-cut
version: 2.2.0
description: Plan and execute CapCut PC edits that must discover scene/shot boundaries or decide which source ranges survive or in what order. Use for splitting at scene changes, rough/first cuts, reels, highlights, montages, best takes, chronological or process assemblies, duration shortening, and removal of pauses, filler, retakes, dead air, extra words, repeated actions, or named brief events. Load before capcut-pc-editor. Do not use for fully specified ranges, import-only, captions/BGM-only, effects/layout-only, export, or AI generation.
---

# CapCut PC rough cut

Use `capcut-pc-editor` as the only draft executor. This Skill chooses evidence and the editorial plan; the editor Skill remains authoritative for commands, revisions, handles, warnings, recovery and draft delivery. Load each Skill once. Requires editor 4.80.0 or newer.

Choose evidence for the unresolved editorial decision, not by a scene label or file count. A complete overview locates content and relationships; continuous video answers motion/progression questions; local frames settle uncertain endpoints or detail; timed speech answers meaning. Once the requested content and usable ranges are established, stop discovery and plan from that evidence. Another modality or a refinement token is not a completion checklist. Explicit exhaustive-event coverage and speech protections still apply.

**Named UI events:** verify a focused region contains all controls needed for the requested decision before using it for a complete scan, and reuse that verified region for local refinement. A crop showing only part of a toolbar cannot prove other controls never changed. If a readable scan and refinement leave zero confirmed events in a narrated tutorial/screen recording, use the one-ASR fallback in section 2.C before planning or concluding that no edit is possible; speech only locates candidates, which still need visual confirmation.

**Speech with packaging:** settle source/canvas fit before captions and finishing. Joins created by removing words, fillers or pauses default to no new visual transition; do not blanket-apply crossfades to these cleanup joins. Judge chapter changes, scene changes and B-roll transitions separately, preserving explicitly requested and already-approved transition treatments. This is not a global ban on `finish-plan.transition`; scope chosen transitions and their verification to the relevant joins. Plain cuts use lightweight text/structure verification, not mandatory listening. Requested enhancement/mix/voice changes, a concrete unresolved acoustic risk or an explicit sound-audit request still need a bounded sound check. Use mapped review before requesting `--audio-review`; never substitute an uncut opening or visual sheet for required sound evidence.

## 1. Compile the request before expensive work

Create a short internal objective ledger with one row per user clause:

| Clause | Evidence | Hard gate | Dependency |
| --- | --- | --- | --- |
| content/event/speech selection | visual, event, ASR, or acoustic | requested content survives | selection |
| duration | exact, maximum, range, or none | matching typed duration flag | selection |
| all sources/process steps | indexed sources | `--require-all-sources` | selection |
| order/story | chronology or semantic roles | explicit `order`/`piece_order` | selection |
| pace | chosen shot-duration distribution | `--shot-min`/`--shot-max` when applicable | selection |
| title/music/captions/format | editor readback | matching verify flag | finishing |

Do not invent user constraints on duration, source coverage, order, music, or style. When shortening/highlights are requested without a length, choose survivors by useful content and let their duration follow; do not require the user to supply seconds or pass an invented target-duration flag. Preserve explicit timestamps as immutable constraints.

When packaging is requested, use the first source read to settle known canvas/fit/background choices before selection evidence and `speech-cues`; pure cleanup preserves the existing composition. Preserve the subject instead of cropping merely to fill a ratio. Apply known same-parameter padding together with `background "seg=<selected handles>" --blur 0.75` (editor 5.4.0+); read its item statuses, then use step 5's final verification and `visual_inputs` instead of a separate background-only review. Applying padding before splitting can avoid per-survivor writes, but verify preservation afterward. Keep the evidence → plan → apply interval free of unrelated appearance writes. Finishing discovered later belongs after apply, followed by review of that final state; never reuse invalidated tokens or duplicate audible video for padding.

A duration-only follow-up revises the current edit, not the original uncut source. Preserve the established content selections, story order and unrelated finishing while adjusting available source handles or rate where appropriate. Do not delete the montage and re-import a raw source prefix merely to hit the new seconds. If the target cannot be met while retaining those choices, explain the tradeoff and ask before rebuilding; reuse the existing source evidence rather than restarting discovery.

“Without changing audio” protects original content, order, gain and timing, including embedded video sound. Record its source ranges/audio carriers from the existing readback. Cut-frequency requests may use in-place splits. Add `--preserve-audio` to any keep plan; do not shorten/remove sounding clips to meet a shot-length rule. Picture-only recutting first needs a verified independent audio spine; do not silently mute or rebuild the original. If pace conflicts with audio preservation, preserve audio and clarify/report the unmet clause. An audio track's presence is not preservation proof.

An intro/teaser does not authorize replacing the full programme: preserve it and resolve separate-output versus insertion when ambiguous.

Ask one early question before perception when two materially different edits are reasonable or a required asset/creative direction is missing. Never analyse or edit first and present an option card afterward. If the visible material contradicts the noun in the request, clarify instead of guessing its meaning.

When a user rejects what a selected moment shows or says the selection is too narrow, invalidate that interpretation and revisit the relevant original-source evidence, including omitted material; rearranging the same survivors does not address that feedback.

Partition mixed work by dependency. Failure of ASR, beat detection, or event evidence blocks only the dependent clause. Independently provable exact trims, canvas, titles, timestamped effects, or music must still be applied and reported separately. Do not call the whole request complete.

Use this workflow only when an editorial decision remains. If every target and range is explicit, use the editor Skill directly. “Use all clips in a smooth/professional video” is still selection work: keep a representative usable range from every required source; untouched concatenation is not a rough cut unless explicitly requested.

## 2. Choose exactly one selection route

Choose from the decision itself, not video length. Generic auto-cut/shorten/highlight requests ask for editorial selection, not merely scene detection; use the shot-boundary subroute only when splitting at scene changes is the requested outcome. With supplied material and an editing request, produce the edit or ask the one material clarification, not just acknowledge it. A genuine capability question remains informational. Do not combine planners that answer the same question.

When a generic rough-cut request leaves the material type unknown, use one complete overview to orient. If it shows speech-led material, switch to the speech route and obtain the transcript before further visual analysis. Do not refine every visual-change candidate in talking-head footage: local visual refinement is only for a named visual requirement or an ambiguity that the overview and transcript cannot resolve. Already-known speech needs no confirming overview.

### A. Speech route

For a plain request such as “帮我剪一下口播”, default to conservative speech cleanup: inspect the transcript for clear fillers/false starts/repetition and pauses, preserving meaning, negation and useful emphasis. Select all clear local removals in the same batch, not only uh/um while deferring obvious repeated starts to another turn. Use one semantic-filter plan with `--remove-silence` when such local removals are evidenced; silence-only is for a pause-only request or when transcript review found no justified semantic removal. Do not describe a silence-only edit as filler/retake cleanup. Do not invent a target duration, new voice, music or subtitle track. Clarify only a material ambiguity, not routine measurable choices.

“Polished”, “smooth”, “YouTube” or “packaged” speech does not request crossfades at removed words. Preserve explicitly requested transition treatments, but do not add a whole-track transition selector as generic finishing.

**Reuse the source manuscript.** Call host `generate_asr` on each original source once, or reuse an already-proven matching full-file result. Submit independent missing sources in parallel with unique output names; do not rerun successful sources after one fails. Preserve each original `words.json` unchanged, on its original-file clock even after trimming or speed changes. Do not combine audio or relabel mixed/window ASR merely to create this attachment.

For a **first workspace speech-manuscript product or an explicitly requested new version**, read the editor's `references/transcript-delivery.md`. Prepare `sources.json` from actual original-path → ASR words-path pairs for planning; do not create a `.draft` merely to use `--source-index`. Only after editing and verification, run `capcut-pc-editor --draft shadow:<id> transcript-index --from <sources.json> --out <new.draft> --name <title>` and pass its returned `data.path` directly to delivery. For a new version, add `--source-draft-id <verified-source-native-id>` to that same command; omit it for a first product. The writer includes top-level `source_draft_id` with the complete transcript; delivery `extra_json` alone is insufficient. That file is the complete product envelope, not an intermediate to rewrite as a smaller delivery file; preserve `transcript.sources` and `transcript.source_duration`. The editor fills `{start:0,end:<full-file duration>}` in original-file seconds; do not substitute timeline positions, trimmed lengths or word end times. Main-timeline edits do not trigger workspace delivery; ordinary follow-ups obey the lifecycle below.

Start with audio; do not run broad visual understanding merely to confirm a visible speaker. For multiple sources, write the original-path → words-path map as soon as ASR is available, before planning; reuse an existing map or transcript `.draft` on later turns. Use `speech-plan --source-index <sources.json|product.draft> --intent silence-only` for pauses, or `speech-cues --source-index <sources.json|product.draft>` for semantic decisions. These map each current source range, order, repeated occurrence and constant speed without exporting audio or re-ASR. A single source may keep `--clock source --from <original.words.json>`. Do not combine index input with --from/--for or cache/window flags. Rebuild cue decisions after timeline changes, not the original ASR. Missing sources need only their missing ASR, not whole-track re-recognition. Source evidence describes the original recordings, not a replacement voice or audible mix; explicit timeline windows and unsupported nonlinear/reverse/mixed-audio work retain the timeline audio/cache contract. An empty recogniser result is not proof of silence or permission to invent cuts.

The plain source index is an object such as `{"/abs/source.mp4":"/abs/source.words.json"}`, not a `sources` array. `speech-decisions` always needs `--out /abs/decisions.json`, including when `--remove-file -` reads stdin.

Use one of these subroutes:

- Non-speaking gaps or every pause from timed ASR: `speech-plan --intent silence-only`.
- `speech_plan.no_change` means the current evidence and requested padding leave no edit to apply, not failed recognition. Explain that outcome; do not export/re-ASR unchanged media or relax explicit padding merely to force a cut.
- Acoustically quiet dead air: one `loudness-plan --profile speech-silence --protect-transcript <original-transcript> --audio-cache-key <returned-key>` with the matching timeline-window flags when applicable. The transcript option for this command is `--protect-transcript`, rather than the `--from` used by `speech-plan`. Judge safety from protected speech and the requested intent, not a fixed removal percentage. Loudness does not prove filler, retakes, breaths, speaker identity, repeated ideas, or complete thoughts.
- Local filler, extra-word, false-start/repetition cleanup within a retained thought: word JSON → one `speech-cues` → one removal-selection array via `speech-decisions --remove-file -` (stdin, or an existing file path) → one `speech-plan --intent semantic-filter --compact`. For default cleanup or a combined pause request, add `--remove-silence --padding 100ms --minimum-silence 200ms`; do not run a second planner. Minimum-silence is tested after padding: these values preserve ordinary short pauses and shorten gaps above about 400ms. Explicit pacing preferences override this starting point. Read candidates in context; never globally delete “like”, “you know” or repeated words merely by spelling.
- Breaths: acoustic understanding only proposes candidates. Reuse timed words through `speech-cues`, then validate survivor ranges with `keep-plan --speech-cues <path> --speech-policy preserve`. Never delete recognized words as breath, even if the audio model reports high confidence. ASR gaps are not breath detections: keep uncertain intervals and report the limitation rather than substituting general silence cleanup.
- Condense, keep key ideas, or build a trailer: read timed text once, select complete thoughts, and build a sentence/idea ledger before choosing ranges. Do not pretend a silence plan performs semantic summarisation.

Choose the editing unit before the command. For a general speech rough cut, organise complete thoughts/takes: keep one coherent rendition, preserve useful topic order, and place recorded introductions/conclusions by meaning rather than source position. If the request combines condensation with filler cleanup, select complete thought ranges and local disposable words before writing, then express both in one `keep-plan` survivor plan with the mapped word guard; a section-only edit does not fulfil the cleanup clause. Excluding a take/off-topic section removes its whole interval, including non-speaking pictures. Use the `speech-decisions`/`speech-plan` word path when the thoughts themselves remain, adding `--remove-silence` only when gap cleanup is intended. Do not apply separate planners or repair already-known omissions afterward.

Use SRT to read the content, not as sentence boundaries. Bind chosen starts/ends to the existing words, reading neighbouring cues together so sentence connectors, negation and the complete selected take survive. Remove a disposable multiword filler as a complete phrase (for example both words of “you know”), not one word that leaves an ungrammatical fragment. Before apply, inspect the returned `speech_preview`: opening, ending, largest removed blocks and text across actual joins. Check topic/take preservation, order and repeated prefixes, not only word IDs. For material truncated removals or ambiguous joins, read `detail_path` once instead of repeated TSV lookups. A ready plan proves executable ranges, not editorial correctness. Complete-section deletion/reordering uses a survivor `keep-plan`, including its unspoken intervals; do not delete hundreds of word cues and then repair the remaining silent fragments. This reuses the same transcript, not another ASR or separate model-review call.

For thought/range selection through `keep-plan`, create/reuse the current `speech-cues` manifest and add `--speech-cues <path> --speech-policy boundaries`. This permits whole-word deletion but rejects partial words after frame rounding; it does not prove sentence meaning. Use `data.word_conflicts` to repair all reported endpoints together using neighbouring words; if truncated, read its `diagnostics_path`. Never omit the guard. Bound `speech-plan` already seals this check, so do not rehearse it again.

If a speech preview exposes a whole-section removal or ordering problem, revise the survivor plan **before apply**, preserving already-approved pause/filler cuts. Start from `speech-plan.data.normalized_plan` (or read the ready artifact's `plan` array without modifying that artifact); intersect/reorder those existing parts and validate the new plan with the same word guard. Do not replace computed survivors with broad uncut source ranges: that silently restores pauses and fillers. A misplaced opening/ending needs explicit piece ordering, not deletion of its surrounding topic. Keep one complete take of a repeated topic unless the user requested dropping that topic.

For cue decisions, use `cue_id`, exact `expected_text`, the manifest times, and one of `filler`, `extra_word`, `retake`, `false_start`, `repetition`, `breath`, or `off_topic`. Read meaning from SRT; locate selected words through `cue_view_path` (two headers, then one cue per line), not a full `Read` of the single-line JSON. Commands still take `cue_manifest_path`; a follow-up word deletion first remaps the same original ASR onto the current cut, not old cue IDs or source timestamps. Prefer `--remove-file -` with a quoted heredoc (`<<'DECISIONS'`), so contractions, dollars and backticks stay literal without a separate file-writing tool. Keep an existing file for large/prepared batches. If fields are unclear, query `speech-decisions --schema` once; do not guess `reason`, `fate` or `action`. Pass the returned `decision_path` unchanged via `speech-plan --intent semantic-filter --cue-manifest <cue_manifest_path> --decisions <decision_path>`; the manifest already binds the source index and clock, so do not also pass `--source-index`, `--from` or clock/window flags. Require `cue_binding_verified=true`, `semantic_no_effect=false`, and `apply_ready=true`. If the requested analyser is unavailable, stop that clause honestly.

After reading the SRT once, check `selection_hints` in context and retrieve all selected cues together with neighbouring retained words in one bounded lookup, rather than repeatedly reading overlapping TSV pages or dumping the whole manifest. Hints locate possible fillers/repeated starts, not mandatory deletions; also consider semantic repetitions from the SRT. Narrow oversized output before returning it. Reuse that context to form one removal batch. Account for every candidate as selected for removal or intentionally retained in context; do not lose candidates through a partial TSV lookup. When examples are truncated, use the full cue view before claiming exhaustive cleanup. The planner expands bound removals to actual frame boundaries through wordless space; rounding at an existing segment edge can use the same small whole-word tolerance as the guard. `frame_alignment.review_edges` means neighbouring speech prevented expansion. Do not add a fixed deletion margin or claim these edges are acoustically clean.

Keep the same explicit `--draft shadow:<id>` (and explicit timeline binding when selected) on every cues, decisions, plan, apply and review command. Omitting the target does not continue the previous command's workspace. Recut the existing workspace and remap its original words; do not re-ASR because cuts or constant speed changed.

**Explicit trim plus pause cleanup:** a requested trim is an edit, not a source-transcript window. If a matching full-source transcript already exists, apply only the user-authorised trim with `keep-plan` → `keep-apply`, refresh the current handles/revision, then run one `speech-plan --clock source --from <unchanged-original.words.json> --intent silence-only --compact` on the retained single-source track and apply its returned ready plan once. Keep the same explicit draft on every command. Source-clock input cannot carry `--audio-cache-key`, `--window-from` or `--window-to`. On `input.bad_value` for that combination, correct the route rather than repeat it, invent a cache key, crop/retime the original words, or discard the pause requirement. Multiple sources use the source index instead. A named event at a timestamp is not an instruction to cut away everything after that event; retain all other requested content and remap its source-time anchors after each edit.

If the request is specifically to analyse the audible mix in a timeline window, extract/ASR that actual window and use `--clock timeline` with its returned audio cache key and matching `--window-from/--window-to`. Add `--drop-before-window` or `--drop-after-window` only when the user explicitly wants that side removed. Do not merely relabel a full-source transcript as timeline-window evidence. A ready speech plan goes directly to `keep-apply`; never retype or rehearse it again.

For two-camera or two-source speech, ASR every source before any split. Alternate angles of the same speech share one continuous audio spine; the other source is picture-only cutaway. Complementary speech switches only between complete thoughts. Equal-duration A/B alternation is forbidden. Express interleaving with each item’s `parts` plus global `piece_order`, and verify source count/switches.

### B. Visual montage, best-take, story, or process route

For a chronological/capture-date request, include `--order-by capture-time` in the first inspection below. Treat ordering as an edit to establish, not a property already true of the imported timeline. Other requests omit this option.

Run one complete snapshot:

```bash
capcut-pc-editor rough-cut-inspect --track T0 \
  --out "$PWD/rough-cut-evidence" --name source
```

Inspect every path in `visual_inputs` together in one visual call. Planning sheets use `contact_sheet_mode=content-auto`: deterministic letterbox/pillarbox is removed from the evidence image without changing the draft, while final verification remains a full-canvas view. Each visible top-left label is a timeline clock; `tiles[].tile` preserves the tile number in structured output. Use `tiles[].handle` and `tiles[].clip_at` for refinement; the printed timeline clock is not a clip-relative offset. Use a factual perception question: “Describe the observed content and main activity/result, its distinct phases or states with approximate ranges, relationships across sources and uncertainty. Distinguish useful activity/results from preparation, cleanup, waiting or repetition when present. Do not select an edit, rank survivor ranges, assign a shot count or fit a final duration.” Adapt the question to the actual requested content without suggesting the expected answer. Make the editorial selection yourself afterward; the edit's seconds/shot budget is not a perception target. Do not run `index`, `track`, or `segment` around a successful inspection; obtain a source path only when additional continuous evidence is needed.

Do not request `--emit-candidates` by default for a montage. It detects pixel changes, not the recording's main activity. After the overview, use the evidence route below for the unresolved content decision; do not run another inspection merely to obtain a candidate file. Before `keep-plan`, check that the main activity/result carries the edit, rather than only its setup, repositioning or recovery; one token appearance is not enough when most retained time is supporting action. More cuts or shorter shots do not satisfy that content check.

When explicitly available, `candidate_manifest_path` contains non-exhaustive visual-change hints, not all important actions or editorial choices. Establish the actual main activity/result and its evidence ranges before allocating seconds; quieter or later moments can carry it. The requested content, or the recording's main activity in a generic montage, must survive unless the user requests otherwise. Larger pixel changes, standing up, putting objects away or other supporting gestures cannot replace that content merely because they look more dynamic. An overview may be sufficient for distinct scenes, before/after relationships or clear process states. For causal processes, semantic step order outranks import order. For highlights/best takes, distinguish new information or an actual payoff from waiting, holding and interchangeable repetitions. Useful context/reaction may support the main content, but there is no mandatory phase structure. Only a request to retain every input source, or required process coverage, needs a usable range from every source.

When selection depends on an action happening, its direction, repetition or completion, establish it with continuous video or a readable ordered frame sequence that resolves that decision. This is motion-dependent selection, not every physical scene: scene/state choices and ordering can remain on the overview route. If the global activity/progression of a short self-contained recording remains unclear, prefer one `excerpt --as source <handle>` and one original-video understanding instead of serially probing rendered windows. Once candidates are located, or for long/multiple sources, use relevant windows, not full-file understanding of every source; merge overlapping windows and submit independent windows for the same question together. Include the corresponding existing planning sheet or clear frames when the subject/object needs context. Ask for locally timed, observable changes and uncertainty; do not presuppose an exercise/action name or repetition count, or supply the edit's seconds/shot budget. A reduced timeline preview can obscure the source subject: if it is unreadable or its description contradicts the corresponding frames, resolve only that window using original media or readable local frames, not more similar previews. Stop discovery when the content decision is established, then check only uncertain endpoints.

An overview tile marks an observed state, not its onset. For an unresolved relevant transition between adjacent tiles, inspect the interval between them instead of starting at the later tile. Original-video ranges use the source-file clock and must be mapped through `source_from/source_to`. A rendered excerpt starts at local zero; add its timeline start before mapping to segment-relative parts.

If existing evidence already establishes the action and usable range, proceed to `keep-plan` without adding refinement solely to obtain a token. A concrete unresolved cut point or intervening state justifies one local check, not dense resampling of every known survivor. A few positions can share one `excerpt --as contact-sheet --at "<actual timeline positions>"` call; use `tiles[].timeline_at` and `clip_at` to keep clocks distinct. Use one `rough-cut-refine --windows ... --compact` batch only for the dependent uncertain ranges (editor 5.4.0+). Its tokens still require complete retained-side or deleted-side coverage under section 3: two endpoint samples do not prove the intervening interval, and evidence already attached to a blocked plan cannot be dropped to pass. If words carry the selection decision, use the speech route instead of expanding the visual scan.

For time ordering, `capture_time.field/kind` distinguishes a recorded capture tag from weaker container creation time; `filename_time_hint` is not capture proof. If `chronology.complete`, assign explicit contiguous `order` values to retained items following `chronology.suggested_order`; inspection does not rearrange the draft. Verify the result with `rough-cut-verify --order-by capture-time`, not just duration/source count. Missing or contradictory time evidence needs clarification or an explicitly agreed semantic order; never call import order chronological or ask the visual model to confirm that presupposition. Do not pass this flag to keep-plan or keep-apply.

For “split whenever a new scene/shot appears”, overview spacing is insufficient. Treat a boundary as a brief visible event and scan the complete track at 500ms, then pass `candidate_manifest_path` directly to refinement with 250ms context; do not upload the coarse sheets first. The coarse pass only locates change and the refined sheets provide the one visual review. Split only between a last-old-scene and first-new-scene pair. This sampled route cannot prove scenes shorter than 500ms; do not claim literal frame-complete coverage for a rapid-cut source without a native shot detector.

```bash
capcut-pc-editor rough-cut-inspect --track T0 --sampling-profile event \
  --event-label 'visual shot boundary' --event-duration 500ms \
  --emit-candidates --candidate-first --require-complete-coverage --coverage-page 1 \
  --max-samples 200 --sheet-size 20 --out "$PWD/rough-cut-evidence" --name shots
capcut-pc-editor rough-cut-refine --candidate-file /abs/shots-candidates.json \
  --padding 250ms --sample-interval 250ms \
  --out "$PWD/rough-cut-evidence" --name shots-refine
```

### C. Named brief-event route

Use event sampling only for a bounded visible action/state change such as a goal, ball strike, fall, erase, gesture, or the explicit shot-boundary route above. A whole game, clip, scene, take, or person is a container and uses overview instead. Set `--event-duration` from how long the evidence stays observable, not from how fast the initiating click or gesture is. Use 1–2s when the result persists across samples, including UI/tool selection, pen-colour state, written/erased content, score changes, or completed process steps. Use 250–500ms only when no lasting before/after cue can reveal the event; keep that density local whenever a coarser complete scan can find candidates:

```bash
capcut-pc-editor rough-cut-inspect --track T0 --sampling-profile event \
  --event-label 'goal scored' --event-duration 1s \
  --emit-candidates --out "$PWD/rough-cut-evidence" --name event
```

For all/every/anytime claims, add `--require-complete-coverage --coverage-page 1 --max-samples 200 --sheet-size 20`. This keeps perception sheets near 4×5 while long timelines continue through coverage pages. Inspect each page once, follow `coverage_next_page` to zero, and retain `coverage_evidence_path`. One confirmed event does not resolve other unreadable or uncertain requested signals; enlarge those local regions rather than rechecking the same global candidates. Do not plan from partial coverage or copy opaque tokens.

Give the visual tool one explicit exhaustive-scan contract. Name the requested event and concrete visible cues implied by the request, require comparison of adjacent samples across sheet boundaries, and request a candidate ledger containing `event_id`, `type`, `handle`, `from_tile`, `to_tile`, `from_timeline_at`, `to_timeline_at`, `visible_cue`, `confidence`, and `needs_refine`. It must also return `scanned_sheet_count`, `last_sample`, and `coverage_complete`. Low-confidence evidence enters the refine ledger rather than being discarded. If the relevant subject, UI, or text is unreadable, return `insufficient_resolution` with the affected labels; “no event” is valid only after every supplied sheet is readable and checked.

Do not add ASR to the normal visual path. Evaluate the fallback again after refinement: if a complete readable scan found zero candidates, or every candidate was rejected/unreadable after refine, and this is a narrated tutorial/screen recording whose speaker may announce the requested action, treat that as zero confirmed visual candidates. Reuse an existing timed transcript when present; otherwise extract the authorised source audio once and call the host `generate_asr` tool once. Use matching words only to propose one small batch of refine windows, then require visual confirmation there. ASR never proves a colour, click, erase, score, or other visible event. Do not repeat ASR, and do not use it while any visually confirmed candidate remains.

For an exhaustive event request, derive refinement from the visual tool's event ledger, including small local changes. Use the deterministic candidate file only when it includes those observed candidates; global pixel change does not prove that unlisted UI actions or events are absent. For a matching single inspection result, refine its candidates with context in one call. Overlapping padded windows are merged automatically:

```bash
capcut-pc-editor rough-cut-refine \
  --candidate-file /abs/event-candidates.json --padding 1s \
  --sample-interval 250ms --out "$PWD/rough-cut-evidence" --name refine --compact
```

After a multi-page exhaustive scan, or when semantic review identifies a window that deterministic visual change missed, batch the explicit ambiguous windows into one fallback call. If small UI, text, tools, or hand/object detail is unreadable, add `--focus-rect left,top,right,bottom` using fractions of the original full frame and a smaller `--sheet-size` for the relevant windows. This enlarges evidence from the same cached frames without cropping the draft; retain the full overview for context. Do not interpret this region as proving events elsewhere:

```bash
capcut-pc-editor rough-cut-refine \
  --windows '[{"handle":"seg:a3f29b41","from":"18s","to":"22s"}]' \
  --sample-interval 250ms --out "$PWD/rough-cut-evidence" --name refine
```

Inspect all refine sheets together. `--compact` keeps the full response in `report_path`; read its `data.tiles` only when exact per-tile clock mapping is missing, and pass `plan_evidence_path` directly to planning. Older editors can omit `--compact`. Keep the shortest continuous action envelope containing approach/onset, contact/peak, and immediate recovery. Setup and celebration are excluded unless requested. Prefer the file-backed handoff in section 3; on older builds put the returned token in that plan item as an array, `"evidence":["<token>"]`, never as a string. For highlight extraction it covers the retained event parts; for event removal it covers every excluded event gap while the surrounding parts remain. Require refined events in both cases. If the subject/action is too small to judge in the sheet, do not certify it—request a source-native/local close review or report event evidence unavailable.

### D. Mixed visual + speech route

Collect each required evidence stream before writing, then form one compatible survivor plan. Resolve whether visual rejects may remove required speech and whether speech cuts break required actions. If the requirements conflict, ask before editing. Never trial-apply one branch and undo it after discovering the other branch.

Beat-led requests must preflight that usable beat/music evidence exists before visual analysis. If unavailable, ask for the intended fallback first. Adding music without beat evidence is not beat synchronisation.

## 3. Build one measurable editorial plan

The plan covers every base-track picture segment exactly once:

```json
[
  {"handle":"seg:a3f29b41","parts":"1s-5s","order":2},
  {"handle":"seg:c5d62e30","parts":"0s-3s","order":1},
  {"handle":"seg:b4c51d20","remove":true}
]
```

`parts` are segment-relative. Use unique contiguous `order` values only when output order changes; removed items have no order. Use `piece_order` for cross-source interleaving. Select ranges for what they contribute: a continuous action/thought, a new state, useful context or payoff. For tightening/highlights, a phase label locates content, not a block to keep: select the useful portion within the main activity as well as trimming its lead-in and tail. Omit stretches that add little new information, while preserving a longer continuous span when meaningful progression, suspense, or a complete action/thought depends on that continuity. Let this content budget determine duration before any small arithmetic balancing; do not split or retain every phase to fill seconds. Avoid accidental fragments below one second. The final survivor must fulfil the ending role.

**Refinement coverage has two legal forms.** When refine returns `plan_evidence_path`, pass that path directly to `keep-plan --refinement-evidence-file` with a range-only plan; the CLI attaches the unchanged matching tokens. Do not parse a truncated `.stdout` file or hand-copy opaque token strings. Older builds can use complete inline `plan_evidence` tokens for the same handle and current `evidence_revision`. Either every retained range must be covered by their combined refinement windows (keep inspected events), or every excluded range in the complement over the whole segment must be covered (remove inspected events and keep the surroundings). Cover one complete side; a mixture of partly covered survivors and partly covered deletions is insufficient. Ranges use the segment's playback clock, not raw source or sheet timeline positions. Adjacent/overlapping evidence windows can jointly cover a range; disjoint windows cannot prove the gap between them. Narrowing a selection inside an already-covered window reuses its unchanged token; do not rerender merely to make the token's endpoints equal the selected endpoints.

For illustration only, a 10s segment with refinement covering 2s–4s can use `"parts":"2s-4s"` to keep that event, or `"parts":"0s-2s,4s-10s"` to remove it. `"parts":"0s-1s,4s-10s"` fails: its 1s–4s deletion is not fully covered, and neither is the retained side. These are field-shape fragments: complete each item with its observed handle and unchanged returned `evidence` tokens for the current revision. Use actual durations and ranges, not these illustrative values. On `input.selection_outside_evidence`, inspect the named plan item and obtain only the missing dependent windows or revise the selection from existing evidence. Preserve already-valid coverage; never remove `evidence`, invent tokens, expand a selection to bypass the guard or apply a blocked plan. A draft change requires fresh binding to the current revision. Coverage supports the edit's boundaries; it does not itself prove that the selected content fulfils the request.

**One segment, one plan item.** Every resolved segment handle appears exactly once in the complete `keep-plan` array, including removed segments. Several survivors from the same segment belong in one comma-separated `parts` string, not duplicate objects or an array of ranges. Choose exactly one action: `parts` or `remove:true`. Distinct aliases for the same segment still resolve to a duplicate. Never discard a repeated item without reconciling its intended ranges and evidence.

For illustration, two survivors from one segment use `{"handle":"seg:a3f29b41","parts":"1s-2s,4s-6s"}`. To place another segment between those survivors, use one item per handle with `piece_order`, not two copies of the first handle:

```json
[
  {"handle":"seg:a3f29b41","parts":"1s-2s,4s-6s","piece_order":[1,3]},
  {"handle":"seg:c5d62e30","parts":"0s-2s","piece_order":[2]}
]
```

This is a plan-shape fragment, not a ready executable selection. Replace illustrative handles and ranges with the actual current selection, include every other base-track item, and carry each dependent item's unchanged returned evidence tokens for the current revision. `piece_order` has one position per retained part, assigned in that part's order; all positions across the plan must form one unique contiguous sequence. Do not combine `piece_order` with item-level `order`, or assign either ordering field to a removed item. On a duplicate-handle refusal, reconcile the same segment's non-overlapping ranges into its single `parts` value, preserve all relevant unchanged evidence tokens, and rehearse the corrected complete plan once. Recheck intended source/order/duration before applying its ready plan. This repairs representation; it does not authorize extra removals, new repeated uses, loss of sound or a replay of landed writes.

For a high-paced/fast/energetic request, make pace measurable before planning: choose a context-appropriate target shot range and ensure multiple independent cuts. A single unchanged continuous survivor is not a high-paced edit. Do not apply a universal shot length: sports/actions may use sub-second to 2s beats, social montage often 1–3s, and instructional/process steps may need longer. Record the chosen range and check planned and actual survivor durations. Use matching `--shot-min/--shot-max` in `rough-cut-verify` only when a hard requirement remains unverified under section 5.

Rehearse visual/event plans once:

```bash
capcut-pc-editor keep-plan --plan-file /abs/plan.json \
  [--refinement-evidence-file /abs/refinement-evidence.json] \
  [--target-duration 60s | --maximum-duration 90s | --minimum-duration 55s --maximum-duration 65s] \
  [--auto-balance any] --require-change --compact
```

Use `--auto-balance any` only when a strict requested duration needs a small arithmetic correction. Add `--require-all-sources` only when each input source must contribute, including required process coverage. All matching events does not mean every source must survive; sources with no matching event can be removed. For exhaustive events add:

```bash
--require-event-coverage --coverage-evidence-file /abs/event-coverage-evidence.json \
--require-refined-events
```

These coverage and refinement flags belong only to `keep-plan`. Never pass them to `keep-apply` or `rough-cut-verify`; the sealed ready plan carries the proof forward.

Proceed only when `ok=true`, `data.ready=true`, no blocking warning exists, all segments are classified, output is non-empty, and every typed constraint passes. For ordered work, inspect `output_order`/`output_piece_order`. If not ready, fix only the named blocker. Do not repeat an already-ready plan.

## 4. Apply once, then finish once

Pass the immutable artifact and planning revision without repeating plan flags:

```bash
capcut-pc-editor keep-apply --ready-plan "$READY_PLAN_PATH" --if-revision r...
```

Never convert a ready plan into sequential `keep`, `split`, `remove`, or `move` commands. On `state.keep_apply_partial`, use `--resume <data.completed.resume_file>` once with the partial revision; only fall back to an unchanged legacy token if file creation failed. Never reconstruct the ordered ID list. If resume does not return `order_ready=true`, stop and report partial state; never repair ordered rough cuts with manual moves.

Planning and apply share a 1000-item limit. A capacity rejection is not permission to truncate the plan or select only items with comma-separated parts: single-range head/tail trims and whole-segment removals are also required work. Report the blocker instead of partially executing a different plan.

For a recut that already has finishing, first read `keep-apply.data.preservation`: repair only `lost` handles, and resolve `needs_decision` against the user's intent. Changed joins are not permission to add transitions everywhere; audio tails are not permission to trim unrelated music. Then run the step-5 `rough-cut-verify` readback **before** any finishing repair. Do not infer that `keep-apply` removed every transition. Read `verification.requirements.missing_transition_handles`: these are the clips **before** missing joins; apply the requested treatment only to this explicit `seg=` subset. Empty means no transition write; for `any`, one suitable missing join is enough. Never replace this readback with a whole-track transition rewrite. Read `verification.trailing_segments[].audio_advice` as conditional arithmetic, not permission or automatic BGM correction: modify only audio meant to end with the picture under the user's request, otherwise preserve it and report the tail. Do not rerun selection or rebuild unaffected tracks to fix finishing.

Apply remaining requested titles, B-roll, local audio, transitions, grade and motion in one file-backed finishing submission. Reuse the composition decisions from section 1 instead of reopening them between evidence and planning. Create the plan file before invoking it:

If its field contract is not already in context, read `finish-apply --schema` once before writing the file. `transition` and `grade` are singular objects; `audio` is an array with `db` or `level`. Missing fields such as text outline are not permission to drop a requested style: use its dedicated editor operation for that remainder.

```bash
capcut-pc-editor finish-apply --plan-file /abs/finish-plan.json \
  --if-revision <keep-apply-or-latest-revision>
```

Batch B-roll placements by reusable concepts, normally at most four distinct searches and one repair wave. Materialise each result once, deduplicate resources, mute B-roll video, and never let it cover the speech spine. For catalogue music prefer one `material-download --kind music --like 'description'`; use only its returned persistent resource. Do not claim unavailable beats, captions, music, or transitions.

For captions after a single-source word-level speech cut that retains the original voice, pass the original words JSON directly to one `add-captions --clock source`. The editor owns normalization, batch writing and verification. `caption-plan` is optional preview/debug, not a required round trip. Run `caption-verify` after partial/unknown writes, suspected existing-caption conflicts, later timeline edits, or an explicit audit request; use the original words and correct clock, never stale pre-recut timeline timings. A clean write needs no extra audit. Follow the editor's scope and recovery contract; never replay a partial batch or transcribe unchanged speech again.

If replacing the voice (including translated TTS), replace its timing evidence too: use actual new-audio timestamps, or recognise/align the new voice once if missing. Never attach old-language ASR times to new speech. Follow the editor's voiceover timing/coverage contract: after placement, run one `caption-verify --voiceover '<replacement-audio-selector>'` with the new transcript and caption track; source clock needs an explicit new-audio `--for`. Check declared required speech windows for complete replacements, excluding normal pauses and intentional outros. Clip-span coverage does not prove word alignment; report unresolved gaps rather than hiding them with silence or caption retiming. Translation-only with unchanged voice may preserve its clock.

## 5. Reuse verified results; review only what remains

For a plain speech-only timing cut with unchanged composition, reuse keep-apply's checked readback and run `speech-cues --review` once: its `review.structure`, `review.text` and remaining candidates are the lightweight final check. Do not additionally render a rough-cut-verify sheet or export audio by default. This exception does not cover requested duration, layout, captions, mixing or other finishing checks.

For visual selection-only work (only cuts/trims/reordering in this turn; unchanged presentation, no dependent tracks or finishing), reuse the latest `keep-apply` readback and ready plan. Reconcile actual duration/order/counts, timeline start/continuity and whole-draft span, exposed source ranges and relevant warnings; fill missing facts with one narrow `index`/`track`/affected `segment` read. Base-video duration is not whole-draft span, and `changes` is not a full source snapshot. Once requested checks are covered, finish without another `rough-cut-verify`, render or perception call unless review was explicitly requested. This confirms application, not a fresh visual/sound review. Later edits invalidate this reuse; partial/unknown writes retain the existing recovery contract, not this shortcut.

For other work, unresolved requested checks or concrete anomalies, run one combined gate with only the relevant flags. Reuse the step-4 recut readback when current; after a repair, recheck only the changed requirements. Never suppress warnings or drop plan evidence to avoid a check:

```bash
capcut-pc-editor rough-cut-verify --track T0 \
  [--target-duration 60s --tolerance 500ms | --maximum-duration 90s] \
  --out "$PWD/rough-cut-evidence" --name final \
  [--fill-cover --if-revision r...] \
  [--require-canvas 9:16] [--require-audio] [--require-text] \
  [--require-transitions all] [--shot-min 1s --shot-max 3s] \
  [--require-source-count 8] [--require-source-switches 3]
```

An explicitly vertical reel requires the canvas ratio, not automatic foreground cropping. Preserve the subject and relevant objects/context; choose crop only when it retains them, otherwise fit with background padding, especially for low-resolution wide sources. `--fill-cover` is an explicit filling choice, not a way to clear advisory risks. When using `rough-cut-verify`, require `verification.ready`, `whole_draft_ready`, `draft_target_ok`, `requirements.ready`, and zero trailing segments. Read `visual_risks` in the composition review; `layout_ready` measures deterministic fill, while `layout_required` says whether that fill was requested. Neither proves subject integrity. A narrative promise is not verification.

For speech-only timing edits, the one final `speech-cues --source-index <same sources.json|product.draft> --review` (or single-source `--clock source --from`) checks current structure, opening/ending, joined text and remaining candidates. `structure_ok` is not a semantic or listening pass. Candidates, repeated phrases and frame-edge residues are not mandatory deletions. If the structure and contextual text checks are satisfactory, deliver with that verification scope; do not initiate another perception sweep. Do not re-ASR unchanged sources or call visual understanding on final sheets by default.

Presentation changes in this turn, a concrete visual contradiction or an explicit visual review request need a final-state visual check. Inspect the relevant `visual_inputs` once for subject visibility, crop/bars, blank frames and visible overlays; reuse an already-reviewed matching final state. Isolated midpoints cannot prove motion, rhythm, action completeness or waiting, so do not ask them to rejudge those decisions or use a still pose to overturn confirmed continuous evidence. A concrete contradiction needs evidence of the appropriate modality at that location; repair only the affected scope and recheck it once. Final review is not a new source-ranking or whole-edit rebuilding stage, and sparse samples do not certify unsampled shots.

Speech cleanup with packaging still needs this mapped speech review. Only a named unresolved acoustic question, requested sound audit or sound-changing treatment that requires listening triggers `--review --audio-review`. Numeric rounding warnings alone do not prove audible defects. Prefer its `review.audio_review.command`, centred on a real cut, over an uncut opening sample. Give the listener the join's offset inside the excerpt (`join` minus `from`); a syllable clipped only at the excerpt edge is not a bad-edit finding. Reuse the same bounded window for seam and mix checks, not an extra enhancement pass. Without listening, report structure/text verification only; never claim no clicks, inaudible residue or smooth sound from ASR or captions.

Keep a speech correction local on the current cut. For confirmed residual words, remap the same ASR and select only those current cues; omit `--remove-silence` when pauses elsewhere are already accepted. Do not undo an entire `keep-apply` batch because a listener reports generic noise, rhythm or a missing crossfade. Those opinions do not prove a wanted word was clipped and do not justify restoring a deleted filler. A proven clipped word needs a supported edit to its affected source boundary; if local restoration is unavailable, report that limitation instead of rebuilding the whole cut. `history_steps` may cover separate split and removal operations: one undo is not a full rollback, and repeating undo blindly is not a local repair.

Reconcile all remaining candidates after the final mapped review, not only the first `audio_review` join. Distinguish intentionally retained language, sub-frame residue that is not proven audible, and unresolved full words. Report the count and locations of every unresolved full-word candidate; never claim all fillers were removed while those remain. This is a text/source-range check, not another ASR or a separate listening call per candidate.

For an evidenced result problem found in review, use the existing one bounded correction pass on affected survivors, presentation or seams, preserving already-satisfied content and protected sound. Batch confirmed corrections together, then reread only changed requirements once. Do not turn a local seam comment into a new topic/take deletion: a misplaced introduction/conclusion is an order problem, not proof that the surrounding section is a retake. Resolve that in the content plan before writing; if discovered late and not safely local, report the unresolved plan issue instead of escalating deletions. Do not merely repeat the planned success claim; repair the issue or report it unresolved. Do not start a second broad review or another repair loop to make the checks look clean; if sensory evidence is unavailable, report review as unavailable rather than claiming a pass.

Final review belongs to the draft after the last write. Keep the `evidence_revision` returned with reviewed audio/clip or the rough-cut report; to reuse it at final verification, pass `--review-evidence-revision <value>`. Later edits invalidate earlier review, including gain changes that do not move structural `revision`. Recheck affected requirements only; do not re-ASR unchanged source speech. For protected original audio, compare final source ranges/order/gains with the recorded baseline. Hearing an utterance before the final cut does not prove it survived. An explicit full-preview request needs a full moving pass, not sheets.

On a partial/no-effective-change response, reread only the missing subset before another write; preserve satisfied joins. A repeated full-track write is not recovery.

## 6. Report only proved outcomes

Report verified target/effective/whole-draft duration, source and survivor counts, plan/apply status, order or concept, verification result, visual review status, and every undelivered clause. For readback-only visual edits, name that verification scope and mark visual review as not run; do not claim an unseen rendered result passed. Never claim semantic removal, beat sync, event completeness, music, captions, transitions, layout, or effects unless the matching evidence and final draft prove it.

First workspace product: verify, write `.draft`, then deliver once. Ordinary follow-ups edit the same workspace in place: do not copy, write/rewrite `.draft`, or deliver again. Only the current intent to preserve the result and make another version/alternative creates a distinct workspace; a prior turn's version request does not apply to all later edits. For that new version, preserve the source and write its verified ID as top-level `source_draft_id`; `draft_id` names the new workspace. Main-timeline edits do not trigger this chain. Do not infer a workspace source from matching media or a main-draft ID, or add the field to a first standalone product. Follow the editor's delivery contract for authoritative IDs and explicit failed-delivery retries. New empty workspaces use the editor's first-visual-input canvas rule; continuing/copying a workspace preserves its canvas unless reframing is requested.

For a visual rough-cut workspace product, use the editor's identity-only `.draft` envelope with `type: "clip"`, including its first delivery; `default` is for ordinary editing, not this rough-cut product. The client derives clip details from `draft_id`. Replace the illustrative ID below with the actual workspace native ID:

```json
{"draft_id":"x9k2","name":"Visual rough cut","type":"clip"}
```

Choose the product type from the requested edit, not the evidence or commands used. `transcript` is for editing spoken delivery/content itself, such as talking-head, interview or lecture cleanup/condensation, or an explicitly requested source manuscript. Narrative/scene/action rough cuts remain `clip` even when ASR, `speech-cues` or word-boundary protection supports their selection; dialogue, narration or captions alone do not make them speech-manuscript products. Only the manuscript product uses `transcript-index` from section 2.A. Do not generate `storyboard` or perform extra analysis for Detail; an explicitly specified composed-film workflow retains its `storyboard` contract. Never invent restoration mappings or relabel mixed-audio ASR as source-clock words. Client parsing/display remains subject to adaptation. Editing the open main draft alone does not require a new workspace or delivery envelope.
