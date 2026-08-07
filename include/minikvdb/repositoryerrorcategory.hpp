#pragma once

#include <boost/system/error_code.hpp>
#include <string>


namespace minikvdb
{

enum class RepositoryError {
    Ok = 0,
    DirectoryCreationFailed,
    SnapshotReadFailed,
    SnapshotWriteFailed,
    SnapshotRenameFailed,
};


class RepositoryErrorCategory final : public boost::system::error_category
{
public:
    const char* name() const noexcept override { return "minikvdb::repository"; }

    std::string message(int value) const override
    {
        switch (static_cast<RepositoryError>(value)) {
        case RepositoryError::Ok:
            return "success";
        case RepositoryError::DirectoryCreationFailed:
            return "failed to create database directory";
        case RepositoryError::SnapshotReadFailed:
            return "failed to read snapshot";
        case RepositoryError::SnapshotWriteFailed:
            return "failed to write snapshot";
        case RepositoryError::SnapshotRenameFailed:
            return "failed to rename snapshot file";
        default:
            return "unknown error";
        }
    }

    static boost::system::error_code getErrorCode(RepositoryError error)
    {
        static const RepositoryErrorCategory category;

        return boost::system::error_code{static_cast<int>(error), category};
    }
};

} // namespace minikvdb
