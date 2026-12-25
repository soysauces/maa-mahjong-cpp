#pragma once

#include "mahjong/hand.hpp"

namespace mahjong {

int standard_shanten(const Hand& hand);
int chiitoitsu_shanten(const Hand& hand);
int kokushi_shanten(const Hand& hand);
int minimum_shanten(const Hand& hand);

} // namespace mahjong
