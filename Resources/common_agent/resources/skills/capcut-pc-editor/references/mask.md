# Geometric masks

Use `mask` to hide/reveal a shaped region on a video or still. It does not crop the source, change segment timing, track a face, generate a matte or create a mosaic.

## Add, update, remove

```bash
capcut-pc-editor materials --kind mask --like circle --limit 3
capcut-pc-editor mask seg:12345678 --shape circle --material <ID_FROM_SEARCH> --width 0.5 --height 0.5 --center-x 0 --center-y 0
capcut-pc-editor mask seg:12345678 --width 70% --rotation 30deg --feather 10% --invert true
capcut-pc-editor mask seg:12345678 --remove
```

`--shape` plus `--material` adds a mask. Without them, geometry/invert options update an existing mask; `--remove` removes a mask, never the segment. Updating geometry does not replace the material/shape. Do not repeat an add as an update or after an uncertain result.

`--material` accepts a numeric catalogue ID or `vimo://ID` returned by `materials --kind mask`. A shape name or local picture is not a mask material. The material and shape must match; do not choose an unrelated search result solely because its ID is available.

Native shape keys: `rectangle`, `circle`, `line`, `mirror`, `geometric_shape`, `heart`, `pentagram`, `custom`, `contour`, `text`, `freeform`. Advanced shapes still require a compatible existing material; this command does not author custom paths, contour points or mask text. Catalogue availability varies; report missing resources rather than inventing an ID.

| Parameter | Contract |
| --- | --- |
| `--width`, `--height` | 0–1 or 0%–100%; mask size, not video scaling |
| `--center-x`, `--center-y` | -1–1 or -100%–100%; normalized mask-center offsets, 0 is centered |
| `--rotation` | Finite degrees, e.g. `30` or `30deg` |
| `--feather`, `--round-corner` | 0–1 or 0%–100% |
| `--invert` | Explicit `true` or `false` |
| `--mask-id` | Optional native mask ID for single-target update/remove; use an actual ID, not a segment handle |

Width and height are normalized independently. On a 16:9 picture, `--width 0.5 --height 0.5` produces a 16:9 ellipse even with `circle` material. For an actual round opening, use the picture dimensions to make the pixel axes equal (for example width 0.28125 and height 0.5 on an untransformed 16:9 picture), then inspect the rendered result; do not treat the shape name as an aspect-ratio lock.

Scalar `x`/`ratio` suffixes are not supported for mask geometry, even if an older native help example shows one. Omitted update properties are left to the native update contract; pass `--invert false` explicitly to turn inversion off.

## Batch and verification

A video/still selector validates the selection, then executes and checks each target serially in one glue call. The current native multi-target add applies geometry only to its first target, so this glue does not use it or retry it after submission. A failure stops the remaining targets and preserves the partial result; do not replay successful members. `--mask-id` is single-target only. `--if-revision` and `--dry-run` use the ordinary glue write contract; dry-run is local prediction, not a guarantee that resource download or the native edit will succeed.

`mask_readback` checks the attachment and requested geometry on every target using the post-write snapshot. `mask.readback_mismatch` blocks a completion claim; do not overrule it with a frame. After a batch, inspect the representative frame requested in `data.verification` once; it does not verify every target's appearance. An unchanged structural revision alone is not proof of failure. Do not replay after a partial/uncertain result; inspect state first. When no lower layer is present, the hidden region appears as canvas background/black, not an exported alpha-channel guarantee.
