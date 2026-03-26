#pragma once

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace fleet {

class Cargo {
 public:
  Cargo(std::string id,
        std::string source,
        std::string destination,
        std::uint64_t weight,
        std::vector<std::string> raw_properties);

  const std::string& id() const noexcept { return id_; }
  const std::string& source() const noexcept { return source_; }
  const std::string& destination() const noexcept { return destination_; }
  std::uint64_t weight() const noexcept { return weight_; }
  const std::set<std::string>& properties() const noexcept { return properties_; }

  bool hasProperty(const std::string& key) const;
  std::string propertyValue(const std::string& key) const;
  int propertyIntValue(const std::string& key, int fallback = 0) const;
  bool isHazardous() const;
  std::set<std::string> hazardousClasses() const;

 private:
  std::string id_;
  std::string source_;
  std::string destination_;
  std::uint64_t weight_;
  std::set<std::string> properties_;
  std::map<std::string, std::string> property_values_;
};

}  // namespace fleet
