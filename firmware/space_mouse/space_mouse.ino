#include <Wire.h>
#include <Adafruit_LSM6DSOX.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_LIS3MDL.h>
#include "HID.h"

// Sensor objects
Adafruit_LSM6DSOX lsm6dsox;
Adafruit_LIS3MDL mag;

// Yaw, pitch, and roll variables
float yaw = 0.0;
float previousYaw = 0.0;  // To store the previous yaw for comparison
float pitch = 0.0;
float roll = 0.0;
unsigned long lastUpdate = 0;

// Deadzone thresholds for yaw, pitch, and roll

float pitchDeadzone = 5.0;  // Pitch deadzone ±5 degrees
float rollDeadzone = 5.0;  // Roll deadzone ±5 degrees
const int potPin = A0;  // Analog pin connected to potentiometer wiper
int potValue = 0;   

// Variables for the reset function based on time
unsigned long lastYawStableTime = 0;
const float yawStabilityThreshold = 0.25;  // Yaw must stay within 0.1 for reset to trigger
const unsigned long yawStableTimeThreshold = 1500;  // Time threshold in milliseconds (1.5 seconds)

// Threshold for detecting significant change in yaw
const float yawChangeThreshold = 0.01;  // Only update yaw if change is larger than 0.05

// Scaling factor for translation from magnetic field readings
const float magScale = 10.0;
// Convert yaw, pitch, roll to HID values (scaled)



// HID Report Descriptor (SpaceMouse Emulation)
static const uint8_t _hidReportDescriptor[] PROGMEM = {
  0x05, 0x01, 0x09, 0x08, 0xa1, 0x01, 0xa1, 0x00,
  0x85, 0x01, 0x16, 0x00, 0x80, 0x26, 0xff, 0x7f,
  0x36, 0x00, 0x80, 0x46, 0xff, 0x7f, 0x09, 0x30,
  0x09, 0x31, 0x09, 0x32, 0x75, 0x10, 0x95, 0x03,
  0x81, 0x02, 0xC0, 0xa1, 0x00, 0x85, 0x02, 0x16,
  0x00, 0x80, 0x26, 0xff, 0x7f, 0x36, 0x00, 0x80,
  0x46, 0xff, 0x7f, 0x09, 0x33, 0x09, 0x34, 0x09,
  0x35, 0x75, 0x10, 0x95, 0x03, 0x81, 0x02, 0xC0,
  0xa1, 0x00, 0x85, 0x03, 0x15, 0x00, 0x25, 0x01,
  0x75, 0x01, 0x95, 32, 0x05, 0x09, 0x19, 1, 0x29,
  0x20, 0x81, 0x02, 0xC0, 0xC0
};

void setup() {
    Wire.begin();
    lsm6dsox.begin_I2C();
    mag.begin_I2C();
    pinMode(5, INPUT_PULLUP);
    static HIDSubDescriptor node(_hidReportDescriptor, sizeof(_hidReportDescriptor));
    HID().AppendDescriptor(&node);
        // Initial calibration to find yaw offset
    sensors_event_t accel, gyro, temp, magEvent;
    lsm6dsox.getEvent(&accel, &gyro, &temp);
    mag.getEvent(&magEvent);
}

void send_command(int16_t rx, int16_t ry, int16_t rz, int16_t x, int16_t y, int16_t z) {
    uint8_t trans[6] = { x & 0xFF, x >> 8, y & 0xFF, y >> 8, z & 0xFF, z >> 8 };
    HID().SendReport(1, trans, 6);
    uint8_t rot[6] = { rx & 0xFF, rx >> 8, ry & 0xFF, ry >> 8, rz & 0xFF, rz >> 8 };
    HID().SendReport(2, rot, 6);
}

void loop() {
    unsigned long now = millis();
    float dt = (now - lastUpdate) / 1000.0; // Calculate delta time in seconds
    lastUpdate = now;
    potValue = analogRead(potPin); 
    sensors_event_t accel, gyro, temp, magEvent;
    lsm6dsox.getEvent(&accel, &gyro, &temp);  // Get the latest accelerometer and gyro data


    // Calculate pitch and roll using accelerometer data
    pitch = atan2(accel.acceleration.y, sqrt(accel.acceleration.x * accel.acceleration.x + accel.acceleration.z * accel.acceleration.z)) * 180.0 / 3.14159;
    roll = atan2(accel.acceleration.x, sqrt(accel.acceleration.y * accel.acceleration.y + accel.acceleration.z * accel.acceleration.z)) * 180.0 / 3.14159;

    // Pitch and Roll Deadzone logic (no deadzone for Yaw)
    if (pitch > pitchDeadzone) {
        pitch -= pitchDeadzone;  // Apply threshold correction
    } else if (pitch < -pitchDeadzone) {
        pitch += pitchDeadzone;  // Apply threshold correction
    } else {
        pitch = 0.0;  // Set to 0 if within deadzone
    }

    if (roll > rollDeadzone) {
        roll -= rollDeadzone;  // Apply threshold correction
    } else if (roll < -rollDeadzone) {
        roll += rollDeadzone;  // Apply threshold correction
    } else {
        roll = 0.0;  // Set to 0 if within deadzone
    }

        yaw += gyro.gyro.z * dt;

    // Check if yaw change is below threshold and freeze yaw if necessary
    if (abs(yaw - previousYaw) < yawChangeThreshold) {
        yaw = previousYaw;  // "Freeze" yaw
        Serial.println("Yaw change below threshold, freezing yaw.");
    } else {
        previousYaw = yaw;  // Update previousYaw to the new value
    }

    // Normalize yaw to -180 to 180 degrees
    if (yaw > 180) yaw -= 360;
    if (yaw < -180) yaw += 360;

    // Check if yaw is stable for a long enough time (1.5 seconds) to reset it
    if (abs(yaw) <= yawStabilityThreshold) {
        if (lastYawStableTime == 0) {
            lastYawStableTime = now;  // Start timing if yaw is stable
        } else if ((now - lastYawStableTime) >= yawStableTimeThreshold) {
            yaw = 0.0;  // Reset yaw to zero if it has been stable for 1.5 seconds
            //Serial.println("Yaw reset to 0 after stability period.");
            lastYawStableTime = 0;  // Reset the timer
        }
    } else {
        lastYawStableTime = 0;  // Reset timer if yaw is not within the stability range
    }
    int16_t tx = 0; // Set to 0 as requested
    int16_t ty = 0; // Set to 0 as requested
    int16_t tz = 0; // Set to 0 as requested
    // Apply conditions where if yaw, pitch, or roll exceed ±5 degrees, rx/ry/rz is set to ±50
    int16_t rx = 0, ry = 0, rz = 0;
    // Yaw conditions
    if (yaw*20 > 5.0) {
        rz = 150 * yaw;  // Set rz to 50 if yaw exceeds +5 degrees
    } else if (yaw *20< -5.0) {
        rz = 150 * yaw;  // Set rz to -50 if yaw is less than -5 degrees
    }

    // Pitch conditions
    if (pitch > 10.0) {
        ry = 3 * pitch;  // Set ry to 50 if pitch exceeds +5 degrees
    } else if (pitch < -10.0) {
        ry = 3 *pitch;  // Set ry to -50 if pitch is less than -5 degrees
    }

    // Roll conditions
    if (roll > 10.0) {
        rx = 3 * roll;  // Set rx to 50 if roll exceeds +5 degrees
    } else if (roll < -10.0) {
        rx = 3 * roll;  // Set rx to -50 if roll is less than -5 degrees
    }
    // Get magnetometer data for visualization
    sensors_event_t event;
    mag.getEvent(&event);

    if (event.magnetic.x>50)
    {
      tx = 50;
    }
    if (event.magnetic.x<-160)
    {
      tx =-50;
    }
    if (event.magnetic.y<0)
    {
      tz = 50;
    }
    if (event.magnetic.y>160)
    {
      tz = -50;
    }
    if (potValue > 575)
    {
      ty = (potValue-550)/5;
    }
    if (potValue < 425)
    {
      ty = -(450-potValue)/5;
    }
    // Send HID command with the computed values
    if (digitalRead(5)==0)
    {
    send_command(rx, ry, rz, tx, ty, tz);
    }
    // Short delay to smooth graphing
    delay(20);
}
