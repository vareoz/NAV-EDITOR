# The built-in catalogue

Subtitle-template `text_slots` describe rendering layers, not a transcript. A verified `logical_text` preserves the original cue even when Native exposes ordered fragments plus a full-text copy (`text_readback_form: ordered_fragments_and_full_copy`). Only an exact fragment concatenation is accepted; this never deduplicates spoken words or changes timing. `visual_outcome:not_evaluated` remains separate: inspect actual template appearance, clipping and unwanted visible text before claiming presentation quality.

Transitions, filters, effects, stickers and canned animations are not files on disk. They live in the application's own catalogue, and using one means naming it rather than pointing at a path.

This is different from the media the user brings and different again from anything you generate yourself: pass those bare absolute file paths unchanged to `add --resource` (quote spaces). For example `/Users/me/clip.mov` on macOS or `C:/Users/me/clip.mov` on Windows; Windows UNC paths are also supported. Do not add `local://` or `file://`, percent-encode filenames, or convert another platform's path. Legacy `local://` media inputs are rejected. Native's resource prefix is added internally after validation; catalogue `vimo://` routing is unchanged. `material-download` returns the same bare path in `path` and `resource`. Path spelling does not imply duration; the existing timing contract is unchanged.

## Named presets or catalogue search

**By name, only for the listed presets:** filter `--style` accepts only `clean`, `cool`, `film`, `mono`, `natural`, `warm`. Other filter names/styles (including anime) must go through `materials --kind filter --like "<requested style>"`, title review, then `filter <target> --material <returned-id>`; never probe them as `--style`.

```bash
capcut-pc-editor transition seg:a3f29b41 --style crossfade --length 0.5s
capcut-pc-editor filter     seg:a3f29b41 --style film --strength 0.8
capcut-pc-editor effect     seg:a3f29b41 --style cinematic
capcut-pc-editor animate    seg:a3f29b41 --preset rise --when in
```

**Changing only an existing filter's intensity:** use `filter <owning-video-or-image-handle> --strength 0.1` for 10%, or `--strength 0.7` for 70%. The input is a scalar from 0 to 1, not bare 10 or 70. Omit `--style` and `--material`: this updates the already attached filter without searching, adding or replacing a resource. Inspect `segment`/`index` to name the picture on the requested main or overlay track; a child `type=filter` handle is the attachment, not a valid target. A wrong attachment target stays rejected and, only when its real ParentID resolves, the error names that parent. Retry there preserving the original action: strength-only keeps the resource, replacement keeps the requested style/material, and removal keeps `--remove`. Do not guess a parent or fall back to another track. A missing existing filter is not permission to invent one. Read `data.verification` for the retained attachment and updated intensity. This command applies to the whole owning picture segment; it does not expose a spatial mask/local-region filter, and must not be presented as satisfying that separate request.

For internal effect sliders, read [effect parameters](effect-parameters.md). Use `effect-params <handle>` for actual keys/current values/engine ranges, then `effect <handle> --params-json '{"actual_key":0.5}'`. This updates an already attached effect; it does not add or replace one. With multiple effects, pass `--material ID` explicitly.

No search round-trip is needed; applying the resolved material can still require a network download. `help <command>` lists the names each one takes, and a wrong name is refused with the list.

**By search, for everything else:**

```bash
capcut-pc-editor materials --kind sticker --like "箭头" --limit 5
capcut-pc-editor materials --kind music --like "warm acoustic" --commercial-only --limit 5
capcut-pc-editor sticker --material 7268135494716837126 --start 2s --duration 3s
```

`materials` accepts search words, but matching depends on the catalogue; cross-language semantic matching is not guaranteed. Every candidate has `material`, `title`, `rights_metadata`, and `preview.image_url`; supported kinds also include their command handoff. The selection fields have the same shape for all kinds:

For cutout outlines (`matting_stroke`), a category-only request such as "search outlines" should use `materials --kind matting_stroke --limit 20` without `--like`, then inspect the returned titles. This lists panel candidates up to the limit, not necessarily the entire catalogue. Explicit `--like` uses case-insensitive title containment in the host's language, not semantic translation: `Stroke` may match `Paper Stroke`, while a translated category name may match nothing. Do not replace every category request with `Stroke`, because other outline titles need not contain that word. Do not silently drop a specific keyword after zero matches. Other kinds still require `--like`.

```json
{
  "material": "resource-id",
  "title": "Candidate title",
  "rights_metadata": {
    "version": 1,
    "commercial_tag": true,
    "premium_tag": null,
    "account_access": "unknown"
  },
  "preview": {"image_url": null}
}
```

`preview.image_url` is an available HTTPS cover URL, or `null` when no suitable cover is available. A cover helps choose a candidate; it is not a rendered preview of the applied effect. Search does not fetch images or apply materials. Raw metadata, signed download URLs, checksums and internal source details are not returned. Do not parse native payloads, issue extra queries, or repeatedly search just to fill unknown fields.

### Commercial use, premium material and account access are different

`rights_metadata.commercial_tag` and `premium_tag` are each `true`, `false`, or `null` (unknown). They report catalogue flags, not a legal opinion or current-account entitlement. A premium material can be commercially usable, and a non-premium material is not automatically commercially usable. A title such as “ADVERTISEMENT” proves neither. `account_access` is `unknown`: this search does not check subscriptions, purchases, trials or regional entitlements. Optional `paid_mode`/`subscribe_package` preserve a reported music payment strategy; they do not prove this account needs to pay, and absent fields do not mean free.

The CLI handles native field differences internally. Explicit catalogue flags are retained; missing, invalid or conflicting information stays `null`. `materials.metadata_incomplete` means some information could not be confirmed within the bounded lookup. Keep those unknowns visible; it does not mean the whole search failed or that every candidate is unavailable. Do not infer an answer from names, successful download or successful application. Authorization and transport failures are still reported as failures, not hidden as missing tags.

For an explicitly commercial-only request:

```bash
capcut-pc-editor materials --kind text_template --like "single-line title" --limit 5 --filter-commercial
```

This makes one search with `--filter-commercial`, resolves the returned metadata internally, then keeps only candidates with a positive commercial tag. It inspects at most `--limit` candidates (default 8; 1–30) and does not keep searching to fill the count. `commercial_filter` reports `checked`, `excluded_unknown` and `excluded_noncommercial` separately. `materials.commercial_unverified` means some returned candidates could not be verified and were excluded; no returned match is not proof the entire catalogue lacks commercial material. Unsupported native filters fail without silently retrying unfiltered. Without the flag, unknown and negative candidates remain visible with their distinct metadata.

For search-only requests, present candidate labels and unknowns without applying them. Describe positive tags as “platform-marked for commercial use” or “premium material”; scope restrictions still need the client's licensing contract. Do not invent account access, promise free use, request a purchase, or create a payment flow from these tags. Actual paid-operation checks and payment UI remain owned by the existing host/client commercial flow.

**Existing `--commercial-only` contract:** request the same native commercial filter, preserve its returned rows for inspection, and report `commercial_only:true`. This flag alone does not locally exclude rows; the provider may still return false or unclassified entries. Use `--filter-commercial` above when only explicitly marked candidates may be presented. Specifying both flags makes one filtered request and applies the strict local gate. Neither mode proves account access or unrestricted usage rights.

Use only `rights_metadata` for these distinctions. The ambiguous legacy `is_business` and `needs_subscription` fields are no longer part of the public response.

The response also declares `ui_panel_opened:false`: this command searches resources, not GUI panels. It never proves that a panel was opened. The editor exposes no panel-navigation command.

**Existing-audio voices and scene sounds:** search `materials --kind voice_change --like "<requested name>"` for changing recorded speech, even when the user calls it a “tone”; `tone` is only for reading new text with cloud TTS. A video's embedded sound is still recorded audio even without a standalone audio segment. `audio-effect <video> --style echo-plus|bad-signal` applies paired-render-verified scene resources. Alternatively use an ID returned with `apply_command` by the search. This mixed catalogue exposes only those entries (`partial_apply:true`); other entries, including Gump/Minion, remain `search_only:true`. Report these as found but not currently applicable through this layer, not as missing or proof of missing VIP access. Do not substitute a scene sound, TTS, detach/recreate the clip, or call native commands to bypass the gate. Native acceptance and structural preservation do not prove audible conversion; never claim to have listened because an audio file exists. No remove/stacking or automatic replay is offered.

For an existing global filter segment, `filter <handle|selector> --strength 0..1` updates the global filter itself through the native track-filter shortcut and verifies its resource and intensity. `filter "type=filter" --strength 1` addresses all global filter segments. Video-attached filter add/remove still uses video targets; global resource replacement/removal is not inferred from those options.

Searchable kinds include the CLI catalogue types `template`, `music`, `sticker`, `effect`, `filter`, `transition`, `text_template`, `sound`, `font`, `flower`, `subtitle_template`, `photo`, `video`, `material_package`, `emoji_sticker`, `lyric_animation`, `anim_text`, `anim_sticker`, `anim_video`, `curve_speed`, `digital_human_template`, `digital_human_background`, `digital_human_model`, `face_effect`, `face_sticker`, `auto_face`, `auto_makeup`, `matting_stroke`, `mix_mode`, `material_lib`, `style`, `tone`, `video_mask`, and `voice_change`. The compatibility names `image` (normalized to `photo`), `body_reshape` (to `auto_body`), `makeup` (to `auto_makeup`), `mixmode`, and `lyric_anim` remain accepted by the glue layer.

`photo` and `video` are catalogue searches, not host-file handoffs. Each result
includes a `vimo://<id>` resource and an `add --type image|video --resource ...`
command. Types without a verified glue-layer write command return
`data.search_only:true` and a `materials.search_only` warning; do not claim that
finding such an ID also applied it.

`mixmode`, `matting_stroke`, and `flower` now return typed write handoffs: `mix-mode <pip-video> --material ID`, `matting-stroke <video-or-photo> --material ID`, and `text-effect <text> --material ID`. These are supported entry points; a search result does not prove application or visual quality. Global filter/adjust additions and global effect parameter updates have separate track scopes. Read [native looks and algorithms](native-commands.md) for exact forms and acceptance boundaries.

The smart-beauty kinds search resources that `beauty` then applies to a video: `body_reshape`→`auto_body` (alias `body`; 美体/瘦身/长腿) and `makeup`→`auto_makeup` (alias `auto_makeup`; 美妆/妆容). Apply one searched id at a time: `beauty <video> --body <id> --amount 0.8` or `beauty <video> --makeup <id> --amount 0.8`; the command applies to all detected faces and keeps the video in place. Use `beauty <video> --off body|makeup` to remove the category. Do not pass these ids to `effect`/`filter`, and do not combine smart-beauty application with another beauty adjustment in one command. Both searches run through the active CapCut App resource pool so they use the same region and account context. If that overseas host rejects `auto_makeup`, return its capability error; never fall back to the standalone domestic resource pool. A given keyword can legitimately return an empty list (`materials.none`); surface that instead of retrying another kind. One-tap beauty presets (一键美颜) are intentionally not exposed because the pool rejects their native type.

`text_template` is for decorative overlays; use `text-template`. `subtitle_template` is for caption styles; use `caption-template`. Never swap these resource IDs. `text-template <target> --material <id> [--text "..."] [--verify]` converts ordinary text or replaces a decorative template. It stages the new design after the occupied timeline, verifies requested words and track, then removes the original and restores the original start. Subtitles/lyrics must use the caption path, never this recreation. This is not atomic: on failure inspect the returned changes/handle; never replay or delete the original manually. A successful final diff preserves other segments.

**Fit the chosen design before choosing another.** For a single template, `restyle <handle> --size ... --color ...` uses native template styling; `scale`/`reposition` adjust the whole design. Plain-text `--wrap` and backgrounds are not template operations. Preserve the requested text and nearby existing titles. Review a fresh representative frame for clipping, overlapping layers and baked-in words that are not editable slots. Fix size/placement when sufficient; choose a different design only when those cannot meet the request. Do not repeatedly replace a template to solve a sizing problem or declare success from its resource ID alone.

<a id="subtitle-keyword-emphasis"></a>
**Subtitle keyword emphasis:** read the existing subtitle text once and choose the meaningful words/phrases from the user's intent and sentence context. Apply each selection to its original cue with `restyle <single text/subtitle handle> --words "exact unique phrase" --color "#FFFF00" --bold`, using only the requested style changes. Use this path directly for ordinary keyword highlighting; do not call `subtitle-keywords` as a prerequisite or fallback. The Agent makes the semantic selection and the CLI computes the UTF-16 range from actual current text. Missing/repeated phrases, selectors and layout changes are refused before writing. Include more surrounding text to disambiguate a repeated phrase. Preserve the complete text, timing, layout and existing styling outside the selected ranges. Do not delete/recreate cues, add separate emphasis titles, or substitute a whole-sentence template. This path handles plain/native subtitles, not template render slots; report that boundary rather than flattening a template. Read back text/timing/track and inspect a fresh representative frame for the selected words and unchanged neighbours; native style acceptance alone does not prove the visual result.

For **styling existing subtitles**, search `materials --kind subtitle_template`, inspect the titles, then use `caption-template <handle | "subtype=subtitle track=T1"> --material <id>`. This uses the client's subtitle conversion, preserving each cue's own words and time range; it does not recreate captions through text overlays. Existing `text_template_subtitle` targets work too. The client may replace segment IDs: read the returned changes and `segment_id_after`, never reuse a removed ID. All selected targets are checked before writing; a later failure stops the batch and preserves its successful prefix. No automatic retry or whole-track fallback. Ordinary titles and decorative templates are refused, even if selected with `type=text`.

The returned `verified` covers readable text, timing (1ms serialization tolerance), track, resource and membership. Word timing is passed through the native conversion, but is not independently readable in stdraft (`word_timing_readback_verified:false`); rendering, not a resource ID, verifies the visible style. Review one representative dense caption after the batch; preserve the original wording/timing while fixing layout. For word-driven styles start from native ASR subtitles or `add-captions --native-words` with genuine word-timed input. SRT has no word times: do not fabricate them. New template segments still use `caption-template --material <id> --text "..." --start 0s --duration 3s` with exact absolute times, without word timing. The legacy single-template `--text` replacement is not the style-only workflow.

`mask` finds actual mask materials. Apply a matching ID with `mask --shape ... --material ...`; the shape name is not a resource ID. See [mask parameters and boundaries](mask.md). Search success does not guarantee a match for every shape.

`anim_text` searches text resource animations and also returns `animation_type` when reported (in/out/loop). Use its ID with `animate --material ... --when ...`; video preset resources are a different kind. `anim_sticker` search and `animate <sticker> --material <id> --when in|out|loop` were verified on the 2026-09-28 client. Choose the requested slot from the resource's intent, then inspect `animation_verification`; a named video `--preset` is not a sticker animation. Do not substitute ordinary stickers or claim application merely because search succeeded. Sticker `--length` remains a client hint, not guaranteed duration readback.

`mix_mode` / `mixmode` find blending-mode materials; `lyric_animation` / `lyric_anim` find lyric-animation materials. Each pair is an accepted alias with the same public result contract. `template` is not an alias for either of these or for `text_template`.

Respect `data.search_only:true` or an individual candidate's `search_only:true`: that result has no verified glue write command. Full templates and lyric animations remain search-only; mixed catalogues may provide an apply handoff for only some candidates. A successful search can be empty or fuzzy-match the wrong title, so an ID alone is not proof that the requested look was found. `body_reshape` and `makeup` results apply only through `beauty --body|--makeup`, never through `effect`/`filter`.

`face_effect` results include an `effect <target> --type face_effect
--material <id>` handoff. `curve_speed` results include a
`speed <target> --curve-material <id>` handoff. Both are backed by the
corresponding typed CLI apply paths; the target must still be a valid video
segment.

Music and sound ids are not audio files and must never be guessed into `vimo://<id>`. Download one, use the returned probed `resource`, then add it:

```bash
capcut-pc-editor materials --kind music --like "requested song and artist" --limit 5
capcut-pc-editor material-download --kind music --material 7065351832362092545
capcut-pc-editor add --type audio --resource /the/returned/path --start 0s
```

The download lands in this tool's persistent material directory rather than a session workspace or signed-URL temporary path. A successful response already includes the client's media probe; failure to decode is a failure, not a silent audio node.

For a **named song, artist or exact sound**, search first, inspect candidate identity, then download the chosen ID. If no candidate matches, say it was not found; do not silently use a similar title or the first downloadable result. Generic mood requests may still use `material-download --kind music --like "soft reflective acoustic"`: it picks the first downloadable fuzzy hit, not the best or an exact match. Its `materials.unreviewed_match` blocking warning, `requested_query`, title and `match_verified:false` require a relevance check before use. Decoding proof is not music identity, mood, licensing or final-mix proof. An unrelated title should not be added; use one host search with an output path if needed. Do not repeatedly download unavailable IDs.

**Catalogue photos and videos are distinct from user-local files.** Search
`materials --kind photo` or `materials --kind video`; use the returned
`vimo://<id>` with the reported `add --type image|video --resource ...`
command. User-provided or host-generated media still uses
a bare absolute path, preceded by `probe <path>`.

## Choosing well

**A requested visual style needs visual evidence.** `filter.data.verification` verifies only attachment and strength (`scope:attachment_and_intensity`, `visual_outcome:not_evaluated`). A filter named Anime is not proof that faces and objects became anime. For a style-transfer request, choose a relevant supported effect/style and inspect one representative rendered frame. If it only adjusts colour or fails to transform the subject, report the limitation; do not stack unrelated filters or claim success. A literal request for a known filter and numeric strength still ends at deterministic readback.

**Decorative stickers should support the subject, not cover it.** Inspect the current composition at the intended time, then add the selected sticker once. Use its created handle with `scale <handle> --to ...` and `reposition <handle> --x ... --y ...`; these change the sticker, not the picture underneath. Choose the size and empty corner from the actual frame, not a universal coordinate. `measure --segment` checks canvas bounds, not faces or text occlusion. Review the final shared timestamp once (or reuse the final `--verify` frame). If it hides the subject, subtitles or product, adjust only that sticker; preserve source framing, caption words and time ranges. Do not add more decorations to compensate for a poor placement. Explicit face-covering/mosaic requests are a different intent.

**Search results are ranked by the catalogue, not by taste.** Asking for "transition" and taking the first result means the ranking decided how the video looks. Search with words that describe the *feeling* you want — `闪黑`, `warm acoustic`, `hand-drawn arrow` — and read the titles before choosing.

**A successful response is not proof of a relevant match.** The catalogue fuzzy-matches: `闪黑` can return 闪黑, 微震闪黑 and 闪黑 II, while nonsense can return real but unrelated transitions. Other searches can be genuinely empty (`materials.none`); `mixmode / screen` was one. Compare titles with the request: `mixmode / 滤色` returned “颜色加深”, not the requested mode. Do not apply or recommend an unrelated top hit as though it matched.

**Most edits want no transition at all.** Around seven cuts in ten should be hard cuts; reach for a transition when two shots genuinely do not belong next to each other, not to paper over a rough join. A crossfade or a flash is almost always the right one when you do.

**A transition belongs to the join, not the shot.** It attaches to a segment and eats into both that one and the one after it, so a transition longer than either neighbour will not fit.

## What is not here

Search and application are separate capabilities: use the commands listed in the main Skill, and do not infer an application command merely because a search returned a material ID. In particular, `mixmode` and `lyric_anim` remain search-only here; smart-beauty ids are applied only by `beauty`.

Music and sound effects are searchable, but their ids are not directly addable audio. Use `material-download`, then add the returned local resource. Do not use `vimo://<music-id>` and do not retain signed catalogue URLs; either can leave a timeline node whose media is missing.

## Global effects

For a global/whole-composition effect, use `global-effect --material <exact-id>
--start 0s --duration 3s`. Both times are explicit and the duration is positive.
This calls native `draft effect add --apply-type 2` once and creates an effect
track segment. `effect <clip|selector>` remains per-clip; selecting every video
does not make a global track. Global adds take no clip selector, named style,
slider update or MotionGraph package. Search the exact requested resource;
failed downloads must not silently switch Flash to another named effect.

`global_effect_verification` checks one new effect track segment, resource ID,
timing, unchanged existing segments and canvas. It does not expose native
apply_type or prove appearance. Inspect one representative frame (or a short
window for motion) before claiming the requested visual effect. A mismatch
returns `state.global_effect_readback_mismatch`; never replay an acknowledged
add. Use the returned effect handle with `remove` for an explicitly requested
removal. Effect track creation is retained in the project and reported.
