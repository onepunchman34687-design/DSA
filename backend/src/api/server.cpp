#include "api/server.h"

#include <cstdio>
#include <mutex>
#include <stdexcept>
#include <string>

#include "httplib.h"
#include "json.hpp"

#include "simulation/disaster.h"

namespace lifeline {

using nlohmann::json;

namespace {

void sendJson(httplib::Response& res, const json& j, int status = 200) {
    res.status = status;
    res.set_content(j.dump(2), "application/json");
}

void sendError(httplib::Response& res, int status, const std::string& msg) {
    sendJson(res, json{{"error", msg}}, status);
}

}  // namespace

void runServer(Graph& g, const std::string& cityName, int port,
               const std::string& frontendDir) {
    httplib::Server svr;

    // Protect graph updates while concurrent requests are being handled.
    std::mutex mtx;

    svr.Get("/api/social", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(mtx);
        json users = json::array(), edges = json::array();
        for (const Node& n : g.nodes()) users.push_back({{"id",n.id},{"name",n.name}});
        for (int u = 0; u < g.size(); ++u)
            for (const Edge& e : g.neighbors(u)) if (u < e.to)
                edges.push_back({{"from",u},{"to",e.to}});
        sendJson(res, json{{"name",cityName},{"users",users},{"friendships",edges}});
    });
    svr.Get("/api/health", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(mtx);
        sendJson(res, json{{"status","ok"},{"users",g.size()},{"friendships",g.edgeCount()}});
    });
    svr.Post("/api/social/users", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(mtx);
        try {
            const auto body = json::parse(req.body);
            const std::string name = body.at("name").get<std::string>();
            if (name.empty() || name.size() > 80) return sendError(res,400,"name must be 1 to 80 characters");
            if (g.findByName(name) >= 0) return sendError(res,409,"a user with that name already exists");
            const int id = g.addNode(name,"user");
            sendJson(res,json{{"id",id},{"name",name}},201);
        } catch (...) { sendError(res,400,"provide a JSON body with a name"); }
    });
    svr.Post("/api/social/friendships", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(mtx);
        try {
            const auto body = json::parse(req.body);
            const int a = body.at("user1").get<int>(), b = body.at("user2").get<int>();
            if (!g.validId(a) || !g.validId(b) || a == b) return sendError(res,400,"choose two different valid users");
            for (const Edge& e : g.neighbors(a)) if (e.to == b) return sendError(res,409,"friendship already exists");
            g.addEdge(a,b,1.0,"friendship");
            sendJson(res,json{{"from",a},{"to",b}},201);
        } catch (...) { sendError(res,400,"provide integer user1 and user2 ids"); }
    });
    svr.Get(R"(/api/social/users/([0-9]+)/friends)", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(mtx);
        const int id = std::stoi(req.matches[1]);
        if (!g.validId(id)) return sendError(res,404,"user not found");
        json friends = json::array();
        for (const Edge& e : g.neighbors(id)) friends.push_back({{"id",e.to},{"name",g.node(e.to).name}});
        sendJson(res,json{{"user",id},{"friends",friends}});
    });
    svr.Get(R"(/api/social/users/([0-9]+)/within/([0-9]+))", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(mtx);
        const int id = std::stoi(req.matches[1]), hops = std::stoi(req.matches[2]);
        if (!g.validId(id) || hops > 1000) return sendError(res,400,"invalid user or hop distance");
        json reachable = json::array();
        for (const FriendReach& r : friendsWithin(g,id,hops)) reachable.push_back({{"id",r.user_id},{"name",g.node(r.user_id).name},{"distance",r.distance}});
        sendJson(res,json{{"user",id},{"max_distance",hops},{"reachable",reachable}});
    });
    svr.Get(R"(/api/social/users/([0-9]+)/connected/([0-9]+))", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(mtx);
        const int a = std::stoi(req.matches[1]), b = std::stoi(req.matches[2]);
        if (!g.validId(a) || !g.validId(b)) return sendError(res,404,"user not found");
        sendJson(res,json{{"user1",a},{"user2",b},{"connected",usersConnected(g,a,b)}});
    });
    svr.Get("/api/social/groups", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(mtx);
        sendJson(res,json{{"groups",friendGroups(g)}});
    });

    // CORS: allow the demo page to fetch from file:// or another port.
    svr.set_default_headers({{"Access-Control-Allow-Origin", "*"}});
    svr.Options(R"(.*)", [](const httplib::Request&, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        res.status = 204;
    });

    // ---- static demo UI at / ---------------------------------------
    if (!frontendDir.empty()) {
        svr.set_mount_point("/", frontendDir);
        svr.Get("/", [frontendDir](const httplib::Request&, httplib::Response& res) {
            res.set_redirect("/index.html");
        });
        svr.Get("/index.html", [frontendDir](const httplib::Request&, httplib::Response& res) {
            std::ifstream t(frontendDir + "/index.html");
            if (!t.is_open()) {
                res.status = 404;
                res.set_content("index.html not found: " + frontendDir + "/index.html", "text/plain");
                return;
            }
            std::string str((std::istreambuf_iterator<char>(t)),
                             std::istreambuf_iterator<char>());
            res.set_header("Cache-Control", "no-store");
            std::printf("Serving index.html with Cache-Control: no-store
");
            res.set_content(str, "text/html");
        });
    }


    std::printf("FriendSpace | %d users, %d friendships\n", g.size(), g.edgeCount());
    std::printf("Open        -> http://localhost:%d/\n", port);
    std::printf("Press Ctrl+C to stop.\n");

    if (!svr.listen("0.0.0.0", port))
        throw std::runtime_error("could not bind port " + std::to_string(port));
}

}  // namespace lifeline
