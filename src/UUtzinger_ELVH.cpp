#include "UUtzinger_ELVH.h"

#include <math.h>

namespace
{
constexpr float kPressureCountsPerPercent = 16384.0f / 100.0f;
constexpr float kTemperatureDegreesPerCount = 200.0f / 2047.0f;

struct CountSpan
{
    uint8_t minimumPercent;
    uint8_t maximumPercent;
};

constexpr CountSpan kTransferFunctions[] = {{10, 90}, {5, 95}, {5, 85}, {4, 94}};
}

uint8_t UUtzinger_ELVH::addressForInterface(char interfaceCode)
{
    if (interfaceCode < '2' || interfaceCode > '7')
    {
        return 0;
    }
    return static_cast<uint8_t>(0x28 + 0x10 * (interfaceCode - '2'));
}

int8_t UUtzinger_ELVH::begin(TwoWire& wire, const Configuration& config)
{
    wire_ = nullptr;
    const uint8_t transfer = static_cast<uint8_t>(config.transferFunction);
    const float pressureSpan = config.pressureMax - config.pressureMin;
    if (config.address < 0x28 || config.address > 0x78 || (config.address & 0x0F) != 0x08 ||
        transfer >= sizeof(kTransferFunctions) / sizeof(kTransferFunctions[0]) ||
        !isfinite(config.pressureMin) || !isfinite(config.pressureMax) ||
        !isfinite(pressureSpan) || pressureSpan <= 0)
    {
        return kInvalidConfiguration;
    }

    wire_ = &wire;
    address_ = config.address;
    uint8_t bytes[4];
    const int8_t status = readFrame(bytes);
    if (status != kOk && status != kNoNewData)
    {
        wire_ = nullptr;
        return status;
    }

    const CountSpan& span = kTransferFunctions[transfer];
    countsMin_ = span.minimumPercent * kPressureCountsPerPercent;
    pressureMin_ = config.pressureMin;
    pressurePerCount_ = pressureSpan / ((span.maximumPercent - span.minimumPercent) *
                                        kPressureCountsPerPercent);
    return kOk;
}

int8_t UUtzinger_ELVH::readFrame(uint8_t (&bytes)[4])
{
    // ELVH streams pressure/status and temperature directly on a read with STOP.
    if (wire_->requestFrom(address_, static_cast<uint8_t>(sizeof(bytes))) != sizeof(bytes))
    {
        while (wire_->available() > 0 && wire_->read() >= 0)
        {
        }
        return kBusError;
    }

    for (uint8_t& byte : bytes)
    {
        const int value = wire_->read();
        if (value < 0)
        {
            return kBusError;
        }
        byte = static_cast<uint8_t>(value);
    }

    switch (bytes[0] >> 6)
    {
        case 0: return kOk;
        case 1: return kReservedStatus;
        case 2: return kNoNewData;
        default: return kSensorFault;
    }
}

int8_t UUtzinger_ELVH::readSample(Sample& sample)
{
    if (wire_ == nullptr)
    {
        return kNotInitialized;
    }

    uint8_t bytes[4];
    const int8_t status = readFrame(bytes);
    if (status != kOk)
    {
        return status;
    }

    const uint16_t pressure = (static_cast<uint16_t>(bytes[0] & 0x3F) << 8) | bytes[1];
    const uint16_t temperature = (static_cast<uint16_t>(bytes[2]) << 3) | (bytes[3] >> 5);
    sample = {pressureMin_ + (pressure - countsMin_) * pressurePerCount_,
              temperature * kTemperatureDegreesPerCount - 50.0f,
              pressure, temperature};
    return kOk;
}
