#pragma once

#include <string>
#include <vector>

namespace fleet::util {

std::string trim(const std::string& input);
std::vector<std::string> split(const std::string& input, char delimiter);
std::string join(const std::vector<std::string>& parts, const std::string& delimiter);

}  // namespace fleet::util
