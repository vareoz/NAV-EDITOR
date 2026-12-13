#pragma once

#include "../core/image.h"
#include "effect_params.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace nav {

// ============================================================================
// Exact GLSL Shader Math Ported from NAV-EDITOR Repository + Extended FX Suite
// ============================================================================

namespace detail {

// From AmazingFeature_adjustColor/xshader/colorAdjust.frag
constexpr Vec3 kSatLuma{0.208540f, 0.702086f, 0.089374f};

inline float adjustShadow(float x, float p) {
    float res = x;
    if (p < 1.0f) {
        if (x < 0.0f) {
            float bias = (std::pow(0.01f, p) + 0.000099f * (p - 1.0f)) * (1.0f - p);
            res = x + bias;
        } else if (x <= 1.0f) {
            float t = 0.99f * x + 0.01f;
            float t2 = t * t;
            float t3 = t2 * t;
            res = x * p + (std::pow(t, p) + (p - 1.0f) * (t2 - t3)) * (1.0f - p);
        }
    } else {
        if (x <= 1.0f && x >= 0.0f) {
            float x2 = x * x;
            float x3 = x2 * x;
            res = std::pow(x, p) + (p - 1.0f) * (x2 - x3) + 0.035f * (1.0f - p) * (1.0f - x);
        }
    }
    return res;
}

inline float adjustHighlight(float x, float p) {
    float res = x;
    if (p > 1.0f) {
        if (x >= 0.0f && x <= 1.0f) {
            float t = 1.0f - x;
            float t2 = t * t;
            float t3 = t2 * t;
            res = 1.0f - std::pow(t, p) - (p - 1.0f) * (t2 - t3) - 0.033f * (1.0f - p) * x;
        }
    } else {
        if (x > 1.0f) {
            float bias = -1.0f + p + (1.0f - std::pow(0.01f, p) - 0.000099f * (p - 1.0f)) * (1.0f - p);
            res = x + bias;
        } else if (x >= 0.0f) {
            float t = -0.99f * x + 1.0f;
            float t2 = t * t;
            float t3 = t2 * t;
            res = x * p + (1.0f - std::pow(t, p) - (p - 1.0f) * (t2 - t3)) * (1.0f - p);
        }
    }
    return res;
}

inline float adjustFade(float x, float p) {
    float res = x;
    if (x < 0.5f) {
        float s = -0.82f * p;
        res = x - s * std::pow(std::max(0.0f, 0.5f - x), 1.6f);
    } else {
        float s = -0.59f * p;
        res = x + s * (0.5f - x) * (0.5f - x);
    }
    return res;
}

inline float contrastSigmoid(float x, float k, float pivot) {
    return 1.0f / (1.0f + std::exp(-k * (x - pivot))) + pivot - 0.5f;
}

// From AmazingFeature_primaryWheel/xshader/fshader.frag
inline float processPrimaryWheelChannel(float src, float lift, float gamma, float gain, float offset) {
    lift = std::min(lift, 0.4995f);
    float liftX = lift / (lift - 0.5f);
    gain = std::max(gain, 0.001f);
    float gainX = 1.0f / gain;
    liftX = std::min(liftX, gainX - 0.0005f);
    float res = (src - offset - liftX) / (gainX - liftX) + offset;
    if (res >= 0.0f) {
        res = std::pow(res, 1.0f / std::max(0.1f, gamma));
    }
    return clampf(res, 0.0f, 1.0f);
}

// From AmazingFeature_hsl/xshader/fshader.frag
inline Vec3 rgb2hsl(const Vec3& rgb) {
    float r = rgb.x, g = rgb.y, b = rgb.z;
    float cmax = std::max({r, g, b});
    float cmin = std::min({r, g, b});
    float delta = cmax - cmin;
    float l = (cmax + cmin) * 0.5f;
    float s = 0.0f, h = 0.0f;
    if (delta > 1e-6f) {
        s = (l <= 0.5f) ? (delta / std::max(1e-6f, cmax + cmin)) : (delta / std::max(1e-6f, 2.0f - (cmax + cmin)));
        if (cmax == r) {
            h = 60.0f * (g - b) / delta + (g < b ? 360.0f : 0.0f);
        } else if (cmax == g) {
            h = 60.0f * (b - r) / delta + 120.0f;
        } else {
            h = 60.0f * (r - g) / delta + 240.0f;
        }
    }
    return {h, s, l};
}

inline float hue2rgb(float p, float q, float t) {
    if (t < 0.0f) t += 1.0f;
    if (t > 1.0f) t -= 1.0f;
    if (t < 1.0f / 6.0f) return p + (q - p) * 6.0f * t;
    if (t < 0.5f) return q;
    if (t < 2.0f / 3.0f) return p + (q - p) * (2.0f / 3.0f - t) * 6.0f;
    return p;
}

inline Vec3 hsl2rgb(const Vec3& hsl) {
    float h = hsl.x / 360.0f;
    float s = clampf(hsl.y, 0.0f, 1.0f);
    float l = clampf(hsl.z, 0.0f, 1.0f);
    if (s <= 1e-6f) return {l, l, l};
    float q = (l < 0.5f) ? (l * (1.0f + s)) : (l + s - l * s);
    float p = 2.0f * l - q;
    return {hue2rgb(p, q, h + 1.0f / 3.0f), hue2rgb(p, q, h), hue2rgb(p, q, h - 1.0f / 3.0f)};
}

// From Resources/Chroma2/amazingfeature/xshader/chromakey.frag
inline Vec3 rgb2yuvChroma(const Vec3& rgb) {
    return {
        0.299f * rgb.x + 0.587f * rgb.y + 0.114f * rgb.z,
        -0.14710802f * rgb.x - 0.28880402f * rgb.y + 0.435912f * rgb.z + 0.5f,
        0.61477697f * rgb.x - 0.514799f * rgb.y - 0.099978f * rgb.z + 0.5f
    };
}

inline Vec3 rgb2hsv(const Vec3& c) {
    float cmax = std::max({c.x, c.y, c.z});
    float cmin = std::min({c.x, c.y, c.z});
    float d = cmax - cmin;
    float h = 0.0f;
    if (d > 1e-6f) {
        if (cmax == c.x) h = std::fmod((c.y - c.z) / d + 6.0f, 6.0f) / 6.0f;
        else if (cmax == c.y) h = ((c.z - c.x) / d + 2.0f) / 6.0f;
        else h = ((c.x - c.y) / d + 4.0f) / 6.0f;
    }
    float s = (cmax > 1e-6f) ? (d / cmax) : 0.0f;
    return {h, s, cmax};
}

inline Vec3 hsv2xyz2(const Vec3& hsv) {
    float z = hsv.z * 1.73205f / 3.0f;
    float angle = hsv.x * 2.0f * 3.1415926535f;
    return {std::cos(angle) * hsv.y * hsv.z, std::sin(angle) * hsv.y * hsv.z, z};
}

inline float doChromaKeyExact(const Vec3& rgb, const Vec3& bgColor, float intensity, float shadow) {
    if (intensity < 0.001f) return 1.0f;
    Vec3 colorYuv = rgb2yuvChroma(rgb);
    Vec3 bgYuv = rgb2yuvChroma(bgColor);
    Vec3 offsetYuv = bgYuv;

    float K_ = clampf(3.0f * (intensity - 0.15f), 0.0f, 1.0f);
    float K_ins = clampf(10.0f * (intensity - 0.05f), 0.0f, 1.0f);
    float sb = std::hypot(0.5f - bgYuv.y, 0.5f - bgYuv.z);
    float intensityRatio = std::max(1.0f, std::min(10.0f, 2.0f / std::max(0.1f, sb)));
    offsetYuv.y = (bgYuv.y - 0.5f) * (1.0f + K_ins * intensity * intensityRatio) + 0.5f;
    offsetYuv.z = (bgYuv.z - 0.5f) * (1.0f + K_ins * intensity * intensityRatio) + 0.5f;

    colorYuv.x = clampf(colorYuv.x);
    colorYuv.y = clampf(colorYuv.y);
    colorYuv.z = clampf(colorYuv.z);

    float intensity_ = std::sqrt(intensity) * 1.8f;
    float X = std::max(0.1f, 0.18f - 0.1f * colorYuv.x * bgYuv.x + 0.01f);
    X = lerpf(0.05f, X, K_ins);
    float L = std::hypot(offsetYuv.y - bgYuv.y, offsetYuv.z - bgYuv.z);
    float disUv = std::hypot(colorYuv.y - bgYuv.y, colorYuv.z - bgYuv.z)
                + std::hypot(colorYuv.y - offsetYuv.y, colorYuv.z - offsetYuv.z);

    float sb_ = std::min(std::max(sb, 0.05f), 0.6f);
    float weightSb = clampf(colorYuv.x / std::max(0.2f, bgYuv.x), 0.0f, 1.0f) * (1.0f - clampf(sb * sb * 4.0f, 0.0f, 1.0f));
    weightSb = lerpf(weightSb, 0.0f, clampf((intensity - 0.4f) * 5.0f, 0.0f, 1.0f));
    disUv = std::max(0.0f, (disUv - L) - sb_ * lerpf(1.0f, sb_, weightSb) * intensity_);

    float auv = (1.0f / X) * disUv;
    auv = std::pow(std::max(auv, 0.0f), 2.0f - 1.4f * sb);
    float ay = std::fabs(colorYuv.x - bgYuv.x) / std::max(1.0f - bgYuv.x, bgYuv.x);
    ay = 14.2857f * (ay - 0.2f * intensity_ * intensity_);
    float weightY = clampf(1.5f - sb * 20.0f, 0.0f, 1.0f);

    Vec3 hsv = rgb2hsv(rgb);
    Vec3 hsvBg = rgb2hsv(bgColor);
    float hsvWeight = clampf(15.0f * (hsvBg.y * hsvBg.z - 0.02f), 0.0f, 1.0f);
    float aHsv = 0.0f;
    weightY = std::max(weightY, 1.0f - hsvWeight);
    weightY = lerpf(1.0f, weightY, K_);

    if (hsvWeight > 0.001f) {
        float dh = std::fabs(hsv.x - hsvBg.x);
        float hWeight = std::min(dh, 1.0f - dh);
        float diffH = 0.12f + 0.1f * clampf((intensity - 0.4f) * 2.0f, 0.0f, 1.0f);
        hWeight = clampf((hWeight - diffH) * 12.0f, 0.0f, 1.0f);
        float intensityHsv = (hsvBg.y * hsvBg.z - 0.1f) * (1.0f - intensity) * (1.0f - intensity);
        float kSv = 10.0f + 50.0f * clampf(intensity - 0.4f, 0.0f, 1.0f);
        aHsv = 1.0f - clampf(kSv * (hsv.y * hsv.z - intensityHsv), 0.0f, 1.0f);
        aHsv = 1.0f - (1.0f - hWeight) * (1.0f - aHsv);
        aHsv = hsvWeight * lerpf(aHsv, 0.0f, clampf((intensity - 0.85f) * 8.0f, 0.0f, 1.0f));
        float hsvWeight_ = clampf(25.0f * (hsvBg.y * hsvBg.z - 0.25f), 0.0f, 1.0f);
        weightY *= lerpf(1.0f, 1.0f - hsvWeight_, clampf(intensity * 10.0f, 0.0f, 1.0f));
    }

    float alpha = std::max(aHsv, std::max(ay * weightY, auv));
    float kAlp = clampf((intensity - 0.5f) * 4.0f, 0.0f, 1.0f) + 1.0f;
    alpha = std::min(alpha, clampf((alpha - 0.5f) * kAlp + 0.4f, 0.0f, 1.0f));

    if (shadow > 0.001f) {
        Vec3 p = hsv2xyz2(hsv);
        float dis2 = std::sqrt(p.x * p.x + p.y * p.y + (p.z - 1.73205f * 1.33333333f) * (p.z - 1.73205f * 1.33333333f));
        float sh = 1.0f / (1.0f + std::exp(-(shadow - 0.3f) * 4.0f));
        float shadow_ = lerpf(1.73205f * 1.33333f, 2.0f, sh);
        float alpShadow = 1.0f - std::min(std::exp(30.0f * (shadow_ - dis2)), 1.0f);
        alpha = std::max(alpShadow, alpha);
    }

    return clampf((alpha - 0.2f) * 1.25f, 0.0f, 1.0f);
}

// From AmazingFeature_particle/xshader/noise.frag
inline float particleGrainHash(float u, float v, float seed, float intensity) {
    constexpr float kScale = 9331.99f;
    Vec3 xyz{fractf(u * kScale * 0.1031f) + seed, fractf(v * kScale * 0.1031f) + seed, fractf(seed * kScale * 0.1031f) + seed};
    float d = xyz.x * (xyz.y + 33.33f) + xyz.y * (xyz.z + 33.33f) + xyz.z * (xyz.x + 33.33f);
    xyz.x += d; xyz.y += d; xyz.z += d;
    float noise = fractf((xyz.x + xyz.y) * xyz.z);
    return (noise - 0.5f) * intensity * 0.35f;
}

// Smooth 5-point Catmull-Rom curve LUT builder (256 entries)
inline std::array<float, 256> buildCurveLut(const std::array<float, 5>& pts) {
    std::array<float, 256> lut{};
    for (int i = 0; i < 256; ++i) {
        float x = static_cast<float>(i) / 255.0f;
        float segF = x * 4.0f;
        int seg = std::min(3, static_cast<int>(segF));
        float t = segF - seg;
        float p0 = pts[std::max(0, seg - 1)];
        float p1 = pts[seg];
        float p2 = pts[seg + 1];
        float p3 = pts[std::min(4, seg + 2)];
        float t2 = t * t;
        float t3 = t2 * t;
        float val = 0.5f * ((2.0f * p1) + (-p0 + p2) * t
                          + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2
                          + (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
        lut[i] = clampf(val, 0.0f, 1.0f);
    }
    return lut;
}

inline Vec3 blendChannel(const Vec3& base, const Vec3& over, BlendMode mode) {
    auto ch = [mode](float b, float o) -> float {
        switch (mode) {
            case BlendMode::Normal: return o;
            case BlendMode::Multiply: return b * o;
            case BlendMode::Screen: return 1.0f - (1.0f - b) * (1.0f - o);
            case BlendMode::Overlay: return b < 0.5f ? (2.0f * b * o) : (1.0f - 2.0f * (1.0f - b) * (1.0f - o));
            case BlendMode::SoftLight: return (1.0f - 2.0f * o) * b * b + 2.0f * o * b;
            case BlendMode::HardLight: return o < 0.5f ? (2.0f * b * o) : (1.0f - 2.0f * (1.0f - b) * (1.0f - o));
            case BlendMode::Darken: return std::min(b, o);
            case BlendMode::Lighten: return std::max(b, o);
            case BlendMode::ColorDodge: return (o >= 0.999f) ? 1.0f : clampf(b / (1.0f - o));
            case BlendMode::ColorBurn: return (o <= 0.001f) ? 0.0f : clampf(1.0f - (1.0f - b) / o);
            case BlendMode::LinearBurn: return clampf(b + o - 1.0f);
            case BlendMode::Difference: return std::fabs(b - o);
            case BlendMode::Exclusion: return b + o - 2.0f * b * o;
            case BlendMode::Add: return clampf(b + o);
        }
        return o;
    };
    return {ch(base.x, over.x), ch(base.y, over.y), ch(base.z, over.z)};
}

} // namespace detail

// Composite top layer over base with opacity & any of the 14 MixMode blend modes
inline void compositeLayer(ImageBuffer& base, const ImageBuffer& top, BlendMode mode, float opacity) {
    if (base.empty() || top.empty() || opacity <= 0.001f) return;
    int w = base.width;
    int h = base.height;
    for (int y = 0; y < h; ++y) {
        float v = static_cast<float>(y) / static_cast<float>(std::max(1, h - 1));
        for (int x = 0; x < w; ++x) {
            float u = static_cast<float>(x) / static_cast<float>(std::max(1, w - 1));
            Vec4 bp = base.getPixel(x, y);
            Vec4 tp = (top.width == w && top.height == h) ? top.getPixel(x, y) : top.sampleBilinear(u, v);
            float effA = clampf(tp.a * opacity);
            if (effA <= 0.0001f) continue;
            Vec3 blended = detail::blendChannel({bp.r, bp.g, bp.b}, {tp.r, tp.g, tp.b}, mode);
            Vec3 out = lerp3({bp.r, bp.g, bp.b}, blended, effA);
            base.setPixel(x, y, {out.x, out.y, out.z, 1.0f});
        }
    }
}

// Transition blend between Frame A and Frame B at progress t in [0, 1]
inline void applyTransition(const ImageBuffer& a, const ImageBuffer& b, ImageBuffer& out, TransitionType type, float t) {
    t = clampf(t, 0.0f, 1.0f);
    int w = a.width;
    int h = a.height;
    out.resize(w, h);
    for (int y = 0; y < h; ++y) {
        float v = static_cast<float>(y) / static_cast<float>(std::max(1, h - 1));
        for (int x = 0; x < w; ++x) {
            float u = static_cast<float>(x) / static_cast<float>(std::max(1, w - 1));
            Vec4 pa = a.getPixel(x, y);
            Vec4 pb = (b.width == w && b.height == h) ? b.getPixel(x, y) : b.sampleBilinear(u, v);
            Vec4 res = pa;
            switch (type) {
                case TransitionType::None:
                    res = (t < 0.5f) ? pa : pb;
                    break;
                case TransitionType::CrossDissolve:
                    res = {lerpf(pa.r, pb.r, t), lerpf(pa.g, pb.g, t), lerpf(pa.b, pb.b, t), 1.0f};
                    break;
                case TransitionType::DipToBlack: {
                    float f = (t < 0.5f) ? (1.0f - t * 2.0f) : ((t - 0.5f) * 2.0f);
                    Vec4 src = (t < 0.5f) ? pa : pb;
                    res = {src.r * f, src.g * f, src.b * f, 1.0f};
                    break;
                }
                case TransitionType::DipToWhite: {
                    float f = (t < 0.5f) ? (t * 2.0f) : (1.0f - (t - 0.5f) * 2.0f);
                    Vec4 src = (t < 0.5f) ? pa : pb;
                    res = {lerpf(src.r, 1.0f, f), lerpf(src.g, 1.0f, f), lerpf(src.b, 1.0f, f), 1.0f};
                    break;
                }
                case TransitionType::WipeLeft: {
                    float m = smoothstepf(t - 0.03f, t + 0.03f, u);
                    res = {lerpf(pb.r, pa.r, m), lerpf(pb.g, pa.g, m), lerpf(pb.b, pa.b, m), 1.0f};
                    break;
                }
                case TransitionType::WipeRight: {
                    float m = smoothstepf(1.0f - t - 0.03f, 1.0f - t + 0.03f, u);
                    res = {lerpf(pa.r, pb.r, m), lerpf(pa.g, pb.g, m), lerpf(pa.b, pb.b, m), 1.0f};
                    break;
                }
                case TransitionType::IrisCircle: {
                    float d = std::hypot((u - 0.5f) * (static_cast<float>(w) / std::max(1, h)), v - 0.5f);
                    float rad = t * 1.15f;
                    float m = smoothstepf(rad - 0.04f, rad + 0.04f, d);
                    res = {lerpf(pb.r, pa.r, m), lerpf(pb.g, pa.g, m), lerpf(pb.b, pa.b, m), 1.0f};
                    break;
                }
                case TransitionType::ZoomPunch: {
                    float scale = (t < 0.5f) ? (1.0f - t * 0.65f) : (0.675f + (t - 0.5f) * 0.65f);
                    float su = (u - 0.5f) * scale + 0.5f;
                    float sv = (v - 0.5f) * scale + 0.5f;
                    Vec4 za = a.sampleBilinear(su, sv);
                    Vec4 zb = b.sampleBilinear(su, sv);
                    res = {lerpf(za.r, zb.r, t), lerpf(za.g, zb.g, t), lerpf(za.b, zb.b, t), 1.0f};
                    break;
                }
                case TransitionType::GlitchCut: {
                    float band = std::floor(v * 22.0f);
                    float hsh = fractf(std::sin(band * 91.7f + std::floor(t * 24.0f) * 13.3f) * 43758.5f);
                    float shift = (hsh - 0.5f) * 0.14f * std::sin(t * 3.14159f);
                    Vec4 src = (hsh < t) ? b.sampleBilinear(u + shift, v) : a.sampleBilinear(u + shift, v);
                    res = {src.r, (hsh < t ? b : a).sampleBilinear(u, v).g, (hsh < t ? b : a).sampleBilinear(u - shift, v).b, 1.0f};
                    break;
                }
            }
            out.setPixel(x, y, res);
        }
    }
}

// Fast separable box blur helper for Glow/Splendor, Halation, SkinSmooth, Clarity, Tilt-Shift
inline void fastBoxBlur(const ImageBuffer& src, ImageBuffer& dst, int radius) {
    if (radius <= 0) { dst = src; return; }
    int w = src.width, h = src.height;
    ImageBuffer tmp(w, h);
    dst.resize(w, h);
    float inv = 1.0f / static_cast<float>(radius * 2 + 1);

    // Horizontal pass
    for (int y = 0; y < h; ++y) {
        float sr = 0, sg = 0, sb = 0;
        for (int dx = -radius; dx <= radius; ++dx) {
            Vec4 p = src.getPixel(dx, y);
            sr += p.r; sg += p.g; sb += p.b;
        }
        for (int x = 0; x < w; ++x) {
            tmp.setPixel(x, y, {sr * inv, sg * inv, sb * inv, 1.0f});
            Vec4 pSub = src.getPixel(x - radius, y);
            Vec4 pAdd = src.getPixel(x + radius + 1, y);
            sr += pAdd.r - pSub.r;
            sg += pAdd.g - pSub.g;
            sb += pAdd.b - pSub.b;
        }
    }
    // Vertical pass
    for (int x = 0; x < w; ++x) {
        float sr = 0, sg = 0, sb = 0;
        for (int dy = -radius; dy <= radius; ++dy) {
            Vec4 p = tmp.getPixel(x, dy);
            sr += p.r; sg += p.g; sb += p.b;
        }
        for (int y = 0; y < h; ++y) {
            dst.setPixel(x, y, {sr * inv, sg * inv, sb * inv, 1.0f});
            Vec4 pSub = tmp.getPixel(x, y - radius);
            Vec4 pAdd = tmp.getPixel(x, y + radius + 1);
            sr += pAdd.r - pSub.r;
            sg += pAdd.g - pSub.g;
            sb += pAdd.b - pSub.b;
        }
    }
}

// Master Full Effect Pipeline (runs every repo shader + all new effects in real-time)
inline void applyEffectStack(const ImageBuffer& input, ImageBuffer& output, const EffectStack& fx, float timeSec = 0.0f) {
    if (input.empty()) return;
    const int w = input.width;
    const int h = input.height;

    // Precompute Curves LUTs if enabled
    std::array<float, 256> lutY{}, lutR{}, lutG{}, lutB{};
    if (fx.curves.enabled) {
        lutY = detail::buildCurveLut(fx.curves.luma);
        lutR = detail::buildCurveLut(fx.curves.red);
        lutG = detail::buildCurveLut(fx.curves.green);
        lutB = detail::buildCurveLut(fx.curves.blue);
    }

    // Pass 1: Spatial UV warping effects (Pixelate, Mirror, Chromatic Aberration, VHS, Glitch, Radial Blur)
    ImageBuffer stage1(w, h);
    const bool hasSpatial = (fx.pixelate > 0.001f || fx.mirrorKaleido > 0.001f ||
                             fx.chromaticAberration > 0.001f || fx.vhsRetro > 0.001f ||
                             fx.digitalGlitch > 0.001f || fx.radialBlur > 0.001f);

    if (!hasSpatial) {
        stage1 = input;
    } else {
        for (int y = 0; y < h; ++y) {
            float v = static_cast<float>(y) / static_cast<float>(std::max(1, h - 1));
            // Glitch horizontal slice jitter
            float glitchOffset = 0.0f;
            if (fx.digitalGlitch > 0.001f) {
                float slice = std::floor(v * (12.0f + fx.digitalGlitch * 24.0f));
                float rHash = fractf(std::sin(slice * 127.1f + std::floor(timeSec * 14.0f) * 311.7f) * 43758.5453f);
                if (rHash > 1.0f - fx.digitalGlitch * 0.45f) {
                    glitchOffset = (rHash - 0.5f) * 0.14f * fx.digitalGlitch;
                }
            }
            // VHS horizontal tracking wobble
            float vhsWobble = 0.0f;
            if (fx.vhsRetro > 0.001f) {
                float tracking = std::sin(v * 28.0f + timeSec * 11.0f) * 0.0035f * fx.vhsRetro;
                float bandWave = std::exp(-std::fabs(v - fractf(timeSec * 0.35f)) * 24.0f) * 0.018f * fx.vhsRetro;
                vhsWobble = tracking + bandWave;
            }

            for (int x = 0; x < w; ++x) {
                float u = static_cast<float>(x) / static_cast<float>(std::max(1, w - 1));
                float su = u + glitchOffset + vhsWobble;
                float sv = v;

                // Mirror / Kaleidoscope
                if (fx.mirrorKaleido > 0.001f) {
                    float mu = (su > 0.5f) ? (1.0f - su) : su;
                    float mv = (fx.mirrorKaleido > 0.5f && sv > 0.5f) ? (1.0f - sv) : sv;
                    su = lerpf(su, mu, clampf(fx.mirrorKaleido * 2.0f));
                    sv = lerpf(sv, mv, clampf((fx.mirrorKaleido - 0.5f) * 2.0f));
                }

                // Mosaic Pixelate
                if (fx.pixelate > 0.001f) {
                    float cells = lerpf(240.0f, 24.0f, fx.pixelate);
                    su = (std::floor(su * cells) + 0.5f) / cells;
                    sv = (std::floor(sv * cells) + 0.5f) / cells;
                }

                Vec4 px;
                if (fx.radialBlur > 0.001f) {
                    float dx = (su - 0.5f) * 0.06f * fx.radialBlur;
                    float dy = (sv - 0.5f) * 0.06f * fx.radialBlur;
                    float rr = 0, gg = 0, bb = 0, aa = 0;
                    constexpr int kSamples = 7;
                    for (int s = 0; s < kSamples; ++s) {
                        float k = static_cast<float>(s) / (kSamples - 1);
                        Vec4 sp = input.sampleBilinear(su - dx * k, sv - dy * k);
                        rr += sp.r; gg += sp.g; bb += sp.b; aa += sp.a;
                    }
                    px = {rr / kSamples, gg / kSamples, bb / kSamples, aa / kSamples};
                } else {
                    px = input.sampleBilinear(su, sv);
                }

                // Chromatic Aberration + Glitch RGB channel tear
                float caAmt = fx.chromaticAberration * 0.014f + fx.digitalGlitch * 0.010f + fx.vhsRetro * 0.006f;
                if (caAmt > 0.0005f) {
                    float radial = std::hypot(u - 0.5f, v - 0.5f) + 0.35f;
                    float shift = caAmt * radial;
                    px.r = input.sampleBilinear(su + shift, sv).r;
                    px.b = input.sampleBilinear(su - shift, sv).b;
                }

                // VHS CRT scanlines & phosphor tint
                if (fx.vhsRetro > 0.001f) {
                    float scan = 1.0f - (0.28f * fx.vhsRetro) * (0.5f + 0.5f * std::sin(static_cast<float>(y) * 3.14159f));
                    px.r *= scan;
                    px.g *= scan * (1.0f - 0.04f * fx.vhsRetro);
                    px.b *= scan * (1.0f + 0.05f * fx.vhsRetro);
                }

                stage1.setPixel(x, y, px);
            }
        }
    }

    // Pass 2: Precompute blurred buffer if Clarity, Glow/Splendor, Halation, SkinSmooth, or TiltShift is active
    ImageBuffer blurred;
    const bool needBlur = (fx.glowSplendor > 0.001f || fx.halation > 0.001f ||
                           fx.clarity > 0.001f || fx.skinSmooth > 0.001f || fx.tiltShift > 0.001f);
    if (needBlur) {
        int radius = std::max(2, std::min(14, w / 80));
        fastBoxBlur(stage1, blurred, radius);
    }

    // Pass 3: Per-pixel Repo Shaders (AdjustColor, Curves, PrimaryWheel, LogWheel, HSL, Chroma2, Sharpen, Dehaze, Vignette, Particle, Letterbox)
    output.resize(w, h);
    const float expMult = std::pow(2.0f, fx.exposure);
    const float satParam = 1.0f + fx.saturation;
    const float hiParam = std::pow(2.0f, -fx.highlights * 0.85f);
    const float shParam = std::pow(2.0f, -fx.shadows * 0.85f);
    const float contrastParam = 1.0f + fx.contrast * 0.85f;

    // 8-band HSL centers (degrees): Red, Orange, Yellow, Green, Cyan, Blue, Purple, Magenta
    static constexpr float kBandCenters[8] = {0.0f, 30.0f, 60.0f, 120.0f, 180.0f, 240.0f, 280.0f, 320.0f};

    for (int y = 0; y < h; ++y) {
        float v = static_cast<float>(y) / static_cast<float>(std::max(1, h - 1));

        // Cinematic Letterbox bars (check early for crisp black cinema framing)
        if (fx.letterbox > 0.001f) {
            float barH = 0.135f * fx.letterbox;
            if (v < barH || v > 1.0f - barH) {
                for (int x = 0; x < w; ++x) output.setPixel(x, y, {0, 0, 0, 1});
                continue;
            }
        }

        for (int x = 0; x < w; ++x) {
            float u = static_cast<float>(x) / static_cast<float>(std::max(1, w - 1));
            Vec4 px = stage1.getPixel(x, y);
            Vec3 col{px.r, px.g, px.b};
            float alpha = px.a;

            // A. Chroma Key (Resources/Chroma2/chromakey.frag + green spill suppression)
            if (fx.chromaKey.enabled) {
                Vec3 keyCol{fx.chromaKey.keyR, fx.chromaKey.keyG, fx.chromaKey.keyB};
                alpha *= detail::doChromaKeyExact(col, keyCol, fx.chromaKey.intensity, fx.chromaKey.shadow);
                // Spill suppression (removes green/blue bounce halo from subject edges)
                if (fx.chromaKey.spillSuppress > 0.001f) {
                    if (keyCol.y >= keyCol.x && keyCol.y >= keyCol.z) {
                        float maxRB = std::max(col.x, col.z);
                        if (col.y > maxRB) {
                            col.y = lerpf(col.y, maxRB, fx.chromaKey.spillSuppress);
                        }
                    } else if (keyCol.z >= keyCol.x && keyCol.z >= keyCol.y) {
                        float maxRG = std::max(col.x, col.y);
                        if (col.z > maxRG) {
                            col.z = lerpf(col.z, maxRG, fx.chromaKey.spillSuppress);
                        }
                    }
                }
            }

            // B. Exposure & Backlight Recovery
            if (std::fabs(fx.exposure) > 0.001f) {
                col = col * expMult;
            }
            if (fx.backlight > 0.001f) {
                float luma = dot3(col, detail::kSatLuma);
                float lift = (1.0f - smoothstepf(0.0f, 0.55f, luma)) * fx.backlight * 0.45f;
                col = col + Vec3(lift);
            }

            // C. AdjustColor: Brightness (colorAdjust.frag exact power curve)
            if (std::fabs(fx.brightness) > 0.001f) {
                if (fx.brightness > 0.0f) {
                    float p = 1.0f + fx.brightness * 2.2f;
                    col.x = 1.0f - std::pow(clampf(1.0f - col.x), p);
                    col.y = 1.0f - std::pow(clampf(1.0f - col.y), p);
                    col.z = 1.0f - std::pow(clampf(1.0f - col.z), p);
                } else {
                    float p = 1.0f / (1.0f - fx.brightness * 1.8f);
                    col.x = 1.0f - std::pow(clampf(1.0f - col.x), p);
                    col.y = 1.0f - std::pow(clampf(1.0f - col.y), p);
                    col.z = 1.0f - std::pow(clampf(1.0f - col.z), p);
                }
            }

            // D. AdjustColor: Highlights & Shadows (exact colorAdjust.frag formulas)
            if (std::fabs(fx.highlights) > 0.001f) {
                col.x = detail::adjustHighlight(col.x, hiParam);
                col.y = detail::adjustHighlight(col.y, hiParam);
                col.z = detail::adjustHighlight(col.z, hiParam);
            }
            if (std::fabs(fx.shadows) > 0.001f) {
                col.x = detail::adjustShadow(col.x, shParam);
                col.y = detail::adjustShadow(col.y, shParam);
                col.z = detail::adjustShadow(col.z, shParam);
            }

            // E. AdjustColor: Contrast (linear below 1, sigmoid S-curve above 1)
            if (std::fabs(fx.contrast) > 0.001f) {
                if (contrastParam <= 1.0f) {
                    col.x = contrastParam * (col.x - 0.5f) + 0.5f;
                    col.y = contrastParam * (col.y - 0.5f) + 0.5f;
                    col.z = contrastParam * (col.z - 0.5f) + 0.5f;
                } else {
                    float k = 4.0f + fx.contrast * 4.5f;
                    float lo = detail::contrastSigmoid(0.0f, k, 0.5f);
                    float hi = detail::contrastSigmoid(1.0f, k, 0.5f);
                    float invSpan = 1.0f / std::max(1e-4f, hi - lo);
                    col.x = (detail::contrastSigmoid(clampf(col.x), k, 0.5f) - lo) * invSpan;
                    col.y = (detail::contrastSigmoid(clampf(col.y), k, 0.5f) - lo) * invSpan;
                    col.z = (detail::contrastSigmoid(clampf(col.z), k, 0.5f) - lo) * invSpan;
                }
            }

            // F. AdjustColor: Fade (exact film matte lift)
            if (fx.fade > 0.001f) {
                col.x = detail::adjustFade(clampf(col.x), fx.fade * 0.55f);
                col.y = detail::adjustFade(clampf(col.y), fx.fade * 0.55f);
                col.z = detail::adjustFade(clampf(col.z), fx.fade * 0.55f);
            }

            // G. AdjustColor: Saturation & B&W
            if (std::fabs(fx.saturation) > 0.001f) {
                float lum = dot3(col, detail::kSatLuma);
                col = lerp3(Vec3(lum), col, satParam);
            }
            if (fx.blackWhite > 0.001f) {
                float bw = clampf(0.28f * col.x + 0.62f * col.y + 0.10f * col.z);
                col = lerp3(col, Vec3(bw), fx.blackWhite);
            }

            // H. AdjustColor: Temperature & Tint
            if (std::fabs(fx.temperature) > 0.001f || std::fabs(fx.tint) > 0.001f) {
                col.x += fx.temperature * 0.14f + fx.tint * 0.06f;
                col.y -= fx.tint * 0.09f;
                col.z -= fx.temperature * 0.14f + fx.tint * 0.05f;
            }

            // I. Light Sensation (luminous highlight airiness)
            if (std::fabs(fx.lightSensation) > 0.001f) {
                float lum = dot3(col, detail::kSatLuma);
                float mask = smoothstepf(0.35f, 0.95f, lum);
                col = col + Vec3(mask * fx.lightSensation * 0.16f);
            }

            // J. Atmospheric Dehaze (AmazingFeature_dehazing dark-channel contrast restoration)
            if (fx.dehaze > 0.001f) {
                float minC = std::min({col.x, col.y, col.z});
                float haze = minC * fx.dehaze * 0.42f;
                float denom = std::max(0.25f, 1.0f - fx.dehaze * 0.35f);
                col.x = (col.x - haze) / denom;
                col.y = (col.y - haze) / denom;
                col.z = (col.z - haze) / denom;
            }

            // K. Primary Color Wheels (AmazingFeature_primaryWheel)
            if (fx.primaryWheel.enabled && fx.primaryWheel.intensity > 0.001f) {
                const auto& pw = fx.primaryWheel;
                Vec3 graded{
                    detail::processPrimaryWheelChannel(col.x, pw.liftR, pw.gammaR, pw.gainR, pw.offsetR),
                    detail::processPrimaryWheelChannel(col.y, pw.liftG, pw.gammaG, pw.gainG, pw.offsetG),
                    detail::processPrimaryWheelChannel(col.z, pw.liftB, pw.gammaB, pw.gainB, pw.offsetB)
                };
                col = lerp3(col, graded, pw.intensity);
            }

            // L. Log Color Wheels (AmazingFeature_logWheel)
            if (fx.logWheel.enabled && fx.logWheel.intensity > 0.001f) {
                const auto& lw = fx.logWheel;
                float lum = dot3(col, detail::kSatLuma);
                float wSh = 1.0f - smoothstepf(0.05f, 0.45f, lum);
                float wHi = smoothstepf(0.55f, 0.95f, lum);
                float wMid = clampf(1.0f - wSh - wHi);
                Vec3 delta{
                    lw.shadowR * wSh + lw.midtoneR * wMid + lw.highlightR * wHi,
                    lw.shadowG * wSh + lw.midtoneG * wMid + lw.highlightG * wHi,
                    lw.shadowB * wSh + lw.midtoneB * wMid + lw.highlightB * wHi
                };
                col = col + delta * (0.35f * lw.intensity);
            }

            // M. Curves 256-LUT (AmazingFeature_curves)
            if (fx.curves.enabled) {
                int ir = static_cast<int>(clampf(col.x) * 255.0f + 0.5f);
                int ig = static_cast<int>(clampf(col.y) * 255.0f + 0.5f);
                int ib = static_cast<int>(clampf(col.z) * 255.0f + 0.5f);
                col.x = lutR[ir];
                col.y = lutG[ig];
                col.z = lutB[ib];
                col.x = lutY[static_cast<int>(clampf(col.x) * 255.0f + 0.5f)];
                col.y = lutY[static_cast<int>(clampf(col.y) * 255.0f + 0.5f)];
                col.z = lutY[static_cast<int>(clampf(col.z) * 255.0f + 0.5f)];
            }

            // N. 8-Band Selective HSL (AmazingFeature_hsl)
            if (fx.hslEnabled) {
                Vec3 hsl = detail::rgb2hsl({clampf(col.x), clampf(col.y), clampf(col.z)});
                float dH = 0.0f, dS = 0.0f, dL = 0.0f;
                for (int b = 0; b < 8; ++b) {
                    const auto& band = fx.hslBands[b];
                    if (std::fabs(band.hue) < 1e-4f && std::fabs(band.saturation) < 1e-4f && std::fabs(band.luminance) < 1e-4f)
                        continue;
                    float dist = std::fabs(hsl.x - kBandCenters[b]);
                    dist = std::min(dist, 360.0f - dist);
                    float wBand = std::max(0.0f, 1.0f - dist / 45.0f);
                    wBand = wBand * wBand * (3.0f - 2.0f * wBand);
                    dH += band.hue * 35.0f * wBand;
                    dS += band.saturation * 0.55f * wBand;
                    dL += band.luminance * 0.35f * wBand;
                }
                hsl.x = std::fmod(hsl.x + dH + 360.0f, 360.0f);
                hsl.y = clampf(hsl.y * (1.0f + dS));
                hsl.z = clampf(hsl.z + dL * hsl.y);
                col = detail::hsl2rgb(hsl);
            }

            // O. Duotone Split-Tone (Cinema Teal-Shadow / Amber-Highlight)
            if (fx.duotone > 0.001f) {
                float lum = dot3(col, detail::kSatLuma);
                Vec3 teal{0.05f, 0.28f, 0.38f};
                Vec3 amber{0.98f, 0.64f, 0.26f};
                Vec3 duo = lerp3(teal, amber, smoothstepf(0.10f, 0.90f, lum));
                col = lerp3(col, duo, fx.duotone * 0.75f);
            }

            // P. Blur-based effects (Clarity, SkinSmooth/Desharpe, Glow/Splendor, Halation, Tilt-Shift)
            if (needBlur) {
                Vec4 bp = blurred.getPixel(x, y);
                Vec3 bcol{bp.r, bp.g, bp.b};
                // Clarity (AmazingFeature_clear local contrast enhancement)
                if (fx.clarity > 0.001f) {
                    Vec3 detailVec = col - bcol;
                    float lum = dot3(col, detail::kSatLuma);
                    float midMask = 4.0f * lum * (1.0f - lum);
                    col = col + detailVec * (fx.clarity * 1.15f * midMask);
                }
                // Skin Smooth / Surface Blur (AmazingFeature_desharpe edge-preserving)
                if (fx.skinSmooth > 0.001f) {
                    float edge = std::fabs(col.x - bcol.x) + std::fabs(col.y - bcol.y) + std::fabs(col.z - bcol.z);
                    float smoothW = (1.0f - smoothstepf(0.08f, 0.35f, edge)) * fx.skinSmooth;
                    col = lerp3(col, bcol, smoothW);
                }
                // Glow / Splendor (AmazingFeature_splendor highlight bloom)
                if (fx.glowSplendor > 0.001f) {
                    float blum = dot3(bcol, detail::kSatLuma);
                    float bloomW = smoothstepf(0.35f, 0.95f, blum) * fx.glowSplendor * 0.65f;
                    col.x = 1.0f - (1.0f - clampf(col.x)) * (1.0f - clampf(bcol.x * bloomW));
                    col.y = 1.0f - (1.0f - clampf(col.y)) * (1.0f - clampf(bcol.y * bloomW));
                    col.z = 1.0f - (1.0f - clampf(col.z)) * (1.0f - clampf(bcol.z * bloomW));
                }
                // 35mm Cinema Halation (warm red-orange glow around bright highlights)
                if (fx.halation > 0.001f) {
                    float blum = dot3(bcol, detail::kSatLuma);
                    float hal = smoothstepf(0.58f, 1.0f, blum) * fx.halation;
                    col.x += hal * 0.42f;
                    col.y += hal * 0.14f;
                    col.z += hal * 0.03f;
                }
                // Tilt-Shift Miniature Blur (sharp center horizon band, soft top & bottom)
                if (fx.tiltShift > 0.001f) {
                    float focusDist = std::fabs(v - 0.5f);
                    float blurAmt = smoothstepf(0.14f, 0.42f, focusDist) * fx.tiltShift;
                    col = lerp3(col, bcol, blurAmt);
                }
            }

            // Q. Directional YCbCr Sharpen (AmazingFeature_sharpen/xshader)
            if (fx.sharpen > 0.001f) {
                auto lumaAt = [&](int ox, int oy) {
                    Vec4 q = stage1.getPixel(x + ox, y + oy);
                    return 0.299f * q.r + 0.587f * q.g + 0.114f * q.b;
                };
                float c0 = lumaAt(0, 0);
                float lap = 4.0f * c0 - lumaAt(-1, 0) - lumaAt(1, 0) - lumaAt(0, -1) - lumaAt(0, 1);
                float boost = clampf(lap * fx.sharpen * 0.85f, -0.25f, 0.25f);
                col = col + Vec3(boost);
            }

            // R. Vignetting (AmazingFeature_vignetting/xshader, sqrt_2 = 1.415)
            if (fx.vignette > 0.001f) {
                float vx = 2.0f * u - 1.0f;
                float vy = 2.0f * v - 1.0f;
                float l = std::hypot(vx, vy);
                float cAlpha = smoothstepf(lerpf(1.0f, 0.25f, fx.vignette) * 1.415f,
                                           lerpf(1.45f, 0.92f, fx.vignette) * 1.415f, l);
                col = col * (1.0f - cAlpha * fx.vignette * 0.88f);
            }

            // S. Film Grain / Particle Noise (AmazingFeature_particle/xshader/noise.frag)
            if (fx.filmGrain > 0.001f) {
                float gNoise = detail::particleGrainHash(u, v, fractf(timeSec * 24.0f * 0.013f) + 0.17f, fx.filmGrain);
                col = col + Vec3(gNoise);
            }

            output.setPixel(x, y, {clampf(col.x), clampf(col.y), clampf(col.z), clampf(alpha)});
        }
    }
}

} // namespace nav
