#pragma once
#include <string>
#include "gridpulse/core/Types.h"
namespace gp {
const char* toString(NodeType);
const char* toString(LineKind);
const char* toString(LoadState);
const char* toString(LineState);
const char* toString(BatteryMode);
const char* toString(EventType);
bool parseEventType(const std::string& s, EventType& out);
bool parseLineKind(const std::string& s, LineKind& out);
bool parseCategory(const std::string& s, LoadCategory& out);
}
