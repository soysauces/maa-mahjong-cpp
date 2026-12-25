#include "mahjong/strategy.hpp"

#include "mahjong/shanten.hpp"

#include <algorithm>
#include <limits>
#include <vector>

namespace mahjong {

Tile recommend_discard(const Hand& hand) {
    Tile best{};
    int best_score = std::numeric_limits<int>::min();
    for (int id = 0; id < 34; ++id) {
        const Tile tile{static_cast<std::uint8_t>(id)};
        if (hand.count(tile) == 0) continue;
        std::string error;
        const Hand reduced = hand.without(tile, error);
        const int score = -minimum_shanten(reduced) * 100;
        if (score > best_score) {
            best = tile;
            best_score = score;
        }
    }
    return best;
}

std::vector<EffectiveTile> effective_tiles(const Hand& hand) {
    const int base = minimum_shanten(hand);
    std::vector<EffectiveTile> result;
    for (int id = 0; id < 34; ++id) {
        const Tile tile{static_cast<std::uint8_t>(id)};
        const auto count = hand.count(tile);
        if (count >= 4) continue;
        std::string error;
        const Hand next = hand.plus(tile, error);
        const int next_shanten = minimum_shanten(next);
        if (next_shanten < base) result.push_back({tile, 4 - count, next_shanten});
    }
    std::sort(result.begin(), result.end(), [](const EffectiveTile& lhs, const EffectiveTile& rhs) {
        if (lhs.resulting_shanten != rhs.resulting_shanten) return lhs.resulting_shanten < rhs.resulting_shanten;
        if (lhs.remaining != rhs.remaining) return lhs.remaining > rhs.remaining;
        return lhs.tile < rhs.tile;
    });
    return result;
}

} // namespace mahjong
