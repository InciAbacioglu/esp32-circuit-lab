# ESP32 Circuit Lab

Arduino sketches that turn an ESP32 into a small circuit-measuring tool. Each one reads node voltages with the ESP32's ADC and works out resistance, current and power from them. They were written for a university electronics lab.

| Sketch | What it measures | ADC pins |
| --- | --- | --- |
| [`resistance_meter`](resistance_meter/resistance_meter.ino) | An unknown resistance, using a 10 kΩ reference and a voltage divider | 34 |
| [`resistance_meter_calibrated`](resistance_meter_calibrated/resistance_meter_calibrated.ino) | The same, with factory ADC calibration and outlier filtering | 34 |
| [`series_circuit`](series_circuit/series_circuit.ino) | Three resistors in series, printed next to the theoretical values | 34, 35 |
| [`parallel_circuit`](parallel_circuit/parallel_circuit.ino) | Branch currents and power for three resistors in parallel | 34 |
| [`mixed_network`](mixed_network/mixed_network.ino) | Seven resistors in series and parallel, from four node voltages | 34, 35, 32, 33 |
| [`mixed_network_theory`](mixed_network_theory/mixed_network_theory.ino) | A second seven-resistor network, compared with the theoretical solution | 34, 35, 32, 33 |
| [`adc_logger`](adc_logger/adc_logger.ino) | Six channels as CSV, corrected with a fitted quadratic curve | 25, 26, 27, 14, 12, 13 |

## How the readings are cleaned up

- **Averaging:** every value comes from 64 to 101 samples.
- **Trimmed mean:** the calibrated sketches sort 101 samples and drop the 10 lowest and 10 highest.
- **Calibration:** they also use the calibration data stored in the chip, and `adc_logger` applies its own fitted curve.

## Running a sketch

1. Install the **esp32** board package in the Arduino IDE (compiled with version 3.3.0).
2. Open a sketch, choose **ESP32 Dev Module** and upload it.
3. Open the Serial Monitor at **115200** baud.

Resistor values are constants at the top of each file, so change them to match your circuit.

> Power the circuit from the ESP32's **3.3 V** pin only. Higher voltages can damage the ADC inputs.

Comments and some of the serial output are in Turkish.
