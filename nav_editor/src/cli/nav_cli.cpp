#include "core/image.h"
#include "core/timeline.h"
#include "core/video_io.h"
#include "effects/effect_params.h"
#include "effects/effect_pipeline.h"
#include <iostream>
#include <string>

using namespace nav;

int main(int argc, char** argv) {
    std::string mode = (argc > 1) ? argv[1] : "--info";

    if (mode == "--info") {
        std::cout << "NAV-Render CLI v1.0 (Native Video & Shader Effect Engine)\n";
        std::cout << "Built-in Presets:\n";
        for (const auto& p : getBuiltInPresets()) {
            std::cout << "  - [" << p.category << "] " << p.id << " : " << p.name << "\n";
        }
        std::cout << "Usage:\n"
                  << "  NAV-Render --export <out.mp4|out.avi> [preset_id] [seconds]\n"
                  << "  NAV-Render --contact-sheet <out.bmp>\n";
        return 0;
    }

    if (mode == "--export") {
        std::string outPath = (argc > 2) ? argv[2] : "nav_render_out.avi";
        std::string presetId = (argc > 3) ? argv[3] : "kodak2383";
        float secs = (argc > 4) ? std::stof(argv[4]) : 3.0f;

        TimelineProject proj;
        for (const auto& p : getBuiltInPresets()) {
            if (p.id == presetId) {
                proj.masterGrade = p.stack;
                std::cout << "Applied preset: " << p.name << "\n";
                break;
            }
        }
        auto r = exportTimelineVideo(proj, outPath, 640, 360, 24, secs);
        std::cout << (r.ok ? "[OK] " : "[ERR] ") << r.message << " (" << r.formatUsed << ")\n";
        return r.ok ? 0 : 1;
    }

    if (mode == "--contact-sheet") {
        std::string outPath = (argc > 2) ? argv[2] : "presets_contact_sheet.bmp";
        auto presets = getBuiltInPresets();
        const int cols = 5, rows = 2;
        const int tw = 256, th = 144;
        ImageBuffer sheet(cols * tw, rows * th);
        ImageBuffer base(tw, th), fxOut(tw, th);
        generateStudioFrame(base, StudioClipKind::CinematicSunset, 1.5f);

        for (size_t i = 0; i < presets.size() && i < static_cast<size_t>(cols * rows); ++i) {
            if (presets[i].id == "chroma_studio") {
                ImageBuffer bg(tw, th), fg(tw, th), keyed(tw, th);
                generateStudioFrame(bg, StudioClipKind::NeonCyberCity, 1.5f);
                generateStudioFrame(fg, StudioClipKind::GreenScreenStudio, 1.5f);
                applyEffectStack(fg, keyed, presets[i].stack, 1.5f);
                compositeLayer(bg, keyed, BlendMode::Normal, 1.0f);
                fxOut = bg;
            } else {
                applyEffectStack(base, fxOut, presets[i].stack, 1.5f);
            }
            int gx = static_cast<int>(i % cols) * tw;
            int gy = static_cast<int>(i / cols) * th;
            for (int y = 0; y < th; ++y) {
                for (int x = 0; x < tw; ++x) {
                    sheet.setPixel(gx + x, gy + y, fxOut.getPixel(x, y));
                }
            }
        }
        bool ok = sheet.saveBMP(outPath);
        std::cout << (ok ? "[OK] Saved contact sheet: " : "[ERR] Failed: ") << outPath << "\n";
        return ok ? 0 : 1;
    }

    std::cerr << "Unknown option: " << mode << "\n";
    return 2;
}
