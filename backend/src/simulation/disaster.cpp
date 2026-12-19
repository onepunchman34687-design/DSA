#include "simulation/disaster.h"

#include <algorithm>
#include <queue>

namespace lifeline {

SocialNetwork makeSocialNetwork() {
    SocialNetwork social;
    const std::vector<std::string> names = {
        "Avery Chen", "Jordan Lee", "Maya Patel", "Noah Williams",
        "Sofia Garcia", "Ethan Kim", "Priya Shah", "Lucas Brown",
        "Amara Okafor", "Oliver Davis", "Zoe Martin", "Ravi Kumar"};
    for (const auto& name : names)
        social.graph.addNode(name, "user");
    const std::vector<std::pair<int, int>> friendships = {
        {0,1},{0,2},{0,3},{1,2},{1,4},{2,4},{2,5},{3,5},
        {4,6},{5,6},{5,7},{6,7},{8,9},{8,10},{9,10},{10,11}};
    for (const auto& [a,b] : friendships)
        social.graph.addEdge(a, b, 1.0, "friendship");
    return social;
}

std::vector<FriendReach> friendsWithin(const Graph& g, int start, int maxHops) {
    std::vector<FriendReach> result;
    if (!g.validId(start) || maxHops < 0) return result;
    std::vector<int> distance(g.size(), -1);
    std::queue<int> q;
    distance[start] = 0;
    q.push(start);
    while (!q.empty()) {
        const int u = q.front(); q.pop();
        if (distance[u] >= maxHops) continue;
        for (const Edge& e : g.neighbors(u)) {
            if (distance[e.to] != -1) continue;
            distance[e.to] = distance[u] + 1;
            result.push_back({e.to, distance[e.to]});
            q.push(e.to);
        }
    }
    std::sort(result.begin(), result.end(), [](const FriendReach& a, const FriendReach& b) {
        return a.distance != b.distance ? a.distance < b.distance : a.user_id < b.user_id;
    });
    return result;
}

std::vector<std::vector<int>> friendGroups(const Graph& g) {
    std::vector<bool> seen(g.size(), false);
    std::vector<std::vector<int>> groups;
    for (int start = 0; start < g.size(); ++start) {
        if (seen[start]) continue;
        std::vector<int> group;
        std::vector<int> stack{start};
        seen[start] = true;
        while (!stack.empty()) {
            const int u = stack.back(); stack.pop_back();
            group.push_back(u);
            for (const Edge& e : g.neighbors(u))
                if (!seen[e.to]) { seen[e.to] = true; stack.push_back(e.to); }
        }
        std::sort(group.begin(), group.end());
        groups.push_back(std::move(group));
    }
    return groups;
}

bool usersConnected(const Graph& g, int from, int to) {
    if (!g.validId(from) || !g.validId(to)) return false;
    std::vector<bool> seen(g.size(), false);
    std::vector<int> stack{from};
    seen[from] = true;
    while (!stack.empty()) {
        const int u = stack.back(); stack.pop_back();
        if (u == to) return true;
        for (const Edge& e : g.neighbors(u))
            if (!seen[e.to]) { seen[e.to] = true; stack.push_back(e.to); }
    }
    return false;
}

}  // namespace lifeline
