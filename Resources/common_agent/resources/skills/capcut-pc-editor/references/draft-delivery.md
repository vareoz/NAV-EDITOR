# Draft product delivery

Use this contract when delivering a workspace draft as an Agent product. Editing the user's open timeline alone does not require a new workspace or `.draft`.

## Product types

The writer contract has four types: `default` for ordinary editing when no specialised product contract applies; `clip` for visual rough-cut products; `transcript` for speech-manuscript products; and `storyboard` for composed-film products with final segment bindings. Emit the type explicitly. First delivery/new version selects when to deliver, not the product type: a first rough cut still uses `clip` or its speech `transcript` contract. Do not emit the retired `finished-video` name. `--draft default` still routes CLI commands to the main draft; `type: "default"` does not select an editing target.

Evidence does not select the product type. Use `transcript` when the edit centres on spoken delivery/content (talking-head, interview or lecture cleanup/condensation), or the user requests a source manuscript. A narrative/scene/action rough cut uses `clip` even if ASR or `speech-cues` protects its dialogue boundaries; dialogue, voiceover or subtitles alone do not imply a manuscript product. Keep those ASR files as internal evidence without calling `transcript-index` for delivery.

Client parsing, persistence and display of these types/extensions must be verified separately. Producing a valid file is testable independently; delivery acceptance does not prove the corresponding view works. Do not rewrite already-delivered products merely to change their type, assume legacy aliases, or downgrade a specialised product to `default`/`clip` to hide a missing client view.

## Basic editing and visual rough cuts

For the first ordinary-editing workspace product, after editing and verification, write a plaintext `*.draft` file in the current session working directory, then pass its absolute path to `agent_result_delivery`:

```json
{
  "draft_id": "x9k2",
  "name": "The edit",
  "type": "default"
}
```

Replace the example ID with the workspace's exact `native_id` from `workspace create/show`, without the routing prefix `shadow:`. Optional `uuid` is compatibility metadata, not the association key. Never invent a native ID for the open main draft.

This envelope identifies the product. It is not the encrypted native draft, an export or another timeline write. Both `default` and `clip` use this identity-only shape; visual rough cuts set `type: "clip"`. The client reads actual content through `draft_id`; do not duplicate clip lists, add `storyboard`, or analyse media merely to populate Detail. Captions-only/basic editing uses `default`, not `transcript` just because ASR or subtitles were used.

Do not turn this example into a specialised product by changing only `type`. For `transcript`, deliver the complete file returned by `transcript-index`, including its `transcript` object; for `storyboard`, keep the workflow's storyboard payload. Reuse a complete matching envelope already generated in this run instead of writing a second simplified delivery file. Tool acceptance alone does not prove client import: if the returned result reports an asset-import failure, report that failure rather than claiming delivery is complete.

## Another version of a rough cut

The latest user intent selects the lifecycle. An ordinary follow-up edits the existing workspace in place: no copy, no new or rewritten `.draft`, no delivery call. “Trim another 10 seconds” or “remove the first 30 seconds” does not by itself request a historical version, even if an earlier turn requested one. Only an intent to preserve the existing result while creating another version/copy/alternative creates a new workspace and a new delivery. This rule applies to ordinary workspace editing as well as rough cuts. On an explicitly requested retry of a failed delivery, reuse the existing envelope and IDs; do not create another version.

Version association applies only between workspace draft products: both the source and the new output must be workspaces. When delivering another version of an existing workspace rough cut, add top-level `source_draft_id`. This applies both when rebuilding from that workspace product's original input materials and when recutting that workspace. Capture the verified source association before creating/selecting the new output workspace. The example below is a visual rough-cut version (`clip`); an ordinary-editing new version uses `default`, and `transcript`/`storyboard` keep their specialised payloads:

```json
{
  "draft_id": "n7p3",
  "name": "The edit - another version",
  "type": "clip",
  "source_draft_id": "x9k2"
}
```

For a transcript version, use `transcript-index --source-draft-id <verified-source-native-id>` on the new output workspace. It writes the top-level association together with the full transcript; pass its returned file directly to delivery. Do not put the association only in delivery `extra_json` or handwrite a second envelope. Omit the flag for a first product.

`draft_id` identifies the newly produced workspace; `source_draft_id` is the exact `draft_id` of the source workspace product the user is revising or regenerating. Take it from that product's existing `.draft`, host context explicitly identifying a workspace product, or the source workspace's `native_id` from `workspace show`. A focused main-timeline ID is not a workspace-product source. Rebuilding from raw inputs does not erase an already established workspace association; reusing the same media alone does not establish one. Do not independently replace the identified source with a guessed first/root/latest version.

Use bare workspace IDs, not `shadow:`/`default` routing references, main-draft IDs, `r...` revisions, filenames, segment IDs, or project Asset UUIDs. Do not use the new output's ID as its own source. For a first or unrelated standalone workspace product, omit `source_draft_id`; do not write an empty string or `null`. If the source workspace identity is missing or ambiguous, resolve it from the host/user before claiming version-linked delivery; never fabricate it. Editing the same workspace in place or retrying delivery does not create a new version: a retry reuses the same envelope and IDs.

Main-timeline editing has no product-version association. Do not create a workspace, `.draft`, or `source_draft_id` merely because the user says to edit the main timeline again. If the user separately requests a first standalone workspace made from main-timeline content or raw inputs, that output has no `source_draft_id` unless an existing workspace product is explicitly the version source. A requested new workspace version must use a distinct output workspace and preserve the source version; a delivery retry instead reuses the same output.

The field lets the client associate draft versions; it does not clone a draft, change the selected editing target, insert clips, or alter `type`. Keep the existing main/workspace routing rules and any specialised product contract. Writing the field is not proof that a particular client build has displayed the version group.

## Specialised product contracts

A specialised workflow or the user may explicitly supply an extended delivery contract, such as `type: "storyboard"` with a `storyboard` object for a composed film. Follow that contract only for that product. Do not automatically add storyboard metadata to basic editing or visual rough cuts just because the result is complete, contains several clips, or was made using the rough-cut Skill. Storyboard composition instructions belong to the specialised workflow, not this executor.

If such a contract needs native segment bindings, copy `segment_id` from current `rough-cut-verify.data.segments`, `index --track`/`track`/`find`, or `segment`. These are full native IDs, not `seg:` handles, source asset IDs or old pre-cut IDs. Reuse an already-current listing rather than querying every segment separately.

`type: "transcript"` uses [transcript delivery](transcript-delivery.md): `transcript.sources` maps original media paths to unchanged full-source ASR words JSON paths; `transcript.source_duration` maps the same paths to `{start,end}` ASR coverage on the original-file clock in seconds (currently `start=0`, `end=probed full-file duration`). Retained ranges, order and speed come from the native draft, not a duplicate snapshot. Use it for the speech-manuscript products defined above, not every rough cut using speech evidence; captions-only/basic edits use `default`. This does not implement text-driven deletion/restoration or live synchronization; client parsing/display still needs adaptation.

Additional fields require client parsing, persistence and UI support. Generating and delivering a file does not prove that the installed client displays its extensions. Never edit the encrypted native draft to repair delivery metadata.

Delivery/registering a draft Asset does not insert its clips into the user's timeline. When the user requests that insertion, obtain its ready project Asset UUID and follow the separate [Session add-draft contract](add-draft.md); neither the envelope filename nor draft_id substitutes for asset_id.
