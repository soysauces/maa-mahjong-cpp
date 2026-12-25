#include "mahjong/hand.hpp"
#include "mahjong/shanten.hpp"
#include "mahjong/strategy.hpp"
#include "platform/platform.hpp"
#include "vision/vision.hpp"

#include <cassert>
#include <cstdint>

int main() {
    mahjong::Hand hand;
    std::string error;
    assert(mahjong::Hand::from_compact("123m456m789m111z22z", hand, error));
    assert(mahjong::standard_shanten(hand) == -1);
    assert(mahjong::minimum_shanten(hand) == -1);

    mahjong::Hand tenpai;
    assert(mahjong::Hand::from_compact("123m456m789m123p1s", tenpai, error));
    const auto waits = mahjong::effective_tiles(tenpai);
    assert(waits.size() == 1);
    assert(waits.front().tile.id == 18 && waits.front().remaining == 3);

    const auto frame = vision::GrayFrame::create(4, 4, {0, 0, 0, 0, 0, 0, 255, 255, 0, 0, 255, 255, 0, 0, 0, 0});
    assert(frame.has_value());
    const vision::GrayTemplate pattern{"tile", 2, 2, {255, 255, 255, 255}};
    const auto match = vision::TemplateMatcher{}.find_best(*frame, {0, 0, 4, 4}, pattern);
    assert(match.has_value());
    assert(match->roi.x == 2 && match->roi.y == 1);
    const auto matches = vision::TemplateMatcher{}.find_all(*frame, {0, 0, 4, 4}, {pattern, pattern});
    assert(matches.size() == 1);
    assert(matches.front().roi.x == 2 && matches.front().roi.y == 1);

    const vision::GrayTemplate malformed{"bad", 2, 2, {255}};
    assert(!vision::TemplateMatcher{}.find_best(*frame, {0, 0, 4, 4}, malformed).has_value());
    assert(!vision::TemplateMatcher{}.find_best(*frame, {UINT32_MAX, 0, 2, 2}, pattern).has_value());

    mahjong::Hand invalid;
    assert(!mahjong::Hand::from_compact("11111m", invalid, error));
    assert(!mahjong::Hand::from_compact("123x", invalid, error));

    platform::CallbackFrameSource callback_source(
        platform::Kind::Web,
        [&](vision::GrayFrame& output, std::string&) {
            output = *frame;
            return true;
        });
    vision::GrayFrame callback_frame;
    assert(callback_source.capture(callback_frame, error));
    assert(callback_source.kind() == platform::Kind::Web);
    platform::CallbackInputSink callback_sink(
        platform::Kind::AndroidEmulator,
        [](platform::Point point, std::string&) { return point.x == 10 && point.y == 20; });
    assert(callback_sink.click({10, 20}, error));
    assert(callback_sink.kind() == platform::Kind::AndroidEmulator);
    return 0;
}
