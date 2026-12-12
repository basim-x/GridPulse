#include "gridpulse/io/ConfigLoader.h"
#include "gridpulse/core/Grid.h"
#include "gridpulse/core/Names.h"
#include <fstream>
#include <cstdlib>

using namespace std;

namespace gp {

namespace {

string trim(const string& text) {
    size_t first = 0;
    size_t last = text.size();

    while (first < last &&
           (text[first] == ' ' || text[first] == '\t' || text[first] == '\r')) {
        first++;
    }

    while (last > first &&
           (text[last - 1] == ' ' || text[last - 1] == '\t' || text[last - 1] == '\r')) {
        last--;
    }

    return text.substr(first, last - first);
}

vector<string> splitCsv(const string& text) {
    vector<string> fields;
    string currentField;

    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] == ',') {
            fields.push_back(trim(currentField));
            currentField.clear();
        }
        else {
            currentField += text[i];
        }
    }

    fields.push_back(trim(currentField));
    return fields;
}

double readNumber(const string& text) {
    return atof(text.c_str());
}

int readInteger(const string& text) {
    return atoi(text.c_str());
}

void makeRoomForNode(GridModel& model, int id) {
    if ((int)model.nodes.size() <= id) {
        model.nodes.resize(id + 1);
    }
}

void makeRoomForLine(GridModel& model, int id) {
    if ((int)model.lines.size() <= id) {
        model.lines.resize(id + 1);
    }
}

bool setError(const string& path, int lineNumber,
              const string& message, string& errorText) {
    errorText = path + ":" + to_string(lineNumber) + ": " + message;
    return false;
}

} // namespace

bool loadGrid(const string& path, GridModel& model, string& error) {
    ifstream inputFile(path);

    if (!inputFile.is_open()) {
        error = "cannot open file: " + path;
        return false;
    }

    model = GridModel();

    string rawLine;
    int lineNumber = 0;
    int eventSequence = 0;

    while (getline(inputFile, rawLine)) {
        lineNumber++;

        size_t commentPosition = rawLine.find('#');
        if (commentPosition != string::npos) {
            rawLine = rawLine.substr(0, commentPosition);
        }

        rawLine = trim(rawLine);
        if (rawLine.empty()) {
            continue;
        }

        vector<string> fields = splitCsv(rawLine);
        string recordType = fields[0];

        // NAME,Grid Name
        if (recordType == "NAME") {
            if (fields.size() >= 2) {
                model.name = fields[1];
            }
        }

        // SIM,stepMinutes,horizonMinutes[,rationBattery]
        else if (recordType == "SIM") {
            if (fields.size() < 3) {
                return setError(path, lineNumber, "SIM needs stepMin,horizonMin", error);
            }

            model.stepMin = readInteger(fields[1]);
            model.horizonMin = readInteger(fields[2]);

            if (fields.size() >= 4) {
                model.rationBattery = (readInteger(fields[3]) != 0);
            }

            if (model.stepMin <= 0 || model.horizonMin <= 0) {
                return setError(path, lineNumber, "SIM values must be positive", error);
            }
        }

        // GEN,id,name,x,y,capacityMW,fuelMWh[,main|backup]
        else if (recordType == "GEN") {
            if (fields.size() < 7) {
                return setError(path, lineNumber,
                                "GEN needs id,name,x,y,capacityMW,fuelMWh", error);
            }

            int id = readInteger(fields[1]);
            if (id < 0) {
                return setError(path, lineNumber, "bad id", error);
            }

            makeRoomForNode(model, id);
            Node& node = model.nodes[id];
            node.id = id;
            node.type = NodeType::Generator;
            node.name = fields[2];
            node.x = readNumber(fields[3]);
            node.y = readNumber(fields[4]);
            node.capacityMW = readNumber(fields[5]);
            node.fuelMWh = readNumber(fields[6]);

            if (fields.size() >= 8 && fields[7] == "backup") {
                node.backup = true;
            }
        }

        // SUB,id,name,x,y
        else if (recordType == "SUB") {
            if (fields.size() < 5) {
                return setError(path, lineNumber, "SUB needs id,name,x,y", error);
            }

            int id = readInteger(fields[1]);
            if (id < 0) {
                return setError(path, lineNumber, "bad id", error);
            }

            makeRoomForNode(model, id);
            Node& node = model.nodes[id];
            node.id = id;
            node.type = NodeType::Substation;
            node.name = fields[2];
            node.x = readNumber(fields[3]);
            node.y = readNumber(fields[4]);
        }

        // LOAD,id,name,x,y,tier,category,essentialMW,deferrableMW
        else if (recordType == "LOAD") {
            if (fields.size() < 9) {
                return setError(path, lineNumber,
                    "LOAD needs id,name,x,y,tier,category,essentialMW,deferrableMW", error);
            }

            int id = readInteger(fields[1]);
            if (id < 0) {
                return setError(path, lineNumber, "bad id", error);
            }

            makeRoomForNode(model, id);
            Node& node = model.nodes[id];
            node.id = id;
            node.type = NodeType::Load;
            node.name = fields[2];
            node.x = readNumber(fields[3]);
            node.y = readNumber(fields[4]);
            node.tier = readInteger(fields[5]);

            if (node.tier < 1) node.tier = 1;
            if (node.tier > 4) node.tier = 4;

            if (!parseCategory(fields[6], node.category)) {
                return setError(path, lineNumber,
                                "unknown load category '" + fields[6] + "'", error);
            }

            node.essentialMW = readNumber(fields[7]);
            node.deferrableMW = readNumber(fields[8]);
        }

        else if (recordType == "BAT") {
            if (fields.size() < 9) {
                return setError(path, lineNumber,
                    "BAT needs id,name,x,y,powerMW,energyMWh,initialSocMWh,efficiency", error);
            }

            int id = readInteger(fields[1]);
            if (id < 0) {
                return setError(path, lineNumber, "bad id", error);
            }

            makeRoomForNode(model, id);
            Node& node = model.nodes[id];
            node.id = id;
            node.type = NodeType::Battery;
            node.name = fields[2];
            node.x = readNumber(fields[3]);
            node.y = readNumber(fields[4]);
            node.batPowerMW = readNumber(fields[5]);
            node.batEnergyMWh = readNumber(fields[6]);
            node.initialSocMWh = readNumber(fields[7]);
            node.efficiency = readNumber(fields[8]);

            if (node.efficiency <= 0 || node.efficiency > 1) {
                return setError(path, lineNumber, "efficiency must be in (0,1]", error);
            }
        }

        else if (recordType == "LINE") {
            if (fields.size() < 7) {
                return setError(path, lineNumber,
                                "LINE needs id,from,to,capacityMW,emergencyMW,kind", error);
            }

            int id = readInteger(fields[1]);
            if (id < 0) {
                return setError(path, lineNumber, "bad id", error);
            }

            makeRoomForLine(model, id);
            Line& line = model.lines[id];
            line.id = id;
            line.from = readInteger(fields[2]);
            line.to = readInteger(fields[3]);
            line.capacityMW = readNumber(fields[4]);
            line.emergencyMW = readNumber(fields[5]);

            if (!parseLineKind(fields[6], line.kind)) {
                return setError(path, lineNumber,
                                "unknown line kind '" + fields[6] + "'", error);
            }

            if (fields.size() >= 8) {
                line.cost = readNumber(fields[7]);
            }
        }

        else if (recordType == "EVENT") {
            if (fields.size() < 4) {
                return setError(path, lineNumber, "EVENT needs timeMin,type,targetId", error);
            }

            Event event;
            event.timeMin = readInteger(fields[1]);
            event.seq = eventSequence;
            eventSequence++;

            if (!parseEventType(fields[2], event.type)) {
                return setError(path, lineNumber,
                                "unknown event type '" + fields[2] + "'", error);
            }

            event.targetId = readInteger(fields[3]);
            if (fields.size() >= 5) {
                event.value = readNumber(fields[4]);
            }

            model.script.push_back(event);
        }

        else {
            return setError(path, lineNumber,
                            "unknown record type '" + recordType + "'", error);
        }
    }

    // Validate that all node IDs were defined with no gaps.
    for (int i = 0; i < (int)model.nodes.size(); i++) {
        if (model.nodes[i].id == kNoId) {
            error = path + ": node id " + to_string(i) +
                    " is never defined (ids must be 0..N-1)";
            return false;
        }
    }

    // Validate line IDs, endpoints, and emergency capacity.
    for (int i = 0; i < (int)model.lines.size(); i++) {
        const Line& line = model.lines[i];

        if (line.id == kNoId) {
            error = path + ": line id " + to_string(i) +
                    " is never defined (ids must be 0..M-1)";
            return false;
        }

        if (line.from < 0 || line.to < 0 ||
            line.from >= (int)model.nodes.size() || line.to >= (int)model.nodes.size()) {
            error = path + ": line " + to_string(i) + " has an unknown endpoint";
            return false;
        }

        if (line.emergencyMW < line.capacityMW) {
            error = path + ": line " + to_string(i) +
                    " emergency rating < normal rating";
            return false;
        }
    }

    for (const Event& event : model.script) {
        bool lineEvent = false;

        if (event.type == EventType::LineFail ||
            event.type == EventType::LineRepair ||
            event.type == EventType::MaintStart ||
            event.type == EventType::MaintEnd ||
            event.type == EventType::ReconnectAttempt) {
            lineEvent = true;
        }

        bool allLoadsEvent = (event.type == EventType::DemandChange && event.targetId < 0);
        bool nodeEvent = (event.type != EventType::Tick && !lineEvent && !allLoadsEvent);

        if (lineEvent &&
            (event.targetId < 0 || event.targetId >= (int)model.lines.size())) {
            error = path + ": event refers to unknown line " + to_string(event.targetId);
            return false;
        }

        if (nodeEvent &&
            (event.targetId < 0 || event.targetId >= (int)model.nodes.size())) {
            error = path + ": event refers to unknown node " + to_string(event.targetId);
            return false;
        }
    }

    // Build the adjacency list after every node and line has passed validation.
    buildAdjacency(model);
    return true;
}

} // namespace gp
