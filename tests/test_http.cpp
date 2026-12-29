#include <doctest/doctest.h>
#include <atomic>
#include <chrono>
#include <stdexcept>
#include <thread>

#include "routes.hpp"

using namespace map_project;
using nlohmann::json;

// Starts an isolated HTTP server for each test.
class HttpTestServer {
public:
    Store store;
    httplib::Server server;
    std::thread worker;
    std::atomic<bool> finished{false};
    int port;

    HttpTestServer() {
        ConfigureRoutes(
            server, store, std::chrono::steady_clock::now());

        port = server.bind_to_any_port("127.0.0.1");

        if (port <= 0) {
            throw std::runtime_error("Cannot bind test server");
        }

        worker = std::thread([this]() {
            server.listen_after_bind();
            finished = true;
        });

        while (!server.is_running() && !finished.load()) {
            std::this_thread::sleep_for(
                std::chrono::milliseconds(1));
        }

        if (!server.is_running()) {
            worker.join();
            throw std::runtime_error("Cannot start test server");
        }
    }

    ~HttpTestServer() {
        server.stop();
        worker.join();
    }
};

// Creates a contact through the HTTP API.
static httplib::Result CreateContact(
    httplib::Client& client,
    const std::string& name,
    const std::string& email,
    const std::string& category) {

    json body = {
        {"name", name},
        {"email", email},
        {"phone", "0722334455"},
        {"category", category}
    };

    return client.Post(
        "/contacts", body.dump(), "application/json");
}

TEST_CASE("HTTP health endpoint returns ok") {
    HttpTestServer api;
    httplib::Client client("127.0.0.1", api.port);

    const auto response = client.Get("/health");

    REQUIRE(static_cast<bool>(response));
    CHECK(response->status == 200);

    const auto body = json::parse(response->body);
    CHECK(body["status"] == "ok");
    CHECK(body.contains("uptime_seconds"));
}

TEST_CASE("HTTP version endpoint returns metadata") {
    HttpTestServer api;
    httplib::Client client("127.0.0.1", api.port);

    const auto response = client.Get("/version");

    REQUIRE(static_cast<bool>(response));
    CHECK(response->status == 200);

    const auto body = json::parse(response->body);
    CHECK(body["app"] == kAppName);
    CHECK(body.contains("version"));
    CHECK(body.contains("commit"));
    CHECK(body.contains("built_at"));
}

TEST_CASE("HTTP contact can be created found and deleted") {
    HttpTestServer api;
    httplib::Client client("127.0.0.1", api.port);

    const auto created = CreateContact(
        client, "Ana Pop", "ana@example.com", "work");

    REQUIRE(static_cast<bool>(created));
    REQUIRE(created->status == 201);
    CHECK(json::parse(created->body)["id"] == 1);

    const auto found = client.Get("/contacts/1");

    REQUIRE(static_cast<bool>(found));
    CHECK(found->status == 200);
    CHECK(json::parse(found->body)["name"] == "Ana Pop");

    const auto removed = client.Delete("/contacts/1");

    REQUIRE(static_cast<bool>(removed));
    CHECK(removed->status == 204);
    CHECK(removed->body.empty());

    const auto missing = client.Get("/contacts/1");

    REQUIRE(static_cast<bool>(missing));
    CHECK(missing->status == 404);
}

TEST_CASE("HTTP duplicate email returns conflict") {
    HttpTestServer api;
    httplib::Client client("127.0.0.1", api.port);

    const auto first = CreateContact(
        client, "Ana", "ana@example.com", "work");

    REQUIRE(static_cast<bool>(first));
    REQUIRE(first->status == 201);

    const auto duplicate = CreateContact(
        client, "Maria", "ANA@EXAMPLE.COM", "family");

    REQUIRE(static_cast<bool>(duplicate));
    CHECK(duplicate->status == 409);
    CHECK(json::parse(duplicate->body)["error"] == "conflict");
}

TEST_CASE("HTTP invalid contact returns bad request") {
    HttpTestServer api;
    httplib::Client client("127.0.0.1", api.port);

    const auto response = CreateContact(
        client, "", "invalid-email", "work");

    REQUIRE(static_cast<bool>(response));
    CHECK(response->status == 400);
    CHECK(json::parse(response->body)["error"] == "validation");
}

TEST_CASE("HTTP malformed JSON returns bad request") {
    HttpTestServer api;
    httplib::Client client("127.0.0.1", api.port);

    const auto response = client.Post(
        "/contacts", "{invalid", "application/json");

    REQUIRE(static_cast<bool>(response));
    CHECK(response->status == 400);
}

TEST_CASE("HTTP large contact IDs return not found") {
    HttpTestServer api;
    httplib::Client client("127.0.0.1", api.port);

    const auto found = client.Get(
        "/contacts/99999999999999999999");

    REQUIRE(static_cast<bool>(found));
    CHECK(found->status == 404);

    const auto removed = client.Delete(
        "/contacts/99999999999999999999");

    REQUIRE(static_cast<bool>(removed));
    CHECK(removed->status == 404);
}

TEST_CASE("HTTP reset clears contacts") {
    HttpTestServer api;
    httplib::Client client("127.0.0.1", api.port);

    const auto created = CreateContact(
        client, "Ana", "ana@example.com", "work");

    REQUIRE(static_cast<bool>(created));
    REQUIRE(created->status == 201);

    const auto reset = client.Post(
        "/reset", "", "application/json");

    REQUIRE(static_cast<bool>(reset));
    CHECK(reset->status == 204);

    const auto contacts = client.Get("/contacts");

    REQUIRE(static_cast<bool>(contacts));
    CHECK(contacts->status == 200);
    CHECK(json::parse(contacts->body).empty());
}


TEST_CASE("HTTP contacts are sorted and filtered") {
    HttpTestServer api;
    httplib::Client client("127.0.0.1", api.port);

    const auto a = CreateContact(
        client, "Zana", "zana@example.com", "family");

    const auto b = CreateContact(
        client, "Mihai", "mihai@example.com", "work");

    const auto c = CreateContact(
        client, "Ana", "ana@example.com", "work");

    REQUIRE(static_cast<bool>(a));
    REQUIRE(static_cast<bool>(b));
    REQUIRE(static_cast<bool>(c));

    REQUIRE(a->status == 201);
    REQUIRE(b->status == 201);
    REQUIRE(c->status == 201);

    const auto response = client.Get("/contacts");

    REQUIRE(static_cast<bool>(response));
    CHECK(response->status == 200);

    const auto contacts = json::parse(response->body);

    REQUIRE(contacts.size() == 3);
    CHECK(contacts[0]["name"] == "Ana");
    CHECK(contacts[1]["name"] == "Mihai");
    CHECK(contacts[2]["name"] == "Zana");

    const auto filtered = client.Get(
        "/contacts?category=work&q=ANA");

    REQUIRE(static_cast<bool>(filtered));
    CHECK(filtered->status == 200);

    const auto result = json::parse(filtered->body);

    REQUIRE(result.size() == 1);
    CHECK(result[0]["name"] == "Ana");
}

TEST_CASE("HTTP stats count contacts by category") {
    HttpTestServer api;
    httplib::Client client("127.0.0.1", api.port);

    const auto a = CreateContact(
        client, "Ana", "ana@example.com", "work");

    const auto b = CreateContact(
        client, "Mihai", "mihai@example.com", "work");

    const auto c = CreateContact(
        client, "Maria", "maria@example.com", "family");

    REQUIRE(static_cast<bool>(a));
    REQUIRE(static_cast<bool>(b));
    REQUIRE(static_cast<bool>(c));

    REQUIRE(a->status == 201);
    REQUIRE(b->status == 201);
    REQUIRE(c->status == 201);

    const auto response = client.Get("/stats");

    REQUIRE(static_cast<bool>(response));
    CHECK(response->status == 200);

    const auto stats = json::parse(response->body);

    CHECK(stats["total"] == 3);
    CHECK(stats["by_category"]["work"] == 2);
    CHECK(stats["by_category"]["family"] == 1);
}

TEST_CASE("HTTP home page and unknown route") {
    HttpTestServer api;
    httplib::Client client("127.0.0.1", api.port);

    const auto home = client.Get("/");

    REQUIRE(static_cast<bool>(home));
    CHECK(home->status == 200);
    CHECK(home->body.find(kAppName) != std::string::npos);

    const auto missing = client.Get("/unknown");

    REQUIRE(static_cast<bool>(missing));
    CHECK(missing->status == 404);
    CHECK(json::parse(missing->body)["error"] == "not_found");
}

TEST_CASE("HTTP missing fields return bad request") {
    HttpTestServer api;
    httplib::Client client("127.0.0.1", api.port);

    const auto response = client.Post(
        "/contacts", "{}", "application/json");

    REQUIRE(static_cast<bool>(response));
    CHECK(response->status == 400);
}