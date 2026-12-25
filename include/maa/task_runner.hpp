#pragma once

#include "maa/task_graph.hpp"
#include "vision/vision.hpp"

#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace maa {

struct RecognitionResult {
    bool matched{};
    std::optional<vision::Roi> roi;
};

using RecognitionCallback = std::function<RecognitionResult(const TaskNode&, const vision::GrayFrame&)>;
using ActionCallback = std::function<bool(const TaskNode&, platform::InputSink&, const std::optional<vision::Roi>&, std::string&)>;

struct TaskRunnerCallbacks {
    RecognitionCallback recognize;
    ActionCallback action;
};

class TaskRunner {
public:
    bool run(const TaskGraph& graph, std::string_view start, platform::FrameSource& frame_source,
             platform::InputSink& input_sink, const TaskRunnerCallbacks& callbacks,
             std::string& error, std::size_t max_steps = 100) const;
};

} // namespace maa
