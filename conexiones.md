# Propeller Arm Autoestabilizador (Setpoint por Serial)

## Objetivo del proyecto

Controlar el ángulo de un brazo de 1 eje utilizando:

- Motor brushless A2212 1000KV
- ESC 30A
- MPU6050
- Arduino UNO
- Control PD
- Setpoint enviado por Serial Monitor

El sistema debe:

- Mantener un ángulo definido por el usuario enviado por Serial.
- Detectar perturbaciones externas.
- Regresar automáticamente al ángulo deseado.

---

# Componentes principales

| Componente         | Función                      |
| ------------------ | ----------------------------- |
| Arduino UNO        | Ejecutar el controlador       |
| MPU6050            | Medir ángulo y velocidad angular |
| ESC 30A            | Controlar velocidad del motor |
| Motor A2212 1000KV | Generar empuje                |
| Batería LiPo/Fuente | Alimentación del sistema    |

---

# Arquitectura general

```text
Serial Monitor -> θref
                      ↓
                  Control PD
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

# Conexiones MPU6050

## Función

Medir:

- Ángulo real
- Velocidad angular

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

# Conexiones ESC 30A

## Función

Controlar la velocidad del motor brushless mediante PWM.

---

## Señal PWM

| ESC                 | Arduino   |
| ------------------- | --------- |
| Señal (naranja)     | D9        |
| GND (café/negro)    | GND       |
| +5V BEC (rojo)      | NO conectar |

---

## Importante

El cable rojo del ESC es una salida de 5V.

NO debe conectarse al Arduino si el Arduino ya está alimentado por USB.

---

## Diagrama señal

```text
Arduino D9 -------- Señal ESC
Arduino GND ------- GND ESC

NO conectar ------- 5V rojo ESC
```

---

# Alimentación del ESC

## Conexiones potencia

| ESC              | Batería/Fuente |
| ---------------- | -------------- |
| Rojo grueso      | + batería     |
| Negro grueso     | - batería     |

---

## Diagrama

```text
Batería + -------- ESC +
Batería - -------- ESC -
```

---

# Conexión Motor Brushless

El motor tiene 3 cables conectados directamente al ESC.

```text
ESC <------> Motor Brushless
```

---

# Tierras comunes

## Muy importante

Todas las tierras deben estar conectadas:

```text
Arduino GND
ESC GND
MPU6050 GND
Batería GND
```

---

# Alimentación recomendada

## Opciones

- LiPo 3S (11.1V)
- Fuente DC 7.4V–12V

## Importante

NO alimentar el motor desde el Arduino.

---

# Conexión Serial

El setpoint se enviará desde:

```text
Serial Monitor
```

por USB.

NO se necesita potenciómetro.

---

# Ejemplo de funcionamiento

Enviar:

```text
10
```

equivale a:

θref = 10°

Enviar:

```text
-20
```

equivale a:

θref = -20°

---

# Variables principales

## Error

```text
e = θref - θreal
```

## Control PD

```text
u = ubase + Kp*e - Kd*ω
```

## Filtro complementario

```text
θ = α(θ + ωΔt) + (1-α)θacc
```

---

# Valores iniciales recomendados

## Filtro

α = 0.98

## Frecuencia de control

200 Hz

## Ganancias iniciales

Kp = 2 a 5

Kd = 0.5 a 2

## PWM recomendado

1100 a 1500 μs

---

# Calibración recomendada

## 1. Calibrar gyro

Con el brazo quieto:

- leer muchas muestras
- calcular promedio
- usar como offset

## 2. Calibrar acelerómetro

Definir:

- brazo horizontal = 0°

## 3. Implementar filtro complementario

Combinar:

- acelerómetro
- giroscopio

---

# Montaje mecánico

## Estructura recomendada

```text
Motor ---- Brazo ---- Pivote
                 |
              MPU6050
```

---

## Ubicación recomendada MPU6050

Debe colocarse:

- cerca del pivote
- lejos del motor
- fija al brazo

---

## Importante

NO colocar la MPU:

- pegada al motor
- cerca de la hélice

Porque hay demasiada vibración.

---

## Recomendación antivibración

Usar:

- espuma fina
- goma suave
- soporte flexible

Pero sin dejar la MPU floja.

---

# Seguridad

## Importante

El motor brushless puede ser peligroso.

## Recomendaciones

- Probar inicialmente SIN hélice
- Usar gafas
- Fijar el brazo
- Limitar PWM máximo
- Mantener distancia del motor

---

# Flujo general del programa

```text
Leer MPU6050
↓
Calcular θreal
↓
Leer Serial
↓
Obtener θref
↓
Calcular error
↓
Aplicar control PD
↓
Actualizar PWM ESC
↓
Mover motor
↓
Repetir
```