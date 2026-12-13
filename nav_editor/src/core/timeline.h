#pragma once

#include "image.h"
#include "../effects/effect_params.h"
#include "../effects/effect_pipeline.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace nav {

enum class ClipSourceType {
    ProceduralStudio = 0,
    StillImageBMP = 1,
    VideoFileFFmpeg = 2,
    TitleGraphic = 3
};

struct TimelineClip {
    int id = 1;
    int trackIndex = 0; // 0 = V1 Main, 1 = V2 Overlay/Chroma, 2 = T1 Titles
    std::string name;
    ClipSourceType sourceType = ClipSourceType::ProceduralStudio;
    StudioClipKind studioKind = StudioClipKind::CinematicSunset;
    std::string filePath;
    std::string titleText;

    float startSec = 0.0f;
    float durationSec = 5.0f;
    float mediaOffsetSec = 0.0f;
    float opacity = 1.0f;
    BlendMode blendMode = BlendMode::Normal;
    TransitionType transitionIn = TransitionType::None;
    float transitionDurSec = 0.8f;

    uint32_t colorTag = 0x00B8D4; // RGB hex for timeline bar accent
    EffectStack effects{};

    // Optional cached still frame for BMP/imported images
    std::shared_ptr<ImageBuffer> cachedImage;

    float endSec() const { return startSec + durationSec; }
};

struct HistogramData {
    std::array<int, 64> r{};
    std::array<int, 64> g{};
    std::array<int, 64> b{};
    std::array<int, 64> luma{};
    int maxCount = 1;
};

inline HistogramData computeHistogram(const ImageBuffer& img) {
    HistogramData h;
    if (img.empty()) return h;
    const size_t pxCount = static_cast<size_t>(img.width) * static_cast<size_t>(img.height);
    const int step = std::max(1, static_cast<int>(pxCount / 16000));
    for (size_t i = 0; i < pxCount; i += step) {
        int r = img.data[i * 4 + 0] >> 2;
        int g = img.data[i * 4 + 1] >> 2;
        int b = img.data[i * 4 + 2] >> 2;
        int l = static_cast<int>(0.299f * img.data[i * 4 + 0] + 0.587f * img.data[i * 4 + 1] + 0.114f * img.data[i * 4 + 2]) >> 2;
        h.r[r]++; h.g[g]++; h.b[b]++; h.luma[l]++;
    }
    for (int i = 0; i < 64; ++i) {
        h.maxCount = std::max({h.maxCount, h.r[i], h.g[i], h.b[i], h.luma[i]});
    }
    return h;
}

class TimelineProject {
public:
    std::string projectName = "NAV Studio Sequence 01";
    int width = 1280;
    int height = 720;
    float fps = 30.0f;
    float playheadSec = 0.0f;
    int selectedClipId = 1;
    int nextClipId = 1;

    EffectStack masterGrade{};
    std::vector<TimelineClip> clips;
    std::vector<std::vector<TimelineClip>> undoStack;
    std::vector<std::vector<TimelineClip>> redoStack;

    TimelineProject() { loadDefaultDemoTimeline(); }

    void pushUndo() {
        undoStack.push_back(clips);
        if (undoStack.size() > 32) undoStack.erase(undoStack.begin());
        redoStack.clear();
    }

    bool undo() {
        if (undoStack.empty()) return false;
        redoStack.push_back(clips);
        clips = undoStack.back();
        undoStack.pop_back();
        if (!findClip(selectedClipId) && !clips.empty()) selectedClipId = clips.front().id;
        return true;
    }

    bool redo() {
        if (redoStack.empty()) return false;
        undoStack.push_back(clips);
        clips = redoStack.back();
        redoStack.pop_back();
        if (!findClip(selectedClipId) && !clips.empty()) selectedClipId = clips.front().id;
        return true;
    }

    void loadDefaultDemoTimeline() {
        clips.clear();
        undoStack.clear();
        redoStack.clear();
        nextClipId = 1;
        masterGrade.reset();

        // V1 Main Sequence: Sunset -> Neon City (CrossDissolve) -> Color Chart (ZoomPunch)
        TimelineClip c1;
        c1.id = nextClipId++;
        c1.trackIndex = 0;
        c1.name = "Golden Sunset 4K";
        c1.studioKind = StudioClipKind::CinematicSunset;
        c1.startSec = 0.0f;
        c1.durationSec = 5.0f;
        c1.colorTag = 0xE67E22;
        clips.push_back(c1);

        TimelineClip c2;
        c2.id = nextClipId++;
        c2.trackIndex = 0;
        c2.name = "Neon Cyber City";
        c2.studioKind = StudioClipKind::NeonCyberCity;
        c2.startSec = 4.2f; // 0.8s overlap for CrossDissolve
        c2.durationSec = 5.2f;
        c2.transitionIn = TransitionType::CrossDissolve;
        c2.transitionDurSec = 0.8f;
        c2.colorTag = 0x00C2FF;
        clips.push_back(c2);

        TimelineClip c3;
        c3.id = nextClipId++;
        c3.trackIndex = 0;
        c3.name = "SMPTE Color Reference";
        c3.studioKind = StudioClipKind::ColorGradingChart;
        c3.startSec = 8.8f;
        c3.durationSec = 4.2f;
        c3.transitionIn = TransitionType::ZoomPunch;
        c3.transitionDurSec = 0.6f;
        c3.colorTag = 0x8E44AD;
        clips.push_back(c3);

        // V2 Overlay Track: Green Screen Subject with Chroma2 Keyer pre-enabled!
        TimelineClip c4;
        c4.id = nextClipId++;
        c4.trackIndex = 1;
        c4.name = "Studio Subject (Chroma2)";
        c4.studioKind = StudioClipKind::GreenScreenStudio;
        c4.startSec = 1.2f;
        c4.durationSec = 6.0f;
        c4.opacity = 1.0f;
        c4.blendMode = BlendMode::Normal;
        c4.colorTag = 0x2ECC71;
        c4.effects.chromaKey.enabled = true;
        c4.effects.chromaKey.keyR = 0.06f;
        c4.effects.chromaKey.keyG = 0.74f;
        c4.effects.chromaKey.keyB = 0.12f;
        c4.effects.chromaKey.intensity = 0.45f;
        c4.effects.chromaKey.shadow = 0.22f;
        c4.effects.chromaKey.spillSuppress = 0.72f;
        clips.push_back(c4);

        selectedClipId = c1.id;
        playheadSec = 2.4f;
    }

    float totalDurationSec() const {
        float maxEnd = 5.0f;
        for (const auto& c : clips) {
            if (c.endSec() > maxEnd) maxEnd = c.endSec();
        }
        return maxEnd;
    }

    TimelineClip* findClip(int id) {
        for (auto& c : clips) {
            if (c.id == id) return &c;
        }
        return nullptr;
    }

    const TimelineClip* findClip(int id) const {
        for (const auto& c : clips) {
            if (c.id == id) return &c;
        }
        return nullptr;
    }

    TimelineClip* selectedClip() { return findClip(selectedClipId); }

    bool splitSelectedAtPlayhead() {
        TimelineClip* c = selectedClip();
        if (!c) return false;
        if (playheadSec <= c->startSec + 0.15f || playheadSec >= c->endSec() - 0.15f) return false;
        pushUndo();
        c = selectedClip();
        float firstDur = playheadSec - c->startSec;
        float secondDur = c->durationSec - firstDur;
        TimelineClip right = *c;
        right.id = nextClipId++;
        right.name = c->name + " (B)";
        right.startSec = playheadSec;
        right.durationSec = secondDur;
        right.mediaOffsetSec = c->mediaOffsetSec + firstDur;
        right.transitionIn = TransitionType::None;
        c->durationSec = firstDur;
        clips.push_back(right);
        selectedClipId = right.id;
        return true;
    }

    bool deleteSelectedClip() {
        for (auto it = clips.begin(); it != clips.end(); ++it) {
            if (it->id == selectedClipId) {
                pushUndo();
                for (auto it2 = clips.begin(); it2 != clips.end(); ++it2) {
                    if (it2->id == selectedClipId) {
                        clips.erase(it2);
                        break;
                    }
                }
                selectedClipId = clips.empty() ? -1 : clips.front().id;
                return true;
            }
        }
        return false;
    }

    bool duplicateSelectedClip() {
        TimelineClip* c = selectedClip();
        if (!c) return false;
        pushUndo();
        c = selectedClip();
        TimelineClip copy = *c;
        copy.id = nextClipId++;
        copy.name = c->name + " Copy";
        copy.startSec = c->endSec() + 0.1f;
        clips.push_back(copy);
        selectedClipId = copy.id;
        return true;
    }

    int addStudioClip(StudioClipKind kind, const std::string& label, int trackIndex) {
        pushUndo();
        TimelineClip c;
        c.id = nextClipId++;
        c.trackIndex = trackIndex;
        c.name = label;
        c.sourceType = ClipSourceType::ProceduralStudio;
        c.studioKind = kind;
        float end = 0.0f;
        for (const auto& ex : clips) {
            if (ex.trackIndex == trackIndex && ex.endSec() > end) end = ex.endSec();
        }
        c.startSec = end;
        c.durationSec = 4.5f;
        c.colorTag = (trackIndex == 0) ? 0x00C2FF : 0x2ECC71;
        if (kind == StudioClipKind::GreenScreenStudio && trackIndex > 0) {
            c.effects.chromaKey.enabled = true;
        }
        clips.push_back(c);
        selectedClipId = c.id;
        return c.id;
    }

    int addImageClip(const std::string& path, const std::string& label, int trackIndex) {
        auto img = std::make_shared<ImageBuffer>();
        if (!img->loadBMP(path)) return -1;
        pushUndo();
        TimelineClip c;
        c.id = nextClipId++;
        c.trackIndex = trackIndex;
        c.name = label;
        c.sourceType = ClipSourceType::StillImageBMP;
        c.filePath = path;
        c.cachedImage = img;
        c.startSec = playheadSec;
        c.durationSec = 5.0f;
        c.colorTag = 0xF39C12;
        clips.push_back(c);
        selectedClipId = c.id;
        return c.id;
    }

    void renderRawClip(const TimelineClip& c, ImageBuffer& out, int w, int h, float timelineSec) const {
        out.resize(w, h);
        float localTime = (timelineSec - c.startSec) + c.mediaOffsetSec;
        if (c.sourceType == ClipSourceType::StillImageBMP && c.cachedImage && !c.cachedImage->empty()) {
            for (int y = 0; y < h; ++y) {
                float v = static_cast<float>(y) / static_cast<float>(std::max(1, h - 1));
                for (int x = 0; x < w; ++x) {
                    float u = static_cast<float>(x) / static_cast<float>(std::max(1, w - 1));
                    out.setPixel(x, y, c.cachedImage->sampleBilinear(u, v));
                }
            }
        } else {
            generateStudioFrame(out, c.studioKind, localTime);
        }
    }

    // Render full composited timeline frame at time tSec (both raw before-grade & final graded)
    void renderFrame(float tSec, int renderW, int renderH, ImageBuffer& outFinal, ImageBuffer* outRaw = nullptr) const {
        outFinal.resize(renderW, renderH);
        // Fill dark cinema canvas background
        for (size_t i = 0; i < outFinal.data.size(); i += 4) {
            outFinal.data[i] = 10; outFinal.data[i + 1] = 12; outFinal.data[i + 2] = 16; outFinal.data[i + 3] = 255;
        }

        // Gather active clips on V1 (track 0) for transition support
        std::vector<const TimelineClip*> v1Active;
        for (const auto& c : clips) {
            if (c.trackIndex == 0 && tSec >= c.startSec && tSec <= c.endSec()) {
                v1Active.push_back(&c);
            }
        }
        std::sort(v1Active.begin(), v1Active.end(), [](const TimelineClip* a, const TimelineClip* b) {
            return a->startSec < b->startSec;
        });

        ImageBuffer rawComposite = outFinal;

        if (v1Active.size() == 1) {
            ImageBuffer rawA;
            renderRawClip(*v1Active[0], rawA, renderW, renderH, tSec);
            rawComposite = rawA;
            applyEffectStack(rawA, outFinal, v1Active[0]->effects, tSec);
        } else if (v1Active.size() >= 2) {
            const TimelineClip* clipA = v1Active[0];
            const TimelineClip* clipB = v1Active[1];
            ImageBuffer rawA, rawB, fxA, fxB;
            renderRawClip(*clipA, rawA, renderW, renderH, tSec);
            renderRawClip(*clipB, rawB, renderW, renderH, tSec);
            applyEffectStack(rawA, fxA, clipA->effects, tSec);
            applyEffectStack(rawB, fxB, clipB->effects, tSec);

            float overlapDur = std::max(0.05f, std::min(clipB->transitionDurSec, clipA->endSec() - clipB->startSec));
            float prog = clampf((tSec - clipB->startSec) / overlapDur, 0.0f, 1.0f);
            TransitionType tr = (clipB->transitionIn == TransitionType::None) ? TransitionType::CrossDissolve : clipB->transitionIn;
            applyTransition(rawA, rawB, rawComposite, tr, prog);
            applyTransition(fxA, fxB, outFinal, tr, prog);
        }

        // Overlay tracks (V2 = track 1+)
        for (int track = 1; track <= 2; ++track) {
            for (const auto& c : clips) {
                if (c.trackIndex != track) continue;
                if (tSec < c.startSec || tSec > c.endSec()) continue;
                ImageBuffer rawOv, fxOv;
                renderRawClip(c, rawOv, renderW, renderH, tSec);
                applyEffectStack(rawOv, fxOv, c.effects, tSec);
                compositeLayer(outFinal, fxOv, c.blendMode, c.opacity);
                compositeLayer(rawComposite, rawOv, BlendMode::Normal, c.opacity * 0.85f);
            }
        }

        if (outRaw) {
            *outRaw = rawComposite;
        }

        // Apply master project color grade
        ImageBuffer graded;
        applyEffectStack(outFinal, graded, masterGrade, tSec);
        outFinal = std::move(graded);
    }

    bool saveProjectFile(const std::string& path) const {
        std::ofstream out(path);
        if (!out) return false;
        out << "NAV_PROJECT_V1\n";
        out << "NAME=" << projectName << "\n";
        out << "WIDTH=" << width << "\nHEIGHT=" << height << "\nFPS=" << fps << "\n";
        out << "CLIPS=" << clips.size() << "\n";
        for (const auto& c : clips) {
            out << "CLIP|" << c.id << "|" << c.trackIndex << "|" << c.name << "|"
                << static_cast<int>(c.studioKind) << "|" << c.startSec << "|" << c.durationSec << "|"
                << c.opacity << "|" << static_cast<int>(c.blendMode) << "|" << static_cast<int>(c.transitionIn) << "\n";
        }
        return out.good();
    }
};

} // namespace nav
