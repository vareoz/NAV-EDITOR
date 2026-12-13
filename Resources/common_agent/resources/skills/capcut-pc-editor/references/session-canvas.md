# Session Canvas and workspace views

These commands use the current CommonAgent Session's Host-authorized CLI channel.
They do not use a draft socket, create a workspace draft or edit a timeline.
Run inside the target Session's Bash/PowerShell tool. Never copy, print or invent
`COMMON_AGENT_CANVAS_*` credentials to make an external terminal work.

| Glue command | Native capability | Target |
| --- | --- | --- |
| `session-canvas ...` | Session Canvas | Current project Assets / Session Canvas |
| `workspace-view ...` | Workspace view | Visible Session workspace tabs |
| `canvas --ratio ...` | Existing draft command | Draft output aspect ratio; unchanged |
| `workspace create/list/show/delete` | Existing workspace commands | Agent draft lifecycle; unchanged |

Use default/omitted `--draft`; if a draft environment variable is set, explicitly
use `--draft default`. Named/shadow drafts, explicit `--timeline` assertions and
legacy `--transport socket` are refused for Session operations. `--project-id`
is a native project assertion, not a project switch. No credential injection,
automatic retry or fallback is performed.

## Read capabilities, Assets and nodes

```bash
capcut-pc-editor session-canvas capabilities
capcut-pc-editor session-canvas asset list --kind image --kind video --status ready --limit 100
capcut-pc-editor session-canvas asset get --id ASSET_UUID --include-local-path
capcut-pc-editor session-canvas read --scope canvas
capcut-pc-editor session-canvas read --scope node --id NODE_ID
```

First use or client upgrades require a capabilities check; successful help is not
proof of Host support. The glue preserves the native report inside its `data`:
Assets are `data.data.assets`, nodes are `data.data.nodes`, and Canvas revision
and page IDs are `data.canvas_revision` and `data.page_ids`. The top-level glue
`revision` is empty and `changes` is null: these are not draft handles/revisions.

- Asset UUID, `resource.id`, Node ID, draft ID and project ID are different IDs.
- Read returns node `object_id`; mutation results return `node_id`.
- Asset filters: repeated `--kind`, `--source`, `--status`; `--query`,
  `--sort updated-at|created-at|name`, `--order asc|desc`, `--limit 1..500` and
  `--cursor`. Keep filters and page size unchanged while following the cursor.
- Native Asset states are `generating/ready/failed/missing`; Canvas read states
  are `placeholder/loading/succeed/failed/missing`.
- `--include-local-path` is opt-in; use only the Host-returned `resource.from`.
- Canvas read filters use `--filter` JSON or repeated `--node-type/--task-status`
  plus `--has-resource`. Node reads use real IDs and expose full current layout.

## One mutation, then readback

```bash
capcut-pc-editor session-canvas node create --type text --title "Shot notes" --x 80 --y 120
capcut-pc-editor session-canvas node update --id NODE_ID --expected-revision NODE_REV \
  --patch '{"title":"Final shot notes","content":"Wide shot, then a close-up."}'
capcut-pc-editor session-canvas node transform --id NODE_ID --expected-revision NODE_REV \
  --x 160 --y 120 --width 640 --height 360 --rotation 10 --scale-x 1 --scale-y 1 --z-index 5
capcut-pc-editor session-canvas node duplicate --id NODE_ID --expected-canvas-revision CANVAS_REV --offset-x 420
capcut-pc-editor session-canvas node frame --id NODE_A --id NODE_B --expected-canvas-revision CANVAS_REV --label "Scene one"
capcut-pc-editor session-canvas node move --id NODE_ID --parent-id PAGE_OR_FRAME_ID --expected-canvas-revision CANVAS_REV --index 0
capcut-pc-editor session-canvas node unframe --id FRAME_ID --expected-canvas-revision CANVAS_REV
capcut-pc-editor session-canvas node delete --id NODE_ID --expected-revision NODE_REV --dry-run
```

Replace every example ID/revision with a real current read; do not run the whole
example as a script. Ordinary create supports `text/image/video/audio/document/frame`.
Creating with generation metadata records an intent, not generated media.

| Operation | Native guard / options |
| --- | --- |
| `create --asset-id` | Current `--expected-asset-revision` and `--expected-canvas-revision`; ready Asset only |
| `update/delete/transform` | Current `--expected-revision` for that node |
| `move/duplicate/frame/unframe` | Current `--expected-canvas-revision` |
| Ordinary create | Optional Canvas guard; `--type` or object `--input` |
| update | Exactly one of `--patch`, `--artifact`, `--generation-error`, `--sandbox-path` |
| Frame-row move | `--row-index`, `--create-row`, `--row-offset-x`, `--layouts` |

Artifact binding requires the complete actual Artifact returned by a current
Session generation/upload tool; never fabricate it. `--sandbox-path` imports an
authorized current Session workspace file and does not support dry-run.
`document` carries files (including a placed draft Asset); it does not edit their
contents or insert that draft into the timeline. Use `add-draft` for insertion.

`--input/--filter/--layouts` accept inline JSON or `@file` in the Session workspace
(UTF-8, at most 1 MiB). `--patch/--artifact/--generation/--generation-error` require
one inline JSON argv value. Native validation remains authoritative; the glue
does not weaken CAS or bypass file/Asset authorization.

Frame requires at least two distinct siblings. Read `op=frame` to identify its
new container. Duplicate returns `source_node_id` and the new `node_id`; resource
IDs/titles can change. Move back to a page using the returned real PAGE ID even
though root nodes read `parent_frame_id:""`. Frame/row moves can change local
coordinates; read final parent and layout. Unframe retains children; deleting a
Frame is not the same operation. Delete only authorized nodes.

After every mutation, re-read the exact nodes/Canvas and obtain fresh revisions.
Dry-run never supplies a revision to reuse for a later commit. On conflicts,
re-read first. Timeout, truncated JSON or an abnormal exit is not proof of no
write; inspect state before retrying. `data.error` and native hint/code are retained.
Empty/missing lists also need inspection; `ok:true` alone is not task completion.
Native timeout/network errors are outcome-unknown transport failures, including a
numeric CLI error whose hint contains `workspace_cli_timeout`. The canonical
native cause is exposed in `error.cause`; the original numeric code stays in data.

All glue output remains JSON. Optional `--output json` is accepted; text output
is rejected before submission. Native `--timeout 1..300` follows the operation;
the outer wait is bounded and no greater than that timeout plus 5 seconds
(a smaller explicit global timeout still wins).

## Workspace tabs

```bash
capcut-pc-editor workspace-view status
capcut-pc-editor workspace-view switch --tab canvas --timeout 60
capcut-pc-editor workspace-view status
```

Targets are `preview/canvas/timeline`. Before switching, require `ready:true`,
`switching:false` and a target present in `availableTabs`. After switching,
check `currentTab`, `ready`, `switching` and unchanged `instanceId/sessionId`.
`changed:false` can be a successful same-tab request. Hidden/closed, ambiguous,
unbound, busy or disabled workspaces must not be fixed by switching unrelated
sessions, opening a project or changing configuration. On timeout inspect status:
the switch may still finish. Restore the original tab after a scoped test.

There is no Canvas viewport selection/zoom/pan/screenshot/export command here.
Node writes do not generate media, imply `.draft` delivery or insert timeline clips.

If status already shows the requested tab but `switching:true`, the transition is
not settled. Keep the partial outcome, stop additional switches, and request
client/workspace recovery if it remains busy. Do not turn it into a same-tab
retry, clear Host flags, or reopen a different Session to bypass the busy guard.
