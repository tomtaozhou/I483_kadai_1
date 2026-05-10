#include <Wire.h>
#include <BH1750.h>

#define I2C_SDA 1
#define I2C_SCL 0
#define INTERVAL_MS 15000UL

BH1750 bh;

void setup() {
  Serial.begin(115200);
  delay(500);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);
  delay(200);

  if (!bh.begin(BH1750::CONTINUOUS_HIGH_RES_MODE_2)) {
    Serial.println("[ERROR] BH1750 begin() failed.");
    while (1) delay(1000);
  }

  bh.setMTreg(254);
}

void loop() {
  while (!bh.measurementReady(true)) delay(10);

  float lux = bh.readLightLevel();
  unsigned long t = millis() / 1000UL;

  Serial.printf("t = %lu s\n", t);
  Serial.printf("  BH1750    Illuminance = %.2f lx\n\n", lux);

  delay(INTERVAL_MS);
}