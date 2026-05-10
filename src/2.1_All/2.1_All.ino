#include <Wire.h>
#include <Adafruit_DPS310.h>
#include <SensirionI2cScd4x.h>
#include <BH1750.h>

#define I2C_SDA 1
#define I2C_SCL 0
#define INTERVAL_MS 15000UL

Adafruit_DPS310    dps;
SensirionI2cScd4x  scd;
BH1750             bh;

#define RPR_ADDR        ((uint8_t)0x38)
#define RPR_SYSTEM_CTRL 0x40
#define RPR_MODE_CTRL   0x41
#define RPR_ALS_PS_CTRL 0x42
#define RPR_PS_CTRL     0x43
#define RPR_ALS0_LSB    0x46

bool rpr_writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(RPR_ADDR);
  Wire.write(reg); Wire.write(val);
  return Wire.endTransmission() == 0;
}
bool rpr_readRegs(uint8_t reg, uint8_t *buf, uint8_t n) {
  Wire.beginTransmission(RPR_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)RPR_ADDR, (uint8_t)n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}
float rpr_lux(uint16_t d0, uint16_t d1) {
  if (d0 == 0) return 0;
  float r = (float)d1 / (float)d0;
  float lx;
  if (r < 0.595f)      lx = 1.682f * d0 - 1.877f * d1;
  else if (r < 1.015f) lx = 0.644f * d0 - 0.132f * d1;
  else if (r < 1.352f) lx = 0.756f * d0 - 0.243f * d1;
  else if (r < 3.053f) lx = 0.766f * d0 - 0.250f * d1;
  else                 lx = 0;
  return lx < 0 ? 0 : lx;
}

bool ok_dps = false, ok_scd = false, ok_rpr = false, ok_bh = false;
unsigned long boot_ms = 0;

void setup() {
  Serial.begin(115200);
  delay(800);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);
  delay(200);

  if (dps.begin_I2C(0x77, &Wire)) {
    dps.configurePressure(DPS310_1HZ, DPS310_128SAMPLES);
    dps.configureTemperature(DPS310_1HZ, DPS310_128SAMPLES);
    ok_dps = true;
  }

  scd.begin(Wire, SCD41_I2C_ADDR_62);
  scd.stopPeriodicMeasurement();
  delay(500);
  uint64_t serial_no = 0;
  if (scd.getSerialNumber(serial_no) == 0) {
    scd.startPeriodicMeasurement();
    ok_scd = true;
  }

  Wire.beginTransmission(RPR_ADDR);
  if (Wire.endTransmission() == 0) {
    rpr_writeReg(RPR_SYSTEM_CTRL, 0xC0); delay(10);
    rpr_writeReg(RPR_ALS_PS_CTRL, 0x02);
    rpr_writeReg(RPR_PS_CTRL,     0x20);
    rpr_writeReg(RPR_MODE_CTRL,   0xC6);
    ok_rpr = true;
  }

  if (bh.begin(BH1750::CONTINUOUS_HIGH_RES_MODE_2)) {
    bh.setMTreg(254);
    ok_bh = true;
  }

  boot_ms = millis();
  delay(2000);
}

void loop() {
  unsigned long t = (millis() - boot_ms) / 1000UL;

  float dps_temp = NAN, dps_pres = NAN;
  if (ok_dps) {
    int retry = 0;
    while ((!dps.temperatureAvailable() || !dps.pressureAvailable()) && retry++ < 200) delay(10);
    sensors_event_t te, pe;
    if (dps.getEvents(&te, &pe)) { dps_temp = te.temperature; dps_pres = pe.pressure; }
  }

  uint16_t scd_co2 = 0;
  float scd_temp = NAN, scd_rh = NAN;
  bool scd_have = false;
  if (ok_scd) {
    bool ready = false;
    for (int i = 0; i < 50 && !ready; i++) {
      if (scd.getDataReadyStatus(ready) != 0) break;
      if (!ready) delay(100);
    }
    if (ready && scd.readMeasurement(scd_co2, scd_temp, scd_rh) == 0) scd_have = true;
  }

  float rpr_lx = NAN;
  if (ok_rpr) {
    uint8_t buf[4];
    if (rpr_readRegs(RPR_ALS0_LSB, buf, 4)) {
      uint16_t d0 = (uint16_t)buf[0] | ((uint16_t)buf[1] << 8);
      uint16_t d1 = (uint16_t)buf[2] | ((uint16_t)buf[3] << 8);
      rpr_lx = rpr_lux(d0, d1);
    }
  }

  float bh_lx = NAN;
  if (ok_bh && bh.measurementReady(true)) bh_lx = bh.readLightLevel();

  Serial.printf("t = %lu s\n", t);

  if (ok_dps && !isnan(dps_temp)) {
    Serial.printf("  DPS310    Temperature = %.2f C       Pressure = %.2f hPa\n",
                  dps_temp, dps_pres);
  } else {
    Serial.println("  DPS310    (no data)");
  }

  if (scd_have) {
    Serial.printf("  SCD41     CO2 = %u ppm              Temperature = %.2f C    Humidity = %.2f %%\n",
                  scd_co2, scd_temp, scd_rh);
  } else {
    Serial.println("  SCD41     (no data yet)");
  }

  if (ok_rpr && !isnan(rpr_lx)) {
    Serial.printf("  RPR-0521  Illuminance = %.2f lx\n", rpr_lx);
  } else {
    Serial.println("  RPR-0521  (no data - sensor failure)");
  }

  if (ok_bh && !isnan(bh_lx)) {
    Serial.printf("  BH1750    Illuminance = %.2f lx\n", bh_lx);
  } else {
    Serial.println("  BH1750    (no data)");
  }

  Serial.println();

  unsigned long elapsed = (millis() - boot_ms) - t * 1000UL;
  long wait = (long)INTERVAL_MS - (long)elapsed;
  if (wait < 1000) wait = 1000;
  delay(wait);
}