#include <chrono>
#include <iostream>

#include "routes.hpp"

int main() {
    using namespace map_project;

    const auto started_at = std::chrono::steady_clock::now();

    Store store;
    httplib::Server server;

    ConfigureRoutes(server, store, started_at);

    std::cout << kAppName << " " << kAppVersion
              << " starting on port 8080" << std::endl;

    if (!server.listen("0.0.0.0", 8080)) {
        std::cerr << "failed to bind port 8080" << std::endl;
        return 1;
    }

    return 0;
}