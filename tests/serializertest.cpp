#include "util.hpp"

#include <minikvdb/serializer.hpp>
#include <minikvdb/serializererrorcategory.hpp>
#include <minikvdb/value.hpp>

#include <boost/optional/optional.hpp>
#include <sstream>
#include <string>

using namespace minikvdb;

static void testRoundTripEmpty()
{
    Serializer ser;
    std::ostringstream oss;
    boost::system::error_code ec;

    CHECK(ser.save({}, oss, ec));
    CHECK(!ec);

    std::istringstream iss(oss.str());
    auto loaded = ser.load(iss, ec);
    CHECK(!ec);
    CHECK(loaded.empty());
}

static void testRoundTripIntValues()
{
    Serializer ser;
    std::ostringstream oss;
    boost::system::error_code ec;

    std::vector<SnapshotEntry> entries = {
        {"a", Value(1), boost::none},
        {"b", Value(42), boost::none},
        {"c", Value(-100), boost::none},
    };
    CHECK(ser.save(entries, oss, ec));

    std::istringstream iss(oss.str());
    auto loaded = ser.load(iss, ec);
    CHECK(!ec);
    CHECK(loaded.size() == 3);
    CHECK(loaded[0].key == "a");
    CHECK(loaded[0].value == Value(1));
    CHECK(loaded[1].key == "b");
    CHECK(loaded[1].value == Value(42));
    CHECK(loaded[2].key == "c");
    CHECK(loaded[2].value == Value(-100));
}

static void testRoundTripDoubleValues()
{
    Serializer ser;
    std::ostringstream oss;
    boost::system::error_code ec;

    std::vector<SnapshotEntry> entries = {
        {"pi", Value(3.14), boost::none},
        {"neg", Value(-2.5), boost::none},
    };
    CHECK(ser.save(entries, oss, ec));

    std::istringstream iss(oss.str());
    auto loaded = ser.load(iss, ec);
    CHECK(!ec);
    CHECK(loaded.size() == 2);
    CHECK(loaded[0].value == Value(3.14));
    CHECK(loaded[1].value == Value(-2.5));
}

static void testRoundTripStringValues()
{
    Serializer ser;
    std::ostringstream oss;
    boost::system::error_code ec;

    std::vector<SnapshotEntry> entries = {
        {"greeting", Value(std::string("hello")), boost::none},
        {"empty", Value(std::string("")), boost::none},
    };
    CHECK(ser.save(entries, oss, ec));

    std::istringstream iss(oss.str());
    auto loaded = ser.load(iss, ec);
    CHECK(!ec);
    CHECK(loaded.size() == 2);
    CHECK(loaded[0].value == Value(std::string("hello")));
    CHECK(loaded[1].value == Value(std::string("")));
}

static void testRoundTripWithTtl()
{
    Serializer ser;
    std::ostringstream oss;
    boost::system::error_code ec;

    std::vector<SnapshotEntry> entries = {
        {"expires", Value(1), boost::make_optional(300L)},
        {"persists", Value(2), boost::none},
    };
    CHECK(ser.save(entries, oss, ec));

    std::istringstream iss(oss.str());
    auto loaded = ser.load(iss, ec);
    CHECK(!ec);
    CHECK(loaded.size() == 2);
    CHECK(loaded[0].key == "expires");
    CHECK(loaded[0].ttlRemaining == boost::make_optional(300L));
    CHECK(loaded[1].key == "persists");
    CHECK(!loaded[1].ttlRemaining);
}

static void testLoadInvalidArchive()
{
    Serializer ser;
    std::istringstream iss("this is not a valid archive");
    boost::system::error_code ec;

    auto loaded = ser.load(iss, ec);
    CHECK(loaded.empty());
    CHECK(ec);
    CHECK(ec == SerializerErrorCategory::getErrorCode(SerializerError::InvalidArchive));
}

static void testLoadEmptyStream()
{
    Serializer ser;
    std::istringstream iss("");
    boost::system::error_code ec;

    auto loaded = ser.load(iss, ec);
    CHECK(loaded.empty());
    CHECK(ec);
    CHECK(ec == SerializerErrorCategory::getErrorCode(SerializerError::InvalidArchive));
}

static void testSaveClearsEc()
{
    Serializer ser;
    std::ostringstream oss;
    boost::system::error_code ec = SerializerErrorCategory::getErrorCode(SerializerError::IoError);

    CHECK(ser.save({}, oss, ec));
    CHECK(!ec);
}

static void testLoadClearsEc()
{
    Serializer ser;
    std::ostringstream oss;
    boost::system::error_code ec;

    ser.save({}, oss, ec);

    std::istringstream iss(oss.str());
    ec = SerializerErrorCategory::getErrorCode(SerializerError::IoError);
    ser.load(iss, ec);
    CHECK(!ec);
}

static void testSaveBadStream()
{
    Serializer ser;
    std::ostringstream oss;
    oss.setstate(std::ios::badbit);
    boost::system::error_code ec;

    CHECK(!ser.save({}, oss, ec));
    CHECK(ec);
    CHECK(ec == SerializerErrorCategory::getErrorCode(SerializerError::IoError));
}

int main()
{
    testRoundTripEmpty();
    testRoundTripIntValues();
    testRoundTripDoubleValues();
    testRoundTripStringValues();
    testRoundTripWithTtl();
    testLoadInvalidArchive();
    testLoadEmptyStream();
    testSaveClearsEc();
    testLoadClearsEc();
    testSaveBadStream();
    return testutil::testSummary();
}
