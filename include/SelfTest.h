#pragma once

#include <string>

namespace hca {

// Runs deterministic unit tests for every custom data structure / algorithm in
// DSA.h plus the procedural noise helpers. Used by `--selftest`.
// Returns true when every check passes; optional summary receives a report.
bool runSelfTests(std::string* summaryOut = nullptr);

} // namespace hca
