#include "mahjong/hand.hpp"
#include "mahjong/shanten.hpp"
#include "mahjong/strategy.hpp"

#include <iostream>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: maa_mahjong_cli \"123m456m789p123s44z\"\n";
        return 2;
    }
    mahjong::Hand hand;
    std::string error;
    if (!mahjong::Hand::from_compact(argv[1], hand, error)) {
        std::cerr << "parse error: " << error << '\n';
        return 2;
    }
    std::cout << "tiles=" << hand.size() << " shanten=" << mahjong::minimum_shanten(hand) << '\n';
    if (hand.size() == 14) std::cout << "discard=" << mahjong::recommend_discard(hand).compact() << '\n';
    return 0;
}
