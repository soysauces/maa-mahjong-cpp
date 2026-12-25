#include "mahjong/vision_decode.hpp"

#include <algorithm>

namespace mahjong {

std::optional<TileObservation> decode_tile_match(const vision::Match& match, std::string& error) {
    std::string label = match.label;
    if (label.starts_with("tile_")) label.erase(0, 5);
    const ParseResult parsed = parse_compact(label);
    if (!parsed.ok || parsed.tiles.size() != 1) {
        error = "template label is not a single tile: " + match.label;
        return std::nullopt;
    }
    return TileObservation{parsed.tiles.front(), match.roi, match.score};
}

std::optional<Hand> hand_from_matches(const std::vector<vision::Match>& matches, std::string& error) {
    std::vector<TileObservation> observations;
    observations.reserve(matches.size());
    for (const auto& match : matches) {
        const auto observation = decode_tile_match(match, error);
        if (!observation) return std::nullopt;
        observations.push_back(*observation);
    }
    std::sort(observations.begin(), observations.end(), [](const TileObservation& lhs, const TileObservation& rhs) {
        if (lhs.roi.y != rhs.roi.y) return lhs.roi.y < rhs.roi.y;
        return lhs.roi.x < rhs.roi.x;
    });

    Hand hand;
    for (const auto& observation : observations) {
        if (!hand.add(observation.tile, error)) return std::nullopt;
    }
    return hand;
}

} // namespace mahjong
