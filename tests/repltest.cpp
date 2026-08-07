#include "util.hpp"

#include <minikvdb/repl.hpp>
#include <minikvdb/repository.hpp>
#include <minikvdb/storage.hpp>
#include <minikvdb/value.hpp>

#include <boost/chrono.hpp>
#include <boost/filesystem.hpp>
#include <boost/system/error_code.hpp>
#include <sstream>
#include <string>

namespace fs = boost::filesystem;

using namespace minikvdb;

static const fs::path testDir = fs::temp_directory_path() / "minikv_repl_test";

struct TestRepo {
    Repository repo;
    TestRepo()
    {
        boost::system::error_code ec;
        repo.open(testDir, ec);
    }
    ~TestRepo()
    {
        boost::system::error_code ec;
        fs::remove_all(testDir, ec);
    }
};

static void testEmptyCommand()
{
    TestRepo tr;
    Storage s(10);
    auto r = repl::executeLine(s, tr.repo, "");
    CHECK(!r.ok);
    CHECK(r.message == "empty command");
    CHECK(!r.quit);
}

static void testWhitespaceOnly()
{
    TestRepo tr;
    Storage s(10);
    auto r = repl::executeLine(s, tr.repo, "   ");
    CHECK(!r.ok);
    CHECK(r.message == "empty command");
}

static void testUnknownCommand()
{
    TestRepo tr;
    Storage s(10);
    auto r = repl::executeLine(s, tr.repo, "FOO bar");
    CHECK(!r.ok);
    CHECK(r.message == "unknown command");
}

static void testQuitCommand()
{
    TestRepo tr;
    Storage s(10);
    auto r = repl::executeLine(s, tr.repo, "QUIT");
    CHECK(r.quit);
}

static void testSetGet()
{
    TestRepo tr;
    Storage s(10);
    auto setResp = repl::executeLine(s, tr.repo, "SET name 42");
    CHECK(setResp.ok);
    CHECK(setResp.message == "OK");

    auto getResp = repl::executeLine(s, tr.repo, "GET name");
    CHECK(getResp.ok);
    CHECK(getResp.message == "42");
}

static void testSetWithTTL()
{
    TestRepo tr;
    Storage s(10);
    auto r = repl::executeLine(s, tr.repo, "SET k v 60");
    CHECK(r.ok);
    CHECK(r.message == "OK");
    CHECK(repl::executeLine(s, tr.repo, "GET k").ok);
}

static void testSetMissingArgs()
{
    TestRepo tr;
    Storage s(10);
    CHECK(!repl::executeLine(s, tr.repo, "SET").ok);
    CHECK(!repl::executeLine(s, tr.repo, "SET key").ok);
}

static void testSetInvalidTTL()
{
    TestRepo tr;
    Storage s(10);
    auto r = repl::executeLine(s, tr.repo, "SET k v abc");
    CHECK(!r.ok);
    CHECK(r.message == "invalid TTL");
}

static void testSetNegativeTTL()
{
    TestRepo tr;
    Storage s(10);
    auto r = repl::executeLine(s, tr.repo, "SET k v -5");
    CHECK(!r.ok);
    CHECK(r.message == "TTL must be positive");
}

static void testGetMissing()
{
    TestRepo tr;
    Storage s(10);
    auto r = repl::executeLine(s, tr.repo, "GET missing");
    CHECK(!r.ok);
    CHECK(r.message == "not found");
}

static void testGetMissingArgs()
{
    TestRepo tr;
    Storage s(10);
    CHECK(!repl::executeLine(s, tr.repo, "GET").ok);
}

static void testDelExisting()
{
    TestRepo tr;
    Storage s(10);
    repl::executeLine(s, tr.repo, "SET k v");
    auto r = repl::executeLine(s, tr.repo, "DEL k");
    CHECK(r.ok);
    CHECK(r.message == "OK");
    CHECK(!repl::executeLine(s, tr.repo, "GET k").ok);
}

static void testDelMissing()
{
    TestRepo tr;
    Storage s(10);
    auto r = repl::executeLine(s, tr.repo, "DEL missing");
    CHECK(!r.ok);
    CHECK(r.message == "not found");
}

static void testDelMissingArgs()
{
    TestRepo tr;
    Storage s(10);
    CHECK(!repl::executeLine(s, tr.repo, "DEL").ok);
}

static void testExpireExisting()
{
    TestRepo tr;
    Storage s(10);
    repl::executeLine(s, tr.repo, "SET k v");
    auto r = repl::executeLine(s, tr.repo, "EXPIRE k 60");
    CHECK(r.ok);
    CHECK(r.message == "OK");
}

static void testExpireMissing()
{
    TestRepo tr;
    Storage s(10);
    auto r = repl::executeLine(s, tr.repo, "EXPIRE missing 60");
    CHECK(!r.ok);
    CHECK(r.message == "not found");
}

static void testExpireMissingArgs()
{
    TestRepo tr;
    Storage s(10);
    CHECK(!repl::executeLine(s, tr.repo, "EXPIRE").ok);
    CHECK(!repl::executeLine(s, tr.repo, "EXPIRE k").ok);
}

static void testExpireInvalidTTL()
{
    TestRepo tr;
    Storage s(10);
    repl::executeLine(s, tr.repo, "SET k v");
    auto r = repl::executeLine(s, tr.repo, "EXPIRE k abc");
    CHECK(!r.ok);
    CHECK(r.message == "invalid TTL");
}

static void testSize()
{
    TestRepo tr;
    Storage s(10);
    CHECK(repl::executeLine(s, tr.repo, "SIZE").message == "0");
    repl::executeLine(s, tr.repo, "SET a 1");
    repl::executeLine(s, tr.repo, "SET b 2");
    CHECK(repl::executeLine(s, tr.repo, "SIZE").message == "2");
}

static void testDumpSavesSnapshot()
{
    TestRepo tr;
    Storage s(10);
    repl::executeLine(s, tr.repo, "SET k 42");

    auto r = repl::executeLine(s, tr.repo, "DUMP");
    CHECK(r.ok);
    CHECK(r.message == "OK");
    CHECK(fs::exists(tr.repo.snapshotPath()));
}

static void testDumpRoundtrip()
{
    TestRepo tr;
    Storage s(10);
    repl::executeLine(s, tr.repo, "SET a 1");
    repl::executeLine(s, tr.repo, "SET b \"hello\"");
    repl::executeLine(s, tr.repo, "DUMP");

    Storage loaded(10);
    boost::system::error_code ec;
    tr.repo.load(loaded, ec);
    CHECK(!ec);
    CHECK(loaded.size() == 2);
    CHECK(loaded.get("a") == Value(1));
    CHECK(loaded.get("b") == Value(std::string("hello")));
}

static void testParseValueInt()
{
    auto v = repl::parseValue("42");
    CHECK(v == Value(42));
}

static void testParseValueNegativeInt()
{
    auto v = repl::parseValue("-7");
    CHECK(v == Value(-7));
}

static void testParseValueDouble()
{
    auto v = repl::parseValue("3.14");
    CHECK(v == Value(3.14));
}

static void testParseValueString()
{
    auto v = repl::parseValue("hello");
    CHECK(v == Value(std::string("hello")));
}

static void testParseValueStringWithDigits()
{
    auto v = repl::parseValue("abc123");
    CHECK(v == Value(std::string("abc123")));
}

static void testTokenizeSimple()
{
    auto tokens = repl::tokenizeLine("SET name 42");
    CHECK(tokens.size() == 3);
    CHECK(tokens[0] == "SET");
    CHECK(tokens[1] == "name");
    CHECK(tokens[2] == "42");
}

static void testTokenizeQuoted()
{
    auto tokens = repl::tokenizeLine("SET name \"hello world\"");
    CHECK(tokens.size() == 3);
    CHECK(tokens[0] == "SET");
    CHECK(tokens[1] == "name");
    CHECK(tokens[2] == "hello world");
}

static void testTokenizeQuotedMiddle()
{
    auto tokens = repl::tokenizeLine("SET \"my key\" 42");
    CHECK(tokens.size() == 3);
    CHECK(tokens[0] == "SET");
    CHECK(tokens[1] == "my key");
    CHECK(tokens[2] == "42");
}

static void testTokenizeExtraSpaces()
{
    auto tokens = repl::tokenizeLine("  SET   name   42  ");
    CHECK(tokens.size() == 3);
    CHECK(tokens[0] == "SET");
    CHECK(tokens[1] == "name");
    CHECK(tokens[2] == "42");
}

static void testTokenizeEmpty()
{
    auto tokens = repl::tokenizeLine("");
    CHECK(tokens.empty());
}

static void testSetQuotedValue()
{
    TestRepo tr;
    Storage s(10);
    auto setResp = repl::executeLine(s, tr.repo, "SET name \"hello world\"");
    CHECK(setResp.ok);

    auto getResp = repl::executeLine(s, tr.repo, "GET name");
    CHECK(getResp.ok);
    CHECK(getResp.message == "hello world");
}

static void testSetIntValue()
{
    TestRepo tr;
    Storage s(10);
    repl::executeLine(s, tr.repo, "SET k 42");
    CHECK(repl::executeLine(s, tr.repo, "GET k").message == "42");
}

static void testSetDoubleValue()
{
    TestRepo tr;
    Storage s(10);
    repl::executeLine(s, tr.repo, "SET k 3.14");
    CHECK(repl::executeLine(s, tr.repo, "GET k").message == "3.140000");
}

static void testSetStringValue()
{
    TestRepo tr;
    Storage s(10);
    repl::executeLine(s, tr.repo, "SET k hello");
    CHECK(repl::executeLine(s, tr.repo, "GET k").message == "hello");
}

static void testCommandCaseInsensitive()
{
    TestRepo tr;
    Storage s(10);
    repl::executeLine(s, tr.repo, "set a 1");
    CHECK(repl::executeLine(s, tr.repo, "get a").message == "1");

    repl::executeLine(s, tr.repo, "SET b 2");
    CHECK(repl::executeLine(s, tr.repo, "GET b").message == "2");

    repl::executeLine(s, tr.repo, "Set c 3");
    CHECK(repl::executeLine(s, tr.repo, "Get c").message == "3");
}

static void testReplLoop()
{
    TestRepo tr;
    Storage s(10);
    std::istringstream in("SET x 10\nGET x\nSIZE\nQUIT\n");
    std::ostringstream out;
    repl::runRepl(s, tr.repo, out, in);

    std::string output = out.str();
    CHECK(output.find("OK") != std::string::npos);
    CHECK(output.find("10") != std::string::npos);
    CHECK(output.find("1") != std::string::npos);
}

static void testReplQuitStopsLoop()
{
    TestRepo tr;
    Storage s(10);
    std::istringstream in("QUIT\nSET y 99\n");
    std::ostringstream out;
    repl::runRepl(s, tr.repo, out, in);

    CHECK(!repl::executeLine(s, tr.repo, "GET y").ok);
}

int main()
{
    testEmptyCommand();
    testWhitespaceOnly();
    testUnknownCommand();
    testQuitCommand();
    testSetGet();
    testSetWithTTL();
    testSetMissingArgs();
    testSetInvalidTTL();
    testSetNegativeTTL();
    testGetMissing();
    testGetMissingArgs();
    testDelExisting();
    testDelMissing();
    testDelMissingArgs();
    testExpireExisting();
    testExpireMissing();
    testExpireMissingArgs();
    testExpireInvalidTTL();
    testSize();
    testDumpSavesSnapshot();
    testDumpRoundtrip();
    testParseValueInt();
    testParseValueNegativeInt();
    testParseValueDouble();
    testParseValueString();
    testParseValueStringWithDigits();
    testTokenizeSimple();
    testTokenizeQuoted();
    testTokenizeQuotedMiddle();
    testTokenizeExtraSpaces();
    testTokenizeEmpty();
    testSetQuotedValue();
    testSetIntValue();
    testSetDoubleValue();
    testSetStringValue();
    testCommandCaseInsensitive();
    testReplLoop();
    testReplQuitStopsLoop();
    return testutil::testSummary();
}
