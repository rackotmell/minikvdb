#include "minikvdb/repl.hpp"

#include "minikvdb/repository.hpp"
#include "minikvdb/storage.hpp"

#include <boost/algorithm/string.hpp>
#include <boost/chrono.hpp>
#include <boost/optional.hpp>
#include <boost/system/error_code.hpp>
#include <boost/tokenizer.hpp>
#include <cstdint>
#include <exception>
#include <string>
#include <vector>

namespace minikvdb
{
    
namespace repl
{

Response Response::success(const std::string& msg) { return {true, msg, false}; }

Response Response::error(const std::string& msg) { return {false, msg, false}; }

Response Response::quitResponse() { return {true, "", true}; }

std::vector<std::string> tokenizeLine(const std::string& line)
{
    std::string trimmed = line;
    boost::trim(trimmed);
    if (trimmed.empty()) return {};

    boost::tokenizer<boost::escaped_list_separator<char>> tok(
        trimmed, boost::escaped_list_separator<char>('\\', ' ', '"'));

    std::vector<std::string> tokens;
    for (const auto& token : tok) {
        if (!token.empty()) {
            tokens.push_back(token);
        }
    }
    return tokens;
}

Value parseValue(const std::string& token)
{
    try {
        std::size_t pos = 0;
        int i = std::stoi(token, &pos);
        if (pos == token.size()) return Value(i);
    } catch (...) {
    }

    try {
        std::size_t pos = 0;
        double d = std::stod(token, &pos);
        if (pos == token.size()) return Value(d);
    } catch (...) {
    }

    return Value(token);
}

boost::optional<int64_t> parseTtl(const std::string& token)
{
    try {
        return static_cast<int64_t>(std::stoll(token));
    } catch (const std::exception&) {
        return boost::none;
    }
}

Response handleSet(Storage& storage, const std::vector<std::string>& tokens)
{
    if (tokens.size() < 3) return Response::error("usage: SET key value [TTL]");

    const auto& key = tokens[1];
    auto value = parseValue(tokens[2]);

    if (tokens.size() >= 4) {
        auto ttl = parseTtl(tokens[3]);
        if (!ttl) return Response::error("invalid TTL");
        if (*ttl <= 0) return Response::error("TTL must be positive");
        storage.set(key, value, boost::make_optional(boost::chrono::seconds(*ttl)));
    } else {
        storage.set(key, value, boost::none);
    }
    return Response::success("OK");
}

Response handleGet(Storage& storage, const std::vector<std::string>& tokens)
{
    if (tokens.size() < 2) return Response::error("usage: GET key");
    auto val = storage.get(tokens[1]);
    if (!val) return Response::error("not found");
    return Response::success(val->toString());
}

Response handleDel(Storage& storage, const std::vector<std::string>& tokens)
{
    if (tokens.size() < 2) return Response::error("usage: DEL key");
    if (!storage.del(tokens[1])) return Response::error("not found");
    return Response::success("OK");
}

Response handleExpire(Storage& storage, const std::vector<std::string>& tokens)
{
    if (tokens.size() < 3) return Response::error("usage: EXPIRE key TTL");
    auto ttl = parseTtl(tokens[2]);
    if (!ttl) return Response::error("invalid TTL");
    if (*ttl <= 0) return Response::error("TTL must be positive");
    if (!storage.expire(tokens[1], boost::chrono::seconds(*ttl)))
        return Response::error("not found");
    return Response::success("OK");
}

Response handleSize(Storage& storage) { return Response::success(std::to_string(storage.size())); }

Response handleDump(Storage& storage, Repository& repository)
{
    boost::system::error_code ec;
    repository.save(storage, ec);
    if (ec) return Response::error(ec.message());
    return Response::success("OK");
}

Response executeLine(Storage& storage, Repository& repository, const std::string& line)
{
    auto tokens = tokenizeLine(line);
    if (tokens.empty()) return Response::error("empty command");

    std::string cmd = tokens[0];
    boost::to_lower(cmd);

    if (cmd == "quit") return Response::quitResponse();
    if (cmd == "set") return handleSet(storage, tokens);
    if (cmd == "get") return handleGet(storage, tokens);
    if (cmd == "del") return handleDel(storage, tokens);
    if (cmd == "expire") return handleExpire(storage, tokens);
    if (cmd == "size") return handleSize(storage);
    if (cmd == "dump") return handleDump(storage, repository);

    return Response::error("unknown command");
}

void runRepl(Storage& storage, Repository& repository, std::ostream& out, std::istream& in)
{
    out << "minikvdb> ready\n";
    std::string line;
    while (true) {
        out << "> " << std::flush;
        if (!std::getline(in, line)) break;

        auto resp = executeLine(storage, repository, line);
        if (resp.quit) break;
        if (!resp.message.empty()) out << resp.message << "\n";
    }
}

} // namespace repl
} // namespace minikvdb
