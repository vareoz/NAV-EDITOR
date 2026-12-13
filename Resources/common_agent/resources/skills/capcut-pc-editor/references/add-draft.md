# Insert a draft Asset into the focused timeline

Use `add-draft` only when the user wants a ready project draft Asset inserted into the current native timeline. This is not `.draft` file delivery, workspace creation, file import by path, or timeline selection.

Run inside the current CommonAgent Session's Bash/PowerShell tool with an updated Host and native client. The command uses the bundled Session/v2 channel; `--transport auto` or `ipc` is required. The legacy `socket` mode cannot authorize Assets. Never copy, print or override `COMMON_AGENT_CANVAS_*` credentials to make an external terminal work.

## Source and preflight

Obtain the real Asset UUID from the Session project Assets library, not a Canvas node, `draft_id`, filename or segment handle. For this Session-specific discovery, the supported read is:

```bash
capcut-pc-editor session-canvas asset list --kind draft --status ready
```

This queries Assets, not Canvas nodes. Follow pagination if needed. It is not permission to invoke arbitrary native edit commands.

```bash
capcut-pc-editor add-draft --asset-id <ASSET_UUID> --dry-run
```

The standard glue envelope preserves the native report in `data`: `asset_revision`, `timeline_id`, `expected_timeline_revision`, `position_us`, `duration_us`, `affected_segments`, and `dry_run`. Preflight does not import, create tracks or commit a timeline transaction; it does not guarantee import/expand will succeed later.

## Execute the same plan

```bash
capcut-pc-editor add-draft --asset-id <ASSET_UUID> \
  --expected-asset-revision <ASSET_REVISION> \
  --target-timeline-id <TIMELINE_ID> \
  --expected-timeline-revision <TIMELINE_REVISION> \
  --request-id <EXECUTION_ID>
```

The glue requires these four assertions/identity fields for execution. `--target-timeline-id` asserts the focused timeline; it does not activate one. Only default/omitted global `--draft` is accepted. The top-level glue `revision` is intentionally empty: native history-derived timeline revision is a different contract from the structural `r...` revision. Do not substitute `--if-revision`.

| Option | Meaning |
| --- | --- |
| `--representation nested|expanded` | Default nested; expanded unfolds only the inserted top-level draft |
| `--placement append|at` | Default append at the latest end across all tracks |
| `--position-us N` | Required for at; non-negative safe integer microseconds, 10000000 = 10s |
| `--collision ripple|overwrite` | Required for at; shift affected later content, or replace content in the insertion range |
| `--expected-asset-revision N` | Source Asset revision from read/preflight |
| `--expected-timeline-revision N` | Native history identity from preflight, not an incrementing counter |
| `--request-id ID` | Stable identifier of one logical execution |
| `--output json` | Optional; the glue always returns JSON, not the native text format |

Append rejects position/collision. Repeat the same representation, placement, position and collision values from the intended preflight when submitting. Overwrite can remove content on affected audio/text/other tracks, not just the main video track; inspect `affected_segments` and user authorization first. Do not automatically unlock tracks or switch projects.

## Completion and retry

`data.committed: true` is the insertion result. `data.added_segment_ids` and `removed_segment_ids` are native IDs, not glue handles; newly split target fragments are not necessarily listed as added. If later editing needs handles, read the intended timeline after confirming focus. This command does not issue a second legacy extract after insertion or fabricate `changes` from truncated UUIDs.

`add_draft.committed_warning` may report a committed transaction whose revision is temporarily unavailable. Keep the successful commit; do not insert again. A transport timeout/unparseable reply is an unknown outcome, not evidence of rollback. Native errors are preserved in `data.error` and `error.cause` when available; inspect conflicts, authorization, locked tracks and rollback failures before retrying.

Use different IDs for preflight and execution. Reuse the execution ID only for an identical logical retry in the same Session; the glue never generates a new retry ID or automatically retries/falls back. Native deduplication is process-local and bounded, and is not guaranteed after restart. Import preparation may populate the native media library even if the later timeline transaction fails. A rollback failure requires stopping writes and inspecting state.
