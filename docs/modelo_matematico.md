# Modelo Matemático del Brazo Levitado por Hélice

## 1. Descripción del Sistema

El sistema es un brazo rígido de 1 grado de libertad que rota alrededor de un pivote. En un extremo se encuentra el motor brushless con hélice (genera empuje), y en el extremo opuesto está el pivote. El MPU6050 mide el ángulo θ y la velocidad angular ω = θ̇.

```
      0° (vertical)
      |
      |   θ > 0
      |
      |______________ 90° (horizontal)
```

| Variable | Descripción |
|----------|-------------|
| θ | Ángulo del brazo (0° = vertical arriba, 90° = horizontal) |
| ω = θ̇ | Velocidad angular |
| u = PWM | Señal de control al ESC (1000–2000 µs) |
| F | Fuerza de empuje de la hélice [N] |

---

## 2. Ecuación de Movimiento (Torques)

Por la segunda ley de Newton para rotación:

```
J · θ̈ = Σ τ
```

Donde J [kg·m²] es el momento de inercia del brazo respecto al pivote.

### 2.1 Torque gravitacional

La gravedad actúa sobre el centro de masas del brazo, ubicado a una distancia L_cm del pivote. Con 0° = vertical, el brazo vertical tiene torque gravitacional cero y el horizontal tiene torque máximo:

```
τ_grav = m · g · L_cm · sin(θ)
```

- m: masa del brazo [kg]
- g: aceleración gravitacional (9.81 m/s²)
- L_cm: distancia pivote → centro de masas [m]

### 2.2 Torque del motor/hélice

El empuje de la hélice es aproximadamente proporcional al cuadrado de la velocidad del motor, que a su vez es proporcional al PWM (para un ESC calibrado). Se modela como:

```
F = k_thrust · (PWM − PWM_0)
τ_motor = F · L_prop = k_thrust · L_prop · (PWM − PWM_0)
```

Donde L_prop es la distancia del pivote al motor y PWM_0 es el PWM mínimo que comienza a producir empuje (~1500 µs observado experimentalmente).

### 2.3 Torque de fricción (amortiguamiento)

La fricción del aire y la fricción mecánica en el pivote se modelan como amortiguamiento viscoso:

```
τ_fric = b · θ̇
```

### 2.4 Ecuación completa no-lineal

```
J · θ̈ = k_thrust · L_prop · (PWM − PWM_0) − m · g · L_cm · sin(θ) − b · θ̇
```

Reordenando:

```
θ̈ = (k_thrust · L_prop / J) · (PWM − PWM_0) − (m · g · L_cm / J) · sin(θ) − (b / J) · θ̇
```

---

## 3. Punto de Equilibrio

En estado estacionario (θ̇ = 0, θ̈ = 0), para un PWM constante:

```
0 = (k_thrust · L_prop / J) · (PWM_eq − PWM_0) − (m · g · L_cm / J) · sin(θ_eq)
```

Despejando:

```
k_thrust · (PWM_eq − PWM_0) · L_prop = m · g · L_cm · sin(θ_eq)
```

Experimentalmente se observó que con PWM = 1700 µs se alcanza θ_eq ≈ 89° (casi horizontal). Con PWM = 1000 µs (mínimo, sin empuje útil) el brazo cae a θ ≈ 30°.

Para el análisis de control se define el punto de equilibrio nominal:

| Parámetro | Valor | Origen |
|-----------|-------|--------|
| θ₀ | 75° | Punto medio de la recuperación en el step response |
| PWM₀ | 1700 µs | Escalón del step response |
| ω₀ | 0 | Reposo |

---

## 4. Linealización Alrededor del Punto de Equilibrio

Se definen variables incrementales alrededor de θ₀ = 75° (≈ 1.309 rad):

```
θ = θ₀ + Δθ
PWM = PWM₀ + Δu
θ̇ = Δθ̇
θ̈ = Δθ̈
```

El término no-lineal sin(θ) se expande en serie de Taylor alrededor de θ₀:

```
sin(θ₀ + Δθ) ≈ sin(θ₀) + cos(θ₀) · Δθ + O(Δθ²)
```

Para θ₀ = 75° = 1.309 rad:

```
sin(75°) ≈ 0.9659
cos(75°) ≈ 0.2588
```

Sustituyendo en la ecuación de movimiento:

```
J · Δθ̈ = k_thrust · L_prop · Δu
          − m · g · L_cm · [sin(θ₀) + cos(θ₀) · Δθ]
          − b · Δθ̇
```

Restando la condición de equilibrio (τ_motor_eq = τ_grav_eq):

```
J · Δθ̈ + b · Δθ̇ + [m · g · L_cm · cos(θ₀)] · Δθ = k_thrust · L_prop · Δu
```

### 4.1 Modelo Lineal Resultante

```
J · Δθ̈ + b · Δθ̇ + k_θ · Δθ = k_u · Δu
```

Donde:

| Coeficiente | Significado físico | Expresión |
|-------------|-------------------|-----------|
| k_θ | Rigidez gravitacional incremental | m · g · L_cm · cos(θ₀) |
| k_u | Ganancia de entrada | k_thrust · L_prop |

Esta es una ecuación diferencial lineal de **segundo orden**.

---

## 5. Función de Transferencia en Laplace

Aplicando transformada de Laplace (condiciones iniciales cero):

```
J · s² · Δθ(s) + b · s · Δθ(s) + k_θ · Δθ(s) = k_u · Δu(s)
```

```
G(s) = Δθ(s) / Δu(s) = k_u / (J · s² + b · s + k_θ)
```

En forma estándar de 2.° orden:

```
G(s) = K · ωn² / (s² + 2 · ζ · ωn · s + ωn²)
```

Donde:

| Parámetro | Expresión |
|-----------|-----------|
| ωn (frecuencia natural) | √(k_θ / J) |
| ζ (factor de amortiguamiento) | b / (2 · √(J · k_θ)) |
| K (ganancia DC) | k_u / k_θ |

### 5.1 Identificación Experimental

A partir de la step response (PWM 1000→1700 µs) y el ajuste por mínimos cuadrados:

| Parámetro | Valor experimental | Unidad |
|-----------|-------------------|--------|
| ζ | 0.882 | — |
| ωn | 4.63 | rad/s |
| ωd = ωn · √(1 − ζ²) | 2.18 | rad/s |
| K = Δθ_ss / ΔPWM | 0.084 | °/µs |

Sustituyendo en G(s):

```
G(s) = 0.084 · 21.44 / (s² + 8.17 · s + 21.44)
     = 1.80 / (s² + 8.17 · s + 21.44)
```

### 5.2 Parámetros Físicos Derivados

Comparando coeficientes:

```
k_θ / J = ωn² = 21.44  →  k_θ = 21.44 · J
b / J   = 2 · ζ · ωn = 8.17  →  b = 8.17 · J
k_u / J = K · ωn² = 1.80  →  k_u = 1.80 · J
```

---

## 6. Modelo FOPDT (Aproximación para Sintonía PID)

Para aplicar Ziegler-Nichols, el sistema se aproxima como un modelo de primer orden con retardo (FOPDT):

```
G_FOPDT(s) = K · e^{−L·s} / (τ · s + 1)
```

Usando el método de la curva de reacción (63.2 %):

| Parámetro | Valor | Cómo se obtuvo |
|-----------|-------|----------------|
| K = Δθ_ss / ΔPWM | 0.084 °/µs | Ganancia estática medida |
| L (retardo) | 1.741 s | Tiempo hasta el valle de la step response |
| τ (constante de tiempo) | 0.589 s | Tiempo del valle al 63.2 % del cambio total |

```
G_FOPDT(s) = 0.084 · e^{−1.741·s} / (0.589 · s + 1)
```

Esta aproximación captura:
- El retardo dominante causado por la inercia de la hélice (L)
- La dinámica de recuperación lenta (τ)

---

## 7. Ecuaciones en Diferencias (Discretización)

### 7.1 Discretización del Modelo FOPDT

Aproximando la derivada por Euler hacia atrás con período de muestreo T_s = 5 ms (200 Hz de control):

```
dy/dt ≈ (y[k] − y[k−1]) / T_s
```

Partiendo de la ecuación diferencial FOPDT:

```
τ · dy/dt + y = K · u(t − L)
```

Donde y = Δθ y u = ΔPWM. Discretizando:

```
τ · (y[k] − y[k−1]) / T_s + y[k] = K · u[k − d]
```

Donde d = round(L / T_s) ≈ round(1.741 / 0.005) = 348 muestras de retardo.

Despejando y[k]:

```
y[k] = (τ / (τ + T_s)) · y[k−1] + (K · T_s / (τ + T_s)) · u[k − d]
```

Con τ = 0.589, T_s = 0.005, K = 0.084:

```
α = τ / (τ + T_s) = 0.589 / 0.594 ≈ 0.9916
β = K · T_s / (τ + T_s) = 0.084 · 0.005 / 0.594 ≈ 0.000707
```

**Ecuación en diferencias (FOPDT):**

```
Δθ[k] = 0.9916 · Δθ[k−1] + 0.000707 · ΔPWM[k − 348]
```

### 7.2 Discretización del Modelo de 2.° Orden

Partiendo de la forma canónica del 2.° orden:

```
θ̈ + 2 · ζ · ωn · θ̇ + ωn² · θ = K · ωn² · u(t − L)
```

Definiendo variables de estado:
- x₁ = θ (posición)
- x₂ = θ̇ (velocidad angular)

```
ẋ₁ = x₂
ẋ₂ = −ωn² · x₁ − 2 · ζ · ωn · x₂ + K · ωn² · u(t − L)
```

Discretizando con Euler hacia adelante:

```
x₁[k+1] = x₁[k] + T_s · x₂[k]
x₂[k+1] = x₂[k] + T_s · [−ωn² · x₁[k] − 2 · ζ · ωn · x₂[k] + K · ωn² · u[k − d]]
```

Con T_s = 0.005 s, ζ = 0.882, ωn = 4.63, K = 0.084:

```
x₁[k+1] = x₁[k] + 0.005 · x₂[k]
x₂[k+1] = x₂[k] + 0.005 · [−21.44 · x₁[k] − 8.17 · x₂[k] + 1.80 · u[k − 348]]
```

Expandiendo:

```
x₂[k+1] = 0.8928 · x₂[k] − 0.1072 · x₁[k] + 0.0090 · u[k − 348]
```

**Ecuaciones en diferencias (2.° orden):**

```
θ[k+1]  =  θ[k] + 0.005 · θ̇[k]
θ̇[k+1]  =  −0.1072 · θ[k] + 0.8928 · θ̇[k] + 0.0090 · PWM[k − 348]
```

---

## 8. Comparación con Datos Experimentales

### 8.1 Validación con Step Response

El modelo FOPDT predice que tras un escalón de 700 µs (1000→1700):

- La salida comienza a cambiar después de L = 1.741 s (retardo)
- Alcanza el 63.2 % del cambio total τ = 0.589 s después del retardo
- Valor final: Δθ_ss = K · 700 = 0.084 · 700 = 58.8°

El modelo de 2.° orden ajustado (ζ = 0.882, ωn = 4.63) tiene un error RMSE < 3° en la porción de recuperación.

### 8.2 Validación en Lazo Cerrado

Los parámetros PID (Kp = 5.5, Ki = 1.8, Kd = 1.2) se derivaron del modelo FOPDT usando las reglas de Ziegler-Nichols modificadas. El sistema en lazo cerrado alcanza:

- Tiempo de subida (10–90 %): ≈ 2 s
- Overshoot: ≈ 25 %
- Error en estado estacionario: < 2° (gracias al término integral)
- Rechazo a perturbaciones: recuperación en ≈ 3 s

---

## 9. Resumen de Ecuaciones

### Modelo no-lineal (continuo)

```
J · θ̈ = k_u · (PWM − PWM_0) − m · g · L_cm · sin(θ) − b · θ̇
```

### Modelo linealizado (continuo)

```
J · Δθ̈ + b · Δθ̇ + k_θ · Δθ = k_u · Δu
```

### Función de transferencia

```
G(s) = 0.084 · e^{−1.741·s} / (0.589 · s + 1)    [FOPDT]
G(s) = 1.80 / (s² + 8.17 · s + 21.44)             [2.° orden]
```

### Ecuación en diferencias (FOPDT)

```
Δθ[k] = 0.9916 · Δθ[k−1] + 0.000707 · ΔPWM[k − 348]
```

### Ecuaciones en diferencias (2.° orden)

```
θ[k+1]  =  θ[k] + 0.005 · θ̇[k]
θ̇[k+1]  =  −0.1072 · θ[k] + 0.8928 · θ̇[k] + 0.0090 · PWM[k − 348]
```
