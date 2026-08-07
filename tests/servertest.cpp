#include "util.hpp"

#include <minikvdb/repository.hpp>
#include <minikvdb/repl.hpp>
#include <minikvdb/server.hpp>
#include <minikvdb/storage.hpp>
#include <minikvdb/value.hpp>

#include <boost/asio.hpp>
#include <boost/filesystem.hpp>
#include <boost/system/error_code.hpp>
#include <string>
#include <thread>
#include <vector>

namespace asio = boost::asio;
using asio::ip::tcp;
namespace fs = boost::filesystem;

using namespace minikvdb;

static const fs::path testDir = fs::temp_directory_path() / "minikv_server_test";
static const uint16_t testPort = 12346;

static std::thread s_serverThread;
static asio::io_context* s_serverIo = nullptr;

namespace
{

class TestClient
{
public:
    TestClient() : m_socket(m_io)
    {
        m_socket.connect(tcp::endpoint(tcp::v4(), testPort));

        asio::streambuf buf;
        asio::read_until(m_socket, buf, '\n');
    }

    ~TestClient()
    {
        boost::system::error_code ec;
        m_socket.close(ec);
    }

    std::string send(const std::string& command)
    {
        asio::write(m_socket, asio::buffer(command + "\n"));

        asio::streambuf buf;
        boost::system::error_code ec;
        asio::read_until(m_socket, buf, '\n', ec);
        if (ec) return {};

        std::istream is(&buf);
        std::string line;
        std::getline(is, line);
        return line;
    }

private:
    asio::io_context m_io;
    tcp::socket m_socket;
};

static void startServer()
{
    static Storage storage(500);
    static Repository repo;

    boost::system::error_code ec;
    repo.open(testDir, ec);

    static asio::io_context io;
    s_serverIo = &io;

    s_serverThread = std::thread([&]() { runServer(storage, repo, testPort, io); });

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
}

static void stopServer()
{
    if (s_serverIo) {
        s_serverIo->stop();
    }
    s_serverThread.join();
    s_serverIo = nullptr;
    boost::system::error_code ec;
    fs::remove_all(testDir, ec);
}

} // anonymous namespace


static void testSetGet()
{
    TestClient client;
    CHECK(client.send("SET name 42") == "OK");
    CHECK(client.send("GET name") == "42");
}

static void testGetMissing()
{
    TestClient client;
    CHECK(client.send("GET missing") == "not found");
}

static void testDel()
{
    TestClient client;
    CHECK(client.send("SET k v") == "OK");
    CHECK(client.send("DEL k") == "OK");
    CHECK(client.send("GET k") == "not found");
}

static void testDelMissing()
{
    TestClient client;
    CHECK(client.send("DEL missing") == "not found");
}

static void testSize()
{
    TestClient client;
    auto before = std::stoi(client.send("SIZE"));
    CHECK(client.send("SET sz_a 1") == "OK");
    CHECK(client.send("SET sz_b 2") == "OK");
    CHECK(client.send("SIZE") == std::to_string(before + 2));
}

static void testQuitClosesConnection()
{
    TestClient client;
    CHECK(client.send("QUIT") == "");
}

static void testMultipleCommands()
{
    TestClient client;
    CHECK(client.send("SET x 10") == "OK");
    CHECK(client.send("GET x") == "10");
    CHECK(client.send("DEL x") == "OK");
    CHECK(client.send("GET x") == "not found");
}

static void testMultipleConnections()
{
    TestClient client1;
    TestClient client2;

    CHECK(client1.send("SET shared key1") == "OK");
    CHECK(client2.send("GET shared") == "key1");

    CHECK(client2.send("SET shared key2") == "OK");
    CHECK(client1.send("GET shared") == "key2");
}

static void testCaseInsensitive()
{
    TestClient client;
    CHECK(client.send("set ci_k 1") == "OK");
    CHECK(client.send("Get ci_k") == "1");
    CHECK(client.send("DEL ci_k") == "OK");
    CHECK(client.send("GET ci_k") == "not found");
}

static void testConcurrentWrites()
{
    constexpr int workers = 4;
    constexpr int perWorker = 100;

    std::vector<std::thread> threads;
    std::vector<std::vector<std::string>> results;
    for (int i = 0; i < workers; ++i) {
        results.push_back(std::vector<std::string>(perWorker));
    }

    for (int i = 0; i < workers; ++i) {
        threads.emplace_back([&results, i, res = &results[i]]() {
            TestClient client;
            for (int j = 0; j < perWorker; ++j) {
                std::string key = "conc_" + std::to_string(i) + std::to_string(j);
                std::string val = "val_" + std::to_string(i) + std::to_string(j);
                (*res)[j] = client.send("SET " + key + " " + val);
            }
        });
    }

    for (auto& t : threads) t.join();

    for (int i = 0; i < workers; ++i) {
        for (int j = 0; j < perWorker; ++j) {
            CHECK(results[i][j] == "OK");
        }
    }

    TestClient verifier;
    for (int i = 0; i < workers; ++i) {
        for (int j = 0; j < perWorker; ++j) {
            std::string key = "conc_" + std::to_string(i) + std::to_string(j);
            std::string expected = "val_" + std::to_string(i) + std::to_string(j);
            auto result = verifier.send("GET " + key);
            CHECK(result == expected);
        }
    }
}

int main()
{
    startServer();

    testSetGet();
    testGetMissing();
    testDel();
    testDelMissing();
    testSize();
    testQuitClosesConnection();
    testMultipleCommands();
    testMultipleConnections();
    testCaseInsensitive();
    testConcurrentWrites();

    stopServer();

    return testutil::testSummary();
}
