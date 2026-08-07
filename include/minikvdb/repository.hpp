#pragma once

#include <boost/filesystem/path.hpp>
#include <boost/system/error_code.hpp>

namespace minikvdb
{

class Storage;

class Repository
{
public:
    bool open(const boost::filesystem::path& dbDir, boost::system::error_code& ec);
    bool load(Storage& storage, boost::system::error_code& ec);
    bool save(const Storage& storage, boost::system::error_code& ec);

    const boost::filesystem::path& dbDir() const;
    const boost::filesystem::path& snapshotPath() const;

private:
    boost::filesystem::path m_dbDir;
    boost::filesystem::path m_snapshotPath;
    boost::filesystem::path m_tmpPath;
};

} // namespace minikvdb
