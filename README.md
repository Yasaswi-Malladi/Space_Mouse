# Space Mouse

A home-made 3D mouse for CAD. Moving the handle pans, zooms and rotates the model, and the computer sees it as a SpaceMouse-style USB device.

<!-- Photo: save as images/build.jpg, then add ![The finished build](images/build.jpg) -->

<img src="images/cad-assembly.png" width="320" alt="CAD view of the assembly">

*SolidWorks assembly.*

## How it works

An Arduino Pro Micro reads the sensors about 50 times a second and sends six axes over USB HID.

| Axis | Sensor | Method |
|---|---|---|
| Pitch and roll | LSM6DSOX accelerometer | Angle from gravity, with a dead zone |
| Yaw | LSM6DSOX gyroscope | Integrated rate. Small changes are ignored, and yaw resets to zero after 1.5 s close to the centre, which limits drift |
| X and Z movement | LIS3MDL magnetometer | Compares the magnetic field with set thresholds |
| Y movement | Potentiometer on A0 | Distance from the centre position |

A button on pin 5 must be held for movement to be sent, so the model does not drift when the mouse is not in use.

## Hardware

- Arduino Pro Micro (ATmega32U4, which has native USB)
- Adafruit LSM6DSOX and LIS3MDL sensors, both on I2C
- Potentiometer on A0
- Push button between pin 5 and ground

## Files

```
firmware/space_mouse/   Main sketch
firmware/tests/         Sensor test sketches
cad/                    SolidWorks assembly and its five parts
print/                  STL files for the holder and the two plates
images/                 CAD view
```

Open `cad/new desgn.SLDASM` for the whole design. The STL files were exported a few days before the last SolidWorks changes, so export fresh ones before printing.

## Running it

1. In the Arduino IDE, install the **Adafruit LSM6DS**, **Adafruit LIS3MDL** and **Adafruit Unified Sensor** libraries.
2. Select the Pro Micro (or Arduino Leonardo) board.
3. Upload `firmware/space_mouse/space_mouse.ino`.
4. Adjust the magnetometer and potentiometer thresholds near the end of `loop()` for your magnet and build.

The sketches in `firmware/tests/` check each sensor on its own.

## Limitations

- Yaw comes from the gyroscope alone, so slow drift is reduced but not removed.
- X and Z movement is on or off, not proportional.

## Credits

Built by Yasaswi Malladi, using Adafruit's sensor libraries.
