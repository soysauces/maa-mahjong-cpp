#include "vision/vision.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace vision {
namespace {
bool fits(const GrayFrame& frame, Roi roi) {
    return roi.x <= frame.width() && roi.y <= frame.height()
        && roi.width <= frame.width() - roi.x && roi.height <= frame.height() - roi.y;
}

float score_at(const GrayFrame& frame, std::uint32_t x, std::uint32_t y, const GrayTemplate& pattern) {
    double error = 0.0;
    for (std::uint32_t row = 0; row < pattern.height; ++row) {
        for (std::uint32_t col = 0; col < pattern.width; ++col) {
            const int delta = static_cast<int>(frame.pixel(x + col, y + row)) - static_cast<int>(pattern.pixels[row * pattern.width + col]);
            error += static_cast<double>(delta * delta);
        }
    }
    const double count = static_cast<double>(pattern.width) * pattern.height;
    return static_cast<float>(1.0 - error / (count * 255.0 * 255.0));
}

float intersection_over_union(const Roi lhs, const Roi rhs) {
    const auto left = std::max(lhs.x, rhs.x);
    const auto top = std::max(lhs.y, rhs.y);
    const auto right = std::min(lhs.x + lhs.width, rhs.x + rhs.width);
    const auto bottom = std::min(lhs.y + lhs.height, rhs.y + rhs.height);
    if (right <= left || bottom <= top) return 0.0F;
    const auto intersection = static_cast<double>(right - left) * (bottom - top);
    const auto lhs_area = static_cast<double>(lhs.width) * lhs.height;
    const auto rhs_area = static_cast<double>(rhs.width) * rhs.height;
    return static_cast<float>(intersection / (lhs_area + rhs_area - intersection));
}
} // namespace

std::optional<GrayFrame> GrayFrame::create(std::uint32_t width, std::uint32_t height, std::vector<std::uint8_t> pixels) {
    if (pixels.size() != static_cast<std::size_t>(width) * height) return std::nullopt;
    return GrayFrame{width, height, std::move(pixels)};
}

std::optional<GrayFrame> GrayFrame::from_rgba(std::uint32_t width, std::uint32_t height, const std::vector<std::uint8_t>& pixels) {
    if (pixels.size() != static_cast<std::size_t>(width) * height * 4) return std::nullopt;
    std::vector<std::uint8_t> gray;
    gray.reserve(static_cast<std::size_t>(width) * height);
    for (std::size_t i = 0; i < pixels.size(); i += 4) {
        gray.push_back(static_cast<std::uint8_t>((299 * pixels[i] + 587 * pixels[i + 1] + 114 * pixels[i + 2]) / 1000));
    }
    return create(width, height, std::move(gray));
}

std::optional<Match> TemplateMatcher::match_at(const GrayFrame& frame, Roi roi, const GrayTemplate& pattern) const {
    if (!pattern.valid() || !fits(frame, roi) || roi.width != pattern.width || roi.height != pattern.height) return std::nullopt;
    const float score = score_at(frame, roi.x, roi.y, pattern);
    if (score < threshold_) return std::nullopt;
    return Match{pattern.label, roi, score};
}

std::optional<Match> TemplateMatcher::find_best(const GrayFrame& frame, Roi search, const GrayTemplate& pattern) const {
    if (!pattern.valid() || !fits(frame, search) || pattern.width > search.width || pattern.height > search.height) return std::nullopt;
    std::optional<Match> best;
    for (std::uint32_t y = search.y; y <= search.y + search.height - pattern.height; ++y) {
        for (std::uint32_t x = search.x; x <= search.x + search.width - pattern.width; ++x) {
            const float score = score_at(frame, x, y, pattern);
            if (!best || score > best->score) best = Match{pattern.label, Roi{x, y, pattern.width, pattern.height}, score};
        }
    }
    if (best && best->score >= threshold_) return best;
    return std::nullopt;
}

std::vector<Match> TemplateMatcher::find_all(const GrayFrame& frame, Roi search,
                                             const std::vector<GrayTemplate>& patterns,
                                             float overlap_threshold) const {
    std::vector<Match> candidates;
    if (!fits(frame, search)) return candidates;
    overlap_threshold = std::clamp(overlap_threshold, 0.0F, 1.0F);

    for (const auto& pattern : patterns) {
        if (!pattern.valid() || pattern.width > search.width || pattern.height > search.height) continue;
        const auto max_x = search.x + search.width - pattern.width;
        const auto max_y = search.y + search.height - pattern.height;
        for (std::uint32_t y = search.y; y <= max_y; ++y) {
            for (std::uint32_t x = search.x; x <= max_x; ++x) {
                const float score = score_at(frame, x, y, pattern);
                if (score >= threshold_) candidates.push_back(Match{pattern.label, Roi{x, y, pattern.width, pattern.height}, score});
            }
        }
    }

    std::sort(candidates.begin(), candidates.end(), [](const Match& lhs, const Match& rhs) {
        return lhs.score > rhs.score;
    });
    std::vector<Match> result;
    result.reserve(candidates.size());
    for (const auto& candidate : candidates) {
        const bool overlaps = std::any_of(result.begin(), result.end(), [&](const Match& accepted) {
            return intersection_over_union(candidate.roi, accepted.roi) > overlap_threshold;
        });
        if (!overlaps) result.push_back(candidate);
    }
    return result;
}

} // namespace vision
