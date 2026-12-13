# Video tracking

`video-tracking` maps to native `draft algo video-tracking`. The source is the video whose target is analysed; the positional segment is the follower receiving its motion. Resolve both from the current target first. This command never creates the follower or chooses an object for the user. Tracking needs a client with the native handler and tracking model resources; glue installation does not upgrade the client.

## Motion tracking

```bash
capcut-pc-editor video-tracking seg:bbbbbbbb --source seg:aaaaaaaa --center-x 0 --center-y 0 --width 0.3 --height 0.3 --rotation 0 --enable-scale
```

Default `--tracker-type 1` tracks a rectangular target. Source must be moving video. Follower must be one different visual segment: video/photo, text, sticker or another supported visual kind. Both are single handles; selectors and batches are not accepted. The source and follower must belong to the same bound timeline.

Supply `--center-x`, `--center-y`, positive `--width` and `--height`; `--rotation` defaults to zero degrees. Centres use normalized -1..1 canvas coordinates, positive y upward. `--coordinate-space target-local` instead uses the source's visible local coordinate frame, which native converts using its layout. Do not flip y manually. Tracking geometry must come from the requested target and inspected frame, not a guessed box.

## Surface tracking

```bash
capcut-pc-editor video-tracking seg:bbbbbbbb --source seg:aaaaaaaa --tracker-type 2 --left-up-x -0.2 --left-up-y 0.2 --left-down-x -0.2 --left-down-y -0.2 --right-up-x 0.2 --right-up-y 0.2 --right-down-x 0.2 --right-down-y -0.2 --surface-name 'Plane 1' --wait=false
```

Type 2 requires all eight corner coordinates in canvas -1..1. Use a photo or ordinary sticker follower for perspective tracking; text and moving-video followers are refused by this facade. Motion-box options and `target-local` cannot be mixed with surface mode. Only first creation is exposed; second editing of an existing surface is not supported.

Optional `--content-u-min`, `--content-u-max`, `--content-v-min`, `--content-v-max` define the follower's content rectangle in plane coordinates. Supply all four together; both axes require `-4 <= min < max <= 4`. The usual 0..1 rectangle fills the tracked quadrilateral. Extrapolation outside that rectangle requires evidence of the same continuous physical plane; do not span seams, corners or different depths.

## Time, resources and write guards

`--begin-time` and `--end-time` must be supplied together with explicit units, such as `3s` / `5.2s`. The range must lie within the source video's timeline span and cover the follower's entire active span. Omit both to use the source span. Optional `--start-time` is the seed frame's absolute timeline time inside that range. The glue forwards these values in explicit microseconds. It never substitutes source-media time for timeline time.

`--enable-scale`, `--enable-relative-distance` and `--commit-immediately` accept `=false` as well as true. `--mode` defaults to native direction 3 and `--tracking-time-range` to native flag 0; both are 32-bit integers. Normally omit `--config-path` so native resolves its model resources; an explicit value must name an existing absolute directory. Native validates the actual model/config files.

The write supports `--dry-run`, structural `--if-revision` and the usual global draft/timeline binding. Dry-run performs no submission. A stale revision refuses before submission; this is not atomic CAS. Native failure, missing resources and authorization errors retain the existing error contract.

## Task results and recovery

The public boolean interface is unchanged. Before a real submission, one read-only native help query selects the installed wire contract: newer clients use bare `--wait` for true and omit it for false; older clients receive `--wait true/false`. Unrecognized or unavailable help stops before submission. Dry-run and invalid/stale requests do not submit or probe a task; never retry a write with another flag spelling.

The default `--wait=true --timeout 10min --poll-interval 1s` waits on the native task. `--wait=false` requests its ID immediately. The result is retained under `data.native_result`, including native `task_id`, `status`, progress, result and persistence evidence when provided. `ok:true` and `completion.state=native_returned` mean the command returned, not that the task finished or its motion looks correct. Read the native status. Pending/running and wait timeout must not be reported as completion.

```bash
capcut-pc-editor video-tracking-status vt_RETURNED_ID
capcut-pc-editor video-tracking-status vt_RETURNED_ID --wait --timeout 10min --poll-interval 1s
```

These map to native `draft algo query/wait --task-id ...` and never submit another tracking job. Use the exact returned `vt_` task ID. Timeout/poll options require `--wait`. Waiting can observe a background task commit but does not initiate another edit; its response has `changes:null`. Query failures and task failures are not a reason to resubmit the write automatically.

A wait timeout does not cancel a background task. Even an unchanged structural revision is not evidence that submission failed. A delivered write with unknown outcome follows the existing no-replay recovery: wait for the host to become idle and reconcile the same target/task. Readback failure retains acknowledged native task data. After native reports success and persistence, inspect a bounded fresh preview of the follower's motion before claiming visual acceptance.
