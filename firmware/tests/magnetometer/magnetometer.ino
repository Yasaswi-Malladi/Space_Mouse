#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_LIS3MDL.h>

// Create an instance of the magnetometer
Adafruit_LIS3MDL mag;

void setup() {
  Serial.begin(115200);
  Wire.begin();  // Initialize I2C on Pro Micro

  if (!mag.begin_I2C()) {
    Serial.println("Couldn't find the magnetometer!");
    while (1);
  }

  Serial.println("Magnetometer initialized!");
}

void loop() {
  sensors_event_t event;
  mag.getEvent(&event);
  
  // Print magnetic field values in a CSV-like format for plotting
  Serial.print(event.magnetic.x);
  Serial.print(",");
  Serial.print(event.magnetic.y);
  Serial.print(",");
  Serial.println(event.magnetic.z);

  delay(50);  // Short delay for smooth plotting
}
