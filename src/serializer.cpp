#include "minikvdb/serializer.hpp"

#include <boost/archive/text_iarchive.hpp>
#include <boost/archive/text_oarchive.hpp>
#include <boost/serialization/optional.hpp>
#include <boost/serialization/string.hpp>
#include <boost/serialization/variant.hpp>
#include <boost/serialization/vector.hpp>

#include "minikvdb/serializererrorcategory.hpp"


namespace minikvdb
{

struct Snapshot {
    int version;
    std::vector<SnapshotEntry> entries;
};

template <class Archive> void serialize(Archive& ar, Snapshot& s, const unsigned int)
{
    ar & s.version;
    ar & s.entries;
}

template <class Archive> void serialize(Archive& ar, SnapshotEntry& e, const unsigned int)
{
    ar & e.key;
    ar & e.value;
    ar & e.ttlRemaining;
}

bool Serializer::save(const std::vector<SnapshotEntry>& entries,
                      std::ostream& os,
                      boost::system::error_code& ec) const
{
    try {
        boost::archive::text_oarchive oa(os);
        oa << Snapshot{s_formatVersion, entries};
    } catch (const std::exception&) {
        ec = SerializerErrorCategory::getErrorCode(SerializerError::IoError);
        return false;
    }
    ec.clear();
    return true;
}

std::vector<SnapshotEntry> Serializer::load(std::istream& is, boost::system::error_code& ec) const
{
    try {
        boost::archive::text_iarchive ia(is);
        Snapshot s;
        ia >> s;

        if (s.version != s_formatVersion) {
            ec = SerializerErrorCategory::getErrorCode(SerializerError::UnsupportedVersion);
            return {};
        }
        ec.clear();
        return std::move(s.entries);
    } catch (const std::exception&) {
        ec = SerializerErrorCategory::getErrorCode(SerializerError::InvalidArchive);
        return {};
    }
}

} // namespace minikvdb