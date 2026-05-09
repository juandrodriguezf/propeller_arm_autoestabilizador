#include <Wire.h>
#include <Servo.h>

// ============================================================
// CALIBRACION
// ============================================================

const float GYRO_OFFSET_Y = 0.7872;

const float ANGLE_0  = -71.8753;
const float ANGLE_90 = 0.7048;

// ============================================================
// MPU6050
// ============================================================

const int MPU_ADDR = 0x68;
const float ACCEL_SCALE = 16384.0;

// ============================================================
// ESC
// ============================================================

const int PIN_ESC = 9;

const int PWM_STOP = 1000;
const int PWM_ARM  = 1100;
const int PWM_STEP = 1700;

// ============================================================
// FILTRO
// ============================================================

const float DT = 0.01;
const float ALPHA = 0.98;

// ============================================================
// TEST
// ============================================================

const unsigned long STEP_DURATION_MS = 8000;
const float ANGULO_SEGURIDAD = 115.0;

// ============================================================

Servo esc;

float angle = 0;

unsigned long t0;
unsigned long t_prev;

bool test_done = false;

// ============================================================
// SETUP
// ============================================================

void setup()
{
    Serial.begin(115200);

    Wire.begin();

    delay(1000);

    Serial.println("=== STEP RESPONSE TEST ===");

    iniciarMPU();

    // ========================================================
    // ARMAR ESC
    // ========================================================

    Serial.println("Armando ESC...");

    esc.attach(PIN_ESC);

    esc.writeMicroseconds(PWM_ARM);

    delay(3000);

    Serial.println("ESC armado");

    // ========================================================
    // MOTOR APAGADO
    // ========================================================

    esc.writeMicroseconds(PWM_STOP);

    delay(2000);

    // ========================================================
    // INICIO STEP
    // ========================================================

    Serial.println("Aplicando STEP PWM...");

    t0 = millis();
    t_prev = micros();

    // STEP
    esc.writeMicroseconds(PWM_STEP);

    // CSV HEADER
    Serial.println("t_ms,theta_real,pwm");
}

// ============================================================
// LOOP
// ============================================================

void loop()
{
    if (test_done)
        return;

    unsigned long now_us = micros();

    if (now_us - t_prev < DT * 1000000)
        return;

    t_prev = now_us;

    unsigned long t_ms = millis() - t0;

    // ========================================================
    // FINALIZAR TEST
    // ========================================================

    if (t_ms > STEP_DURATION_MS)
    {
        esc.writeMicroseconds(PWM_STOP);

        Serial.println("FIN_TEST");

        test_done = true;

        return;
    }

    // ========================================================
    // LEER ANGULO
    // ========================================================

    float theta_real = leerAngulo();

    // Seguridad
    if (theta_real > ANGULO_SEGURIDAD)
    {
        esc.writeMicroseconds(PWM_STOP);

        Serial.println("ERROR_ANGULO");

        test_done = true;

        return;
    }

    // ========================================================
    // ENVIAR CSV
    // ========================================================

    Serial.print(t_ms);
    Serial.print(",");

    Serial.print(theta_real, 3);
    Serial.print(",");

    Serial.println(PWM_STEP);
}

// ============================================================
// MPU6050 INIT
// ============================================================

void iniciarMPU()
{
    // Wake up
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x6B);
    Wire.write(0x00);
    Wire.endTransmission(true);

    delay(100);

    // Gyro ±250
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

// ============================================================
// LEER ANGULO
// ============================================================

float leerAngulo()
{
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x3B);
    Wire.endTransmission(false);

    Wire.requestFrom(MPU_ADDR, 14, true);

    int16_t ax = Wire.read() << 8 | Wire.read();
    int16_t ay = Wire.read() << 8 | Wire.read();
    int16_t az = Wire.read() << 8 | Wire.read();

    Wire.read();
    Wire.read();

    int16_t gx = Wire.read() << 8 | Wire.read();
    int16_t gy = Wire.read() << 8 | Wire.read();

    float gyro_y = gy / 131.0 - GYRO_OFFSET_Y;

    float ax_g = ax / ACCEL_SCALE;
    float az_g = az / ACCEL_SCALE;

    float accel_angle =
        atan2(-ax_g, az_g) * 180.0 / PI;

    angle =
        ALPHA * (angle + gyro_y * DT)
        + (1.0 - ALPHA) * accel_angle;

    // ========================================================
    // CONVERSION CALIBRADA
    // ========================================================

    float theta_real =
        (angle - ANGLE_0)
        * 90.0
        / (ANGLE_90 - ANGLE_0);

    return theta_real;
}