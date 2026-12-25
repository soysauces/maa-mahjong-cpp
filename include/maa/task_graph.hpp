#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace maa {

enum class RecognitionKind { Template, Color, Ocr, Feature, Detector, Always };
enum class ActionKind { None, Click, Swipe, Key, Wait };

struct TaskNode {
    std::string name;
    RecognitionKind recognition{RecognitionKind::Always};
    ActionKind action{ActionKind::None};
    std::vector<std::string> next;
    std::vector<std::string> subtasks;
    int timeout_ms{3000};
    int retry_count{1};
};

class TaskGraph {
public:
    bool add(TaskNode node);
    [[nodiscard]] const TaskNode* find(const std::string& name) const;

private:
    std::unordered_map<std::string, TaskNode> nodes_;
};

} // namespace maa
