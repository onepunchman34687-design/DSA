#include <cstdio>
#include <filesystem>
#include <string>

#include "api/server.h"
#include "simulation/disaster.h"

int main(int argc, char** argv) {
    int port = 8080;
    if (argc > 1) {
        try { port = std::stoi(argv[1]); }
        catch (...) { std::fprintf(stderr, "usage: %s [port]\n", argv[0]); return 1; }
    }
    lifeline::SocialNetwork social = lifeline::makeSocialNetwork();
    const std::string frontend = std::filesystem::exists("../frontend-react/dist")
        ? "../frontend-react/dist"
        : (std::filesystem::exists("frontend-react/dist") ? "frontend-react/dist" : "");
    try { lifeline::runServer(social.graph, "FriendSpace", port, frontend); }
    catch (const std::exception& e) { std::fprintf(stderr, "server error: %s\n", e.what()); return 1; }
    return 0;
}
