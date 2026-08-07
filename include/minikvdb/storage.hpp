#pragma once

#include "minikvdb/value.hpp"

#include <boost/chrono/duration.hpp>
#include <boost/chrono/system_clocks.hpp>
#include <boost/multi_index/hashed_index.hpp>
#include <boost/multi_index/member.hpp>
#include <boost/multi_index/ordered_index.hpp>
#include <boost/multi_index/tag.hpp>
#include <boost/multi_index_container.hpp>
#include <boost/optional/optional.hpp>
#include <boost/thread/mutex.hpp>
#include <cstddef>
#include <string>

namespace minikvdb
{

struct SnapshotEntry {
    std::string key;
    Value value;
    boost::optional<int64_t> ttlRemaining;

    SnapshotEntry() = default;
    SnapshotEntry(std::string k, Value v, boost::optional<int64_t> t)
        : key(std::move(k)), value(std::move(v)), ttlRemaining(t)
    {
    }
};

class Storage
{
    using Clock = boost::chrono::steady_clock;
    using Seconds = boost::chrono::seconds;

public:
    explicit Storage(size_t maxSize);

    void set(const std::string& key, const Value& value, const boost::optional<Seconds>& ttl);

    boost::optional<Value> get(const std::string& key);
    bool del(const std::string& key);
    bool expire(const std::string& key, const Seconds& expiry);

    size_t size();

    std::vector<SnapshotEntry> snapshot() const;
    void restore(const std::vector<SnapshotEntry>& entries);

private:
    void evict();
    void clearExpired();

    struct Record {
        std::string key;
        Value value;
        Clock::time_point lastAccess;
        boost::optional<Clock::time_point> expiry;
    };
    struct ByKey {
    };
    struct ByLastAccess {
    };

    using HashedKey = boost::multi_index::hashed_unique<
        boost::multi_index::tag<ByKey>,
        boost::multi_index::member<Record, std::string, &Record::key>>;

    using OrderedLastAccess = boost::multi_index::ordered_non_unique<
        boost::multi_index::tag<ByLastAccess>,
        boost::multi_index::member<Record, Clock::time_point, &Record::lastAccess>>;

    using Container =
        boost::multi_index_container<Record,
                                     boost::multi_index::indexed_by<HashedKey, OrderedLastAccess>>;

    Container m_container;
    size_t m_maxSize;
    boost::mutex m_mutex;
};

} // namespace minikvdb
