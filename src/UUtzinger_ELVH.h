#pragma once

#include <Wire.h>

class UUtzinger_ELVH
{
public:
    enum class TransferFunction : uint8_t
    {
        A, // 10% to 90%
        B, //  5% to 95%
        C, //  5% to 85%
        D  //  4% to 94%
    };

    struct Configuration
    {
        uint8_t address; // 7-bit address from the complete ordering code
        float pressureMin;
        float pressureMax; // Same units as pressureMin
        TransferFunction transferFunction;
    };

    struct Sample
    {
        float pressure; // Same units as the configured pressure range
        float temperature_C; // Internal sensor temperature
        uint16_t pressureCounts;
        uint16_t temperatureCounts;
    };

    static constexpr int8_t kOk = 0;
    static constexpr int8_t kNoNewData = 1;
    static constexpr int8_t kInvalidConfiguration = -1;
    static constexpr int8_t kBusError = -2;
    static constexpr int8_t kReservedStatus = -3;
    static constexpr int8_t kSensorFault = -4;
    static constexpr int8_t kNotInitialized = -100;

    UUtzinger_ELVH() = default;
    UUtzinger_ELVH(const UUtzinger_ELVH&) = delete;
    UUtzinger_ELVH& operator=(const UUtzinger_ELVH&) = delete;

    // Returns the 7-bit address for ordering codes '2' through '7', or 0.
    static uint8_t addressForInterface(char interfaceCode);

    // Call after the sensor has powered up. The caller configures Wire,
    // owns the bus and serializes access. begin() checks one frame.
    int8_t begin(TwoWire& wire, const Configuration& config);

    // Reads one frame. Only kOk replaces sample.
    int8_t readSample(Sample& sample);

private:
    int8_t readFrame(uint8_t (&bytes)[4]);

    TwoWire* wire_ = nullptr;
    uint8_t address_ = 0;
    float pressureMin_ = 0;
    float countsMin_ = 0;
    float pressurePerCount_ = 0;
};
