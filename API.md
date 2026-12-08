# UUtzinger_ELVH API

## Configuration

Use the calibrated limits for the part, expressed in one pressure unit. These limits can be negative, positive, or span zero. The returned pressure uses that same unit. Example ranges include −100 to +100 mbar for M100D, −500 to 0 mbar for MN50G, and 600 to 1100 mbar absolute for M611A. Use the calibrated range in the ordering table and avoid substituting a proof-pressure or burst-pressure rating. [ELVH datasheet, pp. 4–7](https://www.allsensors.com/hubfs/Product-Data-Sheets/DS-0376.pdf#page=7)

| Output interface code | 7-bit address |
| --- | --- |
| `2` | `0x28` |
| `3` | `0x38` |
| `4` | `0x48` |
| `5` | `0x58` |
| `6` | `0x68` |
| `7` | `0x78` |

`static uint8_t addressForInterface(char interfaceCode)` maps those six output options to a 7-bit address. It returns zero for other codes. Confirm that your controller can issue `0x78` as a 7-bit address before choosing interface 7. That value is in the range normally reserved for 10-bit I²C addressing, so some controllers may reject it.

| Transfer function code | Minimum pressure count | Maximum pressure count |
| --- | --- | --- |
| `TransferFunction::A` | 10% of 16384 | 90% of 16384 |
| `TransferFunction::B` | 5% of 16384 | 95% of 16384 |
| `TransferFunction::C` | 5% of 16384 | 85% of 16384 |
| `TransferFunction::D` | 4% of 16384 | 94% of 16384 |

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
