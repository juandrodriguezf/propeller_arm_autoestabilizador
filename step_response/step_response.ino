#include <Wire.h>
#include <Servo.h>
#include <Arduino.h>

// Prototipos de funciones
void iniciarMPU();
float leerGyroY();
float calcularAnguloAcc();

// ======================================================
// MPU6050
// ======================================================

const int MPU_ADDR = 0x68;

const float ACCEL_SCALE = 16384.0;
const float GYRO_SCALE  = 131.0;

// ======================================================
// ESC
// ======================================================

Servo esc;

const int ESC_PIN = 9;

// ======================================================
// CALIBRACION
// COPIAR TUS VALORES
// ======================================================

float gyro_offset_y = 0.12;
float angle_offset  = -1.35;

// ======================================================
// FILTRO
// ======================================================

float alpha = 0.98;

float theta = 0;

// ======================================================
// TIEMPO
// ======================================================

unsigned long prevMicros = 0;

// ======================================================
// SETUP
// ======================================================

void setup() {

  Serial.begin(115200);

  Wire.begin();

  iniciarMPU();

  esc.attach(ESC_PIN, 1000, 2000);

  // ARM ESC

  esc.writeMicroseconds(1000);

  delay(5000);

  prevMicros = micros();

  Serial.println("time_ms,pwm,theta");
}

// ======================================================
// LOOP
// ======================================================

void loop() {

  // ==================================================
  // dt
  // ==================================================

  unsigned long now = micros();

  float dt = (now - prevMicros) * 1e-6;

  prevMicros = now;

  // ==================================================
  // STEP PWM
  // ==================================================

  int pwm;

  unsigned long t = millis();

  if (t < 5000)
    pwm = 1100;

  else if (t < 10000)
    pwm = 1200;

  else if (t < 15000)
    pwm = 1100;

  else if (t < 20000)
    pwm = 1250;

  else if (t < 25000)
    pwm = 1100;

  else
    pwm = 1000;

  // ==================================================
  // ENVIAR PWM
  // ==================================================

  esc.writeMicroseconds(pwm);

  // ==================================================
  // LEER MPU
  // ==================================================

  float thetaAcc = calcularAnguloAcc() - angle_offset;

  float gyroRate = leerGyroY() - gyro_offset_y;

  // ==================================================
  // FILTRO COMPLEMENTARIO
  // ==================================================

  theta =
      alpha * (theta + gyroRate * dt)
      + (1.0 - alpha) * thetaAcc;

  // ==================================================
  // SERIAL CSV
  // ==================================================

  Serial.print(millis());
  Serial.print(",");

  Serial.print(pwm);
  Serial.print(",");

  Serial.println(theta);

  // ==================================================
  // FRECUENCIA ~200Hz
  // ==================================================

  delay(5);
}

// ======================================================
// INICIAR MPU
// ======================================================

void iniciarMPU() {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);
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
}

// ======================================================
// LEER GYRO Y
// ======================================================

float leerGyroY() {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x45);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU_ADDR, 2, true);

  int16_t gy = Wire.read() << 8 | Wire.read();

  return gy / GYRO_SCALE;
}

// ======================================================
// ANGULO ACELEROMETRO
// ======================================================

float calcularAnguloAcc() {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU_ADDR, 6, true);

  int16_t ax = Wire.read() << 8 | Wire.read();

  // saltar AY

  Wire.read();
  Wire.read();

  int16_t az = Wire.read() << 8 | Wire.read();

  float ax_g = ax / ACCEL_SCALE;
  float az_g = az / ACCEL_SCALE;

  return atan2(-ax_g, az_g) * 180.0 / PI;
}