# UUtzinger_ELVH

<table>
  <tr>
    <td><img src="assets/ELVH.png" alt="ELVH pressure sensors" width="320"></td>
    <td>Arduino driver for the Amphenol All Sensors ELVH pressure sensor family with an I²C output. It reads compensated pressure and internal sensor temperature through the Arduino <code>Wire</code> library. It supports the six standard I²C address options, four transfer functions and the calibrated endpoints of differential, gage and absolute sensors. ELVH parts ordered with an SPI or analog output need their corresponding interface.</td>
  </tr>
</table>

## Installation

Clone this repository into the `libraries` directory of your Arduino sketchbook. Open **File → Examples → UUtzinger_ELVH → BasicReadingsI2C** in the Arduino IDE. The library depends only on Arduino Wire.

[Example sketch](examples/BasicReadingsI2C/BasicReadingsI2C.ino)

## Wiring and setup

- Connect GND, the specified 3.3 V or 5 V supply, SDA and SCL according to the package pinout. Provide appropriate I²C pull-ups and use level shifting if the sensor side is pulled up above the controller's I/O voltage.
- Start `Wire` once and choose 100–400 kHz within the limits of every device on that bus. Allow at least 5 ms after applying power before calling the driver's `begin()`.
- Set the address, lower and upper calibrated pressure in the same unit, and transfer function from the **complete part number**. The example uses `ELVH-M100D-HRND-I-N2A4`, which is −100 to +100 mbar with transfer A at `0x28`. Change the example's displayed unit if you select another unit for the range.

```cpp
#include <UUtzinger_ELVH.h>

UUtzinger_ELVH sensor;
const UUtzinger_ELVH::Configuration configuration{
    0x28, -100.0f, 100.0f, UUtzinger_ELVH::TransferFunction::A
};

// After starting Wire and allowing sensor power-up
// const int8_t status = sensor.begin(Wire, configuration);
```

After `begin()` returns `kOk`, call `readSample()`. A successful read returns pressure in the configured units, sensor temperature in °C and both raw counts. Treat `kNoNewData` as a retry and handle negative codes as errors. [API and ordering-code tables](API.md)

## References

- [Amphenol All Sensors ELVH datasheet DS-0376](https://www.allsensors.com/hubfs/Product-Data-Sheets/DS-0376.pdf)
- [ELVH I²C example in Transparent Pneumatic Tactile Sensors for Soft Biomedical Robotics](https://github.com/sinuo-zsn/Transparent-Pneumatic-Tactile-Sensors-for-Soft-Biomedical-Robotics/blob/main/All%20code/Arduino_I2C/ELVH_I2C_demo.ino)

[MIT license](LICENSE)
