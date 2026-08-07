#include "minikvdb/storage.hpp"
#include "minikvdb/value.hpp"

#include <boost/chrono/duration.hpp>
#include <boost/chrono/system_clocks.hpp>
#include <boost/none.hpp>

#include <boost/thread/lock_guard.hpp>
#include <cstddef>
#include <cstdint>
#include <string>

namespace minikvdb
{

Storage::Storage(size_t maxSize) : m_maxSize(maxSize) {}

void Storage::set(const std::string& key, const Value& value, const boost::optional<Seconds>& ttl)
{
    const auto now = Clock::now();
    const auto expiry = ttl ? boost::make_optional(now + *ttl) : boost::none;

    boost::lock_guard lock(m_mutex);

    auto& byKey = m_container.get<ByKey>();
    auto it = m_container.find(key);
    if (it != byKey.end()) {
        m_container.modify(it, [&](Record& rec) {
            rec.value = value;
            rec.lastAccess = now;
            rec.expiry = expiry;
        });
    } else {
        m_container.emplace(key, value, now, expiry);
    }
    clearExpired();
    evict();
}

boost::optional<Value> Storage::get(const std::string& key)
{
    boost::lock_guard lock(m_mutex);

    auto& byKey = m_container.get<ByKey>();
    auto it = byKey.find(key);

    if (it == byKey.end()) return boost::none;

    auto now = Clock::now();
    if (it->expiry && it->expiry <= now) {
        byKey.erase(it);
        return boost::none;
    }

    Value value = it->value;
    m_container.modify(it, [&now](Record& rec) { rec.lastAccess = now; });
    return value;
}

bool Storage::del(const std::string& key)
{
    boost::lock_guard lock(m_mutex);

    auto& byKey = m_container.get<ByKey>();
    auto it = byKey.find(key);

    if (it == byKey.end()) return false;

    m_container.erase(it);
    return true;
}

bool Storage::expire(const std::string& key, const Seconds& ttl)
{
    boost::lock_guard lock(m_mutex);

    auto& byKey = m_container.get<ByKey>();
    auto it = byKey.find(key);

    if (it == byKey.end()) return false;

    auto deadline = Clock::now() + ttl;
    m_container.modify(it, [&deadline](Record& rec) { rec.expiry = deadline; });
    return true;
}

size_t Storage::size()
{
    boost::lock_guard lock(m_mutex);

    clearExpired();
    return m_container.size();
}

void Storage::evict()
{
    auto& byAccess = m_container.get<ByLastAccess>();
    while (m_maxSize > 0 && m_container.size() > m_maxSize) {
        byAccess.erase(byAccess.begin());
    }
}

void Storage::clearExpired()
{
    auto& byKey = m_container.get<ByKey>();
    for (auto it = byKey.begin(); it != byKey.end();) {
        if (it->expiry && *it->expiry <= Clock::now()) {
            it = byKey.erase(it);
        } else {
            ++it;
        }
    }
}

std::vector<SnapshotEntry> Storage::snapshot() const
{
    const auto now = Clock::now();
    std::vector<SnapshotEntry> out;

    for (const auto& rec : m_container.get<ByKey>()) {
        boost::optional<int64_t> ttl;
        if (rec.expiry) {
            auto remaining = *rec.expiry - now;
            if (remaining <= Seconds::zero()) {
                continue;
            } else {
                auto remainingSecs = boost::chrono::duration_cast<Seconds>(remaining);
                ttl = remainingSecs.count();
            }
        }
        out.push_back({rec.key, rec.value, ttl});
    }
    return out;
}

void Storage::restore(const std::vector<SnapshotEntry>& entries)
{
    const auto now = Clock::now();
    for (const auto& entry : entries) {
        auto expiry = entry.ttlRemaining ? boost::make_optional(now + Seconds(*entry.ttlRemaining))
                                         : boost::none;
        m_container.emplace(entry.key, entry.value, now, expiry);
    }
    clearExpired();
    evict();
}

} // namespace minikvdb
