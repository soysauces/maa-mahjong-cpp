#pragma once

#include "mahjong/hand.hpp"
#include "vision/vision.hpp"

#include <optional>
#include <string>
#include <vector>

namespace mahjong {

struct TileObservation {
    Tile tile;
    vision::Roi roi;
    float score{};
};

std::optional<TileObservation> decode_tile_match(const vision::Match& match, std::string& error);
std::optional<Hand> hand_from_matches(const std::vector<vision::Match>& matches, std::string& error);

} // namespace mahjong
