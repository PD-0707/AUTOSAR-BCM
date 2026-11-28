# ESP32 pin mapping

| GPIO | Direction | Function |
|---|---|---|
| 25 | Input | Front-left door switch |
| 26 | Input | Manual wiper button |
| 33 | Input | Darkness simulation switch |
| 21 | Output | Door warning LED |
| 19 | PWM output | Wiper request LED |
| 18 | Output | Headlight LED |

Inputs use internal pull-ups and active-low switches
connected to GND.

Each LED uses a current-limiting resistor.

The remaining door inputs and selected vehicle
conditions are simulated in software.
