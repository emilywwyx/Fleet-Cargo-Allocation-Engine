#include "ship.hpp"

#include "cargo.hpp"
#include "utils.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace fleet {

Ship::Ship(std::string id,
           std::string type_name,
           std::string source,
           std::string destination,
           std::uint64_t total_capacity)
    : id_(std::move(id)),
      type_name_(std::move(type_name)),
      source_(std::move(source)),
      destination_(std::move(destination)),
      total_capacity_(total_capacity),
      used_capacity_(0) {}

bool Ship::matchesRoute(const Cargo& cargo) const {
  return cargo.source() == source() && cargo.destination() == destination();
}

bool Ship::hasCapacityFor(const Cargo& cargo) const {
  return remainingCapacity() >= cargo.weight();
}

void Ship::consumeCapacity(std::uint64_t amount) {
  if (amount > remainingCapacity()) {
    throw std::logic_error("capacity underflow while loading ship");
  }
  used_capacity_ += amount;
}

ContainerShip::ContainerShip(std::string id,
                             std::string source,
                             std::string destination,
                             std::uint64_t total_capacity,
                             std::uint32_t slots,
                             std::set<std::string> hazmat_capabilities)
    : Ship(std::move(id), "ContainerShip", std::move(source), std::move(destination), total_capacity),
      slots_(slots),
      used_slots_(0),
      hazmat_capabilities_(std::move(hazmat_capabilities)) {}

bool ContainerShip::canLoad(const Cargo& cargo) const {
  if (!matchesRoute(cargo) || !hasCapacityFor(cargo)) {
    return false;
  }
  if (!cargo.hasProperty("container") || used_slots_ >= slots_) {
    return false;
  }
  for (const auto& klass : cargo.hazardousClasses()) {
    if (!hazmat_capabilities_.count(klass)) {
      return false;
    }
  }
  return true;
}

bool ContainerShip::load(const Cargo& cargo) {
  if (!canLoad(cargo)) {
    return false;
  }
  consumeCapacity(cargo.weight());
  ++used_slots_;
  loaded_cargo_ids_.push_back(cargo.id());
  return true;
}

std::string ContainerShip::summary() const {
  std::ostringstream out;
  out << id() << " [ContainerShip] route=" << source() << " -> " << destination()
      << ", used=" << usedCapacity() << "/" << totalCapacity()
      << ", slots=" << used_slots_ << "/" << slots_;
  if (!loaded_cargo_ids_.empty()) {
    out << ", cargo=" << util::join(loaded_cargo_ids_, ", ");
  }
  return out.str();
}

TankerShip::TankerShip(std::string id,
                       std::string source,
                       std::string destination,
                       std::uint64_t total_capacity,
                       int min_temp,
                       int max_temp,
                       std::uint32_t tank_count,
                       std::set<std::string> hazmat_capabilities)
    : Ship(std::move(id), "TankerShip", std::move(source), std::move(destination), total_capacity),
      min_temp_(min_temp),
      max_temp_(max_temp),
      tank_count_(tank_count),
      used_tanks_(0),
      hazmat_capabilities_(std::move(hazmat_capabilities)) {}

bool TankerShip::temperatureCompatible(const Cargo& cargo) const {
  const bool has_min = cargo.hasProperty("mintemp");
  const bool has_max = cargo.hasProperty("maxtemp");
  if (!has_min && !has_max) {
    return true;
  }
  const int cargo_min = cargo.propertyIntValue("mintemp", min_temp_);
  const int cargo_max = cargo.propertyIntValue("maxtemp", max_temp_);
  return !(cargo_max < min_temp_ || cargo_min > max_temp_);
}

bool TankerShip::canLoad(const Cargo& cargo) const {
  if (!matchesRoute(cargo) || !hasCapacityFor(cargo)) {
    return false;
  }
  if (!cargo.hasProperty("liquid") && !cargo.hasProperty("gas")) {
    return false;
  }
  if (!temperatureCompatible(cargo)) {
    return false;
  }
  for (const auto& klass : cargo.hazardousClasses()) {
    if (!hazmat_capabilities_.count(klass)) {
      return false;
    }
  }
  const auto tank_unit = tank_count_ == 0 ? 0 : totalCapacity() / tank_count_;
  if (tank_unit == 0 || used_tanks_ >= tank_count_) {
    return false;
  }
  const auto tanks_needed = static_cast<std::uint32_t>((cargo.weight() + tank_unit - 1) / tank_unit);
  return used_tanks_ + tanks_needed <= tank_count_;
}

bool TankerShip::load(const Cargo& cargo) {
  if (!canLoad(cargo)) {
    return false;
  }
  const auto tank_unit = totalCapacity() / tank_count_;
  auto remaining = cargo.weight();
  while (remaining > 0) {
    const auto fill = std::min<std::uint64_t>(remaining, tank_unit);
    tank_assignments_.push_back({cargo.id(), fill});
    remaining -= fill;
    ++used_tanks_;
  }
  consumeCapacity(cargo.weight());
  return true;
}

std::string TankerShip::summary() const {
  std::vector<std::string> items;
  items.reserve(tank_assignments_.size());
  for (const auto& entry : tank_assignments_) {
    items.push_back(entry.first + "(" + std::to_string(entry.second) + ")");
  }

  std::ostringstream out;
  out << id() << " [TankerShip] route=" << source() << " -> " << destination()
      << ", used=" << usedCapacity() << "/" << totalCapacity()
      << ", tanks=" << used_tanks_ << "/" << tank_count_;
  if (!items.empty()) {
    out << ", assignments=" << util::join(items, ", ");
  }
  return out.str();
}

AnimalShip::AnimalShip(std::string id,
                       std::string source,
                       std::string destination,
                       std::uint64_t total_capacity,
                       std::uint64_t non_animal_weight_limit)
    : Ship(std::move(id), "AnimalShip", std::move(source), std::move(destination), total_capacity),
      non_animal_weight_limit_(non_animal_weight_limit),
      has_roamer_(false) {}

bool AnimalShip::canLoad(const Cargo& cargo) const {
  if (!matchesRoute(cargo) || !hasCapacityFor(cargo)) {
    return false;
  }

  if (cargo.hasProperty("animal")) {
    if (cargo.hasProperty("roamer") && has_roamer_) {
      return false;
    }
    return true;
  }

  if (cargo.hasProperty("liquid") || cargo.hasProperty("gas") || cargo.isHazardous()) {
    return false;
  }
  return cargo.weight() <= non_animal_weight_limit_;
}

bool AnimalShip::load(const Cargo& cargo) {
  if (!canLoad(cargo)) {
    return false;
  }
  consumeCapacity(cargo.weight());
  loaded_cargo_ids_.push_back(cargo.id());
  if (cargo.hasProperty("animal") && cargo.hasProperty("roamer")) {
    has_roamer_ = true;
  }
  return true;
}

std::string AnimalShip::summary() const {
  std::ostringstream out;
  out << id() << " [AnimalShip] route=" << source() << " -> " << destination()
      << ", used=" << usedCapacity() << "/" << totalCapacity()
      << ", roamer_onboard=" << (has_roamer_ ? "true" : "false");
  if (!loaded_cargo_ids_.empty()) {
    out << ", cargo=" << util::join(loaded_cargo_ids_, ", ");
  }
  return out.str();
}

}  // namespace fleet
