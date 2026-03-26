#include "fleet.hpp"

#include "utils.hpp"

#include <algorithm>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace fleet {
namespace {

std::string makeRouteKey(const std::string& source, const std::string& destination) {
  return source + "->" + destination;
}

}  // namespace

void Fleet::loadShipsFromFile(const std::string& path) {
  std::ifstream input(path);
  if (!input.is_open()) {
    throw std::runtime_error("Failed to open ships file: " + path);
  }

  ships_.clear();
  route_index_.clear();
  std::set<std::string> seen_ids;

  std::string line;
  while (std::getline(input, line)) {
    line = util::trim(line);
    if (line.empty()) {
      continue;
    }
    auto ship = parseShipLine(line);
    if (!seen_ids.insert(ship->id()).second) {
      throw std::runtime_error("Duplicate ship id: " + ship->id());
    }
    route_index_[makeRouteKey(ship->source(), ship->destination())].push_back(ship.get());
    ships_.push_back(std::move(ship));
  }
}

std::vector<Cargo> Fleet::loadCargoFromFile(const std::string& path) const {
  std::ifstream input(path);
  if (!input.is_open()) {
    throw std::runtime_error("Failed to open cargo file: " + path);
  }

  std::vector<Cargo> cargo_list;
  std::set<std::string> seen_ids;
  std::string line;
  while (std::getline(input, line)) {
    line = util::trim(line);
    if (line.empty()) {
      continue;
    }
    auto cargo = parseCargoLine(line);
    if (!seen_ids.insert(cargo.id()).second) {
      throw std::runtime_error("Duplicate cargo id: " + cargo.id());
    }
    cargo_list.push_back(std::move(cargo));
  }
  return cargo_list;
}

std::unique_ptr<Ship> Fleet::parseShipLine(const std::string& line) const {
  const auto parts = util::split(line, ':');
  if (parts.size() != 5) {
    throw std::runtime_error("Invalid ship line: " + line);
  }

  const auto type_parts = util::split(parts[1], ',');
  if (type_parts.empty()) {
    throw std::runtime_error("Missing ship type info: " + line);
  }

  const auto& id = parts[0];
  const auto& source = parts[2];
  const auto& destination = parts[3];
  const auto capacity = std::stoull(parts[4]);

  if (type_parts[0] == "Container") {
    if (type_parts.size() < 2) {
      throw std::runtime_error("Container ship missing slot count: " + line);
    }
    std::set<std::string> hazards(type_parts.begin() + 2, type_parts.end());
    return std::make_unique<ContainerShip>(id, source, destination, capacity,
                                           static_cast<std::uint32_t>(std::stoul(type_parts[1])),
                                           std::move(hazards));
  }

  if (type_parts[0] == "Tanker") {
    if (type_parts.size() < 4) {
      throw std::runtime_error("Tanker ship missing temperature or tank config: " + line);
    }
    std::set<std::string> hazards(type_parts.begin() + 4, type_parts.end());
    return std::make_unique<TankerShip>(id, source, destination, capacity,
                                        std::stoi(type_parts[1]),
                                        std::stoi(type_parts[2]),
                                        static_cast<std::uint32_t>(std::stoul(type_parts[3])),
                                        std::move(hazards));
  }

  if (type_parts[0] == "Animals" || type_parts[0] == "Animal") {
    if (type_parts.size() < 2) {
      throw std::runtime_error("Animal ship missing non-animal threshold: " + line);
    }
    return std::make_unique<AnimalShip>(id, source, destination, capacity,
                                        std::stoull(type_parts[1]));
  }

  throw std::runtime_error("Unknown ship type: " + type_parts[0]);
}

Cargo Fleet::parseCargoLine(const std::string& line) const {
  const auto parts = util::split(line, ',');
  if (parts.size() < 5) {
    throw std::runtime_error("Invalid cargo line: " + line);
  }
  return Cargo(parts[0], parts[1], parts[2], std::stoull(parts[3]),
               std::vector<std::string>(parts.begin() + 4, parts.end()));
}

std::vector<Ship*> Fleet::eligibleShips(const Cargo& cargo) const {
  std::vector<Ship*> result;
  const auto route = makeRouteKey(cargo.source(), cargo.destination());
  const auto it = route_index_.find(route);
  if (it == route_index_.end()) {
    return result;
  }
  for (Ship* ship : it->second) {
    if (ship->canLoad(cargo)) {
      result.push_back(ship);
    }
  }
  std::sort(result.begin(), result.end(), [](const Ship* a, const Ship* b) {
    return a->id() < b->id();
  });
  return result;
}

std::vector<AllocationResult> Fleet::allocate(std::vector<Cargo> cargo_list) {
  std::stable_sort(cargo_list.begin(), cargo_list.end(), [](const Cargo& a, const Cargo& b) {
    return a.weight() > b.weight();
  });

  std::multimap<std::uint64_t, Ship*> remaining_capacity_index;
  for (const auto& ship : ships_) {
    remaining_capacity_index.emplace(ship->remainingCapacity(), ship.get());
  }

  std::vector<AllocationResult> results;
  results.reserve(cargo_list.size());

  for (const auto& cargo : cargo_list) {
    auto candidates = eligibleShips(cargo);
    if (candidates.empty()) {
      results.push_back({cargo.id(), "", false, "No eligible ship matches route and handling constraints"});
      continue;
    }

    Ship* best_ship = nullptr;
    std::uint64_t best_remaining = 0;

    for (auto it = remaining_capacity_index.lower_bound(cargo.weight()); it != remaining_capacity_index.end(); ++it) {
      Ship* ship = it->second;
      if (std::find(candidates.begin(), candidates.end(), ship) != candidates.end()) {
        if (best_ship == nullptr || it->first < best_remaining ||
            (it->first == best_remaining && ship->id() < best_ship->id())) {
          best_ship = ship;
          best_remaining = it->first;
        }
      }
    }

    if (best_ship == nullptr) {
      results.push_back({cargo.id(), "", false, "Route matched, but no ship had feasible remaining capacity"});
      continue;
    }

    auto range = remaining_capacity_index.equal_range(best_ship->remainingCapacity());
    for (auto it = range.first; it != range.second; ++it) {
      if (it->second == best_ship) {
        remaining_capacity_index.erase(it);
        break;
      }
    }

    if (!best_ship->load(cargo)) {
      results.push_back({cargo.id(), "", false, "Best-fit candidate rejected cargo during final load"});
      remaining_capacity_index.emplace(best_ship->remainingCapacity(), best_ship);
      continue;
    }

    remaining_capacity_index.emplace(best_ship->remainingCapacity(), best_ship);
    results.push_back({cargo.id(), best_ship->id(), true, "Assigned using best-fit remaining capacity"});
  }

  return results;
}

std::string Fleet::routeCapacityReport() const {
  std::map<std::pair<std::string, std::string>, std::uint64_t> route_totals;
  for (const auto& ship : ships_) {
    route_totals[{ship->source(), ship->destination()}] += ship->totalCapacity();
  }

  std::ostringstream out;
  for (const auto& [route, total] : route_totals) {
    out << "(" << route.first << " -> " << route.second << ") total capacity = " << total << "\n";
  }
  return out.str();
}

std::string Fleet::shipManifestReport() const {
  std::vector<const Ship*> sorted;
  sorted.reserve(ships_.size());
  for (const auto& ship : ships_) {
    sorted.push_back(ship.get());
  }
  std::sort(sorted.begin(), sorted.end(), [](const Ship* a, const Ship* b) {
    return a->id() < b->id();
  });

  std::ostringstream out;
  for (const auto* ship : sorted) {
    out << ship->summary() << "\n";
  }
  return out.str();
}

}  // namespace fleet
