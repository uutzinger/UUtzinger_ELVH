// Read pressure and internal sensor temperature over I2C at 115200 baud.
#include <Wire.h>
#include <UUtzinger_ELVH.h>

// ELVH-M100D-HRND-I-N2A4. Change these settings for a different ordering code.
const UUtzinger_ELVH::Configuration config{
    0x28, -100.0f, 100.0f, UUtzinger_ELVH::TransferFunction::A
};

UUtzinger_ELVH sensor;
bool ready = false;

void setup()
{
    Serial.begin(115200);
    Wire.begin();
    Wire.setClock(100000);
    delay(5); // Allow the digital sensor to start after power is applied.

    const int8_t status = sensor.begin(Wire, config);
    ready = status == UUtzinger_ELVH::kOk;
    if (!ready)
    {
        Serial.print("ELVH setup error ");
        Serial.println(status);
    }
}

void loop()
{
    if (!ready)
    {
        delay(1000);
        return;
    }

    UUtzinger_ELVH::Sample sample{};
    const int8_t status = sensor.readSample(sample);
    if (status == UUtzinger_ELVH::kOk)
    {
        Serial.print("pressure=");
        Serial.print(sample.pressure, 3);
        Serial.print(" mbar, sensor_temp=");
        Serial.print(sample.temperature_C, 2);
        Serial.println(" C");
    }
    else if (status != UUtzinger_ELVH::kNoNewData)
    {
        Serial.print("ELVH read error ");
        Serial.println(status);
    }
    delay(100);
}
