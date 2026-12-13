#pragma once

#include <array>
#include <string>
#include <vector>

namespace nav {

// All 14 blend modes matching Resources/MixMode + extended NLE modes
enum class BlendMode {
    Normal = 0,
    Multiply,
    Screen,
    Overlay,
    SoftLight,
    HardLight,
    Darken,
    Lighten,
    ColorDodge,
    ColorBurn,
    LinearBurn,
    Difference,
    Exclusion,
    Add
};

inline const char* blendModeName(BlendMode m) {
    switch (m) {
        case BlendMode::Normal: return "Normal";
        case BlendMode::Multiply: return "Multiply";
        case BlendMode::Screen: return "Screen";
        case BlendMode::Overlay: return "Overlay";
        case BlendMode::SoftLight: return "Soft Light";
        case BlendMode::HardLight: return "Hard Light";
        case BlendMode::Darken: return "Darken";
        case BlendMode::Lighten: return "Lighten";
        case BlendMode::ColorDodge: return "Color Dodge";
        case BlendMode::ColorBurn: return "Color Burn";
        case BlendMode::LinearBurn: return "Linear Burn";
        case BlendMode::Difference: return "Difference";
        case BlendMode::Exclusion: return "Exclusion";
        case BlendMode::Add: return "Linear Dodge (Add)";
    }
    return "Normal";
}

enum class TransitionType {
    None = 0,
    CrossDissolve,
    DipToBlack,
    DipToWhite,
    WipeLeft,
    WipeRight,
    IrisCircle,
    ZoomPunch,
    GlitchCut
};

inline const char* transitionTypeName(TransitionType t) {
    switch (t) {
        case TransitionType::None: return "None";
        case TransitionType::CrossDissolve: return "Cross Dissolve";
        case TransitionType::DipToBlack: return "Dip to Black";
        case TransitionType::DipToWhite: return "Dip to White";
        case TransitionType::WipeLeft: return "Wipe Left";
        case TransitionType::WipeRight: return "Wipe Right";
        case TransitionType::IrisCircle: return "Iris Circle";
        case TransitionType::ZoomPunch: return "Zoom Punch";
        case TransitionType::GlitchCut: return "Glitch Cut";
    }
    return "None";
}

// 8-band selective HSL (ported from AmazingFeature_hsl/xshader/fshader.frag)
// 0=Red, 1=Orange, 2=Yellow, 3=Green, 4=Cyan, 5=Blue, 6=Purple, 7=Magenta
struct HslBand {
    float hue = 0.0f;        // -1.0 .. +1.0 (maps to +/- 30 deg)
    float saturation = 0.0f; // -1.0 .. +1.0
    float luminance = 0.0f;  // -1.0 .. +1.0
};

// Primary Lift/Gamma/Gain/Offset wheels (ported from AmazingFeature_primaryWheel)
struct PrimaryWheelParams {
    bool enabled = false;
    float intensity = 1.0f;
    float liftR = 0.0f, liftG = 0.0f, liftB = 0.0f;       // -0.4 .. +0.4
    float gammaR = 1.0f, gammaG = 1.0f, gammaB = 1.0f;    // 0.4 .. 2.2
    float gainR = 1.0f, gainG = 1.0f, gainB = 1.0f;       // 0.4 .. 2.2
    float offsetR = 0.0f, offsetG = 0.0f, offsetB = 0.0f; // -0.3 .. +0.3
};

// Log Color Wheels (ported from AmazingFeature_logWheel)
struct LogWheelParams {
    bool enabled = false;
    float intensity = 1.0f;
    float shadowR = 0.0f, shadowG = 0.0f, shadowB = 0.0f;
    float midtoneR = 0.0f, midtoneG = 0.0f, midtoneB = 0.0f;
    float highlightR = 0.0f, highlightG = 0.0f, highlightB = 0.0f;
};

// Curves control points (ported from AmazingFeature_curves / Resources/Curves)
struct CurvesParams {
    bool enabled = false;
    // 5-point spline anchors at x = {0, 0.25, 0.5, 0.75, 1.0}
    std::array<float, 5> luma = {0.0f, 0.25f, 0.5f, 0.75f, 1.0f};
    std::array<float, 5> red  = {0.0f, 0.25f, 0.5f, 0.75f, 1.0f};
    std::array<float, 5> green= {0.0f, 0.25f, 0.5f, 0.75f, 1.0f};
    std::array<float, 5> blue = {0.0f, 0.25f, 0.5f, 0.75f, 1.0f};
};

// Chroma Keyer (ported directly from Resources/Chroma2/amazingfeature/xshader/chromakey.frag)
struct ChromaKeyParams {
    bool enabled = false;
    float keyR = 0.08f;
    float keyG = 0.74f;
    float keyB = 0.14f;
    float intensity = 0.45f;      // 0.0 .. 1.0
    float shadow = 0.20f;         // 0.0 .. 1.0
    float spillSuppress = 0.65f;  // 0.0 .. 1.0 (extra green/blue despill)
    float edgeFeather = 0.25f;    // 0.0 .. 1.0
};

// Complete unified effect stack for a clip or master grade
struct EffectStack {
    // 1. AdjustColor (ported from AmazingFeature_adjustColor/xshader/colorAdjust.frag)
    float exposure = 0.0f;         // -2.0 .. +2.0 EV
    float brightness = 0.0f;       // -1.0 .. +1.0
    float contrast = 0.0f;         // -1.0 .. +1.0
    float saturation = 0.0f;       // -1.0 .. +1.0
    float highlights = 0.0f;       // -1.0 .. +1.0
    float shadows = 0.0f;          // -1.0 .. +1.0
    float temperature = 0.0f;      // -1.0 .. +1.0 (cool .. warm)
    float tint = 0.0f;             // -1.0 .. +1.0 (green .. magenta)
    float fade = 0.0f;             //  0.0 .. +1.0
    float blackWhite = 0.0f;       //  0.0 .. +1.0 (desaturate + B&W contrast curve)
    float lightSensation = 0.0f;   // -1.0 .. +1.0 (film highlight bloom rolloff)

    // 2. Detail & Atmospheric (AmazingFeature_sharpen, clear, dehazing, desharpe, backlight)
    float sharpen = 0.0f;          // 0.0 .. 1.0 (YCbCr 4-axis directional sharpen)
    float clarity = 0.0f;          // 0.0 .. 1.0 (local midtone contrast)
    float dehaze = 0.0f;           // 0.0 .. 1.0 (dark-channel dehazing)
    float skinSmooth = 0.0f;       // 0.0 .. 1.0 (edge-preserving surface blur / desharpe)
    float backlight = 0.0f;        // 0.0 .. 1.0 (shadow lift + highlight recovery)

    // 3. Creative Optical & Film (AmazingFeature_vignetting, particle, splendor)
    float vignette = 0.0f;         // 0.0 .. 1.0
    float filmGrain = 0.0f;        // 0.0 .. 1.0 (procedural particle noise)
    float glowSplendor = 0.0f;     // 0.0 .. 1.0 (dreamy halation & highlight bloom)

    // 4. Advanced Grading (HSL, Curves, PrimaryWheel, LogWheel, Chroma2)
    bool hslEnabled = false;
    std::array<HslBand, 8> hslBands{};
    CurvesParams curves{};
    PrimaryWheelParams primaryWheel{};
    LogWheelParams logWheel{};
    ChromaKeyParams chromaKey{};

    // 5. NEW PRO EFFECTS BEYOND REPOSITORY ("y crees mucho mas")
    float chromaticAberration = 0.0f; // 0.0 .. 1.0 (RGB lens prism split)
    float vhsRetro = 0.0f;            // 0.0 .. 1.0 (CRT scanlines + analog tape drift + phosphor)
    float digitalGlitch = 0.0f;       // 0.0 .. 1.0 (block slice tear + channel offset)
    float radialBlur = 0.0f;          // 0.0 .. 1.0 (zoom/action motion blur from center)
    float tiltShift = 0.0f;           // 0.0 .. 1.0 (miniature focus band blur)
    float halation = 0.0f;            // 0.0 .. 1.0 (35mm cinema red-orange highlight bleed)
    float duotone = 0.0f;             // 0.0 .. 1.0 (cinematic split-tone teal/orange or custom)
    float letterbox = 0.0f;           // 0.0 .. 1.0 (0=off, 0.5=1.85:1, 1.0=2.39:1 anamorphic)
    float mirrorKaleido = 0.0f;       // 0.0 .. 1.0 (symmetrical mirror / kaleidoscope FX)
    float pixelate = 0.0f;            // 0.0 .. 1.0 (mosaic / retro pixelation)

    void reset() { *this = EffectStack{}; }
};

struct LookPreset {
    std::string id;
    std::string name;
    std::string category;
    EffectStack stack;
};

inline std::vector<LookPreset> getBuiltInPresets() {
    std::vector<LookPreset> presets;

    {
        LookPreset p;
        p.id = "clean";
        p.name = "Neutral / Reset";
        p.category = "Utility";
        presets.push_back(p);
    }
    {
        LookPreset p;
        p.id = "kodak2383";
        p.name = "Kodak 2383 Cinema";
        p.category = "Film LUT";
        p.stack.contrast = 0.28f;
        p.stack.saturation = 0.14f;
        p.stack.temperature = 0.16f;
        p.stack.highlights = -0.18f;
        p.stack.shadows = 0.12f;
        p.stack.fade = 0.10f;
        p.stack.vignette = 0.32f;
        p.stack.filmGrain = 0.16f;
        p.stack.halation = 0.35f;
        p.stack.letterbox = 0.85f;
        p.stack.primaryWheel.enabled = true;
        p.stack.primaryWheel.liftR = -0.04f; p.stack.primaryWheel.liftG = 0.01f; p.stack.primaryWheel.liftB = 0.06f;
        p.stack.primaryWheel.gainR = 1.08f; p.stack.primaryWheel.gainG = 1.02f; p.stack.primaryWheel.gainB = 0.90f;
        presets.push_back(p);
    }
    {
        LookPreset p;
        p.id = "cyberpunk";
        p.name = "Cyberpunk Neon";
        p.category = "Stylize";
        p.stack.contrast = 0.36f;
        p.stack.saturation = 0.42f;
        p.stack.temperature = -0.26f;
        p.stack.tint = 0.38f;
        p.stack.glowSplendor = 0.52f;
        p.stack.chromaticAberration = 0.45f;
        p.stack.vignette = 0.44f;
        p.stack.sharpen = 0.35f;
        presets.push_back(p);
    }
    {
        LookPreset p;
        p.id = "vhs1989";
        p.name = "VHS 1989 Tape";
        p.category = "Retro";
        p.stack.vhsRetro = 0.78f;
        p.stack.chromaticAberration = 0.40f;
        p.stack.fade = 0.26f;
        p.stack.filmGrain = 0.34f;
        p.stack.saturation = -0.15f;
        p.stack.vignette = 0.38f;
        presets.push_back(p);
    }
    {
        LookPreset p;
        p.id = "noir";
        p.name = "Silver Noir B&W";
        p.category = "Film LUT";
        p.stack.blackWhite = 1.0f;
        p.stack.contrast = 0.48f;
        p.stack.clarity = 0.40f;
        p.stack.vignette = 0.58f;
        p.stack.filmGrain = 0.28f;
        p.stack.letterbox = 0.75f;
        presets.push_back(p);
    }
    {
        LookPreset p;
        p.id = "golden_hour";
        p.name = "Golden Hour Glow";
        p.category = "Color";
        p.stack.temperature = 0.46f;
        p.stack.tint = 0.08f;
        p.stack.glowSplendor = 0.44f;
        p.stack.lightSensation = 0.42f;
        p.stack.shadows = 0.22f;
        p.stack.saturation = 0.24f;
        p.stack.halation = 0.28f;
        presets.push_back(p);
    }
    {
        LookPreset p;
        p.id = "glitch_hyper";
        p.name = "Hyper Glitch FX";
        p.category = "Stylize";
        p.stack.digitalGlitch = 0.65f;
        p.stack.chromaticAberration = 0.62f;
        p.stack.contrast = 0.32f;
        p.stack.sharpen = 0.45f;
        presets.push_back(p);
    }
    {
        LookPreset p;
        p.id = "chroma_studio";
        p.name = "Chroma Key Studio";
        p.category = "Keying";
        p.stack.chromaKey.enabled = true;
        p.stack.chromaKey.keyR = 0.06f;
        p.stack.chromaKey.keyG = 0.74f;
        p.stack.chromaKey.keyB = 0.12f;
        p.stack.chromaKey.intensity = 0.46f;
        p.stack.chromaKey.shadow = 0.22f;
        p.stack.chromaKey.spillSuppress = 0.75f;
        p.stack.skinSmooth = 0.25f;
        p.stack.clarity = 0.20f;
        presets.push_back(p);
    }
    {
        LookPreset p;
        p.id = "bleach_bypass";
        p.name = "Bleach Bypass Pro";
        p.category = "Film LUT";
        p.stack.saturation = -0.45f;
        p.stack.contrast = 0.55f;
        p.stack.clarity = 0.48f;
        p.stack.dehaze = 0.32f;
        p.stack.sharpen = 0.38f;
        p.stack.vignette = 0.42f;
        presets.push_back(p);
    }
    {
        LookPreset p;
        p.id = "dream_anamorphic";
        p.name = "Dreamy Anamorphic";
        p.category = "Optical";
        p.stack.glowSplendor = 0.65f;
        p.stack.tiltShift = 0.55f;
        p.stack.halation = 0.48f;
        p.stack.fade = 0.16f;
        p.stack.letterbox = 1.0f;
        presets.push_back(p);
    }

    return presets;
}

} // namespace nav
