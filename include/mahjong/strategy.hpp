#pragma once

#include "mahjong/hand.hpp"

#include <vector>

namespace mahjong {

struct EffectiveTile {
    Tile tile;
    int remaining{};
    int resulting_shanten{};
};

Tile recommend_discard(const Hand& hand);
std::vector<EffectiveTile> effective_tiles(const Hand& hand);

} // namespace mahjong
