#include "util.hpp"

#include <minikvdb/repository.hpp>
#include <minikvdb/repositoryerrorcategory.hpp>
#include <minikvdb/storage.hpp>
#include <minikvdb/value.hpp>

#include <boost/filesystem.hpp>
#include <boost/optional/optional.hpp>

namespace fs = boost::filesystem;

using namespace minikvdb;

static const fs::path testDir = fs::temp_directory_path() / "minikv_repository_test";

static void cleanup()
{
    boost::system::error_code ec;
    fs::remove_all(testDir, ec);
}

static void testOpenCreatesDirectory()
{
    cleanup();

    Repository repo;
    boost::system::error_code ec;

    CHECK(repo.open(testDir, ec));
    CHECK(!ec);
    CHECK(fs::is_directory(testDir));
}

static void testOpenExistingDirectory()
{
    cleanup();

    fs::create_directories(testDir);

    Repository repo;
    boost::system::error_code ec;
    CHECK(repo.open(testDir, ec));
    CHECK(!ec);
}

static void testSnapshotPath()
{
    cleanup();

    Repository repo;
    boost::system::error_code ec;
    repo.open(testDir, ec);

    CHECK(repo.snapshotPath() == testDir / "snapshot.db");
}

static void testSaveAndLoadEmpty()
{
    cleanup();

    Repository repo;
    boost::system::error_code ec;
    repo.open(testDir, ec);

    Storage storage(10);
    CHECK(repo.save(storage, ec));
    CHECK(!ec);
    CHECK(fs::exists(repo.snapshotPath()));

    Storage loaded(10);
    CHECK(repo.load(loaded, ec));
    CHECK(!ec);
    CHECK(loaded.size() == 0);
}

static void testSaveAndLoadWithData()
{
    cleanup();

    Repository repo;
    boost::system::error_code ec;
    repo.open(testDir, ec);

    Storage storage(10);
    storage.set("a", Value(42), boost::none);
    storage.set("b", Value(std::string("hello")), boost::none);
    CHECK(repo.save(storage, ec));

    Storage loaded(10);
    CHECK(repo.load(loaded, ec));
    CHECK(loaded.size() == 2);
    CHECK(loaded.get("a") == Value(42));
    CHECK(loaded.get("b") == Value(std::string("hello")));
}

static void testLoadNoSnapshot()
{
    cleanup();

    Repository repo;
    boost::system::error_code ec;
    repo.open(testDir, ec);

    Storage loaded(10);
    CHECK(repo.load(loaded, ec));
    CHECK(!ec);
    CHECK(loaded.size() == 0);
}

static void testSaveOverwritesExisting()
{
    cleanup();

    Repository repo;
    boost::system::error_code ec;
    repo.open(testDir, ec);

    Storage storage(10);
    storage.set("key", Value(1), boost::none);
    CHECK(repo.save(storage, ec));

    storage.set("key", Value(99), boost::none);
    CHECK(repo.save(storage, ec));

    Storage loaded(10);
    CHECK(repo.load(loaded, ec));
    CHECK(loaded.size() == 1);
    CHECK(loaded.get("key") == Value(99));
}

int main()
{
    testOpenCreatesDirectory();
    testOpenExistingDirectory();
    testSnapshotPath();
    testSaveAndLoadEmpty();
    testSaveAndLoadWithData();
    testLoadNoSnapshot();
    testSaveOverwritesExisting();
    return testutil::testSummary();
}
