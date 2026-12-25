#include "mahjong/shanten.hpp"

#include <algorithm>

namespace mahjong {
namespace {
void search(std::array<std::uint8_t, 34>& counts, int index, int melds, int taatsu, int pair, int& best) {
    while (index < 34 && counts[index] == 0) ++index;
    if (index == 34) {
        best = std::min(best, 8 - melds * 2 - std::min(taatsu, 4 - melds) - pair);
        return;
    }
    const int lower_bound = 8 - melds * 2 - std::min(taatsu, 4 - melds) - pair;
    if (lower_bound > best) return;

    if (counts[index] >= 3) {
        counts[index] -= 3;
        search(counts, index, melds + 1, taatsu, pair, best);
        counts[index] += 3;
    }
    if (index < 27 && index % 9 <= 6 && counts[index + 1] > 0 && counts[index + 2] > 0) {
        --counts[index]; --counts[index + 1]; --counts[index + 2];
        search(counts, index, melds + 1, taatsu, pair, best);
        ++counts[index]; ++counts[index + 1]; ++counts[index + 2];
    }
    if (pair == 0 && counts[index] >= 2) {
        counts[index] -= 2;
        search(counts, index, melds, taatsu, 1, best);
        counts[index] += 2;
    }
    if (counts[index] >= 2) {
        counts[index] -= 2;
        search(counts, index, melds, taatsu + 1, pair, best);
        counts[index] += 2;
    }
    if (index < 27 && index % 9 <= 7 && counts[index + 1] > 0) {
        --counts[index]; --counts[index + 1];
        search(counts, index, melds, taatsu + 1, pair, best);
        ++counts[index]; ++counts[index + 1];
    }
    if (index < 27 && index % 9 <= 6 && counts[index + 2] > 0) {
        --counts[index]; --counts[index + 2];
        search(counts, index, melds, taatsu + 1, pair, best);
        ++counts[index]; ++counts[index + 2];
    }
    --counts[index];
    search(counts, index, melds, taatsu, pair, best);
    ++counts[index];
}
} // namespace

int standard_shanten(const Hand& hand) {
    auto counts = hand.counts();
    int best = 8;
    search(counts, 0, 0, 0, 0, best);
    return best;
}

int chiitoitsu_shanten(const Hand& hand) {
    int pairs = 0;
    int unique = 0;
    for (const auto count : hand.counts()) {
        if (count > 0) ++unique;
        if (count >= 2) ++pairs;
    }
    return 6 - pairs + std::max(0, 7 - unique);
}

int kokushi_shanten(const Hand& hand) {
    constexpr int terminals[] = {0, 8, 9, 17, 18, 26, 27, 28, 29, 30, 31, 32, 33};
    int unique = 0;
    bool pair = false;
    for (const int id : terminals) {
        if (hand.count(Tile{static_cast<std::uint8_t>(id)}) > 0) ++unique;
        if (hand.count(Tile{static_cast<std::uint8_t>(id)}) >= 2) pair = true;
    }
    return 13 - unique - (pair ? 1 : 0);
}

int minimum_shanten(const Hand& hand) {
    return std::min({standard_shanten(hand), chiitoitsu_shanten(hand), kokushi_shanten(hand)});
}

} // namespace mahjong
