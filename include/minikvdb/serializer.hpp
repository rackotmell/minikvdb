#pragma once

#include "minikvdb/storage.hpp"

namespace minikvdb
{

class Serializer
{
public:
    bool save(const std::vector<SnapshotEntry>& entries,
              std::ostream& os,
              boost::system::error_code& ec) const;
    std::vector<SnapshotEntry> load(std::istream& is, boost::system::error_code& ec) const;

private:
    static constexpr int s_formatVersion = 1;
};


} // namespace minikvdb