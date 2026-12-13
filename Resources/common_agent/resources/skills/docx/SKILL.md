---
name: docx
description: "Create, edit, inspect, render, and verify DOCX/Word documents. Clarify an ambiguous request to organize supplied content into a file before selecting its output format. Use for .docx creation, content edits, formatting preservation, templates, comments, tracked changes, legacy .doc import/export, and document QA."
metadata:
  version: "1.0.3"
---

# DOCX Skill

## Resolve an Unspecified File Request

For a request such as "organize all of this into a file", first identify the actual
supplied materials. Clarify the output format when it is not established. Ask
about purpose, reader, structure or filename only when the missing decision
materially affects the requested result; bundle necessary questions together.
Include whether the user needs a table of contents, charts or the original media
inside an archive only when relevant. Reuse facts already provided; a DOCX source
attachment does not select DOCX as the output format. If no materials are present,
ask for them rather than inventing content. Keep the clarification in the user's
interaction language.

Proceed with Word creation when DOCX or legacy DOC is established. An explicit
"DOC file" request selects legacy `.doc`; do not ask the user to select DOCX again.
If the user chooses another format or an archive, return control to the caller for
the supported file operation; do not force Word or silently choose ZIP. Preserve
the originals.

## Runtime Contract

Use the artifact runtime. Do not depend on host-specific install paths, global
packages, or repo-local installs.

Primary DOCX mode follows the Codex pattern:

- `ARTIFACT_PYTHON` with bundled document/OOXML packages such as `lxml`,
  `python-docx` when available, and standard zip/xml libraries.
- Bundled DOCX helper scripts in `scripts/` for preview, package validation,
  deterministic OOXML edits, comments, track changes, title sanitization, and
  render orchestration.
- `ARTIFACT_BIN_DIR` containing `soffice` for render QA and `.doc` to `.docx`
  conversion.
- Legacy `.doc` export uses `scripts/docx_to_doc.py`: bundled/PATH `soffice`
  first, or macOS `textutil` on PATH for simple text documents. This native
  fallback does not install software or replace DOCX render QA.
- Zip/unzip or equivalent package APIs.

.NET/OpenXML SDK tooling is optional legacy fallback only. Do not require
`.NET`, NuGet, `dotnet restore`, or a prebuilt C# CLI for the primary path.

Never run `scripts/setup.*`, `brew`, `apt`, `dotnet restore`, or NuGet restore
during a user task. Python helpers may dynamically install missing PyPI packages
into the shared artifact runtime cache under `capcut_agent/resources/runtime`
via `scripts/runtime_deps.py`. Use `scripts/env_check.sh --install` to warm
optional Python packages (`lxml`, `python-docx`) when those richer APIs are
needed. If a non-Python capability is missing, report a blocker or use an
explicitly documented fallback.

## Operation Marker

Before the first create/edit command, emit:

```text
artifact_operation_started(kind="create|edit", format="docx", expected_output_count=1)
```

Skip this for read-only inspection.

## Routing

- **Read-only**: use `scripts/docx_preview.py` and package inspection; do not
  write an output file.
- **Create**: build a DOCX with bundled Python/OOXML helpers. Read
  `references/scenario_a_create.md`, `references/typography_guide.md`, and
  `references/design_principles.md`.
- **Edit/fill**: preserve the source package and apply minimal local OOXML-aware
  changes. Read `references/scenario_b_edit_content.md`.
- **Template/style application**: inspect source and template, then apply styles
  without losing content or relationships. Read
  `references/scenario_c_apply_template.md`.
- **Tracked changes/comments**: use bundled OOXML helpers; read
  `references/track_changes_guide.md` or `references/comments_guide.md`.
- **CJK documents**: read `references/cjk_typography.md` and set explicit CJK
  fonts through styles.
- **Legacy DOC export**: read `references/legacy_doc_export.md`. Probe the export
  helper before building a hidden intermediate DOCX. Missing `soffice` in the
  general environment check alone does not establish that DOC export is blocked.
- **Legacy C# fallback**: use only if the artifact runtime bundles and exposes a tested
  prebuilt DOCX CLI; never restore/build during the task.

## Implementation Rules

- Reply in the language of the user's request, independently of filenames or
  quoted source text. Preserve the language of supplied document content unless
  the user requests translation; document language and reply language can differ.
- Work in a hidden task directory; expose only the requested final `.docx` or `.doc`.
- Preserve headers, footers, relationships, comments, numbering, styles, media,
  custom properties, and unknown parts unless the user asks to change them.
- Never recreate an existing document from scratch for an edit task.
- For OOXML writes, keep required element order: properties before content,
  `tblPr` before `tblGrid` before rows, and `sectPr` last in the body.
- Use real Word styles, numbering, tables, relationships, comments, and revision
  elements instead of visual approximations.
- Strip direct formatting only when applying a template or when the user asks
  for restyling; otherwise keep existing formatting.

## Validation Gate

After every write:

1. Run `scripts/docx_validate.py` to verify package parts, relationships, core
   XML parseability, and required document body structure.
2. Run task-specific audits from the relevant reference file.
3. Render the DOCX through bundled `soffice` using `scripts/render_docx.py`.
4. Inspect rendered pages for clipping, overlap, missing glyphs, broken tables,
   blank pages, bad headers/footers, and page-number issues.
5. Iterate until the latest render is clean.

If render QA cannot run because `soffice` is missing, say exactly which bundled
capability is missing and do not claim visual QA passed.
For legacy export, also run the DOC format/content checks in
`references/legacy_doc_export.md`. Missing render QA does not invalidate a
successful binary DOC conversion and body-text readback; disclose the limitation.

## Deliverable

Return only the requested final DOCX or DOC unless the user asks for QA intermediates. Keep
scratch files, previews, scripts, and validation logs hidden in the task
workspace.

Deliver ordinary documents and archives through the runtime's ordinary-file
attachment contract. `project_package` is reserved for an actual supported native
video project descriptor and binding; never use it for Word documents or ZIP. Verify the
delivery result and registered file identity before claiming the file is delivered.
File creation or a generic success message does not prove that a preview opened or
that a native editable project exists. Describe only the verified file capabilities.
