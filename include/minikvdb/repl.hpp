#pragma once

#include "minikvdb/value.hpp"

#include <istream>
#include <ostream>
#include <string>
#include <vector>

namespace minikvdb
{

class Storage;
class Repository;

namespace repl
{

struct Response {
    bool ok;
    std::string message;
    bool quit;

    static Response success(const std::string& msg);
    static Response error(const std::string& msg);
    static Response quitResponse();
};

Response executeLine(Storage& storage, Repository& repository, const std::string& line);
void runRepl(Storage& storage, Repository& repository, std::ostream& out, std::istream& in);

std::vector<std::string> tokenizeLine(const std::string& line);
Value parseValue(const std::string& token);

} // namespace repl

} // namespace minikvdb
