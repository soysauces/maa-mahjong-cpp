#include "maa/task_runner.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <thread>

namespace maa {
namespace {

platform::Point center_of(const vision::Roi roi) {
    return {roi.x + roi.width / 2, roi.y + roi.height / 2};
}

} // namespace

bool TaskRunner::run(const TaskGraph& graph, const std::string_view start,
                     platform::FrameSource& frame_source, platform::InputSink& input_sink,
                     const TaskRunnerCallbacks& callbacks, std::string& error,
                     const std::size_t max_steps) const {
    std::size_t steps = 0;
    std::function<bool(std::string_view)> execute = [&](const std::string_view name) {
        if (++steps > max_steps) {
            error = "task graph exceeded maximum steps";
            return false;
        }
        const TaskNode* node = graph.find(std::string{name});
        if (!node) {
            error = "task node not found: " + std::string{name};
            return false;
        }

        const int attempts = std::max(1, node->retry_count + 1);
        RecognitionResult recognition{};
        bool matched = false;
        for (int attempt = 0; attempt < attempts; ++attempt) {
            if (node->recognition == RecognitionKind::Always) {
                matched = true;
                recognition = RecognitionResult{true, std::nullopt};
            } else {
                vision::GrayFrame frame;
                if (!frame_source.capture(frame, error)) return false;
                if (!callbacks.recognize) {
                    error = "recognition callback is not configured for node: " + node->name;
                    return false;
                }
                recognition = callbacks.recognize(*node, frame);
                matched = recognition.matched;
            }
            if (matched) break;
        }
        if (!matched) {
            error = "recognition failed: " + node->name;
            return false;
        }

        for (const auto& subtask : node->subtasks) {
            if (!execute(subtask)) return false;
        }

        if (node->action == ActionKind::Click && !callbacks.action) {
            const auto point = node->click_point.value_or(recognition.roi ? center_of(*recognition.roi) : platform::Point{});
            if (!input_sink.click(point, error)) return false;
        } else if (node->action == ActionKind::Wait && !callbacks.action) {
            if (node->wait_ms > 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(node->wait_ms));
            }
        } else if (node->action != ActionKind::None) {
            if (!callbacks.action) {
                error = "action callback is not configured for node: " + node->name;
                return false;
            }
            if (!callbacks.action(*node, input_sink, recognition.roi, error)) return false;
        }

        if (!node->next.empty()) return execute(node->next.front());
        return true;
    };

    return execute(start);
}

} // namespace maa
