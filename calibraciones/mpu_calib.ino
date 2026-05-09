#include <Wire.h>

// ======================================================
// MPU6050
// ======================================================

const int MPU_ADDR = 0x68;

const float ACCEL_SCALE = 16384.0;
const float GYRO_SCALE  = 131.0;

// ======================================================
// VARIABLES
// ======================================================

float gyroOffsetY = 0.0;

// ======================================================
// SETUP
// ======================================================

void setup() {

  Serial.begin(115200);

  Wire.begin();

  // Despertar MPU6050
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);

  delay(1000);

  Serial.println();
  Serial.println("====================================");
  Serial.println("CALIBRACION MPU6050");
  Serial.println("====================================");
  Serial.println();

  // ====================================================
  // CALIBRAR GYRO
  // ====================================================

  calibrateGyro();

  // ====================================================
  // MEDICION ANGULO 30°
  // ====================================================

  Serial.println();
  Serial.println("====================================");
  Serial.println("COLOQUE EL BRAZO EN 30°");
  Serial.println("Presione ENTER");
  Serial.println("====================================");

  waitEnter();

  float angle30 = measureAverageAngle();

  Serial.println();
  Serial.print("ANGLE_30 = ");
  Serial.println(angle30, 4);

  // ====================================================
  // MEDICION ANGULO 90°
  // ====================================================

  Serial.println();
  Serial.println("====================================");
  Serial.println("COLOQUE EL BRAZO EN 90°");
  Serial.println("Presione ENTER");
  Serial.println("====================================");

  waitEnter();

  float angle90 = measureAverageAngle();

  Serial.println();
  Serial.print("ANGLE_90 = ");
  Serial.println(angle90, 4);

  // ====================================================
  // RESULTADOS
  // ====================================================

  Serial.println();
  Serial.println("====================================");
  Serial.println("VALORES FINALES");
  Serial.println("====================================");
  Serial.println();

  Serial.print("const float ANGLE_30      = ");
  Serial.print(angle30, 4);
  Serial.println(";");

  Serial.print("const float ANGLE_90      = ");
  Serial.print(angle90, 4);
  Serial.println(";");

  Serial.print("const float GYRO_OFFSET_Y = ");
  Serial.print(gyroOffsetY, 4);
  Serial.println(";");

  Serial.println();
  Serial.println("COPIAR EN EL CODIGO PID");
}

// ======================================================
// LOOP
// ======================================================

void loop() {

}

// ======================================================
// ESPERAR ENTER
// ======================================================

void waitEnter() {

  while (Serial.available())
    Serial.read();

  while (!Serial.available()) {

  }

  while (Serial.available())
    Serial.read();
}

// ======================================================
// LEER MPU
// ======================================================

void readMPU(

    int16_t &AcX,
    int16_t &AcY,
    int16_t &AcZ,

    int16_t &GyX,
    int16_t &GyY,
    int16_t &GyZ
) {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU_ADDR, 14, true);

  AcX = Wire.read() << 8 | Wire.read();
  AcY = Wire.read() << 8 | Wire.read();
  AcZ = Wire.read() << 8 | Wire.read();

  Wire.read();
  Wire.read();

  GyX = Wire.read() << 8 | Wire.read();
  GyY = Wire.read() << 8 | Wire.read();
  GyZ = Wire.read() << 8 | Wire.read();
}

// ======================================================
// CALIBRAR GYRO
// ======================================================

void calibrateGyro() {

  Serial.println();
  Serial.println("====================================");
  Serial.println("NO MOVER EL BRAZO");
  Serial.println("CALIBRANDO GYRO...");
  Serial.println("====================================");

  const int samples = 2000;

  float sum = 0.0;

  for (int i = 0; i < samples; i++) {

    int16_t AcX, AcY, AcZ;
    int16_t GyX, GyY, GyZ;

    readMPU(
        AcX, AcY, AcZ,
        GyX, GyY, GyZ
    );

    float gyroY =
        GyY / GYRO_SCALE;

    sum += gyroY;

    delay(2);
  }

  gyroOffsetY =
      sum / samples;

  Serial.println();

  Serial.print("GYRO_OFFSET_Y = ");
  Serial.println(gyroOffsetY, 4);
}

// ======================================================
// MEDIR ANGULO PROMEDIO
// ======================================================

float measureAverageAngle() {

  const int samples = 1000;

  float sum = 0.0;

  for (int i = 0; i < samples; i++) {

    int16_t AcX, AcY, AcZ;
    int16_t GyX, GyY, GyZ;

    readMPU(
        AcX, AcY, AcZ,
        GyX, GyY, GyZ
    );

    float accX =
        AcX / ACCEL_SCALE;

    float accZ =
        AcZ / ACCEL_SCALE;

    float angleRaw =
        atan2(accX, accZ)
        * 180.0 / PI;

    sum += angleRaw;

    delay(2);
  }

  return sum / samples;
}