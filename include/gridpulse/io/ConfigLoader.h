#pragma once
#include <string>
#include "gridpulse/core/Types.h"
namespace gp {
// Reads a .grid scenario file. Returns false and fills err on problems.
bool loadGrid(const std::string& path, GridModel& out, std::string& err);
}
