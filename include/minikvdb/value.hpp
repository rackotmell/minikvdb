#pragma once

#include <boost/serialization/access.hpp>
#include <boost/variant/variant.hpp>
#include <ostream>
#include <string>

namespace minikvdb
{

class Value
{
public:
    using Variant = boost::variant<int, double, std::string>;

    Value() = default;
    Value(Variant val);

    std::string toString() const;

    bool operator==(const Value& other) const;

private:
    friend class boost::serialization::access;
    template <class Archive> void serialize(Archive& ar, const unsigned int) { ar & m_val; }

    Variant m_val;
};

inline std::ostream& operator<<(std::ostream& os, const Value& val)
{
    os << val.toString();
    return os;
}

} // namespace minikvdb