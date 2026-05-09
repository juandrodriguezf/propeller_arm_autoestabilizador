#include <Wire.h>
#include <Arduino.h>

// Prototipos de funciones
bool iniciarMPU();
void esperarConfirmacion();
float calibrarGyro();
float calibrarAngulo();
float calcularAnguloAcelerometro();

const int MPU_ADDR = 0x68;

const float ACCEL_SCALE = 16384.0;

// ======================================================
// SETUP
// ======================================================

void setup() {

  Serial.begin(115200);
  Wire.begin();

  delay(1000);

  Serial.println(F("==================================="));
  Serial.println(F(" CALIBRADOR MPU6050"));
  Serial.println(F("==================================="));
  Serial.println();

  // ==================================================
  // INICIAR MPU
  // ==================================================

  if (!iniciarMPU()) {

    Serial.println(F("ERROR: No se pudo comunicar con MPU6050."));
    Serial.println(F("Verifique SDA=A4, SCL=A5, 5V y GND."));

    while (1);
  }

  Serial.println(F("MPU6050 detectado correctamente."));
  Serial.println();

  // ==================================================
  // CALIBRAR GIROSCOPIO
  // ==================================================

  Serial.println(F("FASE 1: CALIBRAR GIROSCOPIO"));
  Serial.println(F("-----------------------------------"));
  Serial.println(F("Mantenga el brazo TOTALMENTE quieto."));
  Serial.println(F("Presione 'c' y ENTER para continuar."));
  Serial.println();

  esperarConfirmacion();

  float gyro_offset_y = calibrarGyro();

  Serial.println();

  // ==================================================
  // CALIBRAR ANGULO 0
  // ==================================================

  Serial.println(F("FASE 2: CALIBRAR ANGULO 0"));
  Serial.println(F("-----------------------------------"));
  Serial.println(F("Coloque el brazo en la posicion"));
  Serial.println(F("que usted define como 0 grados."));
  Serial.println(F("Presione 'c' y ENTER para tomar lectura."));
  Serial.println();

  esperarConfirmacion();

  float angle_0 = calibrarAngulo();

  Serial.print(F("angle_0 = "));
  Serial.println(angle_0, 2);

  Serial.println();

  // ==================================================
  // CALIBRAR ANGULO 60
  // ==================================================

  Serial.println(F("FASE 3: CALIBRAR ANGULO 60"));
  Serial.println(F("-----------------------------------"));
  Serial.println(F("Coloque fisicamente el brazo en 60 grados."));
  Serial.println(F("Presione 'c' y ENTER para tomar lectura."));
  Serial.println();

  esperarConfirmacion();

  float angle_60 = calibrarAngulo();

  Serial.print(F("angle_60 = "));
  Serial.println(angle_60, 2);

  Serial.println();

  // ==================================================
  // CALIBRAR ANGULO 90
  // ==================================================

  Serial.println(F("FASE 4: CALIBRAR ANGULO 90"));
  Serial.println(F("-----------------------------------"));
  Serial.println(F("Coloque fisicamente el brazo en 90 grados."));
  Serial.println(F("Presione 'c' y ENTER para tomar lectura."));
  Serial.println();

  esperarConfirmacion();

  float angle_90 = calibrarAngulo();

  Serial.print(F("angle_90 = "));
  Serial.println(angle_90, 2);

  Serial.println();

  // ==================================================
  // RESUMEN FINAL
  // ==================================================

  Serial.println(F("==================================="));
  Serial.println(F(" RESUMEN FINAL"));
  Serial.println(F("==================================="));
  Serial.println();

  Serial.println(F("// COPIAR ESTOS VALORES"));
  Serial.println();

  Serial.print(F("float gyro_offset_y = "));
  Serial.print(gyro_offset_y, 4);
  Serial.println(F(";"));

  Serial.println();

  Serial.print(F("float angle_0 = "));
  Serial.print(angle_0, 2);
  Serial.println(F(";"));

  Serial.print(F("float angle_60 = "));
  Serial.print(angle_60, 2);
  Serial.println(F(";"));

  Serial.print(F("float angle_90 = "));
  Serial.print(angle_90, 2);
  Serial.println(F(";"));

  Serial.println();
  Serial.println(F("==================================="));
  Serial.println(F(" FIN CALIBRACION"));
  Serial.println(F("==================================="));
  Serial.println();

  Serial.println(F("Copie estos valores al sketch principal."));
}

// ======================================================
// LOOP
// ======================================================

void loop() {

  static unsigned long lastPrint = 0;

  if (millis() - lastPrint >= 100) {

    lastPrint = millis();

    float angle = calcularAnguloAcelerometro();

    Serial.print(F("Angulo actual: "));
    Serial.println(angle, 2);
  }
}

// ======================================================
// INICIAR MPU
// ======================================================

bool iniciarMPU() {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x75);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU_ADDR, 1, true);

  if (Wire.available() == 0) return false;

  uint8_t who = Wire.read();

  Serial.print(F("WHO_AM_I: 0x"));
  Serial.println(who, HEX);

  if (who != 0x68 && who != 0x70 && who != 0x71) {
    return false;
  }

  // Wake up MPU

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x01);
  Wire.endTransmission(true);

  delay(100);

  // Gyro ±250°/s

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x1B);
  Wire.write(0x00);
  Wire.endTransmission(true);

  // Accel ±2g

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x1C);
  Wire.write(0x00);
  Wire.endTransmission(true);

  delay(100);

  return true;
}

// ======================================================
// ESPERAR CONFIRMACION
// ======================================================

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

// ======================================================
// CALIBRAR GYRO
// ======================================================

float calibrarGyro() {

  float gyro_sum = 0.0;

  const int samples = 1000;

  for (int i = 0; i < samples; i++) {

    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x45);
    Wire.endTransmission(false);

    Wire.requestFrom(MPU_ADDR, 2, true);

    int16_t gyro_y = Wire.read() << 8 | Wire.read();

    gyro_sum += gyro_y / 131.0;

    delay(2);

    if (i % 200 == 0) {
      Serial.print(F("."));
    }
  }

  float avg = gyro_sum / samples;

  Serial.println();
  Serial.print(F("gyro_offset_y = "));
  Serial.println(avg, 4);

  return avg;
}

// ======================================================
// CALIBRAR ANGULO
// ======================================================

float calibrarAngulo() {

  float angle_sum = 0.0;

  const int samples = 300;

  for (int i = 0; i < samples; i++) {

    angle_sum += calcularAnguloAcelerometro();

    delay(10);

    if (i % 50 == 0) {
      Serial.print(F("."));
    }
  }

  float avg = angle_sum / samples;

  Serial.println();

  return avg;
}

// ======================================================
// CALCULAR ANGULO ACELEROMETRO
// ======================================================

float calcularAnguloAcelerometro() {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU_ADDR, 6, true);

  int16_t ax = Wire.read() << 8 | Wire.read();

  // Saltar AY
  Wire.read();
  Wire.read();

  int16_t az = Wire.read() << 8 | Wire.read();

  float ax_g = ax / ACCEL_SCALE;
  float az_g = az / ACCEL_SCALE;

  float angle = atan2(-ax_g, az_g) * 180.0 / PI;

  return angle;
}