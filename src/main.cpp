#include <Wire.h>

const int MPU_ADDR = 0x68;
const int PIN_POT = A0;
const float ACCEL_SCALE = 16384.0;

void setup() {
  Serial.begin(115200);
  Wire.begin();
  delay(1000);

  Serial.println(F("=== CALIBRADOR 60 Y 90 GRADOS ==="));
  Serial.println();

  if (!iniciarMPU()) {
    Serial.println(F("ERROR: No se pudo comunicar con MPU6050."));
    Serial.println(F("Verifique SDA=A4, SCL=A5, 5V y GND."));
    while (1);
  }

  Serial.println(F("MPU6050 detectado correctamente."));
  Serial.println();

  Serial.println(F("Fase 1: Calibrar giroscopio"));
  Serial.println(F("Mantenga el brazo totalmente quieto."));
  Serial.println(F("Presione 'c' y Enter para continuar."));
  esperarConfirmacion();

  float gyro_offset_y = calibrarGyro();
  Serial.println();

  Serial.println(F("Fase 2: Calibrar potenciometro - posicion 60 grados"));
  Serial.println(F("Coloque el potenciometro en la posicion que usted define como 60 grados."));
  Serial.println(F("Presione 'c' y Enter para tomar la lectura."));
  esperarConfirmacion();

  int pot_raw_60 = calibrarPotenciometro();
  Serial.print(F("pot_raw_60 = "));
  Serial.println(pot_raw_60);
  Serial.println();

  Serial.println(F("Fase 3: Calibrar potenciometro - posicion 90 grados"));
  Serial.println(F("Coloque el potenciometro en la posicion que usted define como 90 grados."));
  Serial.println(F("Presione 'c' y Enter para tomar la lectura."));
  esperarConfirmacion();

  int pot_raw_90 = calibrarPotenciometro();
  Serial.print(F("pot_raw_90 = "));
  Serial.println(pot_raw_90);
  Serial.println();

  Serial.println(F("Fase 4: Calibrar angulo 60 grados (helice/brazo)"));
  Serial.println(F("Coloque fisicamente el brazo en 60 grados."));
  Serial.println(F("Presione 'c' y Enter para tomar la lectura del MPU."));
  esperarConfirmacion();

  float angle_60 = calibrarAngulo();
  Serial.print(F("angle_60 = "));
  Serial.println(angle_60, 2);
  Serial.println();

  Serial.println(F("Fase 5: Calibrar angulo 90 grados (helice/brazo)"));
  Serial.println(F("Coloque fisicamente el brazo en 90 grados."));
  Serial.println(F("Presione 'c' y Enter para tomar la lectura del MPU."));
  esperarConfirmacion();

  float angle_90 = calibrarAngulo();
  Serial.print(F("angle_90 = "));
  Serial.println(angle_90, 2);
  Serial.println();

  Serial.println(F("=== RESUMEN DE CALIBRACION ==="));
  Serial.println();
  Serial.print(F("gyro_offset_y = "));
  Serial.println(gyro_offset_y, 4);
  Serial.print(F("pot_raw_60 = "));
  Serial.println(pot_raw_60);
  Serial.print(F("pot_raw_90 = "));
  Serial.println(pot_raw_90);
  Serial.print(F("angle_60 = "));
  Serial.println(angle_60, 2);
  Serial.print(F("angle_90 = "));
  Serial.println(angle_90, 2);
  Serial.println();
  Serial.println(F("=== FIN RESUMEN ==="));
  Serial.println();
  Serial.println(F("Copie estos valores al sketch de control."));
}

void loop() {
}

bool iniciarMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x75);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 1, true);
  if (Wire.available() == 0) return false;

  uint8_t who = Wire.read();
  Serial.print(F("WHO_AM_I: 0x"));
  Serial.println(who, HEX);
  if (who != 0x68 && who != 0x70 && who != 0x71) return false;

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x01);
  Wire.endTransmission(true);
  delay(100);

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x1B);
  Wire.write(0x00);
  Wire.endTransmission(true);

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x1C);
  Wire.write(0x00);
  Wire.endTransmission(true);
  delay(100);

  return true;
}

void esperarConfirmacion() {
  while (Serial.available() == 0) {
    delay(10);
  }

  while (Serial.available() > 0) {
    char c = Serial.read();
    delay(10);
    if (c == 'c' || c == 'C') {
      Serial.println(F("  -> Confirmado."));
      return;
    }
  }

  esperarConfirmacion();
}

int calibrarPotenciometro() {
  long pot_sum = 0;
  const int samples = 200;
  for (int i = 0; i < samples; i++) {
    pot_sum += analogRead(PIN_POT);
    delay(10);
  }
  return (int)(pot_sum / samples);
}

float calibrarGyro() {
  float gyro_sum = 0.0;
  const int samples = 500;

  for (int i = 0; i < samples; i++) {
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x45);
    Wire.endTransmission(false);
    Wire.requestFrom(MPU_ADDR, 2, true);
    int16_t gyro_y = Wire.read() << 8 | Wire.read();
    gyro_sum += gyro_y / 131.0;
    delay(2);
  }

  float avg = gyro_sum / samples;
  Serial.print(F("gyro_offset_y = "));
  Serial.println(avg, 4);
  return avg;
}

float calibrarAngulo() {
  float angle_sum = 0.0;
  const int samples = 200;
  for (int i = 0; i < samples; i++) {
    angle_sum += calcularAnguloAcelerometro();
    delay(10);
  }
  return angle_sum / samples;
}

float calcularAnguloAcelerometro() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6, true);

  int16_t ax = Wire.read() << 8 | Wire.read();
  Wire.read(); Wire.read();
  int16_t az = Wire.read() << 8 | Wire.read();

  float ax_g = ax / ACCEL_SCALE;
  float az_g = az / ACCEL_SCALE;
  return atan2(-ax_g, az_g) * 180.0 / PI;
}
