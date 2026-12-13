# Native looks and algorithms

These typed glue commands require a client that registers the corresponding native command and its runtime adapters. A missing adapter, download/service failure or account refusal is returned unchanged through the existing error contract. Glue 4.83.0 does not upgrade the native client. The integration is covered by offline transport/contract tests; rendered and audible outcomes remain unverified until reviewed on the target client.

Use `capcut-pc-editor help COMMAND` for exact options. These target-based commands take one `seg:...` handle, except audio `denoise`, which also accepts selectors. They inherit global `--draft` / `--timeline` binding and support `--dry-run` and structural `--if-revision`. Put globals before the command. `--timeout` after an algorithm command is a duration with units, while global `--timeout` before the command remains transport seconds.

## Command mapping

| Glue command | Native command | Scope |
| --- | --- | --- |
| `mix-mode` | `draft video mix-mode` | One PIP video above T0 |
| `matting-stroke` | `draft video matting-stroke` | One video/photo |
| `smart-color` | `draft video color smart-color` | One video/photo; native enforces availability |
| `color-correct` | `draft video color correct` | One video/photo; resource required on first enable |
| `text-effect` add / target form | `draft text effect add/update` | Flower text creation / one text segment |
| `global-filter` | `draft filter add` | One global filter track segment |
| `global-adjust` add / `--remove` | `draft adjust add/remove` | One global adjustment track segment |
| `global-effect SEG --params-json` | `draft effect update` | Existing global effect segment, not a video attachment |
| `upscale-resolution` | `draft algo upscale-resolution` | One video/photo; wait requested |
| `ai-frame-interpolation` | `draft algo ai-frame-interpolation` | One video; wait requested |
| `beat-markers` | `draft video beat add/remove` | One video/audio; absolute source-media times; see [marker contract](beat-markers.md) |
| `video-tracking` | `draft algo video-tracking` | One source video + one visual follower; see [tracking contract](video-tracking.md) |
| `video-tracking-status` | `draft algo query/wait` | Existing tracking task only; no resubmission |
| `reverse` | `draft algo reverse` | One video or audio, excluding photos |
| `denoise` | `draft algo denoise` | Audio streams selected from video/audio, or one video picture |
| `deflicker` | `draft algo video-deflicker` | One video |
| `lip-sync` | `draft algo lip-sync` | One video/photo subject, audio or text input |
| `subtitle-keywords` | `draft algo subtitle-keywords` | Compatibility entry for explicit automatic-detector diagnostics; ordinary keyword emphasis uses Agent selection + `restyle --words` |

## Looks and global tracks

Search and select exact catalogue IDs first. `materials --kind mixmode`, `matting_stroke`, and `flower` return an `apply_command`. A handoff is a supported write shape, not proof that the resource rendered correctly. Smart-colour resources must come from verified native resource metadata; do not invent an ID or substitute a filter.

```bash
capcut-pc-editor mix-mode seg:12345678 --material ID
capcut-pc-editor mix-mode seg:12345678 --remove
capcut-pc-editor matting-stroke seg:12345678 --material ID --stroke 0.35 --color '#FFFFFF' --alpha 0.8
capcut-pc-editor matting-stroke seg:12345678 --remove
capcut-pc-editor smart-color seg:12345678 --intensity 0.8 --mode 1
capcut-pc-editor color-correct seg:12345678 --material ID --intensity 0.6
capcut-pc-editor color-correct seg:12345678 --remove
capcut-pc-editor text-effect --material ID --text 'Hello' --start 0s --duration 3s
capcut-pc-editor text-effect seg:12345678 --material ID
capcut-pc-editor global-filter --material ID --start 0s --duration 3s --intensity 0.6
capcut-pc-editor global-adjust --start 0s --duration 3s --brightness 0.2 --contrast 0.1
capcut-pc-editor global-adjust seg:12345678 --remove --if-revision REVISION
capcut-pc-editor effect-params seg:12345678
capcut-pc-editor global-effect seg:12345678 --params-json '{"REAL_ENGINE_KEY":0.6}'
```

`--remove` cannot be combined with enabling values. Matting-stroke additionally accepts `--distance`, `--shadow`, and `--texture` as finite native engine values; obtain resource-specific values from metadata instead of assuming a universal 0–100 range. Colours accept hex `#RRGGBB` or `#RRGGBBAA`.

`global-adjust` requires at least one of brightness, contrast, saturation, color-temperature, highlight, shadow or sharpening. Global additions require explicit start/duration; `--track Tn` is optional. Their readback checks one created segment, its kind/time/track, flower text or filter resource, and preservation of existing segments. This verifies structure, not all slider values or pixels. Removal must read back the selected global adjustment as absent.

`effect-params` accepts existing global effect segments as well as attached clip effects. Global effect updates use absolute finite values in each slider's real engine range, inline JSON or `@file` (at most 1 MiB). Relative/string values are not supported by this glue entry. Unknown keys and out-of-range values fail before writing. Readback checks selected slider values and preservation of the effect's resource/timing/layout and other segments. Existing `effect VIDEO --params-json` retains its attachment meaning.

## Algorithms and results

```bash
capcut-pc-editor upscale-resolution seg:12345678 --mode 4k --timeout 10min
capcut-pc-editor ai-frame-interpolation seg:12345678 --fps 60 --model cloud --timeout 10min
capcut-pc-editor reverse seg:12345678 --timeout 10min
capcut-pc-editor denoise seg:12345678 --stream audio --rate 0.8 --denoise-mode 1
capcut-pc-editor denoise "type=video track=T0" --stream audio --rate 0.8 --denoise-mode 1
capcut-pc-editor denoise "seg=12345678,87654321" --remove
capcut-pc-editor denoise seg:12345678 --stream video --level strong --timeout 10min
capcut-pc-editor denoise seg:12345678 --stream audio --remove
capcut-pc-editor deflicker seg:12345678 --mode time-lapse --level strong
capcut-pc-editor lip-sync seg:12345678 --input audio --audio-segment seg:87654321
capcut-pc-editor lip-sync seg:12345678 --input audio --audio-path /abs/voice.wav --audio-start 2s --audio-duration 8s
capcut-pc-editor lip-sync seg:12345678 --input text --text 'Hello' --speaker REAL_SPEAKER_ID
capcut-pc-editor lip-sync seg:12345678 --remove
capcut-pc-editor subtitle-keywords seg:12345678 --language zh --replace
capcut-pc-editor subtitle-keywords seg:12345678 --language en --apply=false
```

Audio `denoise` preflights all selected targets, then uses the existing sequential fan-out with one native `--seg-id` request per clip. Images and non-media targets fail before writing; native still validates audio availability. `--remove` and `--dry-run` support the same selectors. This is not an atomic/native batch: preserve each native result, stop on failure or unknown outcome, and never replay the confirmed prefix. `--stream video` still requires one handle. `segment` does not expose persistent denoise properties; native receipts are not an independent audible-effect check.

Upscaling accepts `1080p|2k|4k`; interpolation accepts `30|50|60` fps and `client|cloud`. Both request terminal waiting. Reverse, video denoise and deflicker use native terminal wait semantics. Denoise audio options (`rate`, `denoise-mode`) cannot be mixed with video `level`; video levels are `weak|strong`. Deflicker modes are `fluorescent|time-lapse`; levels are `weak|recommended|strong`. Algorithm timeout defaults to 10min; lip-sync defaults to 20min. Glue gives the transport at least that deadline plus 5s and restores its options after the call.

Lip-sync audio input needs exactly one audio handle or bare absolute readable file. File start/duration cannot accompany an audio handle. Text input needs literal text and a real speaker ID, optionally positive `--speed` and `--emotion`. `--retain-background-audio` requires video, and `--duration-policy reject|extend` defaults to reject. Native validates faces, reversed video, driver length and products. The remove form starts no new job and cannot carry input values.

Ordinary subtitle keyword emphasis uses [Agent selection + `restyle --words`](materials.md#subtitle-keyword-emphasis) and does not depend on this automatic service. The `subtitle-keywords` compatibility entry remains for explicit detector diagnostics, not the normal highlighting route. With `--apply=false` it returns native detected ranges with `changes:null`; it cannot also replace highlights. Applying/replacing uses the ordinary guarded write. Accept one text segment or a subtitle template (`meta_type=text_template_subtitle`); decorative, lyric and unclassified templates are not subtitle targets. Native determines whether the selected cue supports detection. A detector failure does not establish that phrase styling is unavailable. Do not retry an uncertain write or work around an authorization rejection.

Successful algorithms preserve `data.native_result`, including whatever task IDs, ranges and product evidence native actually supplied, and report `completion.state:native_returned` / `effect_verified:false`. No invented task status or automatic resubmission is added. An acknowledged native success followed by failed readback retains native evidence and returns the existing unknown-outcome error. Once the host is idle, reconcile the same target instead of rerunning the job. Only review the final image/audio after the native task has actually finished; `ok:true` and an unchanged structural revision are insufficient acceptance evidence.
