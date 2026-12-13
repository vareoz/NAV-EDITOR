# Ordered local-media import and per-clip motion

Use this when the user supplies an ordered list of local media to append to one track. This is not an arbitrary command batch, an automatic montage, or permission to reorder existing footage.

## One ordered manifest

```json
{
  "version": 1,
  "items": [
    {"type": "video", "resource": "/Users/me/第一段.mp4"},
    {"type": "video", "resource": "/Users/me/第二段.mp4"},
    {"type": "image", "resource": "/Users/me/still.jpg", "duration": "4s"}
  ]
}
```

```sh
capcut-pc-editor --draft shadow:ACTUAL add --from import.json --track T0 --if-revision ACTUAL_REVISION --dry-run
capcut-pc-editor --draft shadow:ACTUAL add --from import.json --track T0 --if-revision ACTUAL_REVISION
```

- `version` must be `1`; `items` contains 1–100 entries; file size is at most 1 MiB. Unknown fields and trailing JSON are refused.
- Each item requires `type` (`video`, `image`, or `audio`) and an absolute, readable local `resource` path. No catalogue URI, URL, relative media path, shell expression or arbitrary command.
- `duration` is optional for video/audio and required for images. It uses existing CLI units (`4s`, `4500ms`); a bare number is invalid. Omitting it keeps native full-media duration.
- Images and videos may share a picture track. Audio needs a separate manifest and sound track. Text is not supported here.
- `--track` is required. The destination must exist and be unlocked with the matching media family. An entirely empty draft may create its first `T0` on the first add; subsequent items bind to the real track ID read back from that write.
- Do not combine `--from` with single-add options such as `--start`, `--resource`, `--duration` or `--verify`. Put per-item fields in the manifest. The original single-item `add` syntax and its omitted-start-at-zero behavior are unchanged.

The CLI validates the complete manifest, local files, the probe's actual media type (not just extension/dimensions), native metadata and single-add inputs before writing. It imports sequentially: every next start comes from the destination track's **actual readback end**, never a running sum of probe durations. Draft/track identity and revision are checked between items and again immediately before each native add, after its internal media probing; each add then verifies its source, handle and order. Dry-run validates without importing, but does not invent exact future positions from source metadata.

**Default still follows editor focus; these checks are not a focus lock or atomic compare-and-swap.** Keep the target open and avoid concurrent focus/timeline changes during import. `target_guard=current_focus_read_before_write_not_atomic` explicitly reports this limitation. An already authorized explicit draft/timeline target uses the existing addressing path; the CLI does not invent a binding protocol, obtain new authorization, or bypass the host. A focus change in the remaining read/write gap can only be detected at readback, so a verified prefix is not a promise against concurrent edits.

The result includes `draft_id`, `track`, `track_id`, `requested`, `applied`, `order_verified`, and `completed[]` entries mapping `index/source` to the actual `handle/id/start/end/duration`. A partial result includes `failed` and `unattempted`. `completed` describes the confirmed writes at their individual readbacks, not a final-order guarantee after a later failure.

Adjacent endpoints use the existing **1 ms readback tolerance**, not a guessed frame rate or a whole-frame allowance. `time.adjusted` remains visible, the receipt keeps actual stored times, and the next append uses the actual readback end. Larger gaps/overlaps and any genuine reorder still stop the batch.

If an item changes order, lands on another track, cannot be verified, or encounters a changed target, the CLI stops. It does not silently move footage, retry the batch, or undo earlier items. `transport.outcome_unknown` clears the current revision and reports `last_observed_revision` and the confirmed prefix. It also covers an acknowledged write whose readback failed: `submission_state=acknowledged`, `postcondition=unverified` and `cause_code` preserve that distinction and the original cause is in `error.cause`. This does not mean the write failed to land. No additional commands are sent after uncertainty is detected. Once idle, reconcile the failed item and current draft before deciding what to do; never replay the whole manifest.

## Apply the same motion across each chosen clip

Use existing `animate` selector support. `--from` / `--to` spans each segment's own full duration; it does not reuse the first clip's time window. Choose the values from the user's requested effect; these numbers are only an example:

```sh
capcut-pc-editor --draft shadow:ACTUAL animate "seg=ACTUAL_1,ACTUAL_2" --property scale --from 1.08 --to 1 --replace --if-revision ACTUAL_REVISION
```

Use the actual handles returned by import. An explicit set is safer than a whole-track selector when the track also contains pre-existing footage. `--replace` replaces only the named property's point set; it preserves other animated properties. Do not replace an existing scale animation unless that is within the user's requested change.

Each replacement result identifies its `target`, `segment_id`, `track`, actual `timeline`, segment-relative `requested_points`, and native-clock `actual_channels` (`at_us` is microseconds). `replacement_verified` confirms the existing selected-point-set and unrelated-channel checks; it does **not** confirm easing curves or visible motion. `easing_verified` and `visual_verified` remain false.

For visual properties, `visual_review` supplies a target-bound fresh-frame command and near-start / middle / near-end positions inside that clip. Review every requested clip. If still images cannot settle motion, use a bounded moving excerpt; do not repeat the animation write to get evidence. Volume instead reports `visual_review.state=not_applicable`, `audio_verified=false` and a bounded fresh `audio_review`; the excerpt is the timeline mix, not isolated proof of one track. Do not add transitions or silently change scale amplitude/speed solely because clips have different durations.
