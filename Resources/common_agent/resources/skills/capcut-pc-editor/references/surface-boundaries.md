## The edges of the surface

**Native looks and algorithms:** `mix-mode`, `matting-stroke`, `smart-color`, `color-correct`, `text-effect`, `global-filter`, `global-adjust`, and `global-effect <segment> --params-json` expose typed native writes. `upscale-resolution`, `ai-frame-interpolation`, `reverse`, video `denoise`, `deflicker`, and `lip-sync` operate on one explicit segment. Audio `denoise` also accepts selectors, preflights all targets and executes sequentially; it is not an atomic native batch. Read [command mapping, exact forms and acceptance boundaries](native-commands.md) before using them. They support `--dry-run` / `--if-revision`; native success and retained task data do not prove the final visual/audio effect. Never replay an uncertain write. Subtitle keyword emphasis follows [Agent selection + `restyle --words`](materials.md#subtitle-keyword-emphasis); the automatic `subtitle-keywords` compatibility entry is only for explicit detector diagnostics.

**Gaps:** `face-mosaic`, `match-colour` refuse with reasons; `capabilities` lists them and policy-disabled `export` under `unavailable`. Only bounded `excerpt` review is available. Unlisted commands do not exist. Global effects require `global-effect`; `effect` binds clips. Read [global effect scope](materials.md#global-effects).

"No such command" is what a typo produces; a caller who cannot tell the two apart hunts for another spelling, then substitutes the nearest thing that exists. **Cropping is not masking. A filter is not colour grading.**

| Refusal | What it means | What to do |
| --- | --- | --- |
| `capability.not_yet` state `not_yet` | The application does this; this layer cannot drive it yet | Tell the user it needs doing by hand |
| `policy.elsewhere` | Never this layer's job | Use your own tools, or hand it to the user |

Four more limits worth knowing before you plan:

- **You are on the draft they have open, unless you named a workspace.** Never take a draft identifier out of `data`; the one reported there cannot be used for addressing. The only routable references are `default` and the `shadow:<id>` that `workspace create` and `workspace list` hand back.
- **Finding or making new content is your own job, not this one's.** Search catalogue photos/videos with `materials --kind photo|video` and use the returned `vimo://...` add handoff. Search or generate user media with host tools, then pass the original absolute file path to `add --resource` after `probe`. Built-in looks and catalogue media are documented in [references/materials.md](materials.md).
- **One command runs at a time, and a slow one blocks reads too.** Trim source media before doing anything expensive to it.
- **Ask about what is theirs; work out what is not.** Wording, story and pacing are the user's — ask rather than inventing a caption. A clip's length, a hex colour, a workable position are measurable — never stop to ask for those.

## When the ask is craft, not mechanics

Content selection first loads `capcut-pc-rough-cut`; this executor handles the chosen edits. Read [craft routing](execution-safety.md#when-the-ask-is-craft-not-mechanics) and [base techniques](base-techniques.md) for reusable techniques; read caption mechanics before captioning. Genre workflows belong to their own Skill.

Cross-timeline operations preserve the same `--draft` scope. Never use two shadow workspaces as a pair of timelines, pass raw TIDs, use `--ref`, or replay an uncertain transfer. `timeline-copy`/`timeline-move` accept one segment, one placement (`--start` or `--preserve-start`), optional `--track`, and report destination IDs plus source/target readback changes. Separate native transactions mean partial failure is possible; `verified:false` requires inspection of both targets. Creation is workspace-only. Non-main timeline frame evidence is currently blocked because native extraction can return main-timeline pixels; use a bounded clip on the same explicit target. See [target and frame limits](workspace-targets.md).
