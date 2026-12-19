#include "core/graph.h"

#include <algorithm>
#include <cctype>

namespace lifeline {

namespace {
std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return s;
}
}  // namespace

int Graph::addNode(const std::string& name, const std::string& type) {
    Node n;
    n.id = size();
    n.name = name;
    n.type = type;
    nodes_.push_back(n);
    adj_.emplace_back();
    return n.id;
}

void Graph::addEdge(int u, int v, double length, const std::string& label) {
    if (!validId(u) || !validId(v) || u == v) return;
    for (const Edge& edge : adj_[u]) if (edge.to == v) return;
    Edge e1;  e1.to = v;  e1.length_km = length; e1.road = label;
    Edge e2 = e1;  e2.to = u;
    adj_[u].push_back(e1);
    adj_[v].push_back(e2);
}

int Graph::edgeCount() const {
    int total = 0;
    for (const auto& list : adj_) total += static_cast<int>(list.size());
    return total / 2;  // each undirected friendship stored twice
}

int Graph::findByName(const std::string& name) const {
    const std::string target = toLower(name);
    for (const Node& n : nodes_)
        if (toLower(n.name) == target) return n.id;
    return -1;
}

}  // namespace lifeline
