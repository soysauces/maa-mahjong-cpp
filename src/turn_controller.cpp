#include "automation/turn_controller.hpp"

#include "mahjong/vision_decode.hpp"

#include <algorithm>
#include <utility>

namespace automation {

bool TurnController::decide_from_matches(const std::vector<vision::Match>& matches,
                                         const std::size_t expected_tiles,
                                         TurnDecision& output, std::string& error) const {
    if (matches.empty()) {
        error = "no tile matches were detected";
        return false;
    }
    if (expected_tiles != 0 && matches.size() != expected_tiles) {
        error = "unexpected tile count: " + std::to_string(matches.size());
        return false;
    }
    const auto hand = mahjong::hand_from_matches(matches, error);
    if (!hand) return false;

    const mahjong::Tile discard = mahjong::recommend_discard(*hand);
    std::optional<vision::Roi> discard_roi;
    for (const auto& match : matches) {
        const auto decoded = mahjong::decode_tile_match(match, error);
        if (!decoded) return false;
        if (decoded->tile == discard &&
            (!discard_roi || std::pair{match.roi.y, match.roi.x} < std::pair{discard_roi->y, discard_roi->x})) {
            discard_roi = match.roi;
        }
    }
    if (!discard_roi) {
        error = "recommended discard has no visual target";
        return false;
    }
    output = TurnDecision{*hand, discard, *discard_roi, matches};
    return true;
}

bool TurnController::run(platform::FrameSource& frame_source, const TurnConfig& config,
                         TurnDecision& output, std::string& error) const {
    vision::GrayFrame frame;
    if (!frame_source.capture(frame, error)) return false;
    const auto matches = matcher_.find_all(frame, config.hand_roi, config.tile_templates);
    return decide_from_matches(matches, config.expected_tiles, output, error);
}

bool TurnController::execute_discard(const TurnDecision& decision, platform::InputSink& input_sink,
                                     std::string& error) const {
    const platform::Point point{
        decision.discard_roi.x + decision.discard_roi.width / 2,
        decision.discard_roi.y + decision.discard_roi.height / 2,
    };
    return input_sink.click(point, error);
}

} // namespace automation
