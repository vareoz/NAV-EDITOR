# Draft and timeline settings

Use this when the user asks about the project's settings, canvas specification or frame rate. This is not segment grading, playback speed, source-media probing, export configuration, or the Session Canvas.

## Read first

```bash
capcut-pc-editor settings show
capcut-pc-editor settings show --scope timeline
capcut-pc-editor settings show --scope project
capcut-pc-editor --timeline <UUID> settings show
capcut-pc-editor --draft shadow:<id> settings show
```

The command pins the same real timeline identity used by ordinary editing: the user's current focus by default, the shadow workspace's main timeline, or the explicit UUID. It then reads that bound target without switching the GUI. Expired targets or authorization/transport failures are errors, not successful results with unknown fields.

The result separates `project` and `timeline`. Each setting reports `value`, `status` (`known` or `unknown`), `writable`, and a reason when needed. Native snapshot fields also carry `scope` and `source`. Missing values stay `null`: never interpret missing color as SDR or a missing switch as false. A timeline name/UUID is not the engineering project's name/UUID.

Currently observable timeline values are actual `canvas_size`, frame rate and `timecode` with numeric `fps` and `dropFrame`. `aspect_ratio` is derived from current pixel dimensions, **not** proof of the GUI's selected ratio mode. A 1920×1080 canvas may be Original, a fixed preset or custom. Empty Original workspaces can report 0×0 before their first visual; do not invent dimensions or a ratio in that state. `color_space` is reported only when the bound draft actually provides it; it does not certify that all timelines share that project setting.

When the client supplies the version-1 settings snapshot with the same full draft extraction, this entry point reads project name/save path/color space/float rendering/free-layer state and timeline ratio mode/preset, dimensions, color space and exact timebase. Public `fps`, `fps_value` and `frame_rate` values are JSON numbers (for example `29.97002997002997`), not numerator/denominator objects. Settings before/after, requested/applied and dry-run receipts use the same numeric representation; `timecode.value` is `{ "fps": 29.97002997002997, "dropFrame": false }`. No display rounding is applied. Native protocols and internal frame alignment/revision checks retain the rational timebase. Unknown values remain null. `drop_frame` is independent. Project and timeline colors may differ. Original, preset and Custom are distinguished by the reported mode, not by dimensions. A readable setting alone does not establish write support; extended writes require the separate versioned capability below.

The snapshot's timeline UUID, native session, runtime timeline ID and revision must match the bound extraction; mismatch is an error, not an invitation to retry a write. Older clients, unsupported versions and unavailable snapshots keep the previous entity/binding readback, with project settings and unreported modes unknown. Missing project configuration never becomes false. New clients report resolution mode from the canvas mode: Custom is `custom`, other recognized modes are `adaptive`; it is not an independent switch. Material-storage policy remains under `unresolved_scope`, not asserted to be project-wide. Do not open internal files or query raw native commands to fill these values. `writable:false` means this public interface cannot perform that change, not that the desktop application lacks the feature. The timeline revision is not a transactional revision of all project settings.

An explicitly unset project color may be resolved by Native from complete, matching colors across the bound project's already readable timelines. This reports `source=project_timelines.color_space_consensus` and `reason=project_config_color_space_unset`; it does not modify the stored project configuration. Missing, unreadable, unsupported or conflicting values remain unknown. Do not substitute the current timeline's color in the glue layer.

## Write One Bound Timeline

```bash
capcut-pc-editor settings set --scope timeline --ratio 9:16 --dry-run
capcut-pc-editor settings set --scope timeline --ratio 9:16 --if-revision <revision-from-show>
capcut-pc-editor --timeline <UUID> settings set --scope timeline --ratio 1:1 --if-revision <revision-from-that-target>
capcut-pc-editor settings set --scope timeline --ratio original
capcut-pc-editor settings set --scope timeline --ratio 1:2
capcut-pc-editor settings set --scope timeline --ratio custom --width 1080 --height 1920 --fps 29.97 --drop-frame true
capcut-pc-editor settings set --scope timeline --fps 30 --drop-frame false
```

The scope must be explicit. Supported legacy presets are `16:9`, `9:16`, `4:3`, `3:4`, `1:1`, `2:1`, `2.35:1`, `1.85:1`, `1.125:2.436`, `4:5`, `21:9`, `128:27`. The scoped Native settings contract additionally supports `1:2`. This new preset is available only through `settings` with the versioned write capability; it is never lowered to the older ratio shortcut. Existing `canvas --ratio` and workspace preset lists remain unchanged; settings adds a settings-specific before/after receipt and explicit verification limits.

This changes the bound timeline, not every timeline in the project. The client chooses pixel dimensions; a ratio request is not a request for an exact resolution. Native layout behavior may adjust text/layout, so inspect returned changes and layout warnings. Do not promise all subtitles remain visible or automatically scale every clip unless the user also requested that.

Extended writes require Native `timeline_settings_version=1`. Without it, only the existing fixed-preset request remains available, with geometry-only verification; mixed or extended requests are rejected before any write. No socket/raw fallback is used.

`--ratio original|custom|<preset>` selects the actual mode. `--ratio-mode original|preset|custom` is also accepted; preset mode requires `--ratio <preset>`. Width and height must be supplied together (1..16384); without a mode they select Custom. Original/preset cannot be combined with exact sizes. Odd dimensions round upward to even pixels. Optional `--resolution-mode adaptive|custom` must agree with an explicitly selected canvas mode, not independently override it. FPS accepts 24/25/30/50/60 and numeric 23.976/29.97/59.94, which map to 24000/1001, 30000/1001 and 60000/1001 internally. Full-precision numeric readback and the existing rational input remain accepted. Arbitrary nearby values such as 29.98 are rejected, not rounded to a supported rate. Drop-frame uses explicit `true`/`false`; true requires 29.97 or 59.94 (the corresponding rational rates). Omitted drop-frame is preserved, so a switch to incompatible FPS requires explicitly disabling it.

The new receipt includes `requested`, `applied`, `normalized_fields`, `side_effects`, `before`, `after` and `verification.settings_match`. The client validates the full combination, rechecks the bound revision and uses its canvas/FPS business operations; frame alignment can affect subtitles, keyframes and compound drafts. Readback checks both requested and preserved settings, not visual quality. A combination is not a promise of full rollback or atomic business effects. `rejected` means no write, `unverified` means possible partial application, and `unknown` means ambiguous completion. None authorizes replay. Dry-run performs reads/preflight but submits no edit; `after` is null. Equal dimensions do not prove equal mode.

Identity/revision failure before writing stops the edit. A confirmed write whose later readback fails must not be repeated: retain its observed changes/last known state and disclose the verification failure. A genuinely unknown edit outcome still needs same-target inspection, not replay or a different transport.

## Project-wide color space

```bash
capcut-pc-editor settings set --scope project --color-space sdr --dry-run
capcut-pc-editor settings set --scope project --color-space sdr --if-revision <bound-timeline-revision>
capcut-pc-editor --draft shadow:<id> --timeline <UUID> settings set --scope project --color-space hlg
```

Project color requires the separate `project_settings_version=1` capability and a verified `project_id` in the same Native settings snapshot. Accepted values are `sdr`, `sdr-bt2020`, `hlg` and `pq`. A readable color value alone does not establish write support. Missing/unknown capabilities or project identity reject the request before any write; there is no fallback to the old single-timeline color shortcut.

The explicit timeline selects and validates the owning project; it does **not** limit this operation to that timeline. Native updates every independent timeline, including compound drafts and existing HDR adaptation, without switching the user's focus. It may prepare cold siblings and waits for readback and project/timeline saves. This operation can change the appearance of the whole project: use it only for a requested project color-space change, never as an automatic prerequisite for grading one clip.

`--if-revision` checks the bound timeline, not a whole-project compare-and-swap. This interface does not promise a transaction lock over sibling revisions or atomic rollback. Do not combine project color with timeline ratio/dimensions/FPS; mixed-scope requests are rejected as a whole. Omitted settings are not an instruction to reset them.

The receipt reports `requested`, `applied`, `before`, `after`, `affected_timelines`, `verified_timelines` and `write_outcome`. Confirmed success requires the expected complete timeline-ID set, no duplicates, matching color spaces, saved nonempty native revisions, the correct project, and fresh per-timeline readback. `changes` describes only the bound timeline; use `affected_timelines` for the full project scope. Verified state is not a visual-quality assessment. The client retains responsibility for HDR adaptation; do not claim every HDR rendering or compound layout has been visually reviewed.

Dry-run reports `write_outcome=not_submitted`, with `applied` and `after` null. It performs target/capability reads and does not submit the project edit or prepare sibling timelines; normal binding can still prepare the explicitly selected target. Rejected, unverified, malformed, partial and unknown outcomes are not success. Preserve the returned receipt and any readback evidence, inspect the same project, and never repeat the write automatically. None authorizes replay or use of another transport.

## Not writable in this version

- Extended timeline settings on older clients without the versioned write capability.
- Project color on clients without the verified versioned capability; floating-point rendering and free-layer switching on all clients.
- Project renaming, moving the save directory or changing the material-copy policy. The GUI save-directory field itself is display-only, not a relocation control.

Requests containing unavailable settings are rejected as a whole before native work. Do not apply the ratio first and then tell the user the requested FPS was unsupported. Do not substitute `speed` for FPS, `scale` for resolution, `grade` for color space, or `export` for timeline settings. If the user accepts a smaller supported change, submit that explicit request separately.

Project-wide color changes use the dedicated contract above; existing internal first-HDR-media initialization does not establish that capability. Free-layer conversion can restructure tracks and clear undo history, so it must not become an automatic preparation step. Floating-point rendering and material-copy mode also have real resource/file side effects. Those operations remain unavailable here until the client exposes complete, verifiable operations; no raw or filesystem workaround is offered.
