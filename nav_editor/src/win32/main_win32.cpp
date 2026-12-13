#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>

#include "../core/image.h"
#include "../core/timeline.h"
#include "../core/video_io.h"
#include "../effects/effect_params.h"
#include "../effects/effect_pipeline.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

using namespace nav;

namespace {

// Pro NLE Dark Palette (BGR for Win32 COLORREF: RGB(r,g,b))
const COLORREF COL_BG_APP       = RGB(14, 16, 22);
const COLORREF COL_BG_PANEL     = RGB(22, 24, 32);
const COLORREF COL_BG_HEADER    = RGB(18, 20, 27);
const COLORREF COL_BG_ELEVATED  = RGB(30, 34, 46);
const COLORREF COL_BG_HOVER     = RGB(40, 46, 62);
const COLORREF COL_BORDER       = RGB(44, 49, 64);
const COLORREF COL_TEXT_PRIMARY = RGB(236, 240, 248);
const COLORREF COL_TEXT_MUTED   = RGB(144, 154, 174);
const COLORREF COL_ACCENT_CYAN  = RGB(0, 212, 255);
const COLORREF COL_ACCENT_AMBER = RGB(255, 168, 52);
const COLORREF COL_ACCENT_GREEN = RGB(46, 204, 113);
const COLORREF COL_ACCENT_RED   = RGB(235, 77, 75);

struct SliderDef {
    const char* label;
    float minVal;
    float maxVal;
    float defaultVal;
    float* (*getter)(EffectStack&);
};

struct UiButton {
    RECT rc{};
    std::string id;
    std::string label;
    bool primary = false;
    bool active = false;
};

struct UiSliderRow {
    RECT trackRc{};
    RECT fullRc{};
    const SliderDef* def = nullptr;
};

struct UiPresetCard {
    RECT rc{};
    int index = 0;
};

struct UiMediaCard {
    RECT rc{};
    StudioClipKind kind = StudioClipKind::CinematicSunset;
    std::string label;
    int targetTrack = 0;
};

struct UiClipRect {
    RECT rc{};
    int clipId = -1;
};

// Slider Definitions per Inspector Tab
static const SliderDef kColorSliders[] = {
    {"Exposure (EV)",     -2.0f, 2.0f, 0.0f, [](EffectStack& e){ return &e.exposure; }},
    {"Brightness",        -1.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.brightness; }},
    {"Contrast",          -1.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.contrast; }},
    {"Saturation",        -1.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.saturation; }},
    {"Highlights",        -1.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.highlights; }},
    {"Shadows",           -1.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.shadows; }},
    {"Temperature",       -1.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.temperature; }},
    {"Tint (G <-> M)",    -1.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.tint; }},
    {"Film Fade",          0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.fade; }},
    {"Light Sensation",   -1.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.lightSensation; }},
    {"Clarity (Clear)",    0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.clarity; }},
    {"YCbCr Sharpen",      0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.sharpen; }},
    {"Dehaze",             0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.dehaze; }},
    {"Skin Smooth",        0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.skinSmooth; }},
    {"Backlight Lift",     0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.backlight; }},
};

static const SliderDef kGradingSliders[] = {
    {"Primary Lift Red",  -0.3f, 0.3f, 0.0f, [](EffectStack& e){ e.primaryWheel.enabled = true; return &e.primaryWheel.liftR; }},
    {"Primary Lift Blue", -0.3f, 0.3f, 0.0f, [](EffectStack& e){ e.primaryWheel.enabled = true; return &e.primaryWheel.liftB; }},
    {"Primary Gain Red",   0.5f, 1.6f, 1.0f, [](EffectStack& e){ e.primaryWheel.enabled = true; return &e.primaryWheel.gainR; }},
    {"Primary Gain Blue",  0.5f, 1.6f, 1.0f, [](EffectStack& e){ e.primaryWheel.enabled = true; return &e.primaryWheel.gainB; }},
    {"Log Shadow Blue",   -0.5f, 0.5f, 0.0f, [](EffectStack& e){ e.logWheel.enabled = true; return &e.logWheel.shadowB; }},
    {"Log Highlight Red", -0.5f, 0.5f, 0.0f, [](EffectStack& e){ e.logWheel.enabled = true; return &e.logWheel.highlightR; }},
    {"Curves Low (25%)",   0.0f, 0.5f, 0.25f,[](EffectStack& e){ e.curves.enabled = true; return &e.curves.luma[1]; }},
    {"Curves Mid (50%)",   0.2f, 0.8f, 0.50f,[](EffectStack& e){ e.curves.enabled = true; return &e.curves.luma[2]; }},
    {"Curves High (75%)",  0.5f, 1.0f, 0.75f,[](EffectStack& e){ e.curves.enabled = true; return &e.curves.luma[3]; }},
    {"HSL Red Sat",       -1.0f, 1.0f, 0.0f, [](EffectStack& e){ e.hslEnabled = true; return &e.hslBands[0].saturation; }},
    {"HSL Green Hue",     -1.0f, 1.0f, 0.0f, [](EffectStack& e){ e.hslEnabled = true; return &e.hslBands[3].hue; }},
    {"HSL Blue Sat",      -1.0f, 1.0f, 0.0f, [](EffectStack& e){ e.hslEnabled = true; return &e.hslBands[5].saturation; }},
    {"Black & White",      0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.blackWhite; }},
    {"Duotone Split",      0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.duotone; }},
};

static const SliderDef kFxSliders[] = {
    {"Chroma Intensity",   0.0f, 1.0f, 0.45f,[](EffectStack& e){ return &e.chromaKey.intensity; }},
    {"Chroma Shadow",      0.0f, 1.0f, 0.20f,[](EffectStack& e){ return &e.chromaKey.shadow; }},
    {"Spill Suppress",     0.0f, 1.0f, 0.65f,[](EffectStack& e){ return &e.chromaKey.spillSuppress; }},
    {"Vignette",           0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.vignette; }},
    {"Film Grain",         0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.filmGrain; }},
    {"Glow / Splendor",    0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.glowSplendor; }},
    {"35mm Halation",      0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.halation; }},
    {"Chromatic Aberr.",   0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.chromaticAberration; }},
    {"VHS 1989 Tape",      0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.vhsRetro; }},
    {"Digital Glitch",     0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.digitalGlitch; }},
    {"Radial Zoom Blur",   0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.radialBlur; }},
    {"Tilt-Shift Blur",    0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.tiltShift; }},
    {"Cinema Letterbox",   0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.letterbox; }},
    {"Mirror / Kaleido",   0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.mirrorKaleido; }},
    {"Pixelate Mosaic",    0.0f, 1.0f, 0.0f, [](EffectStack& e){ return &e.pixelate; }},
};

struct AppState {
    HWND hwnd = nullptr;
    TimelineProject project;
    std::vector<LookPreset> presets;
    int activePresetIndex = 0;

    // UI tabs & toggles
    int leftTab = 0;      // 0=Presets, 1=Media Bin
    int inspectorTab = 0; // 0=Color, 1=Grading, 2=FX & Key
    bool editMasterGrade = true; // true=Master Grade, false=Selected Clip
    bool showSplitCompare = false;
    float splitRatio = 0.5f;
    bool showHistogram = true;
    bool isPlaying = false;
    std::string statusText = "Kodak 2383 | 24+ FX";

    // Render preview cache
    ImageBuffer previewFinal;
    ImageBuffer previewRaw;
    std::vector<uint8_t> previewBGRA;
    HistogramData histogram;
    bool frameDirty = true;

    // Layout geometry (recomputed on paint/resize)
    RECT rcHeader{}, rcLeft{}, rcCenter{}, rcViewport{}, rcTransport{}, rcRight{}, rcTimeline{}, rcRuler{}, rcTracksArea{};
    std::vector<UiButton> buttons;
    std::vector<UiSliderRow> sliders;
    std::vector<UiPresetCard> presetCards;
    std::vector<UiMediaCard> mediaCards;
    std::vector<UiClipRect> clipRects;

    // Interaction state
    const SliderDef* draggingSlider = nullptr;
    RECT draggingSliderTrack{};
    bool draggingPlayhead = false;
    bool draggingSplit = false;
    int draggingClipId = -1;
    float dragClipStartOrig = 0.0f;
    int dragStartX = 0;
    POINT mousePt{0, 0};

    // Fonts
    HFONT fontTitle = nullptr;
    HFONT fontBold = nullptr;
    HFONT fontRegular = nullptr;
    HFONT fontSmall = nullptr;
    HFONT fontMono = nullptr;

    AppState() {
        presets = getBuiltInPresets();
        // Start with Kodak 2383 Cinema look so first paint immediately showcases rich color grading!
        activePresetIndex = 1;
        project.masterGrade = presets[1].stack;
    }

    EffectStack& activeEffects() {
        if (!editMasterGrade) {
            if (auto* c = project.selectedClip()) return c->effects;
        }
        return project.masterGrade;
    }

    void markDirty() { frameDirty = true; }

    void ensureRendered() {
        if (!frameDirty && !previewFinal.empty()) return;
        constexpr int kRenderW = 640;
        constexpr int kRenderH = 360;
        project.renderFrame(project.playheadSec, kRenderW, kRenderH, previewFinal, &previewRaw);
        histogram = computeHistogram(previewFinal);

        // Convert RGBA to BGRA for Win32 StretchDIBits (with optional Before/After split wipe)
        previewBGRA.resize(static_cast<size_t>(kRenderW) * kRenderH * 4u);
        int splitX = showSplitCompare ? static_cast<int>(splitRatio * kRenderW) : -1;
        for (int y = 0; y < kRenderH; ++y) {
            for (int x = 0; x < kRenderW; ++x) {
                size_t idx = (static_cast<size_t>(y) * kRenderW + x) * 4u;
                const ImageBuffer& src = (x < splitX) ? previewRaw : previewFinal;
                previewBGRA[idx + 0] = src.data[idx + 2]; // B
                previewBGRA[idx + 1] = src.data[idx + 1]; // G
                previewBGRA[idx + 2] = src.data[idx + 0]; // R
                previewBGRA[idx + 3] = 255;
            }
        }
        frameDirty = false;
    }
};

AppState* g_app = nullptr;

std::string formatTimecode(float sec, float fps = 30.0f) {
    if (sec < 0.0f) sec = 0.0f;
    int totalFrames = static_cast<int>(sec * fps + 0.5f);
    int frames = totalFrames % static_cast<int>(fps);
    int totalSec = totalFrames / static_cast<int>(fps);
    int s = totalSec % 60;
    int m = (totalSec / 60) % 60;
    int h = totalSec / 3600;
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d:%02d", h, m, s, frames);
    return buf;
}

void fillRectSolid(HDC hdc, const RECT& rc, COLORREF col) {
    HBRUSH br = CreateSolidBrush(col);
    FillRect(hdc, &rc, br);
    DeleteObject(br);
}

void drawRectBorder(HDC hdc, const RECT& rc, COLORREF fill, COLORREF border, int radius = 0) {
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ oldBr = SelectObject(hdc, br);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    if (radius > 0) {
        RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, radius, radius);
    } else {
        Rectangle(hdc, rc.left, rc.top, rc.right, rc.bottom);
    }
    SelectObject(hdc, oldBr);
    SelectObject(hdc, oldPen);
    DeleteObject(br);
    DeleteObject(pen);
}

void drawTextEx(HDC hdc, const std::string& text, const RECT& rc, COLORREF col, HFONT font, UINT fmt = DT_LEFT | DT_VCENTER | DT_SINGLELINE) {
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, col);
    HGDIOBJ oldF = SelectObject(hdc, font);
    RECT r = rc;
    DrawTextA(hdc, text.c_str(), static_cast<int>(text.size()), &r, fmt | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(hdc, oldF);
}

void buildLayoutAndDraw(HDC hdc, int clientW, int clientH, AppState& app) {
    app.buttons.clear();
    app.sliders.clear();
    app.presetCards.clear();
    app.mediaCards.clear();
    app.clipRects.clear();

    const int headerH = 48;
    const int timelineH = std::max(185, std::min(230, clientH / 4));
    const int leftW = 256;
    const int rightW = 324;
    const int midTop = headerH;
    const int midBottom = clientH - timelineH;

    app.rcHeader   = {0, 0, clientW, headerH};
    app.rcLeft     = {0, midTop, leftW, midBottom};
    app.rcRight    = {clientW - rightW, midTop, clientW, midBottom};
    app.rcCenter   = {leftW, midTop, clientW - rightW, midBottom};
    app.rcTimeline = {0, midBottom, clientW, clientH};

    // 1. Background
    RECT fullRc = {0, 0, clientW, clientH};
    fillRectSolid(hdc, fullRc, COL_BG_APP);

    // 2. Top Header Bar
    fillRectSolid(hdc, app.rcHeader, COL_BG_HEADER);
    {
        HPEN p = CreatePen(PS_SOLID, 1, COL_BORDER);
        HGDIOBJ op = SelectObject(hdc, p);
        MoveToEx(hdc, 0, headerH - 1, nullptr); LineTo(hdc, clientW, headerH - 1);
        SelectObject(hdc, op); DeleteObject(p);
    }

    // Brand Logo Badge
    RECT badgeRc = {14, 10, 42, 38};
    drawRectBorder(hdc, badgeRc, COL_ACCENT_CYAN, COL_ACCENT_CYAN, 7);
    drawTextEx(hdc, "N", badgeRc, RGB(10, 14, 20), app.fontTitle, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    drawTextEx(hdc, "NAV EDITOR", {50, 8, 178, 28}, COL_TEXT_PRIMARY, app.fontTitle);
    drawTextEx(hdc, "NATIVE STUDIO x64", {50, 26, 185, 42}, COL_ACCENT_CYAN, app.fontSmall);

    // Header Action Buttons
    auto addHeaderBtn = [&](int& x, int w, const std::string& id, const std::string& lbl, bool primary = false, bool active = false) {
        RECT r = {x, 10, x + w, 38};
        app.buttons.push_back({r, id, lbl, primary, active});
        x += w + 8;
    };
    int hx = 198;
    addHeaderBtn(hx, 96, "import_bmp", "+ Import BMP");
    addHeaderBtn(hx, 82, "save_proj", "Save Proj");
    addHeaderBtn(hx, 62, "undo", "Undo");
    addHeaderBtn(hx, 62, "redo", "Redo");
    addHeaderBtn(hx, 76, "reset_fx", "Reset FX");

    // Right side of header: Compare Split, Histogram, Export Video CTA
    int rx = clientW - 14;
    auto addRightHeaderBtn = [&](int w, const std::string& id, const std::string& lbl, bool primary = false, bool active = false) {
        rx -= w;
        RECT r = {rx, 10, rx + w, 38};
        app.buttons.push_back({r, id, lbl, primary, active});
        rx -= 8;
    };
    addRightHeaderBtn(122, "export_video", "Export Video", true, false);
    addRightHeaderBtn(92,  "toggle_hist", "Histogram", false, app.showHistogram);
    addRightHeaderBtn(104, "toggle_split", "Before/After", false, app.showSplitCompare);

    // 3. Left Panel (Presets & LUTs / Media Bin)
    drawRectBorder(hdc, app.rcLeft, COL_BG_PANEL, COL_BORDER);
    {
        RECT tab1 = {app.rcLeft.left + 8, app.rcLeft.top + 8, app.rcLeft.left + 124, app.rcLeft.top + 34};
        RECT tab2 = {app.rcLeft.left + 130, app.rcLeft.top + 8, app.rcLeft.right - 8, app.rcLeft.top + 34};
        app.buttons.push_back({tab1, "left_tab_presets", "Presets & FX", false, app.leftTab == 0});
        app.buttons.push_back({tab2, "left_tab_media", "Media Bin", false, app.leftTab == 1});

        int y = app.rcLeft.top + 44;
        if (app.leftTab == 0) {
            drawTextEx(hdc, "CINEMA LUTS & ONE-CLICK LOOKS", {app.rcLeft.left + 12, y, app.rcLeft.right - 12, y + 18}, COL_TEXT_MUTED, app.fontSmall);
            y += 22;
            for (size_t i = 0; i < app.presets.size(); ++i) {
                if (y + 38 > app.rcLeft.bottom - 8) break;
                RECT card = {app.rcLeft.left + 10, y, app.rcLeft.right - 10, y + 36};
                bool sel = (static_cast<int>(i) == app.activePresetIndex);
                bool hov = PtInRect(&card, app.mousePt) != 0;
                drawRectBorder(hdc, card, sel ? RGB(18, 46, 62) : (hov ? COL_BG_HOVER : COL_BG_ELEVATED),
                               sel ? COL_ACCENT_CYAN : COL_BORDER, 6);
                // Color swatch bar on left
                RECT sw = {card.left + 5, card.top + 6, card.left + 10, card.bottom - 6};
                COLORREF swCol = sel ? COL_ACCENT_CYAN : RGB(80 + (i * 23) % 150, 120 + (i * 41) % 120, 180 + (i * 19) % 70);
                fillRectSolid(hdc, sw, swCol);

                drawTextEx(hdc, app.presets[i].name, {card.left + 18, card.top + 2, card.right - 68, card.bottom - 2},
                           sel ? COL_TEXT_PRIMARY : RGB(215, 222, 234), app.fontBold);
                drawTextEx(hdc, app.presets[i].category, {card.right - 68, card.top + 2, card.right - 8, card.bottom - 2},
                           sel ? COL_ACCENT_CYAN : COL_TEXT_MUTED, app.fontSmall, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
                app.presetCards.push_back({card, static_cast<int>(i)});
                y += 42;
            }
        } else {
            drawTextEx(hdc, "CLICK TO ADD TO TIMELINE", {app.rcLeft.left + 12, y, app.rcLeft.right - 12, y + 18}, COL_TEXT_MUTED, app.fontSmall);
            y += 24;
            struct MediaItem { StudioClipKind kind; const char* name; const char* sub; int trk; };
            static const MediaItem kItems[] = {
                {StudioClipKind::CinematicSunset,   "Golden Sunset 4K",     "V1 Main | 4.5s",    0},
                {StudioClipKind::NeonCyberCity,     "Neon Cyber City",      "V1 Main | 4.5s",    0},
                {StudioClipKind::GreenScreenStudio, "Green Screen Subject", "V2 Chroma2 | 4.5s", 1},
                {StudioClipKind::ColorGradingChart, "SMPTE Color Chart",    "V1 Reference",      0},
            };
            for (const auto& m : kItems) {
                RECT card = {app.rcLeft.left + 10, y, app.rcLeft.right - 10, y + 54};
                bool hov = PtInRect(&card, app.mousePt) != 0;
                drawRectBorder(hdc, card, hov ? COL_BG_HOVER : COL_BG_ELEVATED, COL_BORDER, 6);
                drawTextEx(hdc, m.name, {card.left + 12, card.top + 6, card.right - 12, card.top + 28}, COL_TEXT_PRIMARY, app.fontBold);
                drawTextEx(hdc, m.sub,  {card.left + 12, card.top + 28, card.right - 12, card.bottom - 6}, COL_ACCENT_CYAN, app.fontSmall);
                app.mediaCards.push_back({card, m.kind, m.name, m.trk});
                y += 62;
            }
            RECT impBtn = {app.rcLeft.left + 10, y + 6, app.rcLeft.right - 10, y + 40};
            app.buttons.push_back({impBtn, "import_bmp", "+ Import Local BMP Image", false, false});
        }
    }

    // 4. Center Viewport & Transport Bar
    {
        const int transportH = 48;
        RECT viewArea = {app.rcCenter.left + 12, app.rcCenter.top + 10, app.rcCenter.right - 12, app.rcCenter.bottom - transportH - 8};
        app.rcTransport = {app.rcCenter.left + 12, app.rcCenter.bottom - transportH, app.rcCenter.right - 12, app.rcCenter.bottom - 6};

        // Compute aspect-fit 16:9 viewport rect
        int availW = std::max(100, static_cast<int>(viewArea.right - viewArea.left));
        int availH = std::max(60, static_cast<int>(viewArea.bottom - viewArea.top));
        int fitW = availW;
        int fitH = static_cast<int>(fitW * 9.0f / 16.0f);
        if (fitH > availH) {
            fitH = availH;
            fitW = static_cast<int>(fitH * 16.0f / 9.0f);
        }
        int vx = viewArea.left + (availW - fitW) / 2;
        int vy = viewArea.top + (availH - fitH) / 2;
        app.rcViewport = {vx, vy, vx + fitW, vy + fitH};

        // Monitor bezel
        RECT bezel = {vx - 2, vy - 2, vx + fitW + 2, vy + fitH + 2};
        drawRectBorder(hdc, bezel, RGB(6, 8, 12), COL_BORDER);

        // Render and blit frame via StretchDIBits
        app.ensureRendered();
        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = app.previewFinal.width;
        bmi.bmiHeader.biHeight = -app.previewFinal.height; // top-down DIB
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        SetStretchBltMode(hdc, HALFTONE);
        StretchDIBits(hdc, vx, vy, fitW, fitH,
                      0, 0, app.previewFinal.width, app.previewFinal.height,
                      app.previewBGRA.data(), &bmi, DIB_RGB_COLORS, SRCCOPY);

        // Before/After split divider overlay
        if (app.showSplitCompare) {
            int sx = vx + static_cast<int>(app.splitRatio * fitW);
            HPEN sp = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
            HGDIOBJ op = SelectObject(hdc, sp);
            MoveToEx(hdc, sx, vy, nullptr); LineTo(hdc, sx, vy + fitH);
            SelectObject(hdc, op); DeleteObject(sp);
            RECT tagL = {vx + 10, vy + 10, vx + 78, vy + 30};
            RECT tagR = {vx + fitW - 78, vy + 10, vx + fitW - 10, vy + 30};
            drawRectBorder(hdc, tagL, RGB(12, 14, 20), COL_BORDER, 4);
            drawRectBorder(hdc, tagR, RGB(12, 14, 20), COL_ACCENT_CYAN, 4);
            drawTextEx(hdc, "BEFORE", tagL, COL_TEXT_MUTED, app.fontSmall, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            drawTextEx(hdc, "AFTER",  tagR, COL_ACCENT_CYAN, app.fontSmall, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        // Live RGB Histogram HUD in top-right of preview monitor
        if (app.showHistogram && fitW > 280) {
            int hw = 148, hh = 56;
            RECT hrc = {vx + fitW - hw - 10, vy + (app.showSplitCompare ? 38 : 10), vx + fitW - 10, vy + (app.showSplitCompare ? 38 : 10) + hh};
            drawRectBorder(hdc, hrc, RGB(12, 14, 20), COL_BORDER, 4);
            auto drawHistChannel = [&](const std::array<int, 64>& bins, COLORREF c) {
                HPEN pen = CreatePen(PS_SOLID, 1, c);
                HGDIOBJ op = SelectObject(hdc, pen);
                for (int i = 0; i < 64; ++i) {
                    int bx = hrc.left + 6 + static_cast<int>(i * (hw - 12) / 63.0f);
                    float norm = std::min(1.0f, static_cast<float>(bins[i]) / static_cast<float>(std::max(1, app.histogram.maxCount)));
                    int by = hrc.bottom - 5 - static_cast<int>(norm * (hh - 14));
                    if (i == 0) MoveToEx(hdc, bx, by, nullptr);
                    else LineTo(hdc, bx, by);
                }
                SelectObject(hdc, op); DeleteObject(pen);
            };
            drawHistChannel(app.histogram.r, RGB(240, 72, 72));
            drawHistChannel(app.histogram.g, RGB(66, 224, 118));
            drawHistChannel(app.histogram.b, RGB(64, 168, 255));
            drawTextEx(hdc, "RGB SCOPE", {hrc.left + 6, hrc.top + 2, hrc.right - 4, hrc.top + 14}, COL_TEXT_MUTED, app.fontSmall);
        }

        // Transport Bar
        drawRectBorder(hdc, app.rcTransport, COL_BG_PANEL, COL_BORDER, 6);
        std::string tc = formatTimecode(app.project.playheadSec) + "  /  " + formatTimecode(app.project.totalDurationSec());
        drawTextEx(hdc, tc, {app.rcTransport.left + 12, app.rcTransport.top, app.rcTransport.left + 210, app.rcTransport.bottom},
                   COL_ACCENT_CYAN, app.fontMono);

        int cx = (app.rcTransport.left + app.rcTransport.right) / 2;
        app.buttons.push_back({{cx - 108, app.rcTransport.top + 8, cx - 70, app.rcTransport.bottom - 8}, "t_start", "|<<", false, false});
        app.buttons.push_back({{cx - 64,  app.rcTransport.top + 8, cx - 28, app.rcTransport.bottom - 8}, "t_prev",  "<",   false, false});
        app.buttons.push_back({{cx - 22,  app.rcTransport.top + 6, cx + 44, app.rcTransport.bottom - 6}, "t_play",  app.isPlaying ? "PAUSE" : "PLAY", true, app.isPlaying});
        app.buttons.push_back({{cx + 50,  app.rcTransport.top + 8, cx + 86, app.rcTransport.bottom - 8}, "t_next",  ">",   false, false});
        app.buttons.push_back({{cx + 92,  app.rcTransport.top + 8, cx + 130,app.rcTransport.bottom - 8}, "t_end",   ">>|", false, false});

        drawTextEx(hdc, app.statusText, {cx + 140, app.rcTransport.top, app.rcTransport.right - 12, app.rcTransport.bottom},
                   COL_TEXT_MUTED, app.fontSmall, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    }

    // 5. Right Panel (Effects & Color Inspector)
    drawRectBorder(hdc, app.rcRight, COL_BG_PANEL, COL_BORDER);
    {
        int rx0 = app.rcRight.left + 8;
        int rw = (app.rcRight.right - app.rcRight.left - 24) / 3;
        app.buttons.push_back({{rx0,            app.rcRight.top + 8, rx0 + rw,            app.rcRight.top + 34}, "insp_color",   "Color",    false, app.inspectorTab == 0});
        app.buttons.push_back({{rx0 + rw + 4,   app.rcRight.top + 8, rx0 + rw * 2 + 4,    app.rcRight.top + 34}, "insp_grading", "Grading",  false, app.inspectorTab == 1});
        app.buttons.push_back({{rx0 + rw * 2+8, app.rcRight.top + 8, app.rcRight.right-8, app.rcRight.top + 34}, "insp_fx",      "FX & Key", false, app.inspectorTab == 2});

        // Target toggle: Master Grade vs Selected Clip
        int ty = app.rcRight.top + 42;
        int halfW = (app.rcRight.right - app.rcRight.left - 20) / 2;
        app.buttons.push_back({{rx0, ty, rx0 + halfW, ty + 24}, "target_master", "Master Grade", false, app.editMasterGrade});
        app.buttons.push_back({{rx0 + halfW + 4, ty, app.rcRight.right - 8, ty + 24}, "target_clip", "Selected Clip", false, !app.editMasterGrade});

        int sy = ty + 32;
        EffectStack& fx = app.activeEffects();

        // In FX & Key tab, add Chroma Key enable toggle at top
        if (app.inspectorTab == 2) {
            RECT ckBtn = {rx0, sy, app.rcRight.right - 8, sy + 26};
            app.buttons.push_back({ckBtn, "toggle_chroma",
                                   fx.chromaKey.enabled ? "Chroma2 Green-Screen: ON" : "Chroma2 Green-Screen: OFF",
                                   false, fx.chromaKey.enabled});
            sy += 34;
        }

        const SliderDef* list = kColorSliders;
        size_t count = sizeof(kColorSliders) / sizeof(SliderDef);
        if (app.inspectorTab == 1) { list = kGradingSliders; count = sizeof(kGradingSliders) / sizeof(SliderDef); }
        else if (app.inspectorTab == 2) { list = kFxSliders; count = sizeof(kFxSliders) / sizeof(SliderDef); }

        for (size_t i = 0; i < count; ++i) {
            if (sy + 28 > app.rcRight.bottom - 8) break;
            float val = *list[i].getter(fx);
            float norm = clampf((val - list[i].minVal) / std::max(1e-5f, list[i].maxVal - list[i].minVal));
            RECT rowRc = {rx0, sy, app.rcRight.right - 10, sy + 26};
            RECT lblRc = {rx0 + 2, sy, rx0 + 124, sy + 24};
            RECT trkRc = {rx0 + 126, sy + 9, app.rcRight.right - 56, sy + 15};
            RECT valRc = {app.rcRight.right - 52, sy, app.rcRight.right - 10, sy + 24};

            drawTextEx(hdc, list[i].label, lblRc, COL_TEXT_PRIMARY, app.fontSmall);

            // Track background
            drawRectBorder(hdc, trkRc, RGB(38, 42, 56), RGB(52, 58, 76), 3);
            // Active fill
            int knobX = trkRc.left + static_cast<int>(norm * (trkRc.right - trkRc.left));
            int zeroX = trkRc.left + static_cast<int>(clampf((list[i].defaultVal - list[i].minVal) / (list[i].maxVal - list[i].minVal)) * (trkRc.right - trkRc.left));
            RECT fillRc = {std::min(zeroX, knobX), trkRc.top + 1, std::max(zeroX, knobX), trkRc.bottom - 1};
            if (fillRc.right > fillRc.left) fillRectSolid(hdc, fillRc, COL_ACCENT_CYAN);

            // Knob thumb
            RECT knobRc = {knobX - 5, trkRc.top - 4, knobX + 5, trkRc.bottom + 4};
            drawRectBorder(hdc, knobRc, COL_TEXT_PRIMARY, COL_ACCENT_CYAN, 6);

            char vbuf[16];
            std::snprintf(vbuf, sizeof(vbuf), "%+.2f", val);
            drawTextEx(hdc, vbuf, valRc, (std::fabs(val - list[i].defaultVal) > 0.01f) ? COL_ACCENT_CYAN : COL_TEXT_MUTED,
                       app.fontMono, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

            app.sliders.push_back({trkRc, rowRc, &list[i]});
            sy += 29;
        }
    }

    // 6. Bottom Multi-Track NLE Timeline
    drawRectBorder(hdc, app.rcTimeline, COL_BG_HEADER, COL_BORDER);
    {
        const int tlBarH = 34;
        const int rulerH = 24;
        const int trackHdrW = 148;
        RECT tlBar = {app.rcTimeline.left, app.rcTimeline.top, app.rcTimeline.right, app.rcTimeline.top + tlBarH};
        fillRectSolid(hdc, tlBar, COL_BG_PANEL);

        int bx = tlBar.left + 12;
        auto addTlBtn = [&](int w, const std::string& id, const std::string& lbl) {
            app.buttons.push_back({{bx, tlBar.top + 4, bx + w, tlBar.bottom - 4}, id, lbl, false, false});
            bx += w + 8;
        };
        addTlBtn(84, "tl_split",  "Split [S]");
        addTlBtn(82, "tl_dup",    "Duplicate");
        addTlBtn(76, "tl_del",    "Delete");

        std::string blendLbl = "Blend: Normal";
        std::string transLbl = "Trans: None";
        if (auto* sel = app.project.selectedClip()) {
            blendLbl = std::string("Blend: ") + blendModeName(sel->blendMode);
            transLbl = std::string("Trans: ") + transitionTypeName(sel->transitionIn);
        }
        addTlBtn(138, "tl_blend", blendLbl);
        addTlBtn(146, "tl_trans", transLbl);

        drawTextEx(hdc, "DRAG PLAYHEAD OR CLIPS  |  SPACE = PLAY/PAUSE  |  S = SPLIT  |  CTRL+E = EXPORT",
                   {bx + 12, tlBar.top, tlBar.right - 14, tlBar.bottom}, COL_TEXT_MUTED, app.fontSmall, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

        app.rcRuler = {app.rcTimeline.left + trackHdrW, tlBar.bottom, app.rcTimeline.right - 12, tlBar.bottom + rulerH};
        app.rcTracksArea = {app.rcTimeline.left + trackHdrW, app.rcRuler.bottom, app.rcTimeline.right - 12, app.rcTimeline.bottom - 8};
        float totalDur = std::max(14.0f, app.project.totalDurationSec() + 1.0f);
        float pxPerSec = static_cast<float>(app.rcRuler.right - app.rcRuler.left) / totalDur;

        // Ruler ticks
        fillRectSolid(hdc, app.rcRuler, RGB(16, 18, 25));
        HPEN tickPen = CreatePen(PS_SOLID, 1, COL_BORDER);
        HGDIOBJ op = SelectObject(hdc, tickPen);
        for (int s = 0; s <= static_cast<int>(totalDur); ++s) {
            int tx = app.rcRuler.left + static_cast<int>(s * pxPerSec);
            MoveToEx(hdc, tx, app.rcRuler.bottom - 10, nullptr);
            LineTo(hdc, tx, app.rcRuler.bottom);
            if (tx + 26 < app.rcRuler.right) {
                char sb[12];
                std::snprintf(sb, sizeof(sb), "%ds", s);
                drawTextEx(hdc, sb, {tx + 3, app.rcRuler.top + 2, tx + 34, app.rcRuler.bottom - 6}, COL_TEXT_MUTED, app.fontSmall);
            }
        }
        SelectObject(hdc, op); DeleteObject(tickPen);

        // Track Lanes: V2 Overlay, V1 Main Video, A1 Audio Waveform
        int laneH = std::max(34, static_cast<int>((app.rcTracksArea.bottom - app.rcTracksArea.top) / 3));
        const char* laneNames[3] = {"V2  OVERLAY / FX", "V1  MAIN VIDEO", "A1  MASTER AUDIO"};
        const COLORREF laneAccents[3] = {COL_ACCENT_GREEN, COL_ACCENT_CYAN, COL_ACCENT_AMBER};

        for (int i = 0; i < 3; ++i) {
            int ly = app.rcTracksArea.top + i * laneH;
            RECT hdrRc = {app.rcTimeline.left + 4, ly + 2, app.rcTimeline.left + trackHdrW - 4, ly + laneH - 2};
            RECT laneRc = {app.rcTracksArea.left, ly + 2, app.rcTracksArea.right, ly + laneH - 2};
            drawRectBorder(hdc, hdrRc, COL_BG_ELEVATED, COL_BORDER, 4);
            fillRectSolid(hdc, {hdrRc.left + 2, hdrRc.top + 4, hdrRc.left + 5, hdrRc.bottom - 4}, laneAccents[i]);
            drawTextEx(hdc, laneNames[i], {hdrRc.left + 12, hdrRc.top, hdrRc.right - 6, hdrRc.bottom}, COL_TEXT_PRIMARY, app.fontSmall);
            drawRectBorder(hdc, laneRc, RGB(18, 20, 28), RGB(32, 36, 48));

            // Procedural Audio Waveform on lane 2 (A1)
            if (i == 2) {
                int midY = (laneRc.top + laneRc.bottom) / 2;
                HPEN wpen = CreatePen(PS_SOLID, 1, RGB(215, 145, 48));
                HGDIOBJ oldP = SelectObject(hdc, wpen);
                for (int wx = laneRc.left + 4; wx < laneRc.right - 4; wx += 3) {
                    float sec = (wx - laneRc.left) / std::max(1.0f, pxPerSec);
                    if (sec > app.project.totalDurationSec()) break;
                    float amp = 0.25f + 0.65f * std::fabs(std::sin(sec * 3.7f) * std::cos(sec * 11.3f));
                    int hpx = static_cast<int>(amp * (laneH * 0.38f));
                    MoveToEx(hdc, wx, midY - hpx, nullptr);
                    LineTo(hdc, wx, midY + hpx);
                }
                SelectObject(hdc, oldP); DeleteObject(wpen);
            }
        }

        // Render Clips on V2 (trackIndex==1 -> lane 0) and V1 (trackIndex==0 -> lane 1)
        for (const auto& c : app.project.clips) {
            int laneIdx = (c.trackIndex == 1) ? 0 : 1;
            int ly = app.rcTracksArea.top + laneIdx * laneH;
            int cx0 = app.rcTracksArea.left + static_cast<int>(c.startSec * pxPerSec);
            int cx1 = app.rcTracksArea.left + static_cast<int>(c.endSec() * pxPerSec);
            cx0 = std::max<int>(app.rcTracksArea.left, cx0);
            cx1 = std::min<int>(app.rcTracksArea.right, std::max(cx0 + 24, cx1));
            RECT crc = {cx0, ly + 5, cx1, ly + laneH - 5};
            bool sel = (c.id == app.project.selectedClipId);
            COLORREF accent = RGB((c.colorTag >> 16) & 0xFF, (c.colorTag >> 8) & 0xFF, c.colorTag & 0xFF);
            drawRectBorder(hdc, crc, sel ? RGB(28, 56, 74) : RGB(30, 35, 48), sel ? COL_ACCENT_CYAN : accent, 5);
            fillRectSolid(hdc, {crc.left + 2, crc.top + 2, crc.right - 2, crc.top + 5}, accent);

            std::string clipTitle = c.name;
            if (c.effects.chromaKey.enabled) clipTitle += " [CHROMA]";
            if (c.transitionIn != TransitionType::None) clipTitle += std::string(" [") + transitionTypeName(c.transitionIn) + "]";
            drawTextEx(hdc, clipTitle, {crc.left + 8, crc.top + 6, crc.right - 6, crc.bottom - 2}, COL_TEXT_PRIMARY, app.fontSmall);
            app.clipRects.push_back({crc, c.id});
        }

        // Playhead Line & Diamond Handle
        int px = app.rcRuler.left + static_cast<int>(app.project.playheadSec * pxPerSec);
        px = std::max<int>(app.rcRuler.left, std::min<int>(app.rcRuler.right, px));
        RECT phHead = {px - 6, app.rcRuler.top + 2, px + 6, app.rcRuler.bottom - 2};
        drawRectBorder(hdc, phHead, COL_ACCENT_AMBER, COL_ACCENT_AMBER, 3);
        HPEN phPen = CreatePen(PS_SOLID, 2, COL_ACCENT_AMBER);
        HGDIOBJ oph = SelectObject(hdc, phPen);
        MoveToEx(hdc, px, app.rcRuler.bottom, nullptr);
        LineTo(hdc, px, app.rcTracksArea.bottom);
        SelectObject(hdc, oph); DeleteObject(phPen);
    }

    // 7. Draw all registered UI Buttons on top with hover/active styling
    for (const auto& b : app.buttons) {
        bool hov = PtInRect(&b.rc, app.mousePt) != 0;
        COLORREF fill = COL_BG_ELEVATED;
        COLORREF border = COL_BORDER;
        COLORREF txt = COL_TEXT_PRIMARY;
        if (b.primary) {
            fill = hov ? RGB(40, 224, 255) : COL_ACCENT_CYAN;
            border = COL_ACCENT_CYAN;
            txt = RGB(10, 14, 20);
        } else if (b.active) {
            fill = RGB(20, 52, 68);
            border = COL_ACCENT_CYAN;
            txt = COL_ACCENT_CYAN;
        } else if (hov) {
            fill = COL_BG_HOVER;
            border = RGB(76, 86, 110);
        }
        drawRectBorder(hdc, b.rc, fill, border, 5);
        drawTextEx(hdc, b.label, b.rc, txt, b.primary ? app.fontBold : app.fontSmall, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

void updateSliderFromMouse(AppState& app, int mx) {
    if (!app.draggingSlider) return;
    float t = clampf(static_cast<float>(mx - app.draggingSliderTrack.left) /
                     static_cast<float>(std::max<long>(1, app.draggingSliderTrack.right - app.draggingSliderTrack.left)));
    float v = lerpf(app.draggingSlider->minVal, app.draggingSlider->maxVal, t);
    *app.draggingSlider->getter(app.activeEffects()) = v;
    app.markDirty();
}

void updatePlayheadFromMouse(AppState& app, int mx) {
    float totalDur = std::max(14.0f, app.project.totalDurationSec() + 1.0f);
    float t = clampf(static_cast<float>(mx - app.rcRuler.left) /
                     static_cast<float>(std::max<long>(1, app.rcRuler.right - app.rcRuler.left)));
    app.project.playheadSec = t * totalDur;
    app.markDirty();
}

void triggerImportBmp(AppState& app) {
    char fileBuf[MAX_PATH] = {0};
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = app.hwnd;
    ofn.lpstrFilter = "Bitmap Images (*.bmp)\0*.bmp\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameA(&ofn)) {
        std::string p(fileBuf);
        size_t sl = p.find_last_of("\\/");
        std::string fname = (sl == std::string::npos) ? p : p.substr(sl + 1);
        if (app.project.addImageClip(p, fname, 0) > 0) {
            app.statusText = "Imported image: " + fname;
            app.markDirty();
        } else {
            app.statusText = "Could not load BMP file";
        }
    }
}

void triggerExportVideo(AppState& app) {
    char fileBuf[MAX_PATH] = "NAV_Studio_Export.mp4";
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = app.hwnd;
    ofn.lpstrFilter = "MP4 Video (*.mp4)\0*.mp4\0Native AVI Video (*.avi)\0*.avi\0";
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = "mp4";
    ofn.Flags = OFN_OVERWRITEPROMPT;
    if (GetSaveFileNameA(&ofn)) {
        app.statusText = "Rendering timeline video...";
        InvalidateRect(app.hwnd, nullptr, FALSE);
        UpdateWindow(app.hwnd);
        auto res = exportTimelineVideo(app.project, fileBuf, 640, 360, 24, 5.0f);
        app.statusText = res.ok ? ("Exported: " + res.formatUsed) : ("Export failed: " + res.message);
        MessageBoxA(app.hwnd, res.message.c_str(), res.ok ? "NAV Editor Export Complete" : "Export Error",
                    res.ok ? MB_OK | MB_ICONINFORMATION : MB_OK | MB_ICONERROR);
    }
}

void handleButtonClick(AppState& app, const std::string& id) {
    if (id == "left_tab_presets") app.leftTab = 0;
    else if (id == "left_tab_media") app.leftTab = 1;
    else if (id == "insp_color") app.inspectorTab = 0;
    else if (id == "insp_grading") app.inspectorTab = 1;
    else if (id == "insp_fx") app.inspectorTab = 2;
    else if (id == "target_master") app.editMasterGrade = true;
    else if (id == "target_clip") app.editMasterGrade = false;
    else if (id == "toggle_split") { app.showSplitCompare = !app.showSplitCompare; app.markDirty(); }
    else if (id == "toggle_hist") { app.showHistogram = !app.showHistogram; }
    else if (id == "toggle_chroma") {
        auto& fx = app.activeEffects();
        fx.chromaKey.enabled = !fx.chromaKey.enabled;
        app.statusText = fx.chromaKey.enabled ? "Chroma2 Keyer Enabled" : "Chroma2 Keyer Disabled";
        app.markDirty();
    }
    else if (id == "reset_fx") {
        app.activeEffects().reset();
        app.activePresetIndex = 0;
        app.statusText = "Reset active effect stack";
        app.markDirty();
    }
    else if (id == "undo") { if (app.project.undo()) { app.statusText = "Undo"; app.markDirty(); } }
    else if (id == "redo") { if (app.project.redo()) { app.statusText = "Redo"; app.markDirty(); } }
    else if (id == "t_play") { app.isPlaying = !app.isPlaying; }
    else if (id == "t_start") { app.project.playheadSec = 0.0f; app.markDirty(); }
    else if (id == "t_end") { app.project.playheadSec = app.project.totalDurationSec(); app.markDirty(); }
    else if (id == "t_prev") { app.project.playheadSec = std::max(0.0f, app.project.playheadSec - 1.0f / 30.0f); app.markDirty(); }
    else if (id == "t_next") { app.project.playheadSec = std::min(app.project.totalDurationSec(), app.project.playheadSec + 1.0f / 30.0f); app.markDirty(); }
    else if (id == "tl_split") {
        if (app.project.splitSelectedAtPlayhead()) { app.statusText = "Clip split at playhead"; app.markDirty(); }
        else app.statusText = "Place playhead inside selected clip to split";
    }
    else if (id == "tl_dup") {
        if (app.project.duplicateSelectedClip()) { app.statusText = "Duplicated clip"; app.markDirty(); }
    }
    else if (id == "tl_del") {
        if (app.project.deleteSelectedClip()) { app.statusText = "Deleted clip"; app.markDirty(); }
    }
    else if (id == "tl_blend") {
        if (auto* c = app.project.selectedClip()) {
            c->blendMode = static_cast<BlendMode>((static_cast<int>(c->blendMode) + 1) % 14);
            app.statusText = std::string("Blend Mode: ") + blendModeName(c->blendMode);
            app.markDirty();
        }
    }
    else if (id == "tl_trans") {
        if (auto* c = app.project.selectedClip()) {
            c->transitionIn = static_cast<TransitionType>((static_cast<int>(c->transitionIn) + 1) % 9);
            app.statusText = std::string("Transition: ") + transitionTypeName(c->transitionIn);
            app.markDirty();
        }
    }
    else if (id == "save_proj") {
        if (app.project.saveProjectFile("NAV_Studio_Project.navproj")) {
            app.statusText = "Saved NAV_Studio_Project.navproj";
        }
    }
    else if (id == "import_bmp") {
        triggerImportBmp(app);
    }
    else if (id == "export_video") {
        triggerExportVideo(app);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    AppState& app = *g_app;
    switch (msg) {
        case WM_CREATE:
            SetTimer(hwnd, 1, 42, nullptr); // ~24fps playback tick
            return 0;

        case WM_TIMER:
            if (app.isPlaying) {
                app.project.playheadSec += 0.042f;
                if (app.project.playheadSec > app.project.totalDurationSec()) app.project.playheadSec = 0.0f;
                app.markDirty();
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;

        case WM_MOUSEMOVE: {
            app.mousePt = {LOWORD(lParam), HIWORD(lParam)};
            if (app.draggingSlider) {
                updateSliderFromMouse(app, app.mousePt.x);
                InvalidateRect(hwnd, nullptr, FALSE);
            } else if (app.draggingPlayhead) {
                updatePlayheadFromMouse(app, app.mousePt.x);
                InvalidateRect(hwnd, nullptr, FALSE);
            } else if (app.draggingSplit) {
                float r = static_cast<float>(app.mousePt.x - app.rcViewport.left) /
                          static_cast<float>(std::max<long>(1, app.rcViewport.right - app.rcViewport.left));
                app.splitRatio = clampf(r, 0.05f, 0.95f);
                app.markDirty();
                InvalidateRect(hwnd, nullptr, FALSE);
            } else if (app.draggingClipId > 0) {
                float totalDur = std::max(14.0f, app.project.totalDurationSec() + 1.0f);
                float pxPerSec = static_cast<float>(app.rcRuler.right - app.rcRuler.left) / totalDur;
                float deltaSec = static_cast<float>(app.mousePt.x - app.dragStartX) / std::max(1.0f, pxPerSec);
                if (auto* c = app.project.findClip(app.draggingClipId)) {
                    c->startSec = std::max(0.0f, app.dragClipStartOrig + deltaSec);
                    app.markDirty();
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            } else {
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            POINT pt = {LOWORD(lParam), HIWORD(lParam)};
            app.mousePt = pt;
            SetCapture(hwnd);

            // Check buttons
            for (const auto& b : app.buttons) {
                if (PtInRect(&b.rc, pt)) {
                    handleButtonClick(app, b.id);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
            }
            // Check preset cards
            for (const auto& pc : app.presetCards) {
                if (PtInRect(&pc.rc, pt)) {
                    app.activePresetIndex = pc.index;
                    app.activeEffects() = app.presets[pc.index].stack;
                    app.statusText = "Applied Preset: " + app.presets[pc.index].name;
                    app.markDirty();
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
            }
            // Check media cards
            for (const auto& mc : app.mediaCards) {
                if (PtInRect(&mc.rc, pt)) {
                    app.project.addStudioClip(mc.kind, mc.label, mc.targetTrack);
                    app.statusText = "Added clip: " + mc.label;
                    app.markDirty();
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
            }
            // Check sliders
            for (const auto& s : app.sliders) {
                if (PtInRect(&s.fullRc, pt)) {
                    app.draggingSlider = s.def;
                    app.draggingSliderTrack = s.trackRc;
                    updateSliderFromMouse(app, pt.x);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
            }
            // Check split handle in viewport
            if (app.showSplitCompare && PtInRect(&app.rcViewport, pt)) {
                app.draggingSplit = true;
                float r = static_cast<float>(pt.x - app.rcViewport.left) /
                          static_cast<float>(std::max<long>(1, app.rcViewport.right - app.rcViewport.left));
                app.splitRatio = clampf(r, 0.05f, 0.95f);
                app.markDirty();
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            // Check ruler playhead scrub
            if (PtInRect(&app.rcRuler, pt)) {
                app.draggingPlayhead = true;
                updatePlayheadFromMouse(app, pt.x);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            // Check timeline clips
            for (const auto& cr : app.clipRects) {
                if (PtInRect(&cr.rc, pt)) {
                    app.project.selectedClipId = cr.clipId;
                    app.draggingClipId = cr.clipId;
                    app.dragStartX = pt.x;
                    if (auto* c = app.project.findClip(cr.clipId)) {
                        app.dragClipStartOrig = c->startSec;
                        app.statusText = "Selected: " + c->name;
                    }
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
            }
            return 0;
        }

        case WM_LBUTTONDBLCLK: {
            POINT pt = {LOWORD(lParam), HIWORD(lParam)};
            for (const auto& s : app.sliders) {
                if (PtInRect(&s.fullRc, pt)) {
                    *s.def->getter(app.activeEffects()) = s.def->defaultVal;
                    app.statusText = std::string("Reset ") + s.def->label;
                    app.markDirty();
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
            }
            return 0;
        }

        case WM_LBUTTONUP:
            ReleaseCapture();
            app.draggingSlider = nullptr;
            app.draggingPlayhead = false;
            app.draggingSplit = false;
            app.draggingClipId = -1;
            return 0;

        case WM_KEYDOWN:
            if (wParam == VK_SPACE) { app.isPlaying = !app.isPlaying; InvalidateRect(hwnd, nullptr, FALSE); }
            else if (wParam == 'S') { handleButtonClick(app, "tl_split"); InvalidateRect(hwnd, nullptr, FALSE); }
            else if (wParam == VK_DELETE) { handleButtonClick(app, "tl_del"); InvalidateRect(hwnd, nullptr, FALSE); }
            else if (wParam == 'Z' && (GetKeyState(VK_CONTROL) & 0x8000)) { handleButtonClick(app, "undo"); InvalidateRect(hwnd, nullptr, FALSE); }
            else if (wParam == 'E' && (GetKeyState(VK_CONTROL) & 0x8000)) { triggerExportVideo(app); InvalidateRect(hwnd, nullptr, FALSE); }
            return 0;

        case WM_ERASEBKGND:
            return 1; // Double buffered, no flicker!

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT cr;
            GetClientRect(hwnd, &cr);
            int w = std::max<int>(1, cr.right - cr.left);
            int h = std::max<int>(1, cr.bottom - cr.top);

            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
            HGDIOBJ oldBmp = SelectObject(memDC, memBmp);

            buildLayoutAndDraw(memDC, w, h, app);
            BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);

            SelectObject(memDC, oldBmp);
            DeleteObject(memBmp);
            DeleteDC(memDC);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR lpCmdLine, int nShowCmd) {
    AppState app;
    g_app = &app;

    // Optional CLI args for automated preset/tab verification
    if (lpCmdLine && std::strstr(lpCmdLine, "--fx-tab")) app.inspectorTab = 2;
    if (lpCmdLine && std::strstr(lpCmdLine, "--split")) app.showSplitCompare = true;
    if (lpCmdLine && std::strstr(lpCmdLine, "--cyberpunk")) {
        app.activePresetIndex = 2;
        app.project.masterGrade = app.presets[2].stack;
        app.project.playheadSec = 5.2f;
    }

    app.fontTitle   = CreateFontA(18, 0, 0, 0, FW_BOLD,   FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    app.fontBold    = CreateFontA(14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    app.fontRegular = CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    app.fontSmall   = CreateFontA(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    app.fontMono    = CreateFontA(13, 0, 0, 0, FW_BOLD,   FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, FIXED_PITCH, "Consolas");

    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(COL_BG_APP);
    wc.lpszClassName = "NAVEditorStudioClass";
    RegisterClassExA(&wc);

    HWND hwnd = CreateWindowExA(
        0, "NAVEditorStudioClass", "NAV Editor Studio v1.0 - Native Windows x64 Video Editor",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1360, 820,
        nullptr, nullptr, hInst, nullptr
    );
    app.hwnd = hwnd;

    ShowWindow(hwnd, nShowCmd);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    DeleteObject(app.fontTitle);
    DeleteObject(app.fontBold);
    DeleteObject(app.fontRegular);
    DeleteObject(app.fontSmall);
    DeleteObject(app.fontMono);
    return static_cast<int>(msg.wParam);
}
