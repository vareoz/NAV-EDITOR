#pragma once

#include "image.h"
#include "timeline.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

namespace nav {

// Zero-dependency Native Windows Uncompressed AVI (BGR24) Writer
// Guarantees playable video export on ANY Windows machine even without FFmpeg installed!
class NativeAviWriter {
public:
    bool open(const std::string& path, int width, int height, int fps) {
        w_ = width;
        h_ = height;
        fps_ = std::max(1, fps);
        frameCount_ = 0;
        stride_ = (w_ * 3 + 3) & ~3;
        frameBytes_ = static_cast<uint32_t>(stride_) * static_cast<uint32_t>(h_);
        out_.open(path, std::ios::binary | std::ios::trunc);
        if (!out_) return false;
        // Reserve space for RIFF/hdrl/movi headers (patched on close)
        std::vector<uint8_t> zeros(224, 0);
        out_.write(reinterpret_cast<const char*>(zeros.data()), static_cast<std::streamsize>(zeros.size()));
        moviDataStart_ = 224;
        return out_.good();
    }

    bool writeFrame(const ImageBuffer& img) {
        if (!out_.is_open() || img.width != w_ || img.height != h_) return false;
        out_.write("00db", 4);
        writeU32(frameBytes_);
        std::vector<uint8_t> row(static_cast<size_t>(stride_), 0);
        for (int y = h_ - 1; y >= 0; --y) {
            const uint8_t* src = &img.data[static_cast<size_t>(y) * w_ * 4u];
            for (int x = 0; x < w_; ++x) {
                row[x * 3 + 0] = src[x * 4 + 2]; // B
                row[x * 3 + 1] = src[x * 4 + 1]; // G
                row[x * 3 + 2] = src[x * 4 + 0]; // R
            }
            out_.write(reinterpret_cast<const char*>(row.data()), stride_);
        }
        frameOffsets_.push_back(static_cast<uint32_t>(frameCount_) * (frameBytes_ + 8u) + 4u);
        frameCount_++;
        return out_.good();
    }

    bool close() {
        if (!out_.is_open()) return false;
        uint32_t moviPayload = frameCount_ * (frameBytes_ + 8u) + 4u;
        // Write idx1 index chunk
        out_.write("idx1", 4);
        writeU32(frameCount_ * 16u);
        for (uint32_t i = 0; i < frameCount_; ++i) {
            out_.write("00db", 4);
            writeU32(0x10u); // AVIIF_KEYFRAME
            writeU32(frameOffsets_[i]);
            writeU32(frameBytes_);
        }
        uint32_t endPos = static_cast<uint32_t>(out_.tellp());
        uint32_t riffSize = endPos - 8u;

        // Seek back and write exact RIFF AVI header (224 bytes)
        out_.seekp(0, std::ios::beg);
        out_.write("RIFF", 4); writeU32(riffSize); out_.write("AVI ", 4);

        // LIST hdrl (size = 192)
        out_.write("LIST", 4); writeU32(192); out_.write("hdrl", 4);
        // avih (56 bytes)
        out_.write("avih", 4); writeU32(56);
        writeU32(static_cast<uint32_t>(1000000 / fps_)); // dwMicroSecPerFrame
        writeU32(frameBytes_ * static_cast<uint32_t>(fps_)); // dwMaxBytesPerSec
        writeU32(0);
        writeU32(0x10u); // AVIF_HASINDEX
        writeU32(frameCount_);
        writeU32(0);
        writeU32(1); // streams
        writeU32(frameBytes_);
        writeU32(static_cast<uint32_t>(w_));
        writeU32(static_cast<uint32_t>(h_));
        writeU32(0); writeU32(0); writeU32(0); writeU32(0);

        // LIST strl (size = 116)
        out_.write("LIST", 4); writeU32(116); out_.write("strl", 4);
        // strh (56 bytes)
        out_.write("strh", 4); writeU32(56);
        out_.write("vids", 4);
        out_.write("DIB ", 4);
        writeU32(0); writeU32(0); writeU32(0);
        writeU32(1); writeU32(static_cast<uint32_t>(fps_));
        writeU32(0);
        writeU32(frameCount_);
        writeU32(frameBytes_);
        writeU32(0xFFFFFFFFu);
        writeU32(0);
        writeU16(0); writeU16(0); writeU16(static_cast<uint16_t>(w_)); writeU16(static_cast<uint16_t>(h_));

        // strf (40 bytes BITMAPINFOHEADER)
        out_.write("strf", 4); writeU32(40);
        writeU32(40);
        writeU32(static_cast<uint32_t>(w_));
        writeU32(static_cast<uint32_t>(h_));
        writeU16(1);
        writeU16(24);
        writeU32(0); // BI_RGB
        writeU32(frameBytes_);
        writeU32(0); writeU32(0); writeU32(0); writeU32(0);

        // LIST movi (header ends right at byte 224!)
        out_.write("LIST", 4); writeU32(moviPayload); out_.write("movi", 4);

        out_.close();
        return true;
    }

private:
    void writeU32(uint32_t v) { out_.write(reinterpret_cast<const char*>(&v), 4); }
    void writeU16(uint16_t v) { out_.write(reinterpret_cast<const char*>(&v), 2); }

    std::ofstream out_;
    int w_ = 0, h_ = 0, fps_ = 30, stride_ = 0;
    uint32_t frameBytes_ = 0;
    uint32_t frameCount_ = 0;
    uint32_t moviDataStart_ = 224;
    std::vector<uint32_t> frameOffsets_;
};

// Export timeline either to H.264 MP4 via FFmpeg (if available) or native AVI fallback
struct ExportResult {
    bool ok = false;
    std::string outputPath;
    std::string formatUsed;
    int framesRendered = 0;
    std::string message;
};

inline ExportResult exportTimelineVideo(
    const TimelineProject& proj,
    const std::string& outputPath,
    int outW,
    int outH,
    int fps,
    float maxSeconds = 0.0f,
    std::function<void(int, int)> progressCb = nullptr
) {
    ExportResult res;
    res.outputPath = outputPath;
    float dur = proj.totalDurationSec();
    if (maxSeconds > 0.0f && maxSeconds < dur) dur = maxSeconds;
    int totalFrames = std::max(1, static_cast<int>(std::ceil(dur * fps)));

    bool wantsMp4 = (outputPath.size() >= 4 &&
                    (outputPath.substr(outputPath.size() - 4) == ".mp4" ||
                     outputPath.substr(outputPath.size() - 4) == ".MP4"));

    if (wantsMp4) {
        std::string cmd = "ffmpeg -y -loglevel error -f rawvideo -pixel_format rgba -video_size "
                        + std::to_string(outW) + "x" + std::to_string(outH)
                        + " -framerate " + std::to_string(fps)
                        + " -i - -c:v libx264 -pix_fmt yuv420p -crf 20 \"" + outputPath + "\"";
#ifdef _WIN32
        FILE* pipe = _popen(cmd.c_str(), "wb");
#else
        FILE* pipe = popen(cmd.c_str(), "w");
#endif
        if (pipe) {
            ImageBuffer frame(outW, outH);
            bool writeOk = true;
            for (int f = 0; f < totalFrames; ++f) {
                float t = static_cast<float>(f) / static_cast<float>(fps);
                proj.renderFrame(t, outW, outH, frame);
                size_t wrote = std::fwrite(frame.data.data(), 1, frame.data.size(), pipe);
                if (wrote != frame.data.size()) { writeOk = false; break; }
                res.framesRendered = f + 1;
                if (progressCb) progressCb(f + 1, totalFrames);
            }
#ifdef _WIN32
            int rc = _pclose(pipe);
#else
            int rc = pclose(pipe);
#endif
            if (writeOk && rc == 0) {
                res.ok = true;
                res.formatUsed = "MP4 (H.264 / FFmpeg)";
                res.message = "Exported " + std::to_string(res.framesRendered) + " frames to MP4";
                return res;
            }
        }
    }

    // Native zero-dependency AVI writer fallback (always works on Windows!)
    std::string aviPath = outputPath;
    if (wantsMp4) {
        aviPath = outputPath.substr(0, outputPath.size() - 4) + ".avi";
    }
    NativeAviWriter writer;
    if (!writer.open(aviPath, outW, outH, fps)) {
        res.ok = false;
        res.message = "Could not open output file: " + aviPath;
        return res;
    }
    ImageBuffer frame(outW, outH);
    for (int f = 0; f < totalFrames; ++f) {
        float t = static_cast<float>(f) / static_cast<float>(fps);
        proj.renderFrame(t, outW, outH, frame);
        if (!writer.writeFrame(frame)) {
            res.ok = false;
            res.message = "Failed writing AVI frame";
            return res;
        }
        res.framesRendered = f + 1;
        if (progressCb) progressCb(f + 1, totalFrames);
    }
    writer.close();
    res.ok = true;
    res.outputPath = aviPath;
    res.formatUsed = "AVI (Native 24-bit DIB)";
    res.message = "Exported " + std::to_string(res.framesRendered) + " frames to " + aviPath;
    return res;
}

} // namespace nav
