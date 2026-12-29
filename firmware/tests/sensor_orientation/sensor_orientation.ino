#include <Wire.h>
#include <Adafruit_LSM6DSOX.h>
#include <MadgwickAHRS.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_LIS3MDL.h>

// Sensor objects
Adafruit_LSM6DSOX lsm6dsox;
Adafruit_LIS3MDL mag;
Madgwick filter;

// Variables for yaw, pitch, and roll
float yaw = 0.0;
float pitch = 0.0;
float roll = 0.0;
unsigned long lastTime = 0;
float deltaYaw = 0.0;

// Constant drift rate (this will be added or subtracted every loop)
float constantDriftRate = 0.000275;  // You can change this to a positive or negative value for the direction of drift correction

void setup() {
    // Initialize serial communication
    Serial.begin(115200);
    Wire.begin();  // Use the default SDA and SCL pins (no need to specify them)

    // Initialize LSM6DSOX sensor
    if (!lsm6dsox.begin_I2C()) {
        Serial.println("Failed to find LSM6DSOX");
        while (1);
    }
    if (!mag.begin_I2C()) {
        Serial.println("Couldn't find the magnetometer!");
        while (1);
    }

    Serial.println("Magnetometer initialized!");

    // Start Madgwick filter with sampling rate
    filter.begin(100);  // Sampling rate of 100Hz
    Serial.println("Sensors initialized!");
}

void loop() {
    // Time calculation
    unsigned long now = millis();
    float dt = (now - lastTime) / 1000.0; // Time step in seconds
    lastTime = now;

    sensors_event_t accel, gyro, temp;

    // Read accelerometer and gyroscope data from LSM6DSOX
    lsm6dsox.getEvent(&accel, &gyro, &temp);

    // Use accelerometer data for pitch and roll
    pitch = atan2(accel.acceleration.y, sqrt(accel.acceleration.x * accel.acceleration.x + accel.acceleration.z * accel.acceleration.z));
    roll = atan2(accel.acceleration.x, sqrt(accel.acceleration.y * accel.acceleration.y + accel.acceleration.z * accel.acceleration.z));

    // Convert to degrees
    pitch = pitch * 180.0 / 3.14159;
    roll = roll * 180.0 / 3.14159;

    // Use gyroscope for yaw calculation (only small movement)
    deltaYaw = gyro.gyro.z * dt; // Integration of gyro data for yaw change
    yaw += deltaYaw;

    // Apply constant drift correction: add/subtract a constant value every loop
    yaw += constantDriftRate;  // This will either add or subtract the drift rate to the yaw

    // Limit yaw to max 20 degrees in either direction (assuming small movements)
    if (yaw > 20.0) {
        yaw = 20.0;
    } else if (yaw < -20.0) {
        yaw = -20.0;
    }

    // Print the results to the Serial Monitor
    Serial.print("Pitch: "); Serial.print(pitch); Serial.print("° ");
    Serial.print("Roll: "); Serial.print(roll); Serial.print("° ");
    Serial.print("Yaw: "); Serial.println(yaw); // Yaw calculated based on gyro data

    // Get magnetometer data for visualization
    sensors_event_t event;
    mag.getEvent(&event);

    // Print magnetic field values in a format readable by Serial Plotter
    Serial.print(event.magnetic.x);
    Serial.print(",");
    Serial.print(event.magnetic.y);
    Serial.print(",");
    Serial.println(event.magnetic.z);

    delay(50); // Short delay for smooth graphing
}
