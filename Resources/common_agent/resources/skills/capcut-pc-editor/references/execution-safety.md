# Execution safety and collaboration

Read the relevant section before geometry/source-clock edits, undo/recovery alongside user edits, or choosing reusable craft operations. These are the unchanged detailed rules moved out of the main entrypoint for its backend size limit.

### Geometry, tracks and sensory writes

These facts are not discoverable from `help`:

- Coordinates run from -1 to +1 around `(0,0)` and positive `y` is upward. Scaling is centred and multiplies an existing offset; apply the recentering offset reported by `scale` rather than guessing it.
- `reposition --x/--y` are absolute normalized positions. For movement by a pixel amount use `--dx-px/--dy-px`; the command uses the actual canvas and current position, preserving an unspecified axis. Do not guess that 300px means 0.3.
- Subtitle size is normally 8–10, with an outline. On portrait delivery start near `--y -0.35` and keep the verified box bottom at or above the visible 0.75 boundary; the platform UI is absent from rendered evidence. Typeface arguments are catalogue ids. The measured caption limits and title differences live in [base-techniques.md](base-techniques.md).
- `--track` is a hint: the client chooses the lowest compatible layer free for the complete span. Picture, text and sound never share layers; overlap makes another layer, and `track.adjusted` explains why. The base picture layer is packed from zero: a same-slot `move --start` cannot reserve a gap, even with an explicit same-track hint. Reordering across neighbours is different. For insertion, split if necessary and add directly; inspect `changes.relocated` for the shifted tail. Overlay, text, sticker and audio layers keep gaps and requested starts.
- `trim --from` removes the head, `trim --to` removes the tail, and `trim --duration` changes the tail to make the requested length. The boundary is clip-relative unless `--absolute` is present. Use exactly one of the three; the command reads the current segment end itself, so do not `probe` merely to compute it.
- Keyframe and ordinary `split` times are clip-relative unless the command says `--absolute`; do not add the audio source in-point yourself. Native keyframe readback may use source time, so convert it to clip-relative time before specifying new points.
- Text styling, keyframes, loudness, voice enhancement, stabilization, chroma key, grade and enhancement may not read back. Trust the effective value or one bounded `data.verification`; never repeat a successful write because `segment` still shows a default. Position, scale, rotation and opacity do read back in `changes.updated[].layout`.

Render only a property that is not structurally observable. After a styling batch, inspect one representative changed moment; a second pass is only for a moment repaired after the first.


## Working alongside the user

**Pin the writes that address by time; skip the rest.** A handle names one segment forever — if the user deleted it, the write fails by itself with `state.target_missing`. Positions are not fail-safe: `time=[10s,20s]` selectors, `split --absolute`, a `--start` computed from an earlier read. For those, and for every deletion, pass the `revision` you decided from (`--if-revision r8c41f2`); if the draft changed in between, the write fails with `state.revision_mismatch` instead of landing on whatever now sits there. Pinning a plain `retext seg:a3f29b41` buys nothing — save the bookkeeping.

**Undo works, one deliberate step at a time.** It walks one shared stack — the user's edits interleaved with yours — and a successful undo does not say what it reverted, so every step must be decided from a fresh look. That is enforced: `undo` and `redo` require `--if-revision`, and a revision is something only a read hands you. After each step **read `changes`**: it is the only account of what came back. Looping undo blindly is how a session once walked backwards through the user's own edits into a draft nobody had ever made.

**Before undoing your own work, check whose step is on top.** The stack is a line and undo starts at the top, so reaching your step means going through anything the user did after it — and that is their work, gone. The user can edit while you are working, so the only trustworthy check is a fresh one: **keep the `revision` your write returned, read again just before undoing, and only undo if it is unchanged.** A different revision means somebody else's step is on top; reverse your own edit instead — delete what you added, set back what you changed, using the `changes` from the original response.

That check is worth exactly what it says and no more: `revision` fingerprints structure, so it catches an added, moved or deleted segment but not the user restyling something in place. It is a reason to prefer a reverse edit whenever one is easy to write.

**A step on that stack is one command of the application's, and a few commands here send several.** `add --type text` writes a placeholder and then the real words, so a single undo takes the words back but keeps the segment, leaving an `x` on screen; `keep` splits and then deletes; `restyle` with a wrap width sends the style and the wrap apart. Any command that does this returns `history_steps`, and that is how many undos put the draft back where it started. **Stopping partway leaves a state nobody asked for** — that is the whole of "undo did something strange", and it is arithmetic, not caprice.

`redo` is the mirror of it and takes the same count: undo `history_steps` times and redo that many puts the words back, not the placeholder. Undo past the command you meant to reverse and redo still walks forward correctly — but the step you overshot into was somebody's, possibly the user's, so count before you step rather than after.

**Match the recovery to the size of the mistake.** One segment is wrong: fix that segment — repairing a small error by emptying the track trades it for every position, layer and attachment on it. But **discarding a whole round of your own work is not a small error, and undo is the wrong tool for it**: the stack does not say whose step is next, so a round of work is a count you have to keep, over a stack the user is also using. When everything you would delete is something you added this round, from files you still have — no user adjustments on it, no attachments you did not put there, no layers stacked above it — delete it and rebuild from the source: one read, a handful of writes, every value known. Destruction within what the user asked for is recovery; destruction beyond it is never a fix.

**Deleting needs them to have asked.** Name what you are about to remove, in words they will recognise, before removing it.


## When the ask is craft, not mechanics

For content-selection rough cuts — including multi-clip cuts, highlights, target-duration shortening, removing pauses/filler/retakes/dead air or extra words — first load `capcut-pc-rough-cut`; it owns evidence, survivor planning and bounded review. Use this section for reusable editing operations after that selection is known.

[base-techniques.md](base-techniques.md) writes the everyday operations out as command sequences: tightening a talking head, cutaways, captioning a whole track of speech, titles, muting a clip and laying music under it, ducking, speed, push-in, filling a vertical canvas, picture in picture. Reach for it when the ask is shaped like a judgement — "tighten this up", "make it punchier", "put my face in the corner" — rather than a change already specified exactly.

It also carries the numbers that decide whether an edit reads at all: how long a caption may live, how many characters fit a line, how far under the voice the music goes, where the platform's own interface will cover your text. Those are measured facts, not taste — **reach for it before captioning anything, not only when the ask sounds like craft.**

It stops at operations. A whole *genre* — a beat-matched music edit, a product pitch, a channel's fixed opening — is not missing from it but built on top of it, by a skill of its own.
