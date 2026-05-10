#include <Wire.h>

#define I2C_SDA 1
#define I2C_SCL 0
#define INTERVAL_MS 15000UL

#define RPR_ADDR        ((uint8_t)0x38)
#define REG_SYSTEM_CTRL 0x40
#define REG_MODE_CTRL   0x41
#define REG_ALS_PS_CTRL 0x42
#define REG_PS_CTRL     0x43
#define REG_ALS0_LSB    0x46

bool writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(RPR_ADDR);
  Wire.write(reg); Wire.write(val);
  return Wire.endTransmission() == 0;
}

bool readRegs(uint8_t reg, uint8_t *buf, uint8_t n) {
  Wire.beginTransmission(RPR_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)RPR_ADDR, (uint8_t)n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

float convertToLux(uint16_t d0, uint16_t d1) {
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

void setup() {
  Serial.begin(115200);
  delay(500);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);
  delay(200);

  Wire.beginTransmission(RPR_ADDR);
  if (Wire.endTransmission() != 0) {
    Serial.println("[ERROR] RPR-0521RS not found at 0x38.");
    while (1) delay(1000);
  }

  writeReg(REG_SYSTEM_CTRL, 0xC0);
  delay(10);

  writeReg(REG_ALS_PS_CTRL, 0x02);
  writeReg(REG_PS_CTRL,     0x20);
  writeReg(REG_MODE_CTRL,   0xC6);

  delay(450);
}

void loop() {
  uint8_t buf[4];
  if (!readRegs(REG_ALS0_LSB, buf, 4)) {
    delay(INTERVAL_MS);
    return;
  }
  uint16_t d0 = (uint16_t)buf[0] | ((uint16_t)buf[1] << 8);
  uint16_t d1 = (uint16_t)buf[2] | ((uint16_t)buf[3] << 8);
  float lux = convertToLux(d0, d1);

  unsigned long t = millis() / 1000UL;
  Serial.printf("t = %lu s\n", t);
  Serial.printf("  RPR-0521  Illuminance = %.2f lx    (raw D0 = %u, D1 = %u)\n\n",
                lux, d0, d1);

  delay(INTERVAL_MS);
}