#pragma once

#include "cargo.hpp"
#include "ship.hpp"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace fleet {

struct AllocationResult {
  std::string cargo_id;
  std::string assigned_ship_id;
  bool assigned;
  std::string reason;
};

class Fleet {
 public:
  void loadShipsFromFile(const std::string& path);
  std::vector<Cargo> loadCargoFromFile(const std::string& path) const;

  std::vector<AllocationResult> allocate(std::vector<Cargo> cargo_list);
  std::string routeCapacityReport() const;
  std::string shipManifestReport() const;

  const std::vector<std::unique_ptr<Ship>>& ships() const noexcept { return ships_; }

 private:
  std::unique_ptr<Ship> parseShipLine(const std::string& line) const;
  Cargo parseCargoLine(const std::string& line) const;
  std::vector<Ship*> eligibleShips(const Cargo& cargo) const;

  std::vector<std::unique_ptr<Ship>> ships_;
  std::map<std::string, std::vector<Ship*>> route_index_;
};

}  // namespace fleet
