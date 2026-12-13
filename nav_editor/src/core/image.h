#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace nav {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    constexpr Vec3() = default;
    constexpr Vec3(float v) : x(v), y(v), z(v) {}
    constexpr Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(const Vec3& o) const { return {x * o.x, y * o.y, z * o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
};

struct Vec4 {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 1.0f;
};

inline float clampf(float v, float lo = 0.0f, float hi = 1.0f) {
    return v < lo ? lo : (v > hi ? hi : v);
}

inline float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

inline Vec3 lerp3(const Vec3& a, const Vec3& b, float t) {
    return {lerpf(a.x, b.x, t), lerpf(a.y, b.y, t), lerpf(a.z, b.z, t)};
}

inline float smoothstepf(float edge0, float edge1, float x) {
    if (std::fabs(edge1 - edge0) < 1e-6f) return x < edge0 ? 0.0f : 1.0f;
    float t = clampf((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

inline float dot3(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline float fractf(float x) {
    return x - std::floor(x);
}

inline uint8_t f2u8(float v) {
    float c = clampf(v, 0.0f, 1.0f) * 255.0f + 0.5f;
    return static_cast<uint8_t>(c > 255.0f ? 255.0f : (c < 0.0f ? 0.0f : c));
}

// High-precision RGBA image buffer (stored as interleaved uint8 RGBA for speed & Win32 DIB interoperability)
struct ImageBuffer {
    int width = 0;
    int height = 0;
    std::vector<uint8_t> data; // RGBA8

    ImageBuffer() = default;
    ImageBuffer(int w, int h) { resize(w, h); }

    void resize(int w, int h) {
        width = w;
        height = h;
        data.assign(static_cast<size_t>(w) * static_cast<size_t>(h) * 4u, 0);
    }

    bool empty() const { return width <= 0 || height <= 0 || data.empty(); }

    inline Vec4 getPixel(int x, int y) const {
        x = std::max(0, std::min(width - 1, x));
        y = std::max(0, std::min(height - 1, y));
        size_t idx = (static_cast<size_t>(y) * width + x) * 4u;
        constexpr float inv = 1.0f / 255.0f;
        return {data[idx] * inv, data[idx + 1] * inv, data[idx + 2] * inv, data[idx + 3] * inv};
    }

    inline Vec4 sampleBilinear(float u, float v) const {
        float fx = clampf(u, 0.0f, 1.0f) * (width - 1);
        float fy = clampf(v, 0.0f, 1.0f) * (height - 1);
        int x0 = static_cast<int>(std::floor(fx));
        int y0 = static_cast<int>(std::floor(fy));
        int x1 = std::min(width - 1, x0 + 1);
        int y1 = std::min(height - 1, y0 + 1);
        float tx = fx - x0;
        float ty = fy - y0;
        Vec4 c00 = getPixel(x0, y0);
        Vec4 c10 = getPixel(x1, y0);
        Vec4 c01 = getPixel(x0, y1);
        Vec4 c11 = getPixel(x1, y1);
        auto bilerp = [&](float a00, float a10, float a01, float a11) {
            return lerpf(lerpf(a00, a10, tx), lerpf(a01, a11, tx), ty);
        };
        return {
            bilerp(c00.r, c10.r, c01.r, c11.r),
            bilerp(c00.g, c10.g, c01.g, c11.g),
            bilerp(c00.b, c10.b, c01.b, c11.b),
            bilerp(c00.a, c10.a, c01.a, c11.a)
        };
    }

    inline void setPixel(int x, int y, const Vec4& c) {
        if (x < 0 || y < 0 || x >= width || y >= height) return;
        size_t idx = (static_cast<size_t>(y) * width + x) * 4u;
        data[idx] = f2u8(c.r);
        data[idx + 1] = f2u8(c.g);
        data[idx + 2] = f2u8(c.b);
        data[idx + 3] = f2u8(c.a);
    }

    bool savePPM(const std::string& path) const {
        if (empty()) return false;
        std::ofstream out(path, std::ios::binary);
        if (!out) return false;
        out << "P6\n" << width << " " << height << "\n255\n";
        std::vector<uint8_t> row(static_cast<size_t>(width) * 3u);
        for (int y = 0; y < height; ++y) {
            const uint8_t* src = &data[static_cast<size_t>(y) * width * 4u];
            for (int x = 0; x < width; ++x) {
                row[x * 3 + 0] = src[x * 4 + 0];
                row[x * 3 + 1] = src[x * 4 + 1];
                row[x * 3 + 2] = src[x * 4 + 2];
            }
            out.write(reinterpret_cast<const char*>(row.data()), static_cast<std::streamsize>(row.size()));
        }
        return out.good();
    }

    bool saveBMP(const std::string& path) const {
        if (empty()) return false;
        std::ofstream out(path, std::ios::binary);
        if (!out) return false;
        int rowStride = (width * 3 + 3) & ~3;
        uint32_t pixelBytes = static_cast<uint32_t>(rowStride) * static_cast<uint32_t>(height);
        uint32_t fileSize = 54 + pixelBytes;
        uint8_t header[54] = {0};
        header[0] = 'B'; header[1] = 'M';
        std::memcpy(&header[2], &fileSize, 4);
        uint32_t offset = 54;
        std::memcpy(&header[10], &offset, 4);
        uint32_t dibSize = 40;
        std::memcpy(&header[14], &dibSize, 4);
        int32_t w32 = width;
        int32_t h32 = height;
        std::memcpy(&header[18], &w32, 4);
        std::memcpy(&header[22], &h32, 4);
        uint16_t planes = 1;
        uint16_t bpp = 24;
        std::memcpy(&header[26], &planes, 2);
        std::memcpy(&header[28], &bpp, 2);
        std::memcpy(&header[34], &pixelBytes, 4);
        out.write(reinterpret_cast<const char*>(header), 54);
        std::vector<uint8_t> row(static_cast<size_t>(rowStride), 0);
        for (int y = height - 1; y >= 0; --y) {
            const uint8_t* src = &data[static_cast<size_t>(y) * width * 4u];
            for (int x = 0; x < width; ++x) {
                row[x * 3 + 0] = src[x * 4 + 2]; // B
                row[x * 3 + 1] = src[x * 4 + 1]; // G
                row[x * 3 + 2] = src[x * 4 + 0]; // R
            }
            out.write(reinterpret_cast<const char*>(row.data()), rowStride);
        }
        return out.good();
    }

    bool loadBMP(const std::string& path) {
        std::ifstream in(path, std::ios::binary);
        if (!in) return false;
        uint8_t header[54];
        if (!in.read(reinterpret_cast<char*>(header), 54)) return false;
        if (header[0] != 'B' || header[1] != 'M') return false;
        uint32_t offset = 0;
        int32_t w = 0, h = 0;
        uint16_t bpp = 0;
        std::memcpy(&offset, &header[10], 4);
        std::memcpy(&w, &header[18], 4);
        std::memcpy(&h, &header[22], 4);
        std::memcpy(&bpp, &header[28], 2);
        bool topDown = h < 0;
        if (h < 0) h = -h;
        if (w <= 0 || h <= 0 || w > 8192 || h > 8192 || (bpp != 24 && bpp != 32)) return false;
        resize(w, h);
        in.seekg(offset, std::ios::beg);
        int bytesPerPx = bpp / 8;
        int rowStride = ((w * bytesPerPx) + 3) & ~3;
        std::vector<uint8_t> row(static_cast<size_t>(rowStride));
        for (int i = 0; i < h; ++i) {
            int y = topDown ? i : (h - 1 - i);
            if (!in.read(reinterpret_cast<char*>(row.data()), rowStride)) return false;
            uint8_t* dst = &data[static_cast<size_t>(y) * w * 4u];
            for (int x = 0; x < w; ++x) {
                dst[x * 4 + 0] = row[x * bytesPerPx + 2];
                dst[x * 4 + 1] = row[x * bytesPerPx + 1];
                dst[x * 4 + 2] = row[x * bytesPerPx + 0];
                dst[x * 4 + 3] = (bytesPerPx == 4) ? row[x * 4 + 3] : 255;
            }
        }
        return true;
    }
};

// Procedural studio test clip generator (animated high-detail scenes for instant editing & verification)
enum class StudioClipKind {
    CinematicSunset = 0,
    NeonCyberCity = 1,
    GreenScreenStudio = 2,
    ColorGradingChart = 3
};

inline void generateStudioFrame(ImageBuffer& buf, StudioClipKind kind, float timeSec) {
    int w = buf.width;
    int h = buf.height;
    if (w <= 0 || h <= 0) return;

    for (int y = 0; y < h; ++y) {
        float v = static_cast<float>(y) / static_cast<float>(std::max(1, h - 1));
        for (int x = 0; x < w; ++x) {
            float u = static_cast<float>(x) / static_cast<float>(std::max(1, w - 1));
            float r = 0.0f, g = 0.0f, b = 0.0f;

            if (kind == StudioClipKind::CinematicSunset) {
                // Warm golden-hour sky, sun disk, animated ocean reflections, mountain silhouette
                float horizon = 0.56f;
                float sunX = 0.68f + 0.04f * std::sin(timeSec * 0.6f);
                float sunY = 0.42f + 0.02f * std::cos(timeSec * 0.4f);
                float dx = (u - sunX) * (static_cast<float>(w) / static_cast<float>(h));
                float dy = v - sunY;
                float dist = std::sqrt(dx * dx + dy * dy);

                if (v < horizon) {
                    float t = v / horizon;
                    r = lerpf(0.08f, 0.96f, std::pow(t, 1.3f));
                    g = lerpf(0.14f, 0.48f, std::pow(t, 1.6f));
                    b = lerpf(0.32f, 0.24f, t);
                    // Clouds
                    float cloud = 0.5f + 0.5f * std::sin(u * 14.0f + timeSec * 0.7f + std::sin(v * 20.0f) * 1.4f);
                    float cloudMask = smoothstepf(0.15f, 0.48f, v) * (1.0f - smoothstepf(0.42f, 0.56f, v));
                    r = lerpf(r, 0.98f, cloud * cloudMask * 0.22f);
                    g = lerpf(g, 0.66f, cloud * cloudMask * 0.20f);
                    b = lerpf(b, 0.44f, cloud * cloudMask * 0.16f);
                    // Sun glow + disk
                    float glow = std::exp(-dist * 5.2f);
                    float disk = 1.0f - smoothstepf(0.065f, 0.078f, dist);
                    r += glow * 0.75f + disk * 1.2f;
                    g += glow * 0.48f + disk * 1.05f;
                    b += glow * 0.18f + disk * 0.75f;
                    // Mountain range silhouette
                    float mtn = horizon - 0.09f * std::fabs(std::sin(u * 5.5f + 0.8f))
                                        - 0.05f * std::sin(u * 13.0f - 0.5f);
                    if (v > mtn) {
                        float depth = clampf((v - mtn) * 8.0f, 0.0f, 1.0f);
                        r = lerpf(0.16f, 0.07f, depth);
                        g = lerpf(0.12f, 0.08f, depth);
                        b = lerpf(0.22f, 0.14f, depth);
                    }
                } else {
                    float wt = (v - horizon) / (1.0f - horizon);
                    float wave = std::sin(u * 45.0f + timeSec * 3.2f + wt * 28.0f) * 0.012f * (0.2f + wt);
                    r = lerpf(0.24f, 0.04f, std::pow(wt, 0.7f));
                    g = lerpf(0.20f, 0.11f, std::pow(wt, 0.7f));
                    b = lerpf(0.30f, 0.20f, std::pow(wt, 0.6f));
                    // Sun shimmer path on water
                    float shimmer = std::exp(-std::fabs((u + wave) - sunX) * (16.0f - wt * 8.0f));
                    float ripples = 0.55f + 0.45f * std::sin(wt * 90.0f - timeSec * 5.0f + u * 20.0f);
                    r += shimmer * ripples * 0.95f;
                    g += shimmer * ripples * 0.55f;
                    b += shimmer * ripples * 0.22f;
                }
            } else if (kind == StudioClipKind::NeonCyberCity) {
                // Dark rainy cyberpunk skyline + neon signs + animated light grid
                float horizon = 0.62f;
                if (v < horizon) {
                    r = lerpf(0.03f, 0.16f, v / horizon);
                    g = lerpf(0.02f, 0.05f, v / horizon);
                    b = lerpf(0.11f, 0.28f, v / horizon);
                    // Skyline buildings
                    int bldg = static_cast<int>(u * 18.0f);
                    float bh = 0.16f + 0.34f * fractf(std::sin(bldg * 78.233f) * 43758.5453f);
                    if (v > horizon - bh) {
                        r = 0.04f; g = 0.05f; b = 0.09f;
                        // Lit windows
                        float wx = fractf(u * 90.0f);
                        float wy = fractf(v * 60.0f);
                        float hash = fractf(std::sin(std::floor(u * 90.0f) * 12.9898f + std::floor(v * 60.0f) * 78.233f) * 43758.5f);
                        if (wx > 0.25f && wx < 0.75f && wy > 0.25f && wy < 0.75f && hash > 0.62f) {
                            if (hash > 0.84f) { r = 0.05f; g = 0.92f; b = 1.0f; }
                            else if (hash > 0.72f) { r = 1.0f; g = 0.16f; b = 0.62f; }
                            else { r = 1.0f; g = 0.78f; b = 0.25f; }
                        }
                    }
                    // Moving neon orb
                    float orbX = 0.5f + 0.32f * std::cos(timeSec * 1.1f);
                    float orbY = 0.34f + 0.08f * std::sin(timeSec * 1.7f);
                    float od = std::hypot((u - orbX) * 1.6f, v - orbY);
                    float oglow = std::exp(-od * 7.0f);
                    r += oglow * 1.0f;
                    g += oglow * 0.22f;
                    b += oglow * 0.82f;
                } else {
                    // Perspective synthwave wet street grid
                    float z = (v - horizon) / (1.0f - horizon) + 0.04f;
                    float gx = (u - 0.5f) / z;
                    float gz = 1.0f / z + timeSec * 2.4f;
                    float lineX = std::fabs(fractf(gx * 0.5f + 0.5f) - 0.5f);
                    float lineZ = std::fabs(fractf(gz * 0.5f) - 0.5f);
                    float grid = (lineX < 0.03f || lineZ < 0.04f) ? 1.0f : 0.0f;
                    r = 0.04f + grid * 0.05f;
                    g = 0.03f + grid * 0.82f * z;
                    b = 0.09f + grid * 0.98f * z;
                }
            } else if (kind == StudioClipKind::GreenScreenStudio) {
                // True studio chroma green background with animated warm subject silhouette & skin/wardrobe tones
                r = 0.06f + 0.04f * std::sin(u * 3.0f);
                g = 0.74f + 0.05f * std::cos(v * 3.0f);
                b = 0.12f + 0.03f * u;
                float cx = 0.5f + 0.08f * std::sin(timeSec * 1.4f);
                float aspect = static_cast<float>(w) / static_cast<float>(h);
                float headDist = std::hypot((u - cx) * aspect, v - 0.34f);
                float bodyDist = std::hypot((u - cx) * aspect * 0.72f, (v - 0.78f) * 0.75f);
                if (headDist < 0.145f) {
                    // Lit studio skin tone with rim light
                    float shade = clampf(1.0f - headDist / 0.145f, 0.0f, 1.0f);
                    r = 0.82f * (0.65f + 0.35f * shade);
                    g = 0.58f * (0.65f + 0.35f * shade);
                    b = 0.44f * (0.65f + 0.35f * shade);
                } else if (bodyDist < 0.27f && v > 0.45f) {
                    // Royal crimson jacket with specular highlight
                    float fold = 0.5f + 0.5f * std::sin((u - cx) * 28.0f + timeSec);
                    r = 0.72f + 0.18f * fold;
                    g = 0.14f + 0.08f * fold;
                    b = 0.22f + 0.10f * fold;
                }
            } else {
                // SMPTE-inspired pro color grading chart + smooth skin/luma ramps
                if (v < 0.62f) {
                    int bar = std::min(7, static_cast<int>(u * 8.0f));
                    static const float cols[8][3] = {
                        {0.92f, 0.92f, 0.92f}, {0.92f, 0.86f, 0.12f},
                        {0.10f, 0.86f, 0.90f}, {0.14f, 0.82f, 0.24f},
                        {0.86f, 0.16f, 0.84f}, {0.88f, 0.14f, 0.18f},
                        {0.14f, 0.24f, 0.90f}, {0.08f, 0.08f, 0.10f}
                    };
                    r = cols[bar][0]; g = cols[bar][1]; b = cols[bar][2];
                } else if (v < 0.82f) {
                    // Continuous luminance ramp
                    float ramp = clampf(u, 0.0f, 1.0f);
                    r = g = b = ramp;
                } else {
                    // Animated hue sweep
                    float hue = fractf(u + timeSec * 0.12f) * 6.0f;
                    int hi = static_cast<int>(hue) % 6;
                    float f = hue - std::floor(hue);
                    if (hi == 0) { r = 1; g = f; b = 0; }
                    else if (hi == 1) { r = 1 - f; g = 1; b = 0; }
                    else if (hi == 2) { r = 0; g = 1; b = f; }
                    else if (hi == 3) { r = 0; g = 1 - f; b = 1; }
                    else if (hi == 4) { r = f; g = 0; b = 1; }
                    else { r = 1; g = 0; b = 1 - f; }
                }
            }
            buf.setPixel(x, y, {clampf(r), clampf(g), clampf(b), 1.0f});
        }
    }
}

} // namespace nav
