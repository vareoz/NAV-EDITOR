# Exporting a Legacy Word DOC

Use this path when the user explicitly requests a DOC file, including exporting
content already present in the conversation. Reuse that content without asking
the user to choose DOCX instead.

1. Probe only the required conversion capability:

   ```bash
   "${ARTIFACT_PYTHON:-python3}" scripts/docx_to_doc.py --check
   ```

   The helper prefers `soffice` from `ARTIFACT_BIN_DIR`, then PATH. On macOS it
   can instead use native `textutil` from PATH for simple text documents. Do not
   gate this path on the general `env_check.sh` status: a missing renderer is
   separate from a missing DOC converter. Do not install optional Python packages
   merely to probe legacy conversion.

2. Build a hidden intermediate DOCX from the requested content using the normal
   creation workflow, then run `scripts/docx_validate.py`. The operation marker
   still describes this DOCX creation step. Keep the intermediate private.

3. Export with the helper:

   ```bash
   "${ARTIFACT_PYTHON:-python3}" scripts/docx_to_doc.py .work/brief.docx output/brief.doc
   ```

   It checks the binary OLE signature and reads the DOC back to compare body text
   before publishing the output. A filename ending in `.doc` is not sufficient:
   never rename DOCX, RTF or HTML to DOC. A failed conversion must not be delivered.

The `textutil` fallback is limited to simple paragraph-based text. Tables,
numbered lists, images/objects, equations, embedded content, headers/footers,
fields, comments and tracked changes require LibreOffice. Unknown content elements
also require LibreOffice; the native path accepts known paragraph/run text only.
Legacy conversion can change layout. Render/inspect when the runtime supports it;
otherwise disclose that format and body text were checked but visual QA was not
performed. Do not claim exact formatting fidelity or a page count without evidence.

If no converter is available, or verification fails, report the specific blocker
and offer DOCX/RTF as alternatives. Do not silently substitute formats or repeatedly
retry an unavailable converter. Deliver the verified DOC through the ordinary-file
attachment contract and confirm registration before claiming delivery.
