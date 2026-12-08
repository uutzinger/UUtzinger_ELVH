# UUtzinger_ELVH API

## Configuration

Use the calibrated limits for the part, expressed in one pressure unit. These limits can be negative, positive, or span zero. The returned pressure uses that same unit. Example ranges include −100 to +100 mbar for M100D, −500 to 0 mbar for MN50G, and 600 to 1100 mbar absolute for M611A. Use the calibrated range in the ordering table and avoid substituting a proof-pressure or burst-pressure rating. [ELVH datasheet, pp. 4–7](https://www.allsensors.com/hubfs/Product-Data-Sheets/DS-0376.pdf#page=7)

### ELVH part-number lookup

```text
ELVH-XXXX-XXXX-A-BCDE
ELVH-M100D-HRND-I-N2A4
```

The first `XXXX` stands for the pressure range code, whose length varies by model. For example, `M100D` means −100 to +100 mbar differential and `001D` means −1 to +1 psi differential. The second `XXXX` is the four-character package and port code, such as `HRND` or `HRRD`. A through E label positions in the pattern. The actual characters at those positions are decoded below. [ELVH ordering table](https://www.allsensors.com/hubfs/Product-Data-Sheets/DS-0376.pdf#page=7)

| Field | Meaning | Ordering codes | Example `I-N2A4` |
| --- | --- | --- | --- |
| A | Compensated temperature range | `C` = 0 to 50 °C, `I` = −20 to 85 °C | `I` = −20 to 85 °C |
| B | Parylene coating and diagnostics | `C` = uncoated, diagnostics on. `E` = coated, diagnostics on. `N` = uncoated, diagnostics off. `P` = coated, diagnostics off. | `N` = uncoated, diagnostics off |
| C | Output interface | `A` = analog, `S` = SPI, `2`–`7` = I²C | `2` = I²C at `0x28` |
| D | Pressure transfer function | `A`–`D` set the output endpoints at minimum and maximum calibrated pressure | `A` = 10–90% |
| E | Nominal supply voltage | `4` = 3.3 V, `5` = 5 V | `4` = 3.3 V |

Examples:

| ELVH part number | Calibrated range | 7-bit I²C address | Transfer function | Supply |
| --- | --- | --- | --- | --- |
| `ELVH-M100D-HRND-I-N2A4` | −100 to +100 mbar | `0x28` | A (10–90%) | 3.3 V |
| `ELVH-M160D-HRRD-C-N2A5` | −160 to +160 mbar | `0x28` | A (10–90%) | 5 V |
| `ELVH-M100D-HRRD-C-N4A4` | −100 to +100 mbar | `0x48` | A (10–90%) | 3.3 V |
| `ELVH-001D-HRRD-I-N2A4` | −1 to +1 psi | `0x28` | A (10–90%) | 3.3 V |

#### Field C — output interface

| Field C code | Output interface | 7-bit I²C address |
| --- | --- | --- |
| `A` | Analog voltage | — |
| `S` | SPI | — |
| `2` | I²C | `0x28` |
| `3` | I²C | `0x38` |
| `4` | I²C | `0x48` |
| `5` | I²C | `0x58` |
| `6` | I²C | `0x68` |
| `7` | I²C | `0x78` |

The driver supports interface codes `2` through `7`.

`static uint8_t addressForInterface(char interfaceCode)` maps those six output options to a 7-bit address. It returns zero for other codes. Confirm that your controller can issue `0x78` as a 7-bit address before choosing interface 7. That value is in the range normally reserved for 10-bit I²C addressing, so some controllers may reject it.

#### Field D — pressure transfer function

For I²C and SPI parts, the endpoints are percentages of the 14-bit full-scale count base, `2^14 = 16384`. For analog parts, the same percentages apply to the supply voltage.

| Field D code | At minimum calibrated pressure | At maximum calibrated pressure | Driver setting |
| --- | --- | --- | --- |
| `A` | 10% | 90% | `TransferFunction::A` |
| `B` | 5% | 95% | `TransferFunction::B` |
| `C` | 5% | 85% | `TransferFunction::C` |
| `D` | 4% | 94% | `TransferFunction::D` |

#### Field E — Supply Voltage

`4` is 3.3V and `5` is 5V

#### Last 3 digits summary

Match the last three characters of any ELVH I²C part to the table below. Here `x` is `4` for 3.3 V or `5` for 5 V. The table decodes the options printed on the part number and does not imply that every combination is offered for every range or package.

| 7-bit I²C address | A (10–90%) | B (5–95%) | C (5–85%) | D (4–94%) |
| --- | --- | --- | --- | --- |
| `0x28` | `2Ax` | `2Bx` | `2Cx` | `2Dx` |
| `0x38` | `3Ax` | `3Bx` | `3Cx` | `3Dx` |
| `0x48` | `4Ax` | `4Bx` | `4Cx` | `4Dx` |
| `0x58` | `5Ax` | `5Bx` | `5Cx` | `5Dx` |
| `0x68` | `6Ax` | `6Bx` | `6Cx` | `6Dx` |
| `0x78` | `7Ax` | `7Bx` | `7Cx` | `7Dx` |

`Configuration` contains `address`, `pressureMin`, `pressureMax` and `transferFunction`, in that order. Select these settings using the manufacturer's ordering code. A successful I²C transfer confirms that a device is responding but cannot identify its pressure range or transfer function.

## Setup and sampling

`int8_t begin(TwoWire& wire, const Configuration& config)` validates the configuration and requests one four-byte frame to check communication. A stale startup frame is sufficient to establish communication. That first frame is discarded. A failed `begin()` leaves the instance unavailable for sampling. Call it again after correcting the problem.

The application owns the lifetime, pins, clock, timeout and scheduling of `wire`. Serialize calls with other users of the same bus. Each sample uses one I²C read ending in STOP. The sensor produces measurements automatically and needs no register selection or conversion command.

`int8_t readSample(Sample& sample)` updates the following fields only when the transfer is complete and the sensor reports current data.

| Field | Meaning |
| --- | --- |
| `pressure` | Calibrated pressure in the configured units |
| `temperature_C` | Internal sensor temperature in °C |
| `pressureCounts` | 14-bit pressure output |
| `temperatureCounts` | 11-bit temperature output |

Pressure is a linear mapping from the configured count endpoints to the pressure endpoints. Values outside those endpoints are extrapolated and fall outside the calibrated range. The temperature calculation is `raw * 200 / 2047 - 50`. Polling before the sensor has updated can return stale data. [ELVH datasheet, pp. 6 and 9–12](https://www.allsensors.com/hubfs/Product-Data-Sheets/DS-0376.pdf#page=11)

## Return codes

| Code | Value | Meaning |
| --- | --- | --- |
| `kOk` | 0 | Setup succeeded or a fresh sample was read |
| `kNoNewData` | 1 | Sensor status `10`, data has not updated since the last read |
| `kInvalidConfiguration` | −1 | Invalid address, transfer function, or pressure range |
| `kBusError` | −2 | No response or incomplete I²C transfer |
| `kReservedStatus` | −3 | Sensor status `01`, reserved in DS-0376 |
| `kSensorFault` | −4 | Sensor status `11`, electrical fault or invalid sensor configuration |
| `kNotInitialized` | −100 | No successful `begin()` for the current configuration |
