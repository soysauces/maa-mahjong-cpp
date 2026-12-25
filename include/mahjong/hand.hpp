#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace mahjong {

struct Tile {
    std::uint8_t id{};
    [[nodiscard]] bool valid() const noexcept { return id < 34; }
    [[nodiscard]] bool suited() const noexcept { return id < 27; }
    [[nodiscard]] std::uint8_t rank() const noexcept { return static_cast<std::uint8_t>(id % 9 + 1); }
    [[nodiscard]] std::string compact() const;
    friend bool operator==(Tile, Tile) = default;
    friend bool operator<(Tile lhs, Tile rhs) noexcept { return lhs.id < rhs.id; }
};

struct ParseResult {
    bool ok{};
    std::string error;
    std::vector<Tile> tiles;
};

ParseResult parse_compact(std::string_view input);

class Hand {
public:
    static bool from_compact(std::string_view input, Hand& result, std::string& error);

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] std::uint8_t count(Tile tile) const noexcept { return tile.valid() ? counts_[tile.id] : 0; }
    [[nodiscard]] const std::array<std::uint8_t, 34>& counts() const noexcept { return counts_; }
    [[nodiscard]] bool add(Tile tile, std::string& error);
    [[nodiscard]] Hand plus(Tile tile, std::string& error) const;
    [[nodiscard]] Hand without(Tile tile, std::string& error) const;

private:
    std::array<std::uint8_t, 34> counts_{};
    std::size_t size_{};
};

} // namespace mahjong
