#include <Wire.h>
#include <Servo.h>

// ======================================================
// MPU6050
// ======================================================

const int MPU_ADDR = 0x68;

const float ACCEL_SCALE = 16384.0;
const float GYRO_SCALE  = 131.0;

// ======================================================
// CALIBRACION
// ======================================================

const float ANGLE_30      = 50.0218;
const float ANGLE_90      = -0.7763;
const float GYRO_OFFSET_Y = 0.8187;

// ======================================================
// ESC
// ======================================================

Servo esc;

const int ESC_PIN = 9;

// ======================================================
// PWM
// ======================================================

const int PWM_MIN  = 1100;
const int PWM_MAX  = 2000;

// valor donde casi flota
const int PWM_BASE = 1720;

// ======================================================
// PID
// ======================================================

float Kp = 5.5;
float Ki = 1.8;
float Kd = 1.2;

// ======================================================
// FILTRO
// ======================================================

float alpha = 0.995;

// ======================================================
// VARIABLES
// ======================================================

float angle = 90.0;
float setpoint = 90.0;

float integral = 0.0;

unsigned long prevTime = 0;

// ======================================================
// SETUP
// ======================================================

void setup() {

  Serial.begin(115200);

  Wire.begin();

  // ====================================================
  // DESPERTAR MPU
  // ====================================================

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);

  // ====================================================
  // ESC
  // ====================================================

  esc.attach(ESC_PIN, 1000, 2000);

  esc.writeMicroseconds(1000);

  Serial.println("Armando ESC...");

  delay(5000);

  prevTime = micros();

  Serial.println("Sistema iniciado");
}

// ======================================================
// LOOP
// ======================================================

void loop() {

  // ====================================================
  // DT
  // ====================================================

  unsigned long currentTime = micros();

  float dt =
      (currentTime - prevTime)
      / 1000000.0;

  prevTime = currentTime;

  if (dt <= 0 || dt > 0.1)
    return;

  // ====================================================
  // LEER MPU
  // ====================================================

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU_ADDR, 14, true);

  int16_t AcX = Wire.read() << 8 | Wire.read();
  int16_t AcY = Wire.read() << 8 | Wire.read();
  int16_t AcZ = Wire.read() << 8 | Wire.read();

  // temperatura
  Wire.read();
  Wire.read();

  int16_t GyX = Wire.read() << 8 | Wire.read();
  int16_t GyY = Wire.read() << 8 | Wire.read();
  int16_t GyZ = Wire.read() << 8 | Wire.read();

  // ====================================================
  // ACCEL
  // ====================================================

  float accX =
      AcX / ACCEL_SCALE;

  float accZ =
      AcZ / ACCEL_SCALE;

  float angleRaw =
      atan2(accX, accZ)
      * 180.0 / PI;

  // ====================================================
  // CALIBRACION
  // ====================================================

  float angleAccel =
      30.0
      + (angleRaw - ANGLE_30)
      * (90.0 - 30.0)
      / (ANGLE_90 - ANGLE_30);

  // ====================================================
  // GYRO
  // ====================================================

  float gyroY =
      (GyY / GYRO_SCALE)
      - GYRO_OFFSET_Y;

  // ====================================================
  // FILTRO COMPLEMENTARIO
  // ====================================================

  angle =
      alpha * (angle + gyroY * dt)
      + (1.0 - alpha) * angleAccel;

  // ====================================================
  // SERIAL INPUT
  // ====================================================

  if (Serial.available()) {

    String input =
        Serial.readStringUntil('\n');

    float newSP =
        input.toFloat();

    if (newSP >= 30 &&
        newSP <= 90) {

      setpoint = newSP;

      Serial.print("Nuevo SP: ");
      Serial.println(setpoint);
    }
  }

  // ====================================================
  // ERROR
  // ====================================================

  float error =
      setpoint - angle;

  // ====================================================
  // INTEGRAL
  // ====================================================

  integral += error * dt;

  // anti-windup
  integral =
      constrain(
          integral,
          -80,
          80
      );

  // ====================================================
  // PID
  // ====================================================

  float proportional =
      Kp * error;

  float integralTerm =
      Ki * integral;

  float derivative =
      -Kd * gyroY;

  // ====================================================
  // COMPENSACION GRAVEDAD
  // ====================================================

  float gravityComp =
      140.0 *
      sin(angle * PI / 180.0);

  // ====================================================
  // CONTROL TOTAL
  // ====================================================

  float control =
      proportional
      + integralTerm
      + derivative;

  int pwm =
      PWM_BASE
      + gravityComp
      + control;

  pwm = constrain(
      pwm,
      PWM_MIN,
      PWM_MAX
  );

  // ====================================================
  // ESC
  // ====================================================

  esc.writeMicroseconds(pwm);

  // ====================================================
  // SERIAL OUTPUT
  // ====================================================

  Serial.print(setpoint);
  Serial.print(",");

  Serial.print(angle);
  Serial.print(",");

  Serial.println(pwm);

  // ====================================================
  // LOOP RATE
  // ====================================================

  delayMicroseconds(1000);
}