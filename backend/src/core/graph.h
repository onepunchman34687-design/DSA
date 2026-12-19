// core/graph.h
// -----------------------------------------------------------------------
// Undirected adjacency-list graph used for users and friendships.
// -----------------------------------------------------------------------
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace lifeline {

struct Node {
    int         id = -1;
    std::string name;
    std::string type;      // user
};

struct Edge {
    int         to = -1;
    double      length_km = 0.0;   // 1 for a friendship edge
    std::string road;              // friendship label
};

class Graph {
public:
    // Returns the new node's id (ids are assigned 0,1,2,... in order).
    int  addNode(const std::string& name, const std::string& type);

    // Undirected friendship edge: stores u->v and v->u.
    void addEdge(int u, int v, double length,
                 const std::string& label);

    int  size() const { return static_cast<int>(nodes_.size()); }
    bool validId(int id) const { return id >= 0 && id < size(); }

    const Node&              node(int id)      const { return nodes_[id]; }
    const std::vector<Node>& nodes()           const { return nodes_; }
    const std::vector<Edge>& neighbors(int id) const { return adj_[id]; }

    // Total undirected edge count.
    int edgeCount() const;

    // Case-insensitive exact user lookup; -1 if not found.
    int findByName(const std::string& name) const;

private:
    std::vector<Node>              nodes_;
    std::vector<std::vector<Edge>> adj_;
};

}  // namespace lifeline
