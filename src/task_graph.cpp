#include "maa/task_graph.hpp"

#include <utility>

namespace maa {

bool TaskGraph::add(TaskNode node) {
    if (node.name.empty() || nodes_.contains(node.name)) return false;
    nodes_.emplace(node.name, std::move(node));
    return true;
}

const TaskNode* TaskGraph::find(const std::string& name) const {
    const auto it = nodes_.find(name);
    return it == nodes_.end() ? nullptr : &it->second;
}

} // namespace maa
