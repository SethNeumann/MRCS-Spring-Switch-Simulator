/*
I2C scanner. Upload, then open Tools > Serial Monitor at 9600 baud.
Lists the address of every I2C device found on A4 (SDA) / A5 (SCL).
*/

#include <Wire.h>

void setup()
{
  Wire.begin();
  Serial.begin(9600);
  while (!Serial) { }
  Serial.println("I2C scanner");
}

void loop()
{
  int found = 0;
  for (byte address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      Serial.print("Device found at 0x");
      if (address < 16) Serial.print("0");
      Serial.println(address, HEX);
      found++;
    }
  }
  if (found == 0) Serial.println("No I2C devices found - check wiring (SDA=A4, SCL=A5, VCC, GND)");
  Serial.println("----");
  delay(3000);
}
