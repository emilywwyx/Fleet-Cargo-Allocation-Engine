#include "cargo.hpp"

#include <stdexcept>

namespace fleet {

Cargo::Cargo(std::string id,
             std::string source,
             std::string destination,
             std::uint64_t weight,
             std::vector<std::string> raw_properties)
    : id_(std::move(id)),
      source_(std::move(source)),
      destination_(std::move(destination)),
      weight_(weight) {
  for (const auto& raw : raw_properties) {
    const auto pos = raw.find('=');
    if (pos == std::string::npos) {
      properties_.insert(raw);
      continue;
    }
    const auto key = raw.substr(0, pos);
    const auto value = raw.substr(pos + 1);
    properties_.insert(key);
    property_values_[key] = value;
  }
}

bool Cargo::hasProperty(const std::string& key) const {
  return properties_.find(key) != properties_.end();
}

std::string Cargo::propertyValue(const std::string& key) const {
  const auto it = property_values_.find(key);
  return it == property_values_.end() ? "" : it->second;
}

int Cargo::propertyIntValue(const std::string& key, int fallback) const {
  const auto value = propertyValue(key);
  if (value.empty()) {
    return fallback;
  }
  try {
    return std::stoi(value);
  } catch (...) {
    return fallback;
  }
}

bool Cargo::isHazardous() const {
  for (const auto& property : properties_) {
    if (property.rfind("hazardous-", 0) == 0) {
      return true;
    }
  }
  return false;
}

std::set<std::string> Cargo::hazardousClasses() const {
  std::set<std::string> result;
  for (const auto& property : properties_) {
    if (property.rfind("hazardous-", 0) == 0 && property.size() > 10) {
      result.insert(property.substr(10));
    }
  }
  return result;
}

}  // namespace fleet
