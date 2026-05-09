#include <Wire.h>
#include <Arduino.h>
#include <Servo.h>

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

// ======================================================
// PID
// ======================================================

float Kp = 4.0;
float Ki = 0.0;
float Kd = 0.8;

// ======================================================
// VARIABLES CONTROL
// ======================================================

float thetaRef  = 0.0;
float thetaReal = 0.0;

float integral = 0.0;
float prevError = 0.0;

float uBase = 1150;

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

  Serial.println("time_ms,theta_ref,theta_real,pwm");

  Serial.println("Enviar setpoint en grados.");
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
  // LEER SERIAL
  // ==================================================

  if (Serial.available()) {

    thetaRef = Serial.parseFloat();

    Serial.print("Nuevo setpoint: ");
    Serial.println(thetaRef);
  }

  // ==================================================
  // MPU
  // ==================================================

  float thetaAcc = calcularAnguloAcc() - angle_offset;

  float gyroRate = leerGyroY() - gyro_offset_y;

  // ==================================================
  // FILTRO COMPLEMENTARIO
  // ==================================================

  thetaReal =
      alpha * (thetaReal + gyroRate * dt)
      + (1.0 - alpha) * thetaAcc;

  // ==================================================
  // ERROR
  // ==================================================

  float error = thetaRef - thetaReal;

  // ==================================================
  // INTEGRAL
  // ==================================================

  integral += error * dt;

  // Anti-windup

  integral = constrain(integral, -50, 50);

  // ==================================================
  // DERIVATIVO
  // ==================================================

  float derivative = (error - prevError) / dt;

  prevError = error;

  // ==================================================
  // PID
  // ==================================================

  float control =
      Kp * error
      + Ki * integral
      - Kd * gyroRate;

  // ==================================================
  // PWM
  // ==================================================

  float pwm = uBase + control;

  pwm = constrain(pwm, 1100, 1400);

  esc.writeMicroseconds((int)pwm);

  // ==================================================
  // SERIAL CSV
  // ==================================================

  Serial.print(millis());
  Serial.print(",");

  Serial.print(thetaRef);
  Serial.print(",");

  Serial.print(thetaReal);
  Serial.print(",");

  Serial.println(pwm);

  // ==================================================
  // LOOP RATE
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

  // Saltar AY

  Wire.read();
  Wire.read();

  int16_t az = Wire.read() << 8 | Wire.read();

  float ax_g = ax / ACCEL_SCALE;
  float az_g = az / ACCEL_SCALE;

  return atan2(-ax_g, az_g) * 180.0 / PI;
}