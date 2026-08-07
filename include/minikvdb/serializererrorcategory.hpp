#pragma once

#include <boost/system/error_code.hpp>
#include <string>


namespace minikvdb
{

enum class SerializerError {
    Ok = 0,
    InvalidArchive,
    UnsupportedVersion,
    IoError,
};


class SerializerErrorCategory final : public boost::system::error_category
{
public:
    const char* name() const noexcept override { return "minikvdb::serializer"; }

    std::string message(int value) const override
    {
        switch (static_cast<SerializerError>(value)) {
        case SerializerError::Ok:
            return "success";
        case SerializerError::InvalidArchive:
            return "invalid archive";
        case SerializerError::UnsupportedVersion:
            return "unsupported version";
        case SerializerError::IoError:
            return "IO error";
        default:
            return "unknown error";
        }
    }

    static boost::system::error_code getErrorCode(SerializerError error)
    {
        static const SerializerErrorCategory category;


        return boost::system::error_code{static_cast<int>(error), category};
    }
};

} // namespace minikvdb