// api/server.h
// REST layer. Endpoints are documented in docs/api_spec.md — that file
// is the contract between backend and frontend. Change it first, code
// second.
#pragma once

#include <string>

#include "core/graph.h"

namespace lifeline {

// Blocks forever serving the social-network API and optional frontend.
void runServer(Graph& g, const std::string& cityName, int port,
               const std::string& frontendDir);

}  // namespace lifeline
