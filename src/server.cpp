#include "minikvdb/server.hpp"

#include "minikvdb/repl.hpp"
#include "minikvdb/repository.hpp"
#include "minikvdb/storage.hpp"

#include <boost/asio.hpp>
#include <boost/system/error_code.hpp>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace asio = boost::asio;
using asio::ip::tcp;

namespace minikvdb
{

namespace
{

std::vector<std::string> extractLines(asio::streambuf& buf)
{
    std::vector<std::string> lines;
    std::istream is(&buf);
    std::string line;
    while (std::getline(is, line)) {
        lines.push_back(std::move(line));
    }
    return lines;
}

class TcpSession : public std::enable_shared_from_this<TcpSession>
{
public:
    TcpSession(tcp::socket socket, Storage& storage, Repository& repository)
        : m_socket(std::move(socket)), m_storage(storage), m_repository(repository)
    {
    }

    void start()
    {
        m_response = "minikvdb> ready\n";
        doWrite();
    }

private:
    void doRead()
    {
        auto self = shared_from_this();
        asio::async_read_until(
            m_socket,
            m_buffer,
            '\n',
            [this, self](const boost::system::error_code& ec, std::size_t /*n*/) {
                if (ec == asio::error::eof || ec == asio::error::connection_reset ||
                    ec == asio::error::connection_aborted || ec == asio::error::bad_descriptor) {
                    return;
                }
                if (ec) {
                    std::cerr << "read error: " << ec.message() << "\n";
                    return;
                }

                m_lines = extractLines(m_buffer);
                m_lineIndex = 0;
                processNextLine();
            });
    }

    void processNextLine()
    {
        if (m_lineIndex >= m_lines.size()) {
            m_lines.clear();
            m_lineIndex = 0;
            doRead();
            return;
        }

        auto resp = repl::executeLine(m_storage, m_repository, m_lines[m_lineIndex]);
        ++m_lineIndex;
        m_response = resp.message + "\n";
        m_quit = resp.quit;
        doWrite();
    }

    void doWrite()
    {
        auto self = shared_from_this();
        asio::async_write(m_socket,
                          asio::buffer(m_response),
                          [this, self](const boost::system::error_code& ec, std::size_t /*n*/) {
                              if (ec) {
                                  std::cerr << "write error: " << ec.message() << "\n";
                                  return;
                              }
                              if (m_quit) {
                                  doStop();
                                  return;
                              }
                              processNextLine();
                          });
    }

    void doStop()
    {
        boost::system::error_code ec;
        m_socket.close(ec);
    }

    tcp::socket m_socket;
    asio::streambuf m_buffer;
    std::string m_response;
    std::vector<std::string> m_lines;
    std::size_t m_lineIndex = 0;
    bool m_quit = false;
    Storage& m_storage;
    Repository& m_repository;
};

void doAccept(tcp::acceptor& acceptor, Storage& storage, Repository& repository)
{
    acceptor.async_accept([&acceptor, &storage, &repository](const boost::system::error_code& ec,
                                                             tcp::socket socket) {
        if (ec) {
            if (ec != asio::error::operation_aborted) {
                std::cerr << "accept error: " << ec.message() << "\n";
            }
            return;
        }

        std::cout << "new connection from " << socket.remote_endpoint() << "\n";
        auto session = std::make_shared<TcpSession>(std::move(socket), storage, repository);
        session->start();

        doAccept(acceptor, storage, repository);
    });
}

} // anonymous namespace

void runServer(Storage& storage, Repository& repository, uint16_t port, asio::io_context& io)
{
    tcp::acceptor acceptor(io, tcp::endpoint(tcp::v4(), port));

    asio::signal_set signals(io, SIGINT, SIGTERM);
    signals.async_wait([&io](const boost::system::error_code&, int) { io.stop(); });

    doAccept(acceptor, storage, repository);

    std::cout << "server listening on port " << port << "\n";

    io.run();

    std::cout << "server stopped\n";
}

} // namespace minikvdb
