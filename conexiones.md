# Propeller Arm Autoestabilizador

## Objetivo del proyecto

Diseñar un brazo autoestabilizador de un eje utilizando:

* Motor brushless A2212 1000KV
* ESC 30A
* MPU6050
* Potenciómetro de referencia
* Arduino
* Control PID/PD

El sistema debe:

* Mantener un ángulo definido por el usuario mediante un potenciómetro.
* Detectar perturbaciones externas.
* Regresar automáticamente al ángulo deseado.

---

# Componentes principales

| Componente         | Función                      |
| ------------------ | ----------------------------- |
| Motor A2212 1000KV | Generar empuje                |
| ESC 30A            | Controlar velocidad del motor |
| Hélice            | Generar sustentación         |
| Arduino            | Ejecutar control PID          |
| MPU6050            | Medir inclinación real       |
| Potenciómetro     | Definir ángulo deseado       |
| Fuente/Batería    | Alimentación del sistema     |

---

# Arquitectura general

```text
Potenciómetro -> θref
                    ↓
                 PID/PD
                    ↓
                  ESC
                    ↓
          Motor Brushless
                    ↓
                 Brazo
                    ↓
                MPU6050
                    ↓
                 θreal
```

---

# Conexiones eléctricas

# 1. Potenciómetro de referencia

## Función

Define el ángulo deseado:

θref

---

## Conexiones

| Potenciómetro      | Arduino |
| ------------------- | ------- |
| Terminal 1          | 5V      |
| Terminal 2 (centro) | A0      |
| Terminal 3          | GND     |

---

## Diagrama

```text
5V ----- Potenciómetro ----- GND
              |
             A0
```

---

# 2. MPU6050

## Función

Medir:

* Ángulo real
* Velocidad angular

---

## Conexiones I2C

| MPU6050 | Arduino UNO |
| ------- | ----------- |
| VCC     | 5V          |
| GND     | GND         |
| SDA     | A4          |
| SCL     | A5          |

---

## Diagrama

```text
MPU6050 -> Arduino

VCC -> 5V
GND -> GND
SDA -> A4
SCL -> A5
```

---

# 3. ESC 30A

## Función

Controlar la velocidad de un motor brushless mediante señal PWM (tipo servo).

---

## Conexiones señal (PWM)

| ESC                 | Arduino               |
| ------------------- | --------------------- |
| Señal (🟠 naranja) | D9                    |
| GND (🟤 café)      | GND                   |
| +5V BEC (🔴 rojo)   | **No conectar** |

> ⚠️ El cable rojo del ESC es una **salida de 5V (BEC)**.
> No debe conectarse al Arduino si este ya está alimentado por otra fuente.

---

## Alimentación

| ESC              | Fuente                |
| ---------------- | --------------------- |
| + (rojo grueso)  | Batería/Fuente (+)   |
| - (negro grueso) | Batería/Fuente (GND) |

---

## ⚠️ Nota importante

* El ESC **NO se alimenta con 5V del Arduino**
* Se requiere una batería externa (ej: 7.4V – 12V)
* El **GND del Arduino y del ESC debe estar conectado** (tierra común)

---

## Diagrama

```text
Arduino D9 -------- Señal (naranja) ESC
Arduino GND ------- GND (café) ESC

[NO conectar] ----- 5V (rojo) ESC

Batería + --------- ESC + (rojo grueso)
Batería - --------- ESC - (negro grueso)
```

---

# 4. Motor Brushless A2212

## Función

Generar empuje para mover el brazo.

---

## Conexiones

El motor tiene 3 cables conectados directamente al ESC.

```text
ESC <----> Motor Brushless
```

---

# 5. Alimentación del sistema

## Recomendación

Usar:

* batería LiPo 3S
  o
* fuente DC estable

---

# IMPORTANTE

NO alimentar el motor desde Arduino.

---

## Recomendación de tierras

Todas las tierras deben estar conectadas:

```text
Arduino GND
ESC GND
MPU6050 GND
Fuente GND
```

---

# Montaje mecánico

# Estructura recomendada

```text
Motor ---- Brazo ---- Pivote
                 |
              MPU6050
```

---

# Ubicación recomendada MPU6050

Debe colocarse:

* cerca del pivote
* lejos del motor
* fija al brazo

---

# IMPORTANTE

NO colocar la MPU:

* pegada al motor
* cerca de la hélice

Porque:

* hay demasiada vibración.

---

# Recomendación antivibración

Usar:

* espuma fina
* goma suave
* soporte flexible

Pero:

* sin dejar la MPU floja.

---

# Funcionamiento del sistema

# 1. Potenciómetro

El usuario selecciona:

θref

(ángulo deseado)

---

# 2. MPU6050

Mide:

θreal

(ángulo real del brazo)

---

# 3. Error

```text
e = θref - θreal
```

---

# 4. Controlador

El PID/PD calcula:

* cuánto acelerar el motor.

---

# 5. ESC

Convierte la señal PWM en velocidad del motor.

---

# 6. Motor

Genera empuje y mueve el brazo.

---

# Control recomendado

# Primera etapa

Usar control proporcional:

```text
u = Kp * e
```

---

# Segunda etapa

Agregar derivativo usando el giroscopio:

```text
u = ubase + Kp*e - Kd*ω
```

---

# Recomendación

Usar inicialmente:

* PD
* sin Ki

Porque:

* el sistema ya tiene equilibrio físico
* Ki puede generar oscilaciones.

---

# Calibración recomendada

# 1. Calibrar gyro

Con el brazo quieto:

* leer muchas muestras
* calcular promedio
* usar como offset

---

# 2. Calibrar acelerómetro

Definir:

* brazo horizontal = 0°

---

# 3. Implementar filtro complementario

Combinar:

* acelerómetro
* giroscopio

---

# Fórmula

```text
θ = α(θ + ωΔt) + (1-α)θacc
```

---

# Valor típico

```text
α ≈ 0.98
```

---

# Frecuencia recomendada

PID y lectura MPU:

* mínimo 100 Hz
* ideal 200–500 Hz

---

# Seguridad

# IMPORTANTE

El motor brushless puede ser peligroso.

---

# Recomendaciones

* probar inicialmente SIN hélice
* usar gafas
* fijar el brazo
* limitar PWM máximo
* mantener manos alejadas

---

# Flujo general del programa

```text
Leer potenciómetro
↓
Obtener θref
↓
Leer MPU6050
↓
Obtener θreal
↓
Calcular error
↓
Ejecutar PID/PD
↓
Actualizar PWM ESC
↓
Mover brazo
↓
Repetir
```
