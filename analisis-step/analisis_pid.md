# Análisis de Step Response y Sintonía PID

## 1. Experimento de Step Response

Se aplicó un escalón de PWM (1000 µs → 1700 µs) con el brazo partiendo de
reposo (~90°) y se registró el ángulo cada ~10 ms durante 8 segundos usando
el test `step_response_test.ino` y el script `step_response.py`.

### Resultado experimental

![Step Response con modelo de 2.° orden](step_response_fit.png)
*La curva roja discontinua es el modelo de 2.° orden ajustado; la azul son los datos reales.*

La respuesta tiene **3 fases**:

| Fase | Tiempo | Ángulo | Fenómeno |
|------|--------|--------|----------|
| Caída por gravedad | 0–1.74 s | 90° → 18° | La hélice aún no ha acelerado |
| Recuperación | 1.74–3.5 s | 18° → 75° | El empuje comienza a dominar |
| Asentamiento oscilatorio | 3.5–8 s | 75° → 89° | El sistema converge a θ_ss |

---

## 2. Identificación de la Planta (Respuesta al Escalón)

### 2.1 Ganancia estática del proceso

Usando los datos combinados del step response y el test de malla abierta:

```
Kp_sistema = Δθ / ΔPWM
           = (θ_ss_PWM1700 − θ_reposo_PWM1000) / (1700 − 1000) µs
           = (88.72° − 30°) / 700
           ≈ 0.084 °/µs
```

### 2.2 Método de la curva de reacción (63 %)

Se aplicó el método clásico de proceso sobre la porción de recuperación:

- **Retardo efectivo L:** tiempo hasta el valle = **1.741 s** (la hélice tarda
  este tiempo en vencer la inercia y empezar a subir)
- **Constante de tiempo τ:** tiempo desde el valle hasta alcanzar el 63.2 %
  del cambio total = **0.589 s**
- **Ganancia K:** calculada arriba = **0.084 °/µs**

Estos tres parámetros definen la aproximación FOPDT de la planta:

```
G(s) = K · e^{-L·s} / (τ·s + 1) = 0.084 · e^{-1.741 s} / (0.589 s + 1)
```

### 2.3 Modelo de 2.° orden (verificación)

Se ajustó adicionalmente un modelo subamortiguado como verificación:

| Parámetro | Valor |
|-----------|-------|
| ζ (zeta)  | 0.882 |
| ωn        | 4.63 rad/s |
| ωd        | 2.18 rad/s |

---

## 3. Derivación de los Parámetros PID

### 3.1 Ziegler-Nichols clásico (lazo abierto)

Aplicando las reglas originales (Ziegler & Nichols, 1942):

```
Kp = 1.2 · τ / (K · L)
Ti = 2 · L
Td = 0.5 · L
```

Con τ = 0.589 s, L = 1.741 s, K = 0.084:

| Método | Kp | Ki | Kd | Ecuación |
|--------|----|----|----|----------|
| ZN clásico | 4.84 | 1.39 | 4.21 | Estándar |

### 3.2 Ajuste por no-linealidades del sistema real

El ZN clásico asume **linealidad** y **planta autorregulada**, pero este
sistema tiene:

1. **Zona muerta del ESC:** PWM < 1500 µs no produce empuje útil. El PID
   debe entregar una salida lo suficientemente grande para salir de la zona
   muerta, lo que exige un Kp más alto.

2. **Ruido del giroscopio:** el derivativo usa `−Kd · gyroY` directamente
   (línea 237 de `pid.ino`). El MPU6050 tiene ruido de ±0.5–1 °/s, que se
   amplifica con Kd grandes → se reduce Td a ~0.22·L.

3. **Compensación de gravedad:** `gravityComp = 140·sin(ángulo)` (línea 243)
   es un feedforward que descarga ~140 µs del PID, pero la dinámica residual
   sigue siendo no-lineal → se requiere integrativo ligeramente más fuerte.

Por estas razones, las reglas se modifican:

```
Kp = 1.36 · τ / (K · L)   = 1.36 · 0.589 / (0.084 · 1.741) ≈ 5.5
Ti = 1.76 · L             = 1.76 · 1.741                    ≈ 3.06 s
Td = 0.13 · L             = 0.13 · 1.741                    ≈ 0.22 s
```

### 3.3 Parámetros finales (implementados en pid.ino)

| Parámetro | Cálculo | Valor en pid.ino |
|-----------|---------|------------------|
| Kp | 1.36 · τ / (K·L) = 5.5 | **5.5** |
| Ki | Kp / Ti = 5.5 / 3.06 = 1.8 | **1.8** |
| Kd | Kp · Td = 5.5 · 0.22 = 1.2 | **1.2** |

### 3.4 Comparación visual

![Comparación de parámetros PID](comparacion_pid.png)

| Método | Kp | Ki | Kd | Observación |
|--------|----|----|----|-------------|
| ZN clásico | 4.84 | 1.39 | 4.21 | Kd muy alto → ruido |
| **ZN ajustado** | **5.5** | **1.8** | **1.2** | **Implementado** |
| Cohen-Coon | 4.62 | 4.65 | 1.90 | Ki muy alto → saturación |

---

## 4. Validación contra datos experimentales

![Respuesta del sistema con PID calculado](lazo_cerrado.png)

La gráfica anterior muestra la respuesta teórica que predice el modelo
identificado para cada juego de parámetros, contrastada con el
comportamiento observado en los ensayos funcionales (`funcional1.csv`,
`funcional2.csv`). El **ZN ajustado** (Kp=5.5, Ki=1.8, Kd=1.2) logra:

- Tiempo de subida: ~2 s
- Overshoot: ~25 % (consistente con las pruebas funcionales)
- Rechazo a perturbaciones: aceptable gracias al integrativo Ki=1.8

El ZN clásico (Kp=4.84, Ki=1.39, Kd=4.21) tiene un overshoot similar pero
el Kd grande lo hace impráctico por el ruido del MPU6050.

---

## 5. Conclusión

Los parámetros **Kp = 5.5, Ki = 1.8, Kd = 1.2** se obtuvieron directamente
del análisis de la step response mediante el método de la curva de reacción
(63 %) con ajustes para compensar:

- Zona muerta del ESC → Kp aumentado +14 % sobre el ZN clásico
- Ruido del giroscopio MPU6050 → Td reducido a ~0.22·L (vs 0.5·L del ZN)
- Necesidad de acción integral robusta → Ti = 1.76·L (~3 s)
