# When something fails

Read `error.domain` first. It says who has to act, and that determines whether retrying can possibly help.

```json
{"ok": false, "revision": "r8c41f2", "data": null, "changes": null, "warnings": [],
 "error": {"domain": "input", "code": "input.unit_missing", "field": "--duration",
           "severity": "failed", "recovery": "fix_input",
           "message": "\"1000\" has no unit",
           "hint": "write 1000s, 1000ms, or 1000us"}}
```

`code` is a stable string, safe to branch on. `hint` usually contains the fix. `cause` appears when the failure came from the client and quotes its own wording.

## Successful commands can still require recovery

### Blocking warning catalogue

These arrive marked `"severity":"blocking"`: `add.undressed`, `add_draft.committed_warning`, `algorithm.partial_tracking`, `algorithm.pending`, `algorithm.status_unavailable`, `animate.replace_partial`, `animate.replace_unverified`, `animation.batch_stopped`, `background.readback_mismatch`, `batch.stopped`, `caption_plan.structural`, `caption_template.readback_mismatch`, `caption_verify.incomplete`, `caption_verify.voiceover_incomplete`, `captions.batch_incomplete`, `captions.batch_mismatch`, `captions.batch_structure`, `captions.batch_unverified`, `captions.existing_conflict`, `captions.position_failed`, `captions.style_failed`, `captions.wrap_failed`, `compound.outcome_unexpected`, `filter.readback_mismatch`, `finish_apply.partial`, `frame.blank`, `isolate_voice.readback_mismatch`, `keep_apply.captions_incomplete`, `keep_apply.duration_mismatch`, `keep_apply.preservation_review`, `keep_plan.balance_unavailable`, `keep_plan.duration_mismatch`, `keep_plan.empty_output`, `keep_plan.event_coverage_missing`, `keep_plan.incomplete`, `keep_plan.no_change`, `keep_plan.refined_event_evidence_missing`, `keep_plan.source_coverage_incomplete`, `loudness_plan.no_audible_content`, `mask.readback_mismatch`, `materials.unreviewed_match`, `recognize.lyrics_type_unverified`, `remove.collateral`, `resource.unreadable`, `rough_cut.draft_duration_mismatch`, `rough_cut.event_coverage_incomplete`, `rough_cut.layout_open`, `rough_cut.requirements_unmet`, `rough_cut.trailing_segments`, `rough_cut.verify_partial`, `settings.verification_failed`, `speech_plan.incomplete`, `speech_plan.no_speech`, `speech_plan.semantic_no_effect`, `speech_plan.unbound_semantic_decisions`, `text.batch_stopped`, `text.clipped`, `text.not_written`, `verify.skipped`, `write.unverifiable`, `workspace.canvas_defaulted`, `workspace.canvas_mismatch`, `workspace.canvas_unset`, `workspace.canvas_unverified`. Resolve the named condition or disclose it before reporting completion; never blindly replay a partial write.

For `voice-enhance`, `algorithm.pending` blocks claiming completion: query the returned task IDs, not the write command. `algorithm.partial_tracking` means only listed targets have tasks; untracked targets remain unverified. A wait timeout leaves computation running; `algorithm.status_unavailable` retains the task query for later reconciliation. Failed/canceled/preempted tasks and unverified writeback must not be described as Done. On hosts without task support, `write.unverifiable` remains blocking: accepted settings do not prove computation or verified disablement. Never repeat submitted items or invent a task ID. Other commands retain their existing warning severity.

`settings.verification_failed` means a ratio write was accepted but the returned canvas geometry did not match the request. Keep the confirmed changes, disclose the mismatch and inspect the same target; do not retry or claim the setting was rolled back. `capability.settings_unavailable` rejects an unsupported settings request as a whole before native work. It is not a hint to use raw commands, direct file edits or another transport. See [settings](settings.md).

For project color, `state.settings_unverified` or `state.settings_readback_mismatch` means the native receipt or full-project verification did not establish success. Retain `write_outcome`, `native_receipt`, `failure_stage` and any `verified_timelines`; `changes` alone describes only the bound timeline. A confirmed native write followed by failed readback must not be submitted again. `transport.outcome_unknown` retains the same no-replay boundary. Neither a failure nor an unchanged bound structural revision proves that sibling timelines were untouched or rolled back.

`materials.commercial_unverified` means candidates with unknown commercial tags were excluded; `materials.commercial_no_match` means the inspected bounded set has no explicit positive tag. Neither proves the whole catalogue has no matching assets. Premium tags are not current-account entitlement checks.

`materials.metadata_incomplete` means optional catalogue metadata is missing, conflicting or could not be confirmed within the lookup budget. Present the returned candidates with unknown fields unchanged. Do not parse native metadata or repeat the search just to fill those fields; account access remains unknown. A real authorization/transport refusal is a structured error, not this warning.

`beat.readback_incomplete` means native accepted the marker edit, but the full before/after marker state cannot be observed. Inspect the same target, do not claim complete verification, and do not repeat the write merely because the structural revision is unchanged. See [stored marker readback](beat-markers.md#guards-and-verification).

Before the first HDR visual is added to an empty draft, the glue layer silently attempts a matching colour-space configuration. This setup is advisory: rejection, timeout, unknown outcome, missing metadata and unreadable/different readback are all discarded, and the media add continues without a user-facing warning, SDR conversion or confirmation. `rough_cut.capture_time_unavailable` means source capture time could not be established: do not claim chronological sorting or substitute a filename order without agreement.

`recognize.lyrics_type_unverified` means text was added but its native lyrics type could not be confirmed. Inspect the result; do not repeat recognition or call ordinary subtitles lyrics. `algorithm.review_required` means native acceptance still needs the task/product evidence and the relevant visual or audio check; an unchanged structural revision does not justify replay. `speech_plan.no_change` means the validated plan preserves the current timeline under the requested padding/minimum-silence settings: reuse the transcript and explain the no-op, without re-running ASR or reducing the user's padding to force a cut.

`verify.skipped` is blocking when an accepted write cannot be verified because its frame target, session, revision, authorization or transport became invalid, including `capability.timeline_frame_target_unverified` in `add`/`sticker`/`text-template`/`restyle --verify`. Preserve the accepted changes and do not repeat the write or switch routes. The same failures before submission stop the write instead. Other render/identical-image skip conditions retain their existing advisory severity; inspect the returned severity. See [target-bound frames](workspace-targets.md#cold-timelines) for supported clients and recovery boundaries.

`materials.unreviewed_match` is blocking until the returned fuzzy hit is checked against the requested song/sound or mood; successful decoding does not prove identity. `caption_template.readback_mismatch` means a template write did not preserve readable words, timing, track, requested resource or segment membership. Inspect `changes`, stop the remaining batch, and do not recreate or replay already converted subtitles.

New typed commands retain their specific outcome boundaries: `add_draft.committed_warning` means the native insertion committed—do not insert again; `transport.add_draft_outcome_unknown` requires inspecting the target before retry. `state.mask_readback_mismatch` / `mask.readback_mismatch` and `state.animation_readback_mismatch` stop completion or the remaining batch. `audio.normalization_review` requires checking the resulting mix, not replaying normalization. `export` now refuses with `policy.elsewhere / abort`; it starts no job and creates no staging file. Follow the corresponding [insertion](add-draft.md), [mask](mask.md), [animation](base-techniques.md#replace-an-existing-animation), [normalization](base-techniques.md#normalize-loudness) or [review-only rendering](evidence.md#finished-video-export) contract.

Warnings describe how an `ok:true` result differs from the request. Read each message first; it carries handles, offsets, casualties or effective values that no static catalogue can supply. Grouped by the decision they require:

- **State moved or extra work happened**: `remove.collateral`, `remove.rippled`, `add.stacked`, `write.segments_relocated`, `write.track_created`, `track.adjusted`, `time.adjusted`, `layout.adjusted`, `keep.parts_merged`, `keep.gap_left`, `speed.duration_changed`, `canvas.reframed`, `canvas.layout_risks`, `canvas.overlays_need_check`, `scale.recentre_needed`, `keep_apply.duration_mismatch`, `keep_apply.reordered`, `transition.no_join`, `excerpt.window_capped`, `rough_cut.layout_preexisting`.
- **Requested content is absent, incomplete or structurally unsafe**: `add.undressed`, `text.not_written`, `text.altered`, `text.clipped`, `text.wrap_failed`, `text.under_platform_ui`, `caption_plan.structural`, `captions.batch_structure`, `captions.outside_cut`, `layout.offscreen`, `layout.covers_canvas`, `layout.pixels_differ`, `filter.readback_mismatch`, `crop.not_zoomed`, `frame.blank`, `resource.unreadable`. `caption_plan.readability` and `captions.readability` are non-blocking presentation advice; preserve speech timing. Plain-text `text.unreadable` only estimates reading speed: titles/cards have no subtitle 7s ceiling or raw-string line-width limit. Preserve supplied copy, using more time or sequential placement when needed; never delete/recreate or shorten text just to silence advisory warnings. `text.overlap_risk` names concurrent same-anchor text, not a forced collision verdict; distinguish replacement, sequence and intentional overlays.
- **Draft reads cannot confirm the write**: `write.unverifiable`, `write.no_effect`, `verify.skipped`, `duplicate.not_found`. Follow the one bounded verification returned by the command; never repeat the write merely because the revision or attributes stayed unchanged.
- **Workspace/transport state needed repair**: `transport.client_noise`, `workspace.canvas_unset`, `workspace.stale`, `workspace.copy_left`, `workspace.directory_left`, `workspace.listing_unreadable`, `workspace.uuid_unreadable`, `workspace.client_listing_incomplete`. Native deletion failures preserve the directory: do not turn an uncertain lifecycle result into local recursive removal. Successful deletion can still leave metadata on affected builds; do not reuse the reference.
- **A read or rehearsal is incomplete**: `excerpt.no_source`, `materials.none`, `frame.outside_workspace`, `dry_run.unavailable`, `dry_run.client_may_differ`, `keep_plan.incomplete`, `keep_plan.duration_mismatch`, `keep_plan.balance_unavailable`, `keep_plan.event_coverage_missing`, `keep_plan.no_change`, `keep_plan.source_coverage_incomplete`, `rough_cut.layout_open`, `rough_cut.event_coverage_incomplete`, `rough_cut.requirements_unmet`.
- **The final draft extends beyond or differs from the requested picture cut**: `rough_cut.draft_duration_mismatch` and `rough_cut.trailing_segments`. Read the named tails and conditional `audio_advice`; change only picture-bound audio authorised by the request, otherwise preserve it and report the remaining tail. Missing required transitions name the preceding clips in `requirements.missing_transition_handles`; repair only that subset.
- **A multi-operation finishing submission stopped part-way**: `finish_apply.partial`. Earlier operations may already be present; inspect `data.operations` and `changes`, then submit only the missing remainder. `text.batch_stopped` may leave mapped temporary text or unfinished styles; `animation.batch_stopped` retains confirmed target handles. Repair the existing items rather than falling back to per-item adds or replaying the whole batch.
- **Rough-cut verification stopped after automatic layout writes**: `rough_cut.verify_partial`. `--fill-cover` already changed the named handles; use the returned revision, `changes`, and `data.layout_changes`, then rerun only the failed verification/evidence step instead of replaying the write.
- **A selector stopped part-way**: `batch.stopped`. Earlier matches may already be written; inspect `changes` and unattempted handles rather than replaying the full selector. `enhance` has per-target `succeeded`, `failed`, or `not_attempted`; `voice-enhance` uses `submitted`/`disable_submitted` instead of algorithm success, and preserves `outcome_unknown` separately.
- **The captions were written and a shared follow-up was not**: `captions.style_failed`, `captions.position_failed`, `captions.wrap_failed`, `captions.batch_incomplete`, `captions.batch_mismatch` and `captions.batch_unverified`. All blocking, and all one shape: `add-captions` created the lines, and then either the single patch that styles, moves or wraps them together failed, or the read-back that checks each landed as planned could not be completed. **Repair the created handles; never repeat the file** — repeating it leaves a second copy of every line. The first three name which shared patch failed. `batch_incomplete` gives how many segments arrived against how many were asked for; `batch_mismatch` provides `data.caption_verification` for text/timing mismatches or handle/field details for presentation mismatches; `batch_unverified` means the captions exist but could not be read back, so read the caption track before reporting completion.
- **Verification/planning found no safe deliverable**: `caption_verify.incomplete` means the expected caption table does not match the track; `loudness_plan.no_audible_content` means every measured moment is below the requested threshold. Both are blocking: fix the evidence or ask before applying a destructive follow-up.
- **New captions conflict with existing text**: `state.caption_conflict` refuses before any write; blocking `captions.existing_conflict` means native placement landed but conflicts remain. Inspect `data.conflicts`; identical text/time is a duplicate candidate, not proof that a title may be deleted. Audit the caption track with the original transcript and correct clock, then repair only missing/wrong cues. Never replay the whole batch. Unrelated titles on other tracks and non-overlapping existing captions are not conflicts.
- **A plan does not yet meet what was asked** — all blocking, and all about the plan rather than the draft, so the fix is the plan and never a retry: `keep_plan.no_change` (every segment, range and output position is what it already was, so applying this changes nothing), `keep_plan.source_coverage_incomplete` (`--require-all-sources` was asked for and some imported source has no surviving segment — the named sources are the ones to give a part to), `caption_plan.structural` (normalization would still lose/duplicate text, overlap, cross a picture cut, exceed programme end, create non-positive time or exceed the two-line layout; report it rather than manually moving captions), `rough_cut.trailing_segments` (audio or overlay runs past the base picture ending; use the conditional tail guidance above) and `rough_cut.draft_duration_mismatch` (the whole draft is not the requested length — compare `requested` with `effective`) and `keep_plan.refined_event_evidence_missing` (kept event segments carry profile evidence but no candidate-window evidence from `rough-cut-refine`, so onset/contact/recovery boundaries cannot be claimed — refine those segments or narrow the claim; `keep_plan.event_coverage_missing` is the weaker case, where the profile evidence itself is absent).

- **Animation/background postconditions failed**: `animate.replace_partial`, `animate.replace_unverified`, `background.readback_mismatch` are blocking. Inspect the actual affected properties; never replay successful members blindly.
- **Other evidence needs review**: `caption_verify.voiceover_incomplete` reports voiceover coverage failure; `captions.binding_unavailable` means written captions lack persisted timing bindings; `keep_apply.preservation_review` requests review of retained transitions/overlays. These do not authorize deleting/rebuilding unrelated content.

- **A workspace canvas is not confirmed**: blocking `workspace.canvas_defaulted`, `workspace.canvas_mismatch` and `workspace.canvas_unverified` require inspecting and correcting the same workspace before adding media. Compare requested and actual canvas values; an unreadable canvas is not proof that creation failed. Never create a replacement workspace merely to retry verification.
- **A template replacement stopped part-way**: `text_template.track_move_failed` and `caption_template.track_move_failed` mean the new template could not be moved to the original track and the old segment was preserved. `text_template.cleanup_failed` and `caption_template.cleanup_failed` mean the new template was added but removing the old segment failed; both may remain. Inspect the returned handles and repair only the incomplete step instead of replaying replacement.
- **A cross-timeline transfer may have partially applied**: `timeline.transfer_partial` accompanies failure with source and destination readback. Inspect both timelines before recovery; do not replay the copy or move blindly.

## `input` — the arguments are wrong

Fix them and retry. Nothing was sent to the client for most of these; the check happens here.

| code | Meaning |
| --- | --- |
| `input.bad_time` | A time value has no unit, or is zero or negative where it cannot be. |
| `input.missing_option` | A required argument is absent. |
| `input.option_required` | The client calls this optional, but omitting it makes the command ruinously expensive. See `--timestamp` on extract-frames below. |
| `input.above_ceiling` | The value exceeds a limit this skill enforces. See `undo` below. |
| `input.bad_selector` | The selector expression does not parse. |
| `input.no_fields_given` | The command needs at least one value to change and got only a target. |
| `input.value_breaks_expression` | A semicolon or quote broke the expression the client builds internally. |
| `input.resource_unusable` | The resource is missing, unreadable, a directory, or the client completed its media probe without usable metadata. An add rejected at this preflight has not submitted an import; check format/readability/client support, not another transport. |
| `input.output_unwritable` | `--out` names a directory that cannot be created. |
| `input.track_is_packed` | A same-slot `move --start` would leave a gap on the packed base picture track; an explicit same-track `--track` does not avoid it. See below. |
| `input.selector_too_broad` | A predicate would empty a picture layer. The refusal hands back the explicit `seg=` list. |
| `input.not_batchable` | A selector was given to a command that changes one segment per call. The hint names the ones that do take a selector. |
| `input.caption_structure` | A subtitle file cannot be written as it stands: the message names every structural problem found — lines that overlap once placed, text that normalization would lose or duplicate, a cue crossing a picture cut, one running past the programme, non-positive time, or a layout no two lines can hold. Fix the named problem or hand over word-timed JSON; do not move captions for readability. |
| `input.rejected` | The client rejected the arguments. |

### `input.track_is_packed`

A packed base picture track cannot hold a gap. Sliding a clip later within its own slot, or sliding the last clip beyond the end, does not change its order: the client can leave it at the old start and report `move postcondition failed: target start not changed`. The glue refuses this known case before a native move, whether `--track` is omitted or names the current track. Do not retry it unchanged.

For insertion, split only when the insertion point is inside a clip, then add directly at that boundary on the base track; check the inserted interval and `changes.relocated` for the shifted tail. Do not pre-move the tail to reserve space or lift it onto an overlay merely to suppress the error.

Reordering across neighbours, real cross-track moves and already-gapped tracks are left to the client; this guard does not promise their exact final placement. Overlay picture, text, sticker and audio tracks can hold gaps. Read back actual starts and tracks after a move, rather than reporting all picture moves as unavailable.

### `input.no_fields_given`

The client reports this as `gen_patch --update has no registered handler for field(s)`, which reads like a missing implementation and is not. Commands such as `draft video volume` mark every value option optional, so calling one with just a target passes argument checking, reaches the engine, and finds nothing to do. The command works; it needs a value.

```bash
volume seg:a3f29b41                 # input.nothing_to_do — no value given
volume seg:a3f29b41 --level 0.5     # fine
```

Do not conclude the capability is unavailable.

## `state` — the draft is not as assumed

Read again, then decide. Do not retry unchanged.

| code | Meaning |
| --- | --- |
| `state.target_missing` | The segment is gone, or the handle matches nothing. |
| `state.no_match` | The selector matched nothing. |
| `state.revision_mismatch` | The draft changed since the revision passed as `--if-revision`. |
| `state.draft_not_found` | The draft identifier does not address anything. |
| `state.draft_unreadable` | The client reported success and returned no draft. |
| `state.nothing_to_render` | Nothing is on the timeline where you asked to look — an empty draft, or a moment past the end. No argument fixes it; put something there first. |
| `state.track_missing` | No track goes by that name. Read the index for the names that exist. |
| `state.no_canvas` | The draft reports no canvas size, so there is nothing to measure against. |
| `state.no_length` | The segment has no duration, so there is nothing to animate across. |
| `state.source_unknown` | The draft reports no media file for that segment, so times on the file's clock cannot be placed. Pass `--clock timeline` if yours are timeline positions. |
| `state.caption_conflict` | Existing text duplicates the requested caption timing/content, or overlaps on the explicitly targeted track. Nothing was written; inspect `data.conflicts` before deciding how to recover. |
| `state.shadow_not_found` | No workspace is registered under that reference. |
| `state.shadow_stale` | The workspace is registered and its draft directory is gone. |

### `state.revision_mismatch`

Someone edited the draft between the read and the write. This is the intended outcome, not a fault: the alternative is landing the edit on whatever now occupies that position. Read again and decide whether the intent still holds.

### `state.draft_not_found`

A draft has two identifiers that look identical, and only one addresses it. The one inside `data` does not. Omit `--draft` entirely and act on the draft the user has open.

### `state.shadow_not_found` and `state.shadow_stale`

Both are about an agent workspace and they are kept apart because the next move is opposite. `not_found` means the reference is wrong — `workspace list` says what exists. `stale` means the registry has it and the draft is gone, which does not come back: make another workspace and rebuild it.

Neither of them is a reason to drop `--draft` and continue on the user's draft. That is the one recovery that turns a failed command into an edit the user can see.

## `capability` — this client cannot do it

Stop. Retrying and rephrasing both fail.

| code | Meaning |
| --- | --- |
| `capability.catalogue_unavailable` | This application session cannot fetch catalogue material at all, on any draft. |
| `capability.not_available` | The client's own gate refuses it in this mode. |
| `capability.not_implemented` | The command is published with nothing behind it. |
| `capability.not_in_workspace` | The same, met first on a workspace draft. |
| `capability.not_yet` | The application does this and this layer cannot drive it yet. |

### An application older than this Skill

Two halves can be out of date independently, and they fail differently, so the symptom names the half.

| Symptom | Which half | What it means |
| --- | --- | --- |
| `grade`, `beauty` or `cutout` fails on a missing built-in or product default resource | The application | Older than 9.6.0, where all three were connected in the application itself |
| an unavailable host authentication adapter | The application | Same |
| every catalogue id answers `capability.catalogue_unavailable` or `capability.not_in_workspace` | The runtime package | Older than the 2026-09-05 stamp, which is where the application began supplying the material downloader for these sessions |
| `beats` or `isolate-voice` fails asking for an upload token | The runtime package | Same: the network adapter arrived in that package |

Both answers are final for the session. Say which half is behind and stop; there is no argument, draft or spelling that gets around either.

### `capability.catalogue_unavailable` and `capability.not_in_workspace`

Catalogue material — `filter`, `effect`, `transition`, `sticker`, `text-template`, `animate --preset` — could not be fetched. The two codes are one condition met from two directions: the first on the user's own draft, the second on a workspace draft. Neither is a property of the draft, the command or the arguments.

**On the runtime package this Skill expects, neither should appear**, and both were measured working on both kinds of draft on 2026-09-07. Where one does appear the package is older: the application injects the material downloader only when it runs the client as its own process, otherwise leaving it to the host, and older hosts registered it as a side effect of opening their own agent panel — so an application nobody had opened it in had no downloader at all.

Everything that does not come from the catalogue is unaffected: local media, text, captions, speed, volume, fades, opacity, crop, scale, rotation, keyframe animation, cutout, stabilisation and every kind of evidence. So build what can be built, and tell the user plainly that the looks could not be applied — do not retry, do not reword the request, and do not move the work to another draft, because no draft escapes it.

### `capability.not_implemented`

The client answers `No handler found`, adding arguments will not help, and the feature is not built yet.

The list that used to be here has emptied. Re-measured 2026-09-07 against the 2026-09-05 runtime package, all six of `denoise`, `loudness-normalize`, `material-understand`, `subtitle-keywords`, `video-stabilize` and `ai-frame-interpolation` have handlers: four answer, `ai-frame-interpolation` asks for `--fps`, and `material-understand` fails further along, at an upload token its host does not supply. So treat this code as a claim to check rather than a known set, and read the client's own sentence.

This is a different message from `has no registered handler for field(s)`, which is an input problem. The wording is nearly identical and the causes are opposite.

### Multiple timelines and expired bindings

Use `timelines` for a metadata-only catalog. Cold catalogs omit nativeSessionId, TID and history revision. Use `--timeline UUID <command>` to prepare a target on demand, or `timeline-prepare UUID` to obtain a runtime binding. Optional `--native-session SESSION` pins that runtime; `--native-revision REV` also requires the session assertion. On an expired assertion, reconsider the operation using a fresh catalog; never silently drop the original guard. `timeline_prepare_failed` / `timeline_prepare_timeout` require checking target state before retrying; a timeout does not prove initialization never happened. `timeline_catalog_unavailable` means metadata could not be read without opening the draft; do not fall back to creating or opening the user's default project.

`timeline-create` creates an unfocused workspace timeline. `timeline-copy` and `timeline-move` operate within the same project and read back both sides. A partial/unknown result must not be automatically replayed. Native revisions are per-timeline history/timecode preconditions; the catalog's catalogRevision is not a write guard. Neither the structural `--if-revision` check nor the native preflight claims atomic CAS across concurrent UI edits or two timelines.

## `policy` — this skill withholds it

| code | Meaning |
| --- | --- |
| `policy.withheld` | Belongs elsewhere. Not coming back. |
| `policy.not_adapted` | The client is expected to support it and does not yet. |

Do not look for a way around a `policy.withheld` refusal; no other command here performs the operation. Report where the capability belongs.

`policy.not_adapted` is temporary and covers the remaining unverified capabilities. `text-add-tone` fails inside the application's speech synthesis, which answers without a task id or token. Native `recognize-captions` and `freeze` was revalidated on the 2026-09-09 runtime and is no longer gated.

`sound-separation` and `music-beats` were on this list until that same package registered the network adapter they were missing, and both now work; they are `isolate-voice` and `beats`. Tell the user a capability here is being worked on, not that it is missing.

`quality-enhance` is implemented as `enhance`, including selector batches. Current-client success has been measured; older builds can fail at upload/download. If `capability.quality_enhance_unavailable` is returned, stop and preserve successful batch items rather than retrying the whole selection.

`recognize-captions` waits for native completion and protects existing text by default. `state.captions_present` requires inspecting existing content; use --replace only for an explicitly authorised replacement. Native creation counts are derived from readback.

Run `capabilities` for the current lists.

## `runtime` — execution failed

Use `error.recovery`, not the domain alone. `retry` permits a bounded retry; `fix_input` and `abort` prohibit unchanged retries. Inspect uncertain writes before any resubmission.


## `transport` — the channel failed

**Establish that the host is idle, then read the same target before deciding on recovery.** The command may already have been applied or may still complete. Silence on stdout is not proof that it never started.

| code | Meaning |
| --- | --- |
| `transport.unreachable` | No channel. Is the desktop client running? |
| `transport.outcome_unknown` | Delivery became possible but no authoritative result arrived. Do not replay or switch transports. |
| `transport.truncated` | The client cut its response short; the result is incomplete. |
| `transport.rejected` | The client refused the request before running it. |
| `transport.unparseable` | The reply was not an envelope. |

A long-running command blocks every other command on the channel, reads included, because the client serialises everything through one queue. A read that seems to hang is usually waiting behind a write. Trim source media before running algorithms.

In `auto`, ordinary argv commands—including voice enhancement, stabilization, quality enhancement and AI matting—prefer the installed application's authenticated IPC launcher. The bundled client carries its own IPC authentication; long duration does not select direct socket anymore. Only a proven client launch failure permits fallback. An authorization rejection, a slow response or an unknown outcome never permits a replay or transport switch. Explicit socket and the existing typed-control route retain their separate compatibility limits; this change does not add token handling or a new typed protocol.

For `outcome_unknown`, this CLI invocation stops further native requests, including nested batch/reorder recovery. The response does not claim a current revision; `last_observed_revision` and confirmed-prefix counts describe earlier observations only. It does not issue an automatic resume token. Reconcile in a fresh invocation after quiescence; do not undo, remove or recreate content based solely on an uncertain error. Only a proven pre-delivery launch failure permits automatic transport fallback.

The same recovery applies when native acknowledged a write but its post-write draft read failed: `submission_state=acknowledged`, `postcondition=unverified` and `cause_code` preserve that distinction. It is not proof that the write failed. The current revision is empty; keep the last observed revision only as historical evidence and never resubmit automatically.

## Two guards worth knowing about

**`--timestamp` on `extract-frames`.** A moment is the scope. `--seg-id` used to be: without it the old client rendered one composited frame for every segment. On 9.5.0 that option is the one that makes the command return no frame, and a timestamp alone renders the composite. The requirement moved with the working shape.

**`--steps` on undo and redo, capped at one — and `--if-revision` required.** Asking for more steps than the history holds does not fail cleanly: the client rewinds everything it can, empties the draft, and only then reports that there was nothing left to undo. Measured on a 14-segment draft, `undo --steps 999` returned an error with the draft at zero segments, and repeated redo recovered only 9 of the 14. The cap alone turned out not to be enough: fifty capped steps in a shell loop are still fifty blind steps, and a traced session took them, straight through the user's own edits. So each step now demands a revision, which only a fresh read hands out — a bare `undo` is refused with `input.missing_option`, and a stale revision stops the loop with `state.revision_mismatch` the moment the draft is not what the last look saw.

## Warnings are not decoration

A command can succeed and still not do what was asked.

| Warning | What to do |
| --- | --- |
| `write.no_effect` | No difference was detected by this read surface; not proof that an unobservable edit failed. Check command-specific readback before any retry. Verified video-animation no-ops return ready=true without this warning. |
| `write.track_created` | A track was created and cannot be deleted through this tool. Mention it. |
| `write.segments_relocated` | Other segments moved. Check `changes.relocated`; undo may not move them back. |
| `text.altered` | The stored text differs from what was sent. Compare `requested` with `effective`. |
| `evidence.cache_unavailable` | The read or render succeeded, but this evidence could not be recorded for reuse. Continue with the returned artifact; expect a later identical request to run again. |
| `evidence.cache_fallback` | The evidence was recorded, but the working directory could not hold the cache so it went to a temporary directory. Use the returned path; expect the operating system to clear it eventually. |
| `frame.batch_fallback` | The bounded range renderer was unavailable, so the frames came from individual timestamps instead. The frames are complete and the message carries the client's reason; this is not something to retry. |
| `keep_plan.artifact_unavailable` | The plan is valid and its immutable apply artifact is not where it belongs. Read `ready_plan_path`: present means it went to the fallback cache and can still be passed to `keep-apply`; absent means nothing was stored, so apply through `normalized_plan_json`. |
| `speech_plan.artifact_unavailable` | The same for `speech-plan`, which also reports `apply_ready:false` when nothing could be stored. Plan again rather than retyping `normalized_plan_json` by hand. |
| `speech_plan.incomplete` | The ASR/VAD windows do not cover the authorised requested window. Blocking: analyse the missing cached audio before applying that cut. |
| `speech_plan.no_speech` | Nothing safe survived the analysis. Blocking: do not remove the whole picture track on this evidence. |
| `speech_plan.unknown_kept` | Uncertain intervals were deliberately kept. Review them only if the user's request requires a stronger claim. |
| `speech_plan.frame_boundary_review` | A bound removal could not expand to a frame boundary without trimming neighbouring speech, so that edge stayed unchanged. After apply use the mapped `speech-cues --review` and its bounded `audio_review`; do not infer clean sound from missing caption text or widen every cut. This is not permission to delete a neighbouring word. |
| `speech_plan.semantic_no_effect` | Blocking, and the one that matters most in a semantic filter: the named cues were accepted and remove no picture — the words sit in a stretch that was going anyway, or in none at all. Do not apply, and do not report the semantic edit as done. The cue ids in the message are where to look. |
| `speech_plan.unbound_semantic_decisions` | Blocking: `--intent semantic-filter` was given decisions that are not bound to an immutable cue manifest, so nothing ties a chosen word to the audio it was chosen from. Build `speech-cues` and a decisions/v2 file. The legacy flag exists, but using it is not the safe path and must not be described as one. |
| `speech_plan.unbound_semantic_compatibility` | Not blocking: the legacy unbound form was explicitly allowed and the plan proceeded on it. The plan is usable; the caller is the thing to fix. Migrate it to `speech-cues` plus decisions/v2. |
| `keep_plan.empty_output` | Blocking: the complete plan removes every base-track picture segment, which is a cleared draft rather than a cut. Keep at least one stretch with a positive duration, or say plainly that clearing the draft is what was asked and use the command for it. |
| `speech_plan.boundary_clamped` | One or more timed interval edges drifted no more than `--boundary-tolerance` beyond the cached audio window and were clamped. Continue with the returned plan; do not edit the transcript or rerun ASR for frame rounding. |
| `loudness_plan.speech_protected` | One or more quiet intervals overlap timed ASR cues and were kept. This is the expected speech-safety guard, not a reason to retry at a louder threshold. |
| `batch.stopped` | One CLI batch partially wrote and then stopped. Read `changes`, the warning's unattempted handles, and per-target `enhance` items when present; never repeat the whole selection. |
| `rough_cut.verify_partial` | `--fill-cover` wrote before verification/evidence failed. Blocking: recover from the returned revision and delta; do not replay the whole command. |

## Permanent resource-pool failures

`runtime.material_cache_permission_denied` means the client could not create its material cache because the filesystem denied permission. Preserve the original error and ask the host to restore its authorized cache access; do not repeat the download or change user-directory permissions automatically.

`runtime.material_request_invalid` means the native resource request was rejected with the measured resource-pool `-7002 / code=1000 / from_net=1 / ret=1000` contract. Stop unchanged retries and report the client/catalogue request failure; this is not proof that the requested material is absent or that the user's valid CLI arguments are wrong. Other resource failures retain their existing recovery, and typed authentication/entitlement codes keep priority.
