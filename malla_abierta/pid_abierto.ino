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

int pwm = 1000;

// ======================================================
// FILTRO
// ======================================================

float alpha = 0.995;

// ======================================================
// VARIABLES
// ======================================================

float angle = 90.0;

unsigned long prevTime = 0;

// ======================================================
// SETUP
// ======================================================

void setup() {

  Serial.begin(115200);

  Wire.begin();

  // ====================================================
  // DESPERTAR MPU6050
  // ====================================================

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);

  // ====================================================
  // ESC
  // ====================================================

  esc.attach(ESC_PIN, 1000, 2000);

  // armar ESC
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
  // LEER MPU6050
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
  // SERIAL INPUT PWM
  // ====================================================

  if (Serial.available()) {

    int newPWM =
        Serial.parseInt();

    if (newPWM >= 1000 &&
        newPWM <= 2000) {

      pwm = newPWM;

      Serial.print("PWM nuevo: ");
      Serial.println(pwm);
    }
  }

  // ====================================================
  // ESCRIBIR PWM
  // ====================================================

  esc.writeMicroseconds(pwm);

  // ====================================================
  // SERIAL OUTPUT
  // pwm,angle
  // ====================================================

  Serial.print(pwm);
  Serial.print(",");

  Serial.println(angle);

  delayMicroseconds(1000);
}