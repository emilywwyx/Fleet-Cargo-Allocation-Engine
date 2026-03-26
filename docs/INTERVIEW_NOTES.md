# Interview Notes

## What problem does this project solve?
It models real-world freight allocation where ships are heterogeneous and not every cargo can be placed on every vessel. The engine makes assignment decisions using route, safety, storage, and operating constraints instead of treating allocation as a simple capacity-only problem.

## Why is the design good?
The key design choice is polymorphism. Each ship subtype owns its own loading rules, so the allocation loop can stay generic and call `canLoad()` and `load()` through the base-class interface.

## Why sort cargo by weight first?
Sorting heavier cargo first reduces the risk that small early assignments fragment ship capacity and block larger cargo later.

## Why best-fit instead of first-fit?
Best-fit tends to leave larger ships available for future large cargo and improves overall capacity utilization.
