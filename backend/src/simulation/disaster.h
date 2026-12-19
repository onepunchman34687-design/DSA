// simulation/disaster.h
// Social graph sample and traversal helpers.
#pragma once

#include <string>
#include <utility>
#include <vector>

#include "core/graph.h"

namespace lifeline {

// Social-network traversal results (distances are measured in friendship hops).
struct SocialNetwork {
    Graph graph;
};

struct FriendReach {
    int user_id = -1;
    int distance = 0;
};

SocialNetwork makeSocialNetwork();
std::vector<FriendReach> friendsWithin(const Graph& g, int start, int maxHops);
std::vector<std::vector<int>> friendGroups(const Graph& g);
bool usersConnected(const Graph& g, int from, int to);

}  // namespace lifeline
