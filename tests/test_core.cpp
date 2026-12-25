#include "mahjong/hand.hpp"
#include "mahjong/shanten.hpp"
#include "mahjong/strategy.hpp"
#include "mahjong/vision_decode.hpp"
#include "automation/turn_controller.hpp"
#include "maa/task_runner.hpp"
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

    maa::TaskGraph graph;
    assert(graph.add(maa::TaskNode{"detect", maa::RecognitionKind::Template, maa::ActionKind::Click,
                                   {"finish"}, {}, std::nullopt, 3000, 1, 0}));
    assert(graph.add(maa::TaskNode{"finish", maa::RecognitionKind::Always, maa::ActionKind::None}));
    int recognition_calls = 0;
    platform::CallbackFrameSource runner_source(
        platform::Kind::Web,
        [&](vision::GrayFrame& output, std::string&) {
            output = *frame;
            return true;
        });
    platform::Point clicked{};
    platform::CallbackInputSink runner_sink(
        platform::Kind::Web,
        [&](platform::Point point, std::string&) {
            clicked = point;
            return true;
        });
    maa::TaskRunner runner;
    maa::TaskRunnerCallbacks callbacks;
    callbacks.recognize = [&](const maa::TaskNode&, const vision::GrayFrame&) {
        ++recognition_calls;
        return maa::RecognitionResult{recognition_calls == 2, vision::Roi{2, 1, 2, 2}};
    };
    assert(runner.run(graph, "detect", runner_source, runner_sink, callbacks, error));
    assert(recognition_calls == 2);
    assert(clicked.x == 3 && clicked.y == 2);

    const std::vector<vision::Match> tile_matches{
        {"tile_3m", {30, 0, 10, 10}, 0.98F},
        {"1m", {10, 0, 10, 10}, 0.99F},
        {"2m", {20, 0, 10, 10}, 0.97F},
    };
    const auto decoded = mahjong::hand_from_matches(tile_matches, error);
    assert(decoded.has_value());
    assert(decoded->size() == 3);
    assert(decoded->count(mahjong::Tile{0}) == 1);
    assert(decoded->count(mahjong::Tile{1}) == 1);
    assert(decoded->count(mahjong::Tile{2}) == 1);
    const auto invalid_match = mahjong::decode_tile_match({"button", {0, 0, 1, 1}, 1.0F}, error);
    assert(!invalid_match.has_value());

    const auto parsed_tiles = mahjong::parse_compact("123m456m789m111z22z");
    assert(parsed_tiles.ok && parsed_tiles.tiles.size() == 14);
    std::vector<vision::Match> full_hand_matches;
    for (std::size_t index = 0; index < parsed_tiles.tiles.size(); ++index) {
        full_hand_matches.push_back({parsed_tiles.tiles[index].compact(),
                                     {static_cast<std::uint32_t>(index * 20), 100, 16, 24}, 0.99F});
    }
    automation::TurnController turn_controller;
    automation::TurnDecision decision;
    assert(turn_controller.decide_from_matches(full_hand_matches, 14, decision, error));
    assert(decision.hand.size() == 14);
    platform::Point discard_click{};
    platform::CallbackInputSink discard_sink(
        platform::Kind::Windows,
        [&](platform::Point point, std::string&) {
            discard_click = point;
            return true;
        });
    assert(turn_controller.execute_discard(decision, discard_sink, error));
    assert(discard_click.x == decision.discard_roi.x + decision.discard_roi.width / 2);
    assert(discard_click.y == decision.discard_roi.y + decision.discard_roi.height / 2);
    return 0;
}
