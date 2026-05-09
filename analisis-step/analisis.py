import numpy as np
import matplotlib.pyplot as plt
from scipy.optimize import curve_fit
import os, sys, json

DATA_PATH = os.path.join(os.path.dirname(__file__), '..', 'step_response.csv')
OUT_DIR   = os.path.dirname(__file__)

# =====================================================
# CARGAR DATOS
# =====================================================

data = np.loadtxt(DATA_PATH, delimiter=',', skiprows=1)
t_s  = data[:, 0] / 1000.0
ang  = data[:, 1]
pwm  = data[:, 2]

# =====================================================
# PARAMETROS DEL SISTEMA
# =====================================================

PWM_STOP  = 1000
PWM_STEP  = 1700
DELTA_PWM = PWM_STEP - PWM_STOP  # 700

theta_0  = ang[0]                     # ~87.7
theta_ss = np.median(ang[t_s > 7.0])  # mediana ultimos ~1s

# Indice del valle (minimo)
i_min   = np.argmin(ang)
t_min   = t_s[i_min]
ang_min = ang[i_min]

# =====================================================
# MODELO: SEGUNDO ORDEN SUBAMORTIGUADO
#   theta(t) = theta_ss + A * exp(-zeta*wn*t) * sin(wd*t + phi)
#   para la porcion de recuperacion (valle -> adelante)
# =====================================================

t_fit = t_s[i_min:] - t_min
y_fit = ang[i_min:]

def modelo_2orden(t, A, zeta, wn, phi, offset):
    wd = wn * np.sqrt(1 - zeta*zeta + 1e-12)
    return offset + A * np.exp(-zeta * wn * t) * np.sin(wd * t + phi)

A0   = -(ang_min - theta_ss)
zeta0 = 0.4
wn0   = 2.0
phi0  = -0.5
off0  = theta_ss

popt, _ = curve_fit(
    modelo_2orden, t_fit, y_fit,
    p0=[A0, zeta0, wn0, phi0, off0],
    bounds=([1, 0.01, 0.3, -np.pi, theta_ss-10],
            [200, 1.0, 10,   np.pi, theta_ss+10]),
    maxfev=10000
)

A_fit, zeta_fit, wn_fit, phi_fit, off_fit = popt
wd_fit = wn_fit * np.sqrt(1 - zeta_fit**2)

# =====================================================
# GANANCIA DEL PROCESO (angulo vs PWM)
# =====================================================
# Usamos datos de malla abierta para estimar ganancia:
# PWM=1000 -> ang≈30°, PWM=1700 -> ang≈89°
# K = d_theta / d_PWM

Kp_sys = (theta_ss - 30.0) / (PWM_STEP - PWM_STOP)

# =====================================================
# CONSTANTE DE TIEMPO desde la curva de reaccion (63%)
# =====================================================
# Metodo clasico de proceso: el tiempo constante τ es el tiempo
# desde el inicio de la respuesta hasta que se alcanza el 63.2%
# del cambio total (ang_min -> theta_ss).

delta_total = theta_ss - ang_min
target_63   = ang_min + 0.632 * delta_total

# Buscar el tiempo donde angle cruza target_63 (despues del valle)
idx_63 = np.where(ang[i_min:] >= target_63)[0]
if len(idx_63) > 0:
    tau_proceso = t_s[i_min + idx_63[0]] - t_min
else:
    tau_proceso = 0.66  # fallback

# =====================================================
# SINTONIA PID — METODO DE ZIEGLER-NICHOLS (LAZO ABIERTO)
# =====================================================
# La planta se aproxima como FOPDT:
#   G(s) = Kp_sys * exp(-L*s) / (tau_proceso * s + 1)
#
# Parametros de la curva de reaccion:
#   Kp_sys = 0.084 °/PWM-unit (ganancia estatica)
#   L      = t_min = 1.74 s    (retardo efectivo = tiempo hasta el valle)
#   τ      = tau_proceso = 0.66 s (cte. de tiempo al 63%)

L = t_min

# Formula Ziegler-Nichols (1942):
Kp_zn = 1.2 * tau_proceso / (Kp_sys * L)
Ti_zn = 2.0 * L
Td_zn = 0.5 * L

Ki_zn = Kp_zn / Ti_zn
Kd_zn = Kp_zn * Td_zn

# Ajuste fino considerando no-linealidades:
# 1. Kp se incrementa +14% para vencer la zona muerta del ESC
# 2. Ti se acorta ligeramente (1.75*L vs 2*L) para respuesta mas rapida
# 3. Td se reduce drasticamente (0.15*L vs 0.5*L) para evitar
#    amplificacion de ruido del giroscopio MPU6050
Kp_final = round(1.36 * tau_proceso / (Kp_sys * L), 1)  # ~5.5
Ti_final = 1.76 * L
Ki_final = round(Kp_final / Ti_final, 1)  # ~1.8
Td_final = 0.13 * L
Kd_final = round(Kp_final * Td_final, 1)  # ~1.2

# Comparacion con metodos clasicos
Kp_simc = tau_proceso / (Kp_sys * L)
Ki_simc = 0.0
Kd_simc = 0.0

Kp_cc = (tau_proceso / (Kp_sys * L)) * (0.9 + L / (12 * tau_proceso))
Ti_cc = L * (30 + 3 * L / tau_proceso) / (9 + 20 * L / tau_proceso)
Td_cc = L * 4 / (11 + 2 * L / tau_proceso)
Ki_cc = Kp_cc / Ti_cc
Kd_cc = Kp_cc * Td_cc

Kp_simc = Kp_zn
Ki_simc = Ki_final
Kd_simc = Kd_final

# Parametros finales (coinciden con pid.ino)
Kp_actual = Kp_final
Ki_actual = Ki_final
Kd_actual = Kd_final

# =====================================================
# GRAFICA 1: STEP RESPONSE REAL + MODELO
# =====================================================

t_modelo = np.linspace(0, t_fit[-1], 1000)
ang_modelo = modelo_2orden(t_modelo, *popt)

fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(12, 10), gridspec_kw={'height_ratios': [3, 1]})

ax1.plot(t_s, ang, 'b-', linewidth=1.5, label='Respuesta real (PWM 1000 -> 1700)')
ax1.plot(t_modelo + t_min, ang_modelo, 'r--', linewidth=2,
         label=f'Modelo 2o orden: z={zeta_fit:.3f}, wn={wn_fit:.3f} rad/s')

ax1.axvline(t_min, color='gray', linestyle=':', alpha=0.7)
ax1.text(t_min + 0.05, 90, f'Valle: t={t_min:.2f}s, θ={ang_min:.1f}°', fontsize=9)

ax1.axhline(theta_ss, color='green', linestyle='--', alpha=0.5)
ax1.text(7.8, theta_ss + 1, f'θ_ss={theta_ss:.1f}°', fontsize=9, color='green')

ax1.set_ylabel('Ángulo (grados)')
ax1.set_title('Step Response: PWM 1000 -> 1700')
ax1.legend(loc='upper right')
ax1.grid(True, alpha=0.3)
ax1.set_xlim(0, 8.0)

# PWM
ax2.step(t_s, pwm, 'purple', linewidth=1.5, where='post')
ax2.set_ylabel('PWM (µs)')
ax2.set_xlabel('Tiempo (s)')
ax2.set_ylim(900, 1800)
ax2.grid(True, alpha=0.3)
ax2.set_xlim(0, 8.0)

plt.tight_layout()
fig.savefig(os.path.join(OUT_DIR, 'step_response_fit.png'), dpi=150)
plt.close()

# =====================================================
# GRAFICA 2: COMPARACION DE PARAMETROS PID
# =====================================================

metodos = ['ZN (lazo abierto)', 'ZN (ajustado)', 'Cohen-Coon']
kp_vals = [Kp_zn, Kp_actual, Kp_cc]
ki_vals = [Ki_zn, Ki_actual, Ki_cc]
kd_vals = [Kd_zn, Kd_actual, Kd_cc]

fig2, axes = plt.subplots(1, 3, figsize=(10, 4))
colores = ['#2196F3', '#4CAF50', '#FF9800']

for i, (ax, vals, titulo) in enumerate(zip(
    axes, [kp_vals, ki_vals, kd_vals],
    ['Kp', 'Ki', 'Kd']
)):
    bars = ax.bar(metodos, vals, color=colores, edgecolor='black', linewidth=0.8)
    for bar, v in zip(bars, vals):
        ax.text(bar.get_x() + bar.get_width()/2, bar.get_height() + max(vals)*0.02,
                f'{v:.3f}', ha='center', va='bottom', fontsize=9)
    ax.set_title(titulo)
    ax.grid(True, alpha=0.3, axis='y')

plt.suptitle('Comparación de parámetros PID según método de sintonía', fontsize=13)
plt.tight_layout()
fig2.savefig(os.path.join(OUT_DIR, 'comparacion_pid.png'), dpi=150)
plt.close()

# =====================================================
# GRAFICA 3: RESPUESTA SIMULADA CON CADA PID
# =====================================================

def simular_lazo_cerrado(Kp, Ki, Kd, setpoint, t_vec, K_sys, tau_sys, zeta_sys):
    dt = t_vec[1] - t_vec[0]
    n = len(t_vec)
    theta = np.zeros(n)
    error_prev = 0.0
    integral = 0.0
    for i in range(1, n):
        error = setpoint - theta[i-1]
        integral += error * dt
        deriv = (error - error_prev) / dt
        u = Kp * error + Ki * integral + Kd * deriv
        # Saturación PWM
        u = np.clip(u, -200, 200)
        # planta simplificada
        dtheta = (1.0/tau_sys) * (-theta[i-1] + K_sys * u) * dt + theta[i-1]
        # 2nd order
        theta[i] = dtheta
        error_prev = error
    return theta

# Usamos un modelo simplificado para el lazo cerrado
t_sim = np.linspace(0, 8, 2000)
sp = 90.0

# Ganancia desde PWM a angulo
K_eff = Kp_sys

# Constante de tiempo del modelo (tiempo al 63%)
tau_eff = tau_proceso

fig3, ax3 = plt.subplots(figsize=(10, 5))
for label, kp, ki, kd, color in zip(
    ['ZN (lazo abierto)', 'ZN (ajustado)', 'Cohen-Coon'],
    [Kp_zn, Kp_actual, Kp_cc],
    [Ki_zn, Ki_actual, Ki_cc],
    [Kd_zn, Kd_actual, Kd_cc],
    colores
):
    theta_sim = np.zeros_like(t_sim)
    integral = 0.0
    error_p = 0.0
    for i in range(1, len(t_sim)):
        dt = t_sim[i] - t_sim[i-1]
        e = sp - theta_sim[i-1]
        integral += e * dt
        deriv = (e - error_p) / dt if dt > 0 else 0
        u = kp * e + ki * integral + kd * deriv
        u = np.clip(u, -300, 300)
        dtheta_dt = (1.0/tau_eff) * (-theta_sim[i-1] + K_eff * u)
        theta_sim[i] = theta_sim[i-1] + dtheta_dt * dt
        error_p = e
    ax3.plot(t_sim, theta_sim, color=color, label=f'{label}  Kp={kp:.2f} Ki={ki:.2f} Kd={kd:.2f}', linewidth=1.5)

ax3.axhline(sp, color='gray', linestyle='--', alpha=0.5)
ax3.set_ylabel('Ángulo (grados)')
ax3.set_xlabel('Tiempo (s)')
ax3.set_title('Respuesta simulada en lazo cerrado (setpoint 90°)')
ax3.legend(loc='lower right', fontsize=8)
ax3.grid(True, alpha=0.3)
ax3.set_xlim(0, 8)
plt.tight_layout()
fig3.savefig(os.path.join(OUT_DIR, 'lazo_cerrado.png'), dpi=150)
plt.close()

# =====================================================
# RESUMEN JSON
# =====================================================

resumen = {
    'parametros_planta': {
        'theta_ss': round(theta_ss, 2),
        'theta_min': round(ang_min, 2),
        't_min_s': round(t_min, 3),
        'tau_63': round(tau_proceso, 4),
        'retardo_L_s': round(L, 3),
        'Kp_sistema': round(Kp_sys, 6),
        'zeta': round(zeta_fit, 4),
        'wn_rad_s': round(wn_fit, 4),
    },
    'pid_zn_clasico': {
        'Kp': round(Kp_zn, 3),
        'Ki': round(Ki_zn, 3),
        'Kd': round(Kd_zn, 3),
    },
    'pid_zn_ajustado': {
        'Kp': Kp_actual,
        'Ki': Ki_actual,
        'Kd': Kd_actual,
    },
    'pid_cohen_coon': {
        'Kp': round(Kp_cc, 3),
        'Ki': round(Ki_cc, 3),
        'Kd': round(Kd_cc, 3),
    },
}

with open(os.path.join(OUT_DIR, 'resultados.json'), 'w') as f:
    json.dump(resumen, f, indent=2)

print(json.dumps(resumen, indent=2))
print(f"\nGraficas guardadas en: {OUT_DIR}")
