# Text curvature

`restyle <text handle | "selector"> --curve-angle 162deg` enables a static text
curve and sets its angle in one native style patch. Bare degree values are also
accepted. The value must be finite and in `[-360,360]`; percentages and radians
are not accepted. `--curve true` enables the stored angle; `--curve false`
disables the curve without resetting its angle. Combining `--curve false` with
an angle is rejected before writing.

Only ordinary text segments are supported, as with the existing restyle
contract. A selector uses one native multi-target patch. A failure can leave a
partial outcome: inspect the same target, never automatically repeat the batch.
An angle is not an animation property, font size, rotation or position.

Preserve the original words, timeline and track. Native full extraction currently
omits the curve fields. `curve_request.angle_verified=false` and
`write.unverifiable` report this boundary; acknowledgement is not angle readback.
Use one fresh representative frame to inspect appearance. During controlled
testing, the saved draft's material `text_curve.enable/angle` provides additional
independent evidence; the executor does not infer those fields from defaults.
This capability test does not restore an unavailable historical project.
