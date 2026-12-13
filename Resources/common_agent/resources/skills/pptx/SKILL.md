---
name: pptx
description: "Read, create, edit, render, and verify PowerPoint presentations. Use for .pptx/.ppt tasks including new decks, template-based edits, speaker notes, layout changes, visual QA, and slide extraction."
---

# PPTX Skill

## Runtime Contract

Prefer the preconfigured artifact runtime. When it is incomplete, bootstrap
missing dependencies into an isolated cache under the task's initial working
directory. Do not use global installers or modify global package locations.

### Filesystem And Authorization Policy

Treat the process working directory at the start of the task as
`WORKSPACE_ROOT`.

- Read and write outputs, builders, QA files, and dependency caches inside
  `WORKSPACE_ROOT` directly without requesting permission.
- Install missing dependencies under `$WORKSPACE_ROOT/.pptx-runtime/` directly
  without requesting permission.
- Request authorization before writing outputs, temporary files, or dependency
  caches outside `WORKSPACE_ROOT`.
- Resolve paths before classifying them so `..` segments and symlinks cannot
  bypass the boundary.
- If no output path is given, write the final PPTX directly under
  `WORKSPACE_ROOT`.

### Mandatory Recovery From Missing Dependencies

Missing `ARTIFACT_*` variables, `@oai/artifact-tool`, `pptxgenjs`, or `soffice`
is not by itself a reason to stop:

1. Use `scripts/run_js.sh` for the PptxGenJS fallback. It selects the JavaScript
   runtime and loads the full dependency from the builder's module context.
   A successful `require.resolve` alone is not a usable-dependency check.
2. The entrypoint checks explicit `ARTIFACT_NODE_MODULES` first, then reuses
   dependencies available to the builder, `$HOME/.bun/node_modules`, and the
   task-local runtime.
   It passes the verified entry path to that same builder as `PPTXGENJS_MODULE`.
3. If installation is needed, the entrypoint creates a local project manifest
   under `$WORKSPACE_ROOT/.pptx-runtime/node` before invoking its installer.
   Bun runs with automatic imports disabled and task-local installation caches;
   it does not need a separate Node or npm installation.
4. Do not finish the task after merely searching for or checking a missing
   package. Run the dependency resolution commands below first.
5. If `soffice` remains unavailable, skip rendered visual QA, run structural
   validation (`unzip -t`) and bundled text extraction, disclose that rendered
   visual QA was not run, and still deliver the PPTX.
6. Report a generation blocker only after existing module roots were tested and
   workspace-local installation was attempted and failed, or when no Node/Bun
   runtime is available. Include the failed command and stderr.

Required runtime capabilities:

- JavaScript runtime from `ARTIFACT_NODE` (an executable Node or Bun path), or
  host `node`, then host `bun`, if that path is unset or unavailable. If the
  runtime environment reports a bundled Bun executable outside `PATH`, set
  `ARTIFACT_NODE` to that reported absolute path; do not assume a fixed
  application installation directory.
- Node modules from `ARTIFACT_NODE_MODULES`, or
  `$WORKSPACE_ROOT/.pptx-runtime/node/node_modules`. Use
  `@oai/artifact-tool` when available; `pptxgenjs` is the supported fallback.
- Python from `ARTIFACT_PYTHON`, or host `python3` as a fallback. For
  read-only PPTX text extraction, bundled scripts may fall back to `python3`
  because they use only the Python standard library.
- `soffice` from `ARTIFACT_BIN_DIR` or `PATH` for PPTX render/export checks.

Python helpers may dynamically install missing PyPI packages into a dependency
cache using `scripts/runtime_deps.py`. Before invoking the helper, set
`ARTIFACT_PYTHON_DEPS_DIR` to an existing artifact cache or to
`$WORKSPACE_ROOT/.pptx-runtime/python/py<major><minor>`. Do not install beside
the interpreter or into global site-packages.

For a PptxGenJS builder, use CommonJS (`builder.cjs`) and the bundled entrypoint
for both the preflight and generation. The builder must load the verified
module entry rather than re-resolving a bare package name:

```javascript
const PptxGenJS = require(process.env.PPTXGENJS_MODULE);
```

Run from the task's initial working directory, preserving the same `ARTIFACT_*`
variables:

```bash
bash <skill-dir>/scripts/run_js.sh --check ./builder.cjs
# If dependencies are missing, this same entrypoint installs locally and rechecks.
bash <skill-dir>/scripts/run_js.sh ./builder.cjs
```

`--check` loads PptxGenJS and its transitive dependencies without installation or
running the builder. It exits `2` with the actual load error when unavailable.
The generation invocation uses the same runtime and lookup, installs only when
needed, and never runs the builder after a failed dependency load. Both report
`PPTX_JS_RUNTIME`, `PPTX_JS_VERSION`, and the successfully loaded
`PPTXGENJS_MODULE`; preserve these diagnostics in the execution record.
Do not bypass a failed check by importing an internal package-cache file or
reconstructing an ad hoc install command. On a sandbox denial, use the actual
reported denied resource to request access; a task-directory grant does not
cover an unrelated parent manifest or host cache. This helper does not grant
filesystem or network permissions.

Never run `npm install -g`, `bun add -g`, `pip install` without an isolated
target, Homebrew, `apt`, or another system/global installer.

## Operation Marker

Before the first create/edit command, emit:

```text
artifact_operation_started(kind="create|edit", format="pptx", expected_output_count=1)
```

Skip for read-only inspection.

## Routing

- **Read-only**: inspect slides, notes, layouts, charts, and media; do not
  rewrite the file.
- **Template/source deck edit**: preserve the master/layout hierarchy and edit
  inherited elements in place when appropriate; read `references/editing.md`.
- **New deck with explicit visual direction**: build from scratch using that
  direction and `references/design-system.md`.
- **New deck without visual direction**: choose a clean default theme from
  `references/design-system.md` and vary slide structures using
  `references/slide-types.md`.
- **PPT content extraction**: use bundled inspection tooling. Do not depend on
  `markitdown` unless it is included in the runtime.

## Read-Only PPTX Extraction

For read-only `.pptx` inspection, first extract structured content with the
bundled standard-library script:

```bash
SKILL_DIR=/path/to/this/skill
PPTX_PATH=/path/to/file.pptx
PY_BIN="${ARTIFACT_PYTHON:-python3}"
PYTHONDONTWRITEBYTECODE=1 "$PY_BIN" -B "$SKILL_DIR/scripts/extract_pptx_text.py" "$PPTX_PATH"
```

Rules for this path:

- Set `SKILL_DIR` to the directory containing this `SKILL.md`.
- Set `PPTX_PATH` to the local `.pptx` file path.
- Do not use generic `ReadFile` or `inline_content` on `.pptx` files.
- Do not pass raw `.pptx` bytes through the model/tool IPC channel.
- Do not inline an ad hoc Python heredoc when the bundled script exists.
- Keep `PYTHONDONTWRITEBYTECODE=1` and `-B` to avoid sandbox-denied
  `__pycache__` writes.
- Summarize the returned JSON: slide count, notes count, media count, and slide
  text. If visual fidelity is required, render/export with the bundled
  `soffice` after this text extraction succeeds.
- If extraction fails, report the script error and do not fall back to
  `inline_content` for the original `.pptx`.

For richer optional APIs such as `python-pptx`, warm dependencies only through:

```bash
WORKSPACE_ROOT="$(pwd -P)"
PY_BIN="${ARTIFACT_PYTHON:-python3}"
PY_TAG="$("$PY_BIN" -c 'import sys; print(f"py{sys.version_info.major}{sys.version_info.minor}")')"
export ARTIFACT_PYTHON_DEPS_DIR="${ARTIFACT_PYTHON_DEPS_DIR:-$WORKSPACE_ROOT/.pptx-runtime/python/$PY_TAG}"
PYTHONDONTWRITEBYTECODE=1 "$PY_BIN" -B \
  "$SKILL_DIR/scripts/runtime_deps.py" python-pptx
```

The helper must install into `ARTIFACT_PYTHON_DEPS_DIR`, never beside the
interpreter executable and never into global site-packages.

## Implementation Rules

- Prefer the structured artifact authoring API for new decks and major edits.
- Use `pptxgenjs` only when the primary artifact API is unavailable and the
  runtime or workspace-local cache has `pptxgenjs`.
- Keep one builder script in the hidden task directory; patch and rerun it
  instead of creating many conflicting builders.
- Store source notes for externally researched claims and image assets.
- Use clear slide hierarchy, readable type, and audience-facing copy only.
- Avoid exposing planning notes, model instructions, or unresolved placeholders
  on visible slides.

## Visual Rules

- Default to 16:9 slides.
- Keep titles large enough to read; shorten copy before shrinking text.
- Do not let title boxes wrap unexpectedly.
- Use images only when they improve the slide; verify crops at rendered size.
- Do not repeat the same layout silhouette for adjacent content-heavy slides.

## Validation Gate

Before delivery:

1. Render every final slide to PNG using the bundled renderer.
2. Inspect every slide at full size.
3. Fix unintended overlap, clipping, off-canvas objects, broken connectors,
   unreadable charts, missing images, and placeholder text.
4. Re-render after fixes.
5. Confirm the final PPTX opens and the output file is non-empty.

If visual rendering cannot run, disclose the missing capability and do not claim
visual QA passed. Still generate the deck, run structural checks such as
`unzip -t`, and deliver it unless generation itself failed.

## Deliverable

Return only the final PPTX unless the user asks for previews or source files.
Keep builders, rendered PNGs, and QA logs hidden.
