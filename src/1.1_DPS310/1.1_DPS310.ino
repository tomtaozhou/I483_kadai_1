#include <Wire.h>
#include <Adafruit_DPS310.h>

#define I2C_SDA 1
#define I2C_SCL 0
#define INTERVAL_MS 15000UL

Adafruit_DPS310 dps;

void setup() {
  Serial.begin(115200);
  delay(500);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);
  delay(200);

  if (!dps.begin_I2C(0x77, &Wire)) {
    Serial.println("[ERROR] DPS310 not found at 0x77.");
    while (1) delay(1000);
  }

  dps.configurePressure(DPS310_1HZ, DPS310_128SAMPLES);
  dps.configureTemperature(DPS310_1HZ, DPS310_128SAMPLES);
}

void loop() {
  while (!dps.temperatureAvailable() || !dps.pressureAvailable()) delay(10);

  sensors_event_t te, pe;
  dps.getEvents(&te, &pe);

  unsigned long t = millis() / 1000UL;
  Serial.printf("t = %lu s\n", t);
  Serial.printf("  DPS310    Temperature = %.2f C    Pressure = %.2f hPa\n\n",
                te.temperature, pe.pressure);

  delay(INTERVAL_MS);
}