#pragma once

#include <boost/asio.hpp>
#include <cstdint>

namespace minikvdb
{

class Storage;
class Repository;

void runServer(Storage& storage, Repository& repository, uint16_t port,
               boost::asio::io_context& io);

} // namespace minikvdb
