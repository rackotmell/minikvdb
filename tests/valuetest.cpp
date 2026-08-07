#include "util.hpp"

#include <minikvdb/value.hpp>

#include <sstream>
#include <string>

using minikvdb::Value;

static void testToStringInt()
{
    CHECK(Value(42).toString() == "42");
    CHECK(Value(0).toString() == "0");
    CHECK(Value(-7).toString() == "-7");
}

static void testToStringDouble()
{
    CHECK(Value(3.14).toString() == "3.140000");
    CHECK(Value(0.0).toString() == "0.000000");
    CHECK(Value(-2.5).toString() == "-2.500000");
}

static void testToStringString()
{
    CHECK(Value(std::string("hello")).toString() == "hello");
    CHECK(Value(std::string("")).toString() == "");
}

static void testEqualSameType()
{
    CHECK(Value(42) == Value(42));
    CHECK(Value(3.14) == Value(3.14));
    CHECK(Value(std::string("abc")) == Value(std::string("abc")));
}

static void testNotEqualSameType()
{
    CHECK(!(Value(1) == Value(2)));
    CHECK(!(Value(1.5) == Value(2.5)));
    CHECK(!(Value(std::string("a")) == Value(std::string("b"))));
}

static void testNotEqualDifferentType()
{
    CHECK(!(Value(1) == Value(1.0)));
    CHECK(!(Value(1) == Value(std::string("1"))));
    CHECK(!(Value(1.5) == Value(std::string("1.5"))));
}

static void testSelfEqual()
{
    const Value v(10);
    CHECK(v == v);
}

static void testStreamOperator()
{
    std::ostringstream oss;
    oss << Value(42);
    CHECK(oss.str() == "42");

    oss.str("");
    oss << Value(std::string("value"));
    CHECK(oss.str() == "value");
}

int main() {
    testToStringInt();
    testToStringDouble();
    testToStringString();
    testEqualSameType();
    testNotEqualSameType();
    testNotEqualDifferentType();
    testSelfEqual();
    testStreamOperator();
    return testutil::testSummary();
}
