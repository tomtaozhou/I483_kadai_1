#include <Wire.h>
#include <SensirionI2cScd4x.h>

#define I2C_SDA 1
#define I2C_SCL 0
#define INTERVAL_MS 15000UL

SensirionI2cScd4x scd;

void setup() {
  Serial.begin(115200);
  delay(500);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);
  delay(200);

  scd.begin(Wire, SCD41_I2C_ADDR_62);
  scd.stopPeriodicMeasurement();
  delay(500);

  uint64_t serial = 0;
  if (scd.getSerialNumber(serial) != 0) {
    Serial.println("[ERROR] SCD41 not responding.");
    while (1) delay(1000);
  }

  scd.startPeriodicMeasurement();
}

void loop() {
  delay(INTERVAL_MS);

  bool ready = false;
  for (int i = 0; i < 50 && !ready; i++) {
    if (scd.getDataReadyStatus(ready) != 0) break;
    if (!ready) delay(100);
  }
  if (!ready) return;

  uint16_t co2 = 0;
  float temp = 0, rh = 0;
  if (scd.readMeasurement(co2, temp, rh) != 0) return;

  unsigned long t = millis() / 1000UL;
  Serial.printf("t = %lu s\n", t);
  Serial.printf("  SCD41     CO2 = %u ppm    Temperature = %.2f C    Humidity = %.2f %%\n\n",
                co2, temp, rh);
}