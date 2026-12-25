#include "mahjong/hand.hpp"

#include <algorithm>

namespace mahjong {

std::string Tile::compact() const {
    const char suit = id < 9 ? 'm' : id < 18 ? 'p' : id < 27 ? 's' : 'z';
    const auto value = id < 27 ? static_cast<int>(id % 9 + 1) : static_cast<int>(id - 27 + 1);
    return std::to_string(value) + suit;
}

ParseResult parse_compact(std::string_view input) {
    ParseResult result{true, {}, {}};
    std::vector<int> digits;
    for (const char ch : input) {
        if (ch >= '1' && ch <= '9') {
            digits.push_back(ch - '0');
            continue;
        }
        int base = -1;
        if (ch == 'm') base = 0;
        if (ch == 'p') base = 9;
        if (ch == 's') base = 18;
        if (ch == 'z') base = 27;
        if (base < 0 || digits.empty()) {
            return {false, "invalid compact notation", {}};
        }
        for (const int digit : digits) {
            if (ch == 'z' && digit > 7) return {false, "honor tile must be 1z..7z", {}};
            result.tiles.push_back(Tile{static_cast<std::uint8_t>(base + digit - 1)});
        }
        digits.clear();
    }
    if (!digits.empty()) return {false, "trailing digits need a suit", {}};
    std::array<int, 34> copies{};
    for (const Tile tile : result.tiles) {
        if (++copies[tile.id] > 4) return {false, "a tile cannot appear more than four times", {}};
    }
    return result;
}

bool Hand::from_compact(std::string_view input, Hand& result, std::string& error) {
    const ParseResult parsed = parse_compact(input);
    if (!parsed.ok) {
        error = parsed.error;
        return false;
    }
    result = Hand{};
    for (const Tile tile : parsed.tiles) {
        if (!result.add(tile, error)) return false;
    }
    return true;
}

bool Hand::add(const Tile tile, std::string& error) {
    if (!tile.valid()) {
        error = "invalid tile";
        return false;
    }
    if (counts_[tile.id] >= 4) {
        error = "tile exceeds four copies";
        return false;
    }
    ++counts_[tile.id];
    ++size_;
    return true;
}

Hand Hand::plus(const Tile tile, std::string& error) const {
    Hand result = *this;
    if (!result.add(tile, error)) return *this;
    return result;
}

Hand Hand::without(const Tile tile, std::string& error) const {
    Hand result = *this;
    if (!tile.valid() || result.counts_[tile.id] == 0) {
        error = "tile is not in hand";
        return result;
    }
    --result.counts_[tile.id];
    --result.size_;
    return result;
}

} // namespace mahjong
