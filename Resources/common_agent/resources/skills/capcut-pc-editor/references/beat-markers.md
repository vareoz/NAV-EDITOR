# Stored beat markers

`beats` detects rhythm and returns times. `beat-markers` adds/removes stored markers on one existing video/audio segment using native `draft video beat add/remove`. It does not detect rhythm, split clips, adjust playback or generate audio. Photos, text and selectors are refused.

```bash
# Add manual points, sorted and deduplicated by the glue
capcut-pc-editor beat-markers seg:aaaaaaaa --times 500ms,1s,1.5s
# Remove these exact manual points, preserving other points
capcut-pc-editor beat-markers seg:aaaaaaaa --remove --times 500ms,1s
# Explicitly clear the whole beat object, including automatic beat settings
capcut-pc-editor beat-markers seg:aaaaaaaa --remove --all
```

## Time basis

Every `--times` value is an absolute position within the **original source media**, not a position on the timeline or an offset from the trimmed clip's beginning. This matches native `user_beats` and the `beats` field returned by the detector. Do not pass `beats.on_timeline`: that field is for timeline cuts/placement. A clip trimmed to source 5s and moved to timeline 20s still stores its source 6s marker as 6s. The glue makes no speed, trim or timeline conversion, including for curve-speed clips.

Each value must carry `us`, `ms`, `s`, `m` or `min`; bare numbers, negative/nonfinite values and empty CSV entries are rejected before reading or writing. Zero is allowed. Up to 1000 points per invocation; inputs are sorted/deduplicated and forwarded as explicit integer microseconds without millisecond rounding. Points outside the visible source window can remain stored but will not necessarily be shown on this trimmed clip; use the intended source times, not a guessed conversion.

## Automatic beats

Native add reconstructs a manual beat object, preserving the existing manual point set but resetting automatic beat configuration. If readback shows automatic beats enabled, addition refuses unless the caller supplies `--replace-auto`, explicitly authorizing that reset. An audio client that does not expose automatic beat state also requires this option. Do not add it merely to bypass a refusal; use it only when replacing automatic state is intended. A video client omitting the entire beat field cannot prove the previous automatic state; treat that readback boundary honestly.

Selective removal keeps the automatic-beat enable state and other manual points; `--remove --all` clears the whole native beat object. Removal with no `--times` is refused unless `--all` is explicit, even though native defaults to clearing all. `--all` cannot be combined with `--times`, and `--replace-auto` is only for addition.

## Guards and verification

Both operations use the existing global draft/timeline binding, `--dry-run` and structural `--if-revision` guards. Dry-run submits nothing. A stale revision refuses before submission; it is not atomic CAS.

`data.clock` is `source`; returned `requested_times` and `observed_times` carry explicit microseconds. `data.readback` distinguishes:

- `verified`: the expected complete manual set read back, along with preservation of clip timing/layout/audio and other observable nodes. Selective removal also verifies the observed automatic-beat enable state.
- `partial`: the requested addition/removal read back, but the previous complete point set was not available, so preservation of all previous markers cannot be certified.
- `unobservable`: the client accepted the write but did not expose usable marker state. In particular, some audio projections omit it. `observed_times_known=false` means an empty list is not proof that no markers exist.
- `mismatch`: the requested point set or unrelated-content preservation differed; the response fails without replaying the write.

`--all` can verify omission of a beat object if the same reader exposed it before deletion; omission in both snapshots alone does not prove removal. Verified idempotent writes are successful. An unchanged structural revision or incomplete readback never justifies resubmission; accepted writes do not emit `write.no_effect`. Native failure and unknown-outcome recovery retain their existing contracts. Stored marker verification does not certify rhythmic accuracy or a real client's visual marker display.
