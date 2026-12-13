---
name: pdf
description: Read, create, fill, inspect, extract, render, and verify PDFs; convert Word to PDF. Use for PDF text, tables, images, scanned pages, OCR, generation, forms, and visual QA.
metadata:
  version: "1.0.3"
---

# PDF Skill

## Choose the operation

Resolve the skill directory first. Run `bash <skill-dir>/scripts/make.sh ...`;
do not assume the caller's working directory is the skill installation.
Input/output arguments are relative to the caller's directory unless absolute.
Paths inside `document.json` are relative to the directory containing that JSON.

| Request | Route | Important boundary |
| --- | --- | --- |
| Ordinary PDF text | Available `pypdf` / `pdfplumber` | Text order may differ from reading order |
| Columns, tables, figures, scans | `extract` below | Inspect page renders for meaning and layout |
| New PDF | Read `design/design.md`, then `run` | ReportLab body; optional Chromium cover |
| Word layout preservation | `word2pdf` | LibreOffice only; not text reflow |
| Fill existing form | `fill --inspect`, then `fill` | AcroForm fields; reopen and inspect appearance |
| Restyle Markdown/text/PDF | `reformat` | Rebuilds content, does not preserve source layout |
| Cover + body merge | `scripts/merge.py` | Validate resulting page count |

Before the first create/edit/fill command, emit the host operation marker when
available:

```text
artifact_operation_started(kind="create|edit", format="pdf", expected_output_count=1)
```

Skip the marker for read-only operations. Never claim that a tool ran if the
host does not expose it.

## Runtime and installation approval

Python 3.10+ is required. Explicit `ARTIFACT_*` values always take precedence:

| Capability | Runtime |
| --- | --- |
| Python | `ARTIFACT_PYTHON` |
| Creation | `reportlab`, `pypdf`, `pdfplumber` |
| Structured extraction | `pymupdf`, `pdfplumber` |
| Forms | `pypdf` |
| OCR | `pytesseract`, `pillow`, Tesseract and requested language data |
| Charts/math/flowcharts | `matplotlib` |
| Cover | `ARTIFACT_NODE`, Playwright, bundled Chromium or `ARTIFACT_CHROMIUM` |
| Poppler rendering | `ARTIFACT_BIN_DIR` containing `pdftoppm` and `pdfinfo` |
| Word conversion | `ARTIFACT_SOFFICE` pointing to LibreOffice `soffice` |

OCR accepts `ARTIFACT_TESSERACT` for an explicit executable, otherwise searches
PATH. If runtime variables are absent, the Bash entrypoint discovers existing
tools on PATH and common Homebrew, system, Conda, and user locations. It never
replaces an explicitly selected Python with a different interpreter.

Node remains preferred. If no installed Node is found, the entrypoint reuses
Bun on PATH or the host's `COMMON_AGENT_BUN_PATH` / `COMMON_AGENT_EXEC_PATH`.
`ARTIFACT_NODE` can explicitly select Node or Bun. Existing Playwright in
`ARTIFACT_NODE_DEPS_DIR` is reused before any installation request. Unavailable
Playwright or browser launch failures keep the existing body-only fallback;
report the omitted cover and the actual diagnostic. Only a missing browser
binary may request browser installation. Content/PDF rendering errors still fail.
Python installation overrides only pip's user/prefix/root/target destinations;
configured package sources, certificates and proxies remain in effect.

Dependency installation is **disabled by default**. Do not run `brew`, `apt`,
`pip install`, `npm install`, or browser downloads until the user explicitly
approves the named dependencies and commands. Never set
`ARTIFACT_ALLOW_INSTALL=1` without that approval. Existing authorization for
the same named operation remains valid.

Python/Node dependency target precedence:
`ARTIFACT_PYTHON_DEPS_DIR` / `ARTIFACT_NODE_DEPS_DIR`, then
`ARTIFACT_RUNTIME_ROOT`, then the current user's platform cache directory.
The default never depends on the workspace, skill installation, or another
user's home directory. Do not install into the global interpreter, workspace
source directories, or product tool directories.

For a new PDF built from content, run the full inventory before the first
`run` or `reformat` operation:

```bash
bash <skill-dir>/scripts/make.sh check
```

For Word-to-PDF conversion, call `word2pdf` directly. Its operation-specific
gate checks LibreOffice and Python 3.10+; it does not need ReportLab,
pdfplumber, Node, Chromium, or matplotlib. Do not run the full inventory first
or ask to install those unrelated dependencies. Poppler enables visual QA;
if it is missing, retain any converted PDF and report visual QA as unverified
until that inspection can run. An unavailable LibreOffice still blocks the
conversion and requires an explicit installation decision.

For read-only structured extraction, do **not** run the full inventory. Use its
narrow check, then the operation:

```bash
bash <skill-dir>/scripts/make.sh check --for extract
bash <skill-dir>/scripts/make.sh extract --input source.pdf --out-dir extracted
```

`check --for extract` checks only Python 3.10+, `pymupdf`, and `pdfplumber`.
The full inventory checks creation packages and Poppler; Node/cover,
LibreOffice, and matplotlib are optional capabilities. Operation commands also
check their own dependencies. An unrelated missing generation, form, cover, or
Word dependency must not block extraction. If a read/extract request is already
running `make.sh extract`, do not insert the full `make.sh check` before it.

When the relevant operation/check exits `2` or reports
`DEPENDENCY_ACTION_REQUIRED=1` / `USER_DECISION_REQUIRED=1`:

1. Identify the dependencies needed for the user's requested operation.
2. Identify the packages/tool required by the operation. For skill-managed
   Python packages, use the helper's rerun command; do not construct a
   host-specific `pip --target`, `PYTHONPATH`, interpreter, or install path.
   The creation check reports `PDF_INSTALL_PERMISSIONS=<JSON>` without writing
   to the destination. It includes the first missing ancestor when the selected
   dependency directory needs parent directories created; an existing target
   reports only itself. Install destinations and `ARTIFACT_*` overrides are unchanged.
3. Actively ask for approval before downloading or installing. Example:
   “检测到当前 PDF 操作缺少以下依赖，是否允许执行这些安装命令？”
4. After approval, execute only those commands. For skill-managed installs,
   use `request_permissions` if the runtime still needs filesystem or network
   access, copying the reported JSON as its `permissions` value. Use the exact
   reported directory rather than an inferred platform cache path. If the
   record is unavailable, resolve the actual target before requesting access.
   Then set `ARTIFACT_ALLOW_INSTALL=1` in that command invocation. Preserve any
   `ARTIFACT_*` variables from the original invocation. The record covers only
   the managed Python install, not Poppler or other installers.
5. Rerun the same relevant operation/check with the same runtime variables,
   then continue the original task.

Keep exports and their command in the same tool invocation; independent shell
calls do not retain environment changes. The `make.sh` entrypoint resolves its
own helper path and runtime target. Do not run `runtime_deps` directly or
require users to set `PYTHONPATH`. Do not expose internal paths in ordinary
task responses; permission requests must use the actual reported directory.
When the helper prints `RERUN_SAME_PDF_COMMAND_WITH=ARTIFACT_ALLOW_INSTALL=1`,
the Agent must reissue the same command it just ran with that environment
variable; it must not invent a new path or reconstruct an installation command.
`PDF_PYTHON_SETUP_FAILED=1` means target resolution or an approved install
failed, not that the user has withheld installation approval. Retain that
approval, report the actual failure, and request only any missing runtime
permissions before retrying the same command. Without a known denied resource,
do not repeat a broader guessed permission request.
Do not request Node, LibreOffice, matplotlib, or OCR languages for operations
that do not need them. `check` does not test a browser launch and must not be
reported as proof that cover rendering works.

Never replace an environment failure with “upload a screenshot/text instead”,
or declare the PDF corrupt before an available reader has actually tried it.
No installation or upgrade may occur silently, even to repair a failed test.

### Windows

The entrypoint requires Bash; native PowerShell/CMD execution is unsupported.
For Git Bash, use POSIX paths for native Windows executables:

```bash
export ARTIFACT_PYTHON="/c/Users/USER/AppData/Local/Programs/Python/Python313/python.exe"
export ARTIFACT_NODE="/c/Program Files/nodejs/node.exe"
export ARTIFACT_BIN_DIR="/c/tools/poppler/bin"
export ARTIFACT_SOFFICE="/c/Program Files/LibreOffice/program/soffice.exe"
bash <skill-dir>/scripts/make.sh check
```

WSL is a separate Linux environment: use its Linux Python, Node, Poppler and
LibreOffice. Do not reuse Git Bash `/c/...` examples as WSL configuration.
Windows execution needs platform regression; a macOS test does not establish
Windows compatibility.

## Structured extraction and scans

```bash
bash <skill-dir>/scripts/make.sh extract \
  --input source.pdf --out-dir extracted/source --render

# Work on a bounded page range for large documents
bash <skill-dir>/scripts/make.sh extract \
  --input source.pdf --out-dir extracted/pages-3-5 \
  --page-start 3 --page-end 5

# Explicit OCR: language data must already be installed or approved
bash <skill-dir>/scripts/make.sh extract \
  --input scanned.pdf --out-dir extracted/ocr \
  --ocr --ocr-lang chi_sim+eng --ocr-timeout 60
```

`--dpi` supports 72–220, default 144. Page ranges are 1-based and inclusive.
`--ocr-timeout` is seconds per tile, default 60, maximum 600; it is not a
whole-document timeout. For large PDFs, use small page ranges.

The extractor writes `document.json`, image assets and page PNG parts:

- `page_count`: total source pages; `extracted_page_count` and `page_range`:
  selected subset. `pages[].page` keeps original page numbering.
- `pages[].blocks`: native text/spans with bounding boxes, font and size.
- `pages[].images`: embedded image assets, SHA-256, dimensions and placements.
- `pages[].tables`: best-effort rows/cells; `table_warning` records failure.
- `pages[].ocr_blocks`: OCR words, boxes and confidence. OCR runs only on pages
  with no native text and only when explicitly requested.
- `visual_fallback_pages`: selected pages without usable extracted text.
  Each such page automatically gets bounded PNGs, even in a mixed text/scan
  document and even without `--render`. Blank pages also need visual review.
- `rendered_pages`: ordered page/part paths, dimensions, DPI and clip boxes.
  Each PNG is bounded to 4096px per dimension; long pages are split.
- `status=partial` and `pages[].ocr_warning`: OCR failed or timed out, but
  native evidence and visual fallback remain available. This is not full OCR
  success. Read warnings in the manifest and CLI summary.

When `visual_fallback_required=true`, inspect the indicated PNGs in page/part
order with the available vision tool, or use approved OCR. Continue the
requested summary/transcription; do not stop at “no text layer”.
If no vision tool exists, explain the specific missing capability.

A page with native header/footer text and a scanned body still needs
`--render` and visual inspection. Nonempty OCR is not proof of complete or
correct recognition. Tesseract defaults to English; Chinese requires language
data such as `chi_sim`. Handwriting and complex formulas are not guaranteed.

Text/image/OCR boxes use unrotated PyMuPDF coordinates. Render clip boxes and
page width/height use rotated page coordinates. Table boxes use pdfplumber's
page coordinates, which can differ for cropped/rotated pages. Do not overlay
these layers without the appropriate transformation.

Never send the original PDF, a full-resolution long raster, or a failed
intermediate file to a vision tool. Verify PNG existence and dimensions first.
No tile overlap or document-wide output quota is provided; review text crossing
tile boundaries and control large jobs with page ranges. Password input is not
implemented: request an unlocked copy for encrypted PDFs.

## Create and reformat

Read `design/design.md`, prepare the user's actual content, then:

```bash
bash <skill-dir>/scripts/make.sh run \
  --title "Document title" --type report \
  --content content.json --out artifacts/report.pdf --no-cover
```

Omit `--no-cover` to request a cover. Missing Chromium causes a body-only
fallback; report the omitted cover explicitly. Cover setup timeout is
`ARTIFACT_TOOL_TIMEOUT_MS` (default 120000). Missing requested chart/math
support must fail clearly; use text-only output only if the user accepts it.
Never deliver the demo/placeholder body as the user's finished document.

`reformat` supports Markdown, plain text, PDF and content JSON. Markdown
supports basic headings, emphasis, lists, fenced code and simple tables.
Plain text remains literal. PDF reformatting uses heuristics and can duplicate
table text or reorder figures; inspect extracted evidence before promising
faithfulness. It does not provide arbitrary in-place PDF editing, redaction,
PDF/A conversion, accessibility tagging, or pixel-identical reconstruction.

## Forms

```bash
bash <skill-dir>/scripts/make.sh fill --input form.pdf --inspect
bash <skill-dir>/scripts/make.sh fill \
  --input form.pdf --out filled.pdf --values '{"FullName": "Jane Doe"}'
```

Use exactly one of `--values` or `--data values.json`. Only use discovered
field names and allowed choices. Unknown fields/invalid choices return a
validation error, not a successful partial fill. The writer regenerates
appearances and reopens the output to verify values; still render the output
to check glyphs and selected radio/checkbox appearance.

Inspect AcroForm fields and page Widget annotations. Widget-only, inherited
field structures and multi-select fields may require additional handling.
XFA, signing, signature-preserving edits and flattening are not implemented.
Do not rewrite a signed document or claim flattening without a separate
supported route. Preserve form interactivity.

## Word conversion and delivery checks

```bash
bash <skill-dir>/scripts/make.sh word2pdf \
  --input documents/source.docx --out artifacts/source.pdf
```

Supports `.doc` and `.docx` through LibreOffice. Discovery considers
`ARTIFACT_SOFFICE`, skill-private `.runtime/office`,
`ARTIFACT_RUNTIME_ROOT/office`, PATH and common host locations.
If absent, show the platform command (e.g. macOS
`brew install --cask libreoffice`) and ask approval before executing.
Use the conversion command's actual diagnostic to request only the missing
conversion dependency. Reply in the language of the user's request unless
they explicitly select another language. A dependency request is a blocked
conversion, not a completed PDF delivery.

Do not implicitly substitute AppleScript, `osascript`, Microsoft Word
automation, `cupsfilter`, Preview or Python text reflow. An explicitly
requested Word automation route needs separate host Automation permission.
LibreOffice preserves many layouts but not proprietary fonts, macros,
ActiveX, all tracked-change views or every Word-specific feature.

Retain generated PDFs before optional QA. `validate_pdf.py` checks existence,
size, header/EOF, and page count with an available reader. Reader absence is
`unverified`; failure of all available readers is an error. Source image/table
counts are heuristics, not proof of content equivalence.

Before claiming visual quality:

1. Render final pages with Poppler using a bounded page range and DPI.
2. Actually inspect for blank output, clipping, overlap, missing glyphs,
   broken tables, stale form appearances and unreadable charts.
3. Verify plausible page count/file size and reopened form values.
4. After corrections, render and inspect again.

Successful PNG rendering only proves renderability, not visual inspection.
If Poppler or a vision tool is unavailable, retain and return the generated
PDF with `visual QA: unverified`; do not claim inspection passed.
Do not delete a valid output due only to a missing optional validator.

Return the final PDF and material limitations. Keep intermediate HTML, body/
cover PDFs, assets and logs out of the delivery unless requested.
