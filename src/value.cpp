#include <minikvdb/value.hpp>

#include <boost/variant/detail/apply_visitor_binary.hpp>
#include <boost/variant/static_visitor.hpp>
#include <string>
#include <utility>

namespace minikvdb
{

struct ToStringVisitor : public boost::static_visitor<std::string> {
    std::string operator()(const int i) const { return std::to_string(i); }
    std::string operator()(const double d) const { return std::to_string(d); }
    std::string operator()(const std::string& str) const { return str; }
};

struct EqualVisitor : public boost::static_visitor<bool> {
    bool operator()(const int a, const int b) const { return a == b; }
    bool operator()(const double a, const double b) const { return a == b; }
    bool operator()(const std::string& a, const std::string& b) const { return a == b; }

    template <typename T, typename U>
    bool operator()([[maybe_unused]] const T a, [[maybe_unused]] const U b) const
    {
        return false;
    }
};

Value::Value(Variant val) : m_val(std::move(val)) {}

std::string Value::toString() const { return boost::apply_visitor(ToStringVisitor(), m_val); }

bool Value::operator==(const Value& other) const
{
    return boost::apply_visitor(EqualVisitor(), m_val, other.m_val);
}

} // namespace minikvdb