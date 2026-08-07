#include "minikvdb/repository.hpp"

#include "minikvdb/repositoryerrorcategory.hpp"
#include "minikvdb/serializer.hpp"
#include "minikvdb/storage.hpp"

#include <boost/filesystem/operations.hpp>
#include <fstream>
#include <iostream>

namespace minikvdb
{

bool Repository::open(const boost::filesystem::path& dbDir, boost::system::error_code& ec)
{
    boost::filesystem::create_directories(dbDir, ec);
    if (ec) {
        std::cerr << "filesystem error: " << ec.message() << "\n";
        ec = RepositoryErrorCategory::getErrorCode(RepositoryError::DirectoryCreationFailed);
        return false;
    }

    m_dbDir = dbDir;
    m_snapshotPath = dbDir / "snapshot.db";
    m_tmpPath = dbDir / "snapshot.tmp";

    ec.clear();
    return true;
}

bool Repository::load(Storage& storage, boost::system::error_code& ec)
{
    if (!boost::filesystem::exists(m_snapshotPath)) {
        ec.clear();
        return true;
    }

    std::ifstream ifs(m_snapshotPath, std::ios::binary);
    if (!ifs.is_open()) {
        ec = RepositoryErrorCategory::getErrorCode(RepositoryError::SnapshotReadFailed);
        return false;
    }

    Serializer serializer;
    auto entries = serializer.load(ifs, ec);
    if (ec) {
        std::cerr << "serializer error: " << ec.message() << "\n";
        ec = RepositoryErrorCategory::getErrorCode(RepositoryError::SnapshotReadFailed);
        return false;
    }

    storage.restore(entries);
    ec.clear();
    return true;
}

bool Repository::save(const Storage& storage, boost::system::error_code& ec)
{
    {
        std::ofstream ofs(m_tmpPath, std::ios::binary | std::ios::trunc);
        if (!ofs.is_open()) {
            ec = RepositoryErrorCategory::getErrorCode(RepositoryError::SnapshotWriteFailed);
            return false;
        }

        Serializer serializer;
        auto entries = storage.snapshot();
        if (!serializer.save(entries, ofs, ec)) {
            std::cerr << "serializer error: " << ec.message() << "\n";
            ec = RepositoryErrorCategory::getErrorCode(RepositoryError::SnapshotWriteFailed);
            boost::system::error_code removeEc;
            boost::filesystem::remove(m_tmpPath, removeEc);
            return false;
        }
    }

    boost::filesystem::rename(m_tmpPath, m_snapshotPath, ec);
    if (ec) {
        std::cerr << "filesystem error: " << ec.message() << "\n";
        boost::system::error_code removeEc;
        boost::filesystem::remove(m_tmpPath, removeEc);
        ec = RepositoryErrorCategory::getErrorCode(RepositoryError::SnapshotRenameFailed);
        return false;
    }

    ec.clear();
    return true;
}

const boost::filesystem::path& Repository::dbDir() const { return m_dbDir; }

const boost::filesystem::path& Repository::snapshotPath() const { return m_snapshotPath; }

} // namespace minikvdb
