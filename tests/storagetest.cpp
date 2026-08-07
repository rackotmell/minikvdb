#include "util.hpp"

#include <minikvdb/storage.hpp>
#include <minikvdb/value.hpp>

#include <boost/chrono.hpp>
#include <boost/optional/optional.hpp>
#include <string>
#include <thread>

using boost::chrono::seconds;
using minikvdb::Storage;
using minikvdb::Value;

static void testEmptySize()
{
    Storage s(10);
    CHECK(s.size() == 0);
}

static void testSetGet()
{
    Storage s(10);
    s.set("int", Value(42), boost::none);
    s.set("dbl", Value(3.14), boost::none);
    s.set("str", Value(std::string("hello")), boost::none);

    CHECK(s.get("int") == Value(42));
    CHECK(s.get("dbl") == Value(3.14));
    CHECK(s.get("str") == Value(std::string("hello")));
    CHECK(s.size() == 3);
}

static void testGetMissing()
{
    Storage s(10);
    CHECK(!s.get("nothing"));
    CHECK(s.get("nothing") == boost::none);
}

static void testOverwrite()
{
    Storage s(10);
    s.set("k", Value(1), boost::none);
    s.set("k", Value("two"), boost::none);

    CHECK(s.get("k") == Value(std::string("two")));
    CHECK(s.size() == 1);
}

static void testDelExisting()
{
    Storage s(10);
    s.set("k", Value(1), boost::none);

    CHECK(s.del("k"));
    CHECK(!s.get("k"));
    CHECK(s.size() == 0);
}

static void testDelMissing()
{
    Storage s(10);
    CHECK(!s.del("k"));
}

static void testDelMultiple()
{
    Storage s(10);
    s.set("a", Value(1), boost::none);
    s.set("b", Value(2), boost::none);
    s.set("c", Value(3), boost::none);

    CHECK(s.del("b"));
    CHECK(!s.get("b"));
    CHECK(s.get("a") == Value(1));
    CHECK(s.get("c") == Value(3));
    CHECK(s.size() == 2);
}

static void testExpireSetsDeadline()
{
    Storage s(10);
    s.set("k", Value(1), boost::none);
    CHECK(s.expire("k", seconds(1)));
    CHECK(s.get("k") == Value(1));

    std::this_thread::sleep_for(std::chrono::seconds(2));
    CHECK(!s.get("k"));
}

static void testExpireMissing()
{
    Storage s(10);
    CHECK(!s.expire("missing", seconds(1)));
}

static void testTtl()
{
    Storage s(10);
    s.set("short", Value(1), boost::make_optional(seconds(1)));
    s.set("long", Value(2), boost::none);

    CHECK(s.get("short") == Value(1));
    CHECK(s.get("long") == Value(2));

    std::this_thread::sleep_for(std::chrono::seconds(2));
    CHECK(!s.get("short"));
    CHECK(s.get("long") == Value(2));
    CHECK(s.size() == 1);
}

static void testSizeDropsExpired()
{
    Storage s(10);
    s.set("gone", Value(1), boost::make_optional(seconds(1)));
    CHECK(s.size() == 1);

    std::this_thread::sleep_for(std::chrono::seconds(2));
    CHECK(s.size() == 0);
}

static void testEvictionOldestFirst()
{
    Storage s(2);
    s.set("a", Value(1), boost::none);
    s.set("b", Value(2), boost::none);

    s.set("c", Value(3), boost::none);
    CHECK(!s.get("a"));
    CHECK(s.get("b") == Value(2));
    CHECK(s.get("c") == Value(3));
    CHECK(s.size() == 2);
}

static void testGetUpdatesLruOrder()
{
    Storage s(2);
    s.set("a", Value(1), boost::none);
    s.set("b", Value(2), boost::none);

    CHECK(s.get("a") == Value(1));

    s.set("c", Value(3), boost::none);
    CHECK(s.get("a") == Value(1));
    CHECK(!s.get("b"));
    CHECK(s.get("c") == Value(3));
}

static void testEvictionCapsAtMax()
{
    Storage s(3);
    for (int i = 0; i < 100; ++i) {
        s.set(std::to_string(i), Value(i), boost::none);
        CHECK(s.size() <= 3);
    }
    CHECK(s.size() == 3);
}

static void testZeroMaxCapacity()
{
    Storage s(0);
    s.set("a", Value(1), boost::none);
    CHECK(s.size() == 1);
    CHECK(s.get("a"));
}

int main()
{
    testEmptySize();
    testSetGet();
    testGetMissing();
    testOverwrite();
    testDelExisting();
    testDelMissing();
    testDelMultiple();
    testExpireSetsDeadline();
    testExpireMissing();
    testTtl();
    testSizeDropsExpired();
    testEvictionOldestFirst();
    testGetUpdatesLruOrder();
    testEvictionCapsAtMax();
    testZeroMaxCapacity();
    return testutil::testSummary();
}
