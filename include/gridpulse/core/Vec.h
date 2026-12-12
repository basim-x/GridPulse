#pragma once

#include <vector>

namespace gp {

// Alias kept for the GUI event log; engine code uses std::vector directly.
template <class T>
using Vec = std::vector<T>;

} // namespace gp
