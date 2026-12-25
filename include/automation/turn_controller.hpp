#pragma once

#include "mahjong/strategy.hpp"
#include "platform/platform.hpp"
#include "vision/vision.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace automation {

struct TurnConfig {
    vision::Roi hand_roi;
    std::vector<vision::GrayTemplate> tile_templates;
    std::size_t expected_tiles{14};
};

struct TurnDecision {
    mahjong::Hand hand;
    mahjong::Tile discard;
    vision::Roi discard_roi;
    std::vector<vision::Match> matches;
};

class TurnController {
public:
    explicit TurnController(float threshold = 0.92F) : matcher_(threshold) {}

    bool decide_from_matches(const std::vector<vision::Match>& matches, std::size_t expected_tiles,
                             TurnDecision& output, std::string& error) const;
    bool run(platform::FrameSource& frame_source, const TurnConfig& config,
             TurnDecision& output, std::string& error) const;
    bool execute_discard(const TurnDecision& decision, platform::InputSink& input_sink,
                         std::string& error) const;

private:
    vision::TemplateMatcher matcher_;
};

} // namespace automation
