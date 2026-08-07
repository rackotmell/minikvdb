#include "minikvdb/repl.hpp"
#include "minikvdb/repository.hpp"
#include "minikvdb/server.hpp"
#include "minikvdb/storage.hpp"

#include <boost/asio.hpp>
#include <boost/filesystem/path.hpp>
#include <boost/program_options.hpp>
#include <boost/system/error_code.hpp>
#include <iostream>
#include <string>

namespace po = boost::program_options;

struct Config {
    std::string dbDir;
    size_t maxSize;
    uint16_t port;
    bool serve;
};

bool parseArgs(int argc, char* argv[], Config& config, std::ostream& out)
{
    po::options_description desc("Usage: minikvdb [options]");
    // clang-format off
    desc.add_options()
        ("help,h",     "show this help message")
        ("db-dir,d",   po::value<std::string>()->default_value("./miniKV"),
                       "database directory")
        ("max-size,m", po::value<size_t>()->default_value(1000),
                       "max number of records (LRU eviction)")
        ("serve",      "start TCP server instead of REPL")
        ("port,p",     po::value<uint16_t>()->default_value(12345),
                       "TCP server port");
    // clang-format on

    po::variables_map vm;
    try {
        po::store(po::parse_command_line(argc, argv, desc), vm);
        po::notify(vm);
    } catch (const po::error& e) {
        out << "Error: " << e.what() << "\n";
        out << desc << "\n";
        return false;
    }

    if (vm.count("help")) {
        out << desc << "\n";
        return false;
    }

    config.dbDir = vm["db-dir"].as<std::string>();
    config.maxSize = vm["max-size"].as<size_t>();
    config.port = vm["port"].as<uint16_t>();
    config.serve = vm.count("serve") != 0;

    return true;
}

int main(int argc, char* argv[])
{
    using namespace minikvdb;

    Config config;
    if (!parseArgs(argc, argv, config, std::cout)) {
        return 0;
    }

    boost::system::error_code ec;

    Repository repository;
    if (!repository.open(config.dbDir, ec)) {
        std::cerr << "Failed to open repository: " << ec.message() << "\n";
        return 1;
    }

    Storage storage(config.maxSize);

    if (!repository.load(storage, ec)) {
        std::cerr << "Failed to load snapshot: " << ec.message() << "\n";
        return 1;
    }

    if (config.serve) {
        boost::asio::io_context io;
        runServer(storage, repository, config.port, io);

        if (!repository.save(storage, ec)) {
            std::cerr << "Failed to save snapshot: " << ec.message() << "\n";
            return 1;
        }

        return 0;
    }

    repl::runRepl(storage, repository, std::cout, std::cin);

    if (!repository.save(storage, ec)) {
        std::cerr << "Failed to save snapshot: " << ec.message() << "\n";
        return 1;
    }

    return 0;
}
