#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "hid_state.h"

namespace hidcore {

enum class SerialCommandKind : uint8_t {
    Empty = 0,
    HidEvents,
    Status,
    MouseTest,
    ForgetBond,
    FactoryReset,
    Help,
    Error
};

struct SerialParseResult {
    SerialCommandKind kind{SerialCommandKind::Empty};
    std::vector<HidEvent> events{};
    std::string reply{};
};

bool asciiToHid(char c, uint8_t& usage, uint8_t& shiftMask);
bool namedKeyToHid(const std::string& name, uint8_t& usage, uint8_t& modBit);

class SerialCliParser {
public:
    SerialParseResult parse(const std::string& line);
    void reset();
    uint8_t heldModifiers() const { return heldModifiers_; }

private:
    uint8_t heldModifiers_{0};
};

}  // namespace hidcore
