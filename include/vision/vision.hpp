#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vision {

struct Roi {
    std::uint32_t x{};
    std::uint32_t y{};
    std::uint32_t width{};
    std::uint32_t height{};
};

class GrayFrame {
public:
    GrayFrame() = default;
    static std::optional<GrayFrame> create(std::uint32_t width, std::uint32_t height, std::vector<std::uint8_t> pixels);
    static std::optional<GrayFrame> from_rgba(std::uint32_t width, std::uint32_t height, const std::vector<std::uint8_t>& pixels);
    [[nodiscard]] std::uint32_t width() const noexcept { return width_; }
    [[nodiscard]] std::uint32_t height() const noexcept { return height_; }
    [[nodiscard]] std::uint8_t pixel(std::uint32_t x, std::uint32_t y) const noexcept { return pixels_[static_cast<std::size_t>(y) * width_ + x]; }

private:
    GrayFrame(std::uint32_t width, std::uint32_t height, std::vector<std::uint8_t> pixels)
        : width_(width), height_(height), pixels_(std::move(pixels)) {}
    std::uint32_t width_{};
    std::uint32_t height_{};
    std::vector<std::uint8_t> pixels_;
};

struct GrayTemplate {
    std::string label;
    std::uint32_t width{};
    std::uint32_t height{};
    std::vector<std::uint8_t> pixels;

    [[nodiscard]] bool valid() const noexcept {
        return width > 0 && height > 0 && pixels.size() == static_cast<std::size_t>(width) * height;
    }
};

struct Match {
    std::string label;
    Roi roi;
    float score{};
};

class TemplateMatcher {
public:
    explicit TemplateMatcher(float threshold = 0.92F) : threshold_(threshold) {}
    [[nodiscard]] std::optional<Match> match_at(const GrayFrame& frame, Roi roi, const GrayTemplate& pattern) const;
    [[nodiscard]] std::optional<Match> find_best(const GrayFrame& frame, Roi search, const GrayTemplate& pattern) const;
    [[nodiscard]] std::vector<Match> find_all(const GrayFrame& frame, Roi search,
                                              const std::vector<GrayTemplate>& patterns,
                                              float overlap_threshold = 0.35F) const;

private:
    float threshold_;
};

} // namespace vision
