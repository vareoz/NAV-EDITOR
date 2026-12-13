#include "../src/core/image.h"
#include "../src/core/timeline.h"
#include "../src/core/video_io.h"
#include "../src/effects/effect_params.h"
#include "../src/effects/effect_pipeline.h"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace nav;

static float meanLuma(const ImageBuffer& img) {
    double sum = 0.0;
    size_t n = static_cast<size_t>(img.width) * static_cast<size_t>(img.height);
    for (size_t i = 0; i < n; ++i) {
        sum += (0.299 * img.data[i * 4] + 0.587 * img.data[i * 4 + 1] + 0.114 * img.data[i * 4 + 2]) / 255.0;
    }
    return static_cast<float>(sum / std::max<size_t>(1, n));
}

int main() {
    std::cout << "=== NAV Editor Core Engine Test Suite ===\n";

    // 1. Test studio frame generation & AdjustColor brightness/contrast/B&W
    ImageBuffer base(160, 90), bright(160, 90), dark(160, 90), bw(160, 90);
    generateStudioFrame(base, StudioClipKind::CinematicSunset, 1.0f);
    float baseL = meanLuma(base);
    assert(baseL > 0.1f && baseL < 0.9f);

    EffectStack fx;
    fx.brightness = 0.6f;
    applyEffectStack(base, bright, fx, 1.0f);
    assert(meanLuma(bright) > baseL + 0.08f);

    fx.reset();
    fx.brightness = -0.6f;
    applyEffectStack(base, dark, fx, 1.0f);
    assert(meanLuma(dark) < baseL - 0.08f);

    fx.reset();
    fx.blackWhite = 1.0f;
    applyEffectStack(base, bw, fx, 1.0f);
    for (int y = 0; y < bw.height; y += 5) {
        for (int x = 0; x < bw.width; x += 5) {
            Vec4 p = bw.getPixel(x, y);
            assert(std::fabs(p.r - p.g) < 0.02f && std::fabs(p.g - p.b) < 0.02f);
        }
    }
    std::cout << "[PASS] AdjustColor (Brightness, Darkness, B&W)\n";

    // 2. Test Chroma2 exact keyer on GreenScreenStudio clip
    ImageBuffer gs(160, 90), keyed(160, 90);
    generateStudioFrame(gs, StudioClipKind::GreenScreenStudio, 0.0f);
    fx.reset();
    fx.chromaKey.enabled = true;
    fx.chromaKey.keyR = 0.06f; fx.chromaKey.keyG = 0.74f; fx.chromaKey.keyB = 0.12f;
    fx.chromaKey.intensity = 0.48f;
    fx.chromaKey.spillSuppress = 0.7f;
    applyEffectStack(gs, keyed, fx, 0.0f);
    // Corner pixel is pure green screen -> alpha should be ~0
    Vec4 corner = keyed.getPixel(5, 5);
    // Center head subject is skin tone -> alpha should be ~1
    Vec4 subject = keyed.getPixel(80, 30);
    assert(corner.a < 0.10f);
    assert(subject.a > 0.85f);
    std::cout << "[PASS] Chroma2 Keyer (corner alpha=" << corner.a << ", subject alpha=" << subject.a << ")\n";

    // 3. Test Curves, PrimaryWheel, LogWheel, 8-Band HSL, Vignette, Letterbox
    fx.reset();
    fx.curves.enabled = true;
    fx.curves.luma = {0.0f, 0.15f, 0.5f, 0.85f, 1.0f}; // S-curve
    fx.primaryWheel.enabled = true;
    fx.primaryWheel.gainR = 1.15f;
    fx.logWheel.enabled = true;
    fx.logWheel.shadowB = 0.15f;
    fx.hslEnabled = true;
    fx.hslBands[0].saturation = 0.4f; // boost reds
    fx.vignette = 0.6f;
    fx.letterbox = 1.0f;
    ImageBuffer graded(160, 90);
    applyEffectStack(base, graded, fx, 0.5f);
    // Letterbox top row must be pure black
    Vec4 topPx = graded.getPixel(80, 2);
    assert(topPx.r < 0.01f && topPx.g < 0.01f && topPx.b < 0.01f);
    std::cout << "[PASS] Curves + PrimaryWheel + LogWheel + HSL + Vignette + Letterbox\n";

    // 4. Test ALL new pro FX (VHS, Glitch, Chromatic Aberration, Radial Blur, TiltShift, Halation, Duotone, Pixelate)
    for (const auto& preset : getBuiltInPresets()) {
        ImageBuffer out(128, 72);
        applyEffectStack(base, out, preset.stack, 1.25f);
        assert(!out.empty());
    }
    std::cout << "[PASS] All " << getBuiltInPresets().size() << " built-in look presets render cleanly\n";

    // 5. Test TimelineProject multi-track composite, split, duplicate, undo/redo, save
    TimelineProject proj;
    size_t initialCount = proj.clips.size();
    proj.selectedClipId = 1;
    proj.playheadSec = 2.0f;
    assert(proj.splitSelectedAtPlayhead());
    assert(proj.clips.size() == initialCount + 1);
    assert(proj.undo());
    assert(proj.clips.size() == initialCount);
    assert(proj.redo());
    assert(proj.clips.size() == initialCount + 1);

    ImageBuffer frameFinal, frameRaw;
    proj.renderFrame(4.6f, 320, 180, frameFinal, &frameRaw); // right inside CrossDissolve + Chroma2 overlay!
    assert(!frameFinal.empty() && !frameRaw.empty());
    auto hist = computeHistogram(frameFinal);
    assert(hist.maxCount > 0);
    std::cout << "[PASS] Multi-track Timeline + Transitions + Undo/Redo + Histogram\n";

    // 6. Test Native Zero-Dependency AVI export + BMP save/load roundtrip
    assert(frameFinal.saveBMP("/tmp/nav_test_frame.bmp"));
    ImageBuffer loadedBmp;
    assert(loadedBmp.loadBMP("/tmp/nav_test_frame.bmp"));
    assert(loadedBmp.width == 320 && loadedBmp.height == 180);

    auto expAvi = exportTimelineVideo(proj, "/tmp/nav_test_out.avi", 160, 90, 12, 1.0f);
    assert(expAvi.ok && expAvi.framesRendered >= 12);
    std::cout << "[PASS] Native AVI Export (" << expAvi.framesRendered << " frames)\n";

    std::cout << "ALL ENGINE TESTS PASSED!\n";
    return 0;
}
