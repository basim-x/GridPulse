#include "gridpulse/core/Names.h"
#include <cctype>

using namespace std;

namespace gp {

const char* toString(NodeType type) {
    switch (type) {
    case NodeType::Generator:   return "Generator";
    case NodeType::Substation:  return "Substation";
    case NodeType::Load:        return "Load";
    case NodeType::Battery:     return "Battery";
    }
    return "?";
}

const char* toString(LineKind kind) {
    switch (kind) {
    case LineKind::Transmission: return "Transmission";
    case LineKind::Feeder:       return "Feeder";
    case LineKind::Transformer:  return "Transformer";
    case LineKind::Tie:          return "Tie";
    }
    return "?";
}

const char* toString(LoadState state) {
    switch (state) {
    case LoadState::Powered:      return "Powered";
    case LoadState::Partial:      return "Partial";
    case LoadState::Disconnected:return "Disconnected";
    }
    return "?";
}

const char* toString(LineState state) {
    switch (state) {
    case LineState::Up:         return "Up";
    case LineState::Overloaded: return "Overloaded";
    case LineState::Down:       return "Down";
    }
    return "?";
}

const char* toString(BatteryMode mode) {
    switch (mode) {
    case BatteryMode::Idle:        return "Idle";
    case BatteryMode::Charging:    return "Charging";
    case BatteryMode::Discharging: return "Discharging";
    case BatteryMode::Empty:       return "Empty";
    }
    return "?";
}

namespace {

string lowerCase(string text) {
    for (int i = 0; i < (int)text.size(); i++) {
        text[i] = (char)tolower((unsigned char)text[i]);
    }
    return text;
}

struct EventName {
    const char* name;
    EventType type;
};

const EventName eventNames[] = {
    {"linefail", EventType::LineFail},
    {"linerepair", EventType::LineRepair},
    {"genfail", EventType::GenFail},
    {"genrepair", EventType::GenRepair},
    {"batteryfail", EventType::BatteryFail},
    {"batteryrepair", EventType::BatteryRepair},
    {"nodefail", EventType::NodeFail},
    {"noderepair", EventType::NodeRepair},
    {"demandchange", EventType::DemandChange},
    {"maintstart", EventType::MaintStart},
    {"maintend", EventType::MaintEnd},
    {"tick", EventType::Tick},
    {"reconnectattempt", EventType::ReconnectAttempt},
    {"sensorloss", EventType::SensorLoss}
};

} // namespace

const char* toString(EventType type) {
    for (int i = 0; i < (int)(sizeof(eventNames) / sizeof(eventNames[0])); i++) {
        if (eventNames[i].type == type) {
            return eventNames[i].name;
        }
    }
    return "?";
}

bool parseEventType(const string& text, EventType& result) {
    string key = lowerCase(text);

    for (int i = 0; i < (int)(sizeof(eventNames) / sizeof(eventNames[0])); i++) {
        if (key == eventNames[i].name) {
            result = eventNames[i].type;
            return true;
        }
    }

    return false;
}

bool parseLineKind(const string& text, LineKind& result) {
    string key = lowerCase(text);

    if (key == "transmission") {
        result = LineKind::Transmission;
    }
    else if (key == "feeder") {
        result = LineKind::Feeder;
    }
    else if (key == "transformer") {
        result = LineKind::Transformer;
    }
    else if (key == "tie") {
        result = LineKind::Tie;
    }
    else {
        return false;
    }

    return true;
}

bool parseCategory(const string& text, LoadCategory& result) {
    string key = lowerCase(text);

    if (key == "hospital") result = LoadCategory::Hospital;
    else if (key == "emergency") result = LoadCategory::Emergency;
    else if (key == "water") result = LoadCategory::Water;
    else if (key == "telecom") result = LoadCategory::Telecom;
    else if (key == "university") result = LoadCategory::University;
    else if (key == "industry") result = LoadCategory::Industry;
    else if (key == "commercial") result = LoadCategory::Commercial;
    else if (key == "residential") result = LoadCategory::Residential;
    else return false;

    return true;
}

} // namespace gp
