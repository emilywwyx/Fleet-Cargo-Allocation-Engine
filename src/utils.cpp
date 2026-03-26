#include "utils.hpp"

#include <sstream>

namespace fleet::util {

std::string trim(const std::string& input) {
  std::size_t start = 0;
  while (start < input.size() && std::isspace(static_cast<unsigned char>(input[start]))) {
    ++start;
  }

  std::size_t end = input.size();
  while (end > start && std::isspace(static_cast<unsigned char>(input[end - 1]))) {
    --end;
  }

  return input.substr(start, end - start);
}

std::vector<std::string> split(const std::string& input, char delimiter) {
  std::vector<std::string> tokens;
  std::stringstream stream(input);
  std::string token;
  while (std::getline(stream, token, delimiter)) {
    tokens.push_back(trim(token));
  }
  return tokens;
}

std::string join(const std::vector<std::string>& parts, const std::string& delimiter) {
  std::ostringstream out;
  for (std::size_t i = 0; i < parts.size(); ++i) {
    if (i > 0) {
      out << delimiter;
    }
    out << parts[i];
  }
  return out.str();
}

}  // namespace fleet::util
