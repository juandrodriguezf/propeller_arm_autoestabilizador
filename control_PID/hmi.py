import serial
import time
import threading
import pandas as pd
import matplotlib.pyplot as plt
from collections import deque

# =====================================================
# CONFIG SERIAL
# =====================================================

PORT = 'COM5'      # CAMBIAR
BAUD = 115200

# =====================================================
# ABRIR SERIAL
# =====================================================

ser = serial.Serial(PORT, BAUD)

time.sleep(2)

print("Conexion serial establecida.")

# =====================================================
# DATOS
# =====================================================

times = []
theta_ref_list = []
theta_real_list = []
pwm_list = []

buffer_size = 1000

plot_t = deque(maxlen=buffer_size)
plot_ref = deque(maxlen=buffer_size)
plot_real = deque(maxlen=buffer_size)

# =====================================================
# GRAFICA
# =====================================================

plt.ion()

fig, ax = plt.subplots()

line_ref, = ax.plot([], [], label='Theta Ref')
line_real, = ax.plot([], [], label='Theta Real')

ax.set_xlabel('Tiempo [ms]')
ax.set_ylabel('Angulo [deg]')

ax.set_title('Respuesta PID en Tiempo Real')

ax.legend()

# =====================================================
# FUNCION PARA ENVIAR SETPOINT
# =====================================================

def enviar_setpoint():

    while True:

        try:

            angulo = input("\nIngrese angulo deseado: ")

            # enviar al Arduino
            ser.write((angulo + '\n').encode())

            print(f"Setpoint enviado: {angulo}")

        except:
            break

# =====================================================
# THREAD PARA INPUT
# =====================================================

thread_input = threading.Thread(target=enviar_setpoint)

thread_input.daemon = True

thread_input.start()

# =====================================================
# LOOP PRINCIPAL
# =====================================================

try:

    while True:

        line = ser.readline().decode().strip()

        # ignorar mensajes no CSV

        if "time_ms" in line:
            continue

        if "Nuevo setpoint" in line:
            print(line)
            continue

        try:

            data = line.split(',')

            t = float(data[0])
            theta_ref = float(data[1])
            theta_real = float(data[2])
            pwm = float(data[3])

            # ==========================================
            # GUARDAR
            # ==========================================

            times.append(t)
            theta_ref_list.append(theta_ref)
            theta_real_list.append(theta_real)
            pwm_list.append(pwm)

            # ==========================================
            # BUFFERS GRAFICA
            # ==========================================

            plot_t.append(t)
            plot_ref.append(theta_ref)
            plot_real.append(theta_real)

            # ==========================================
            # ACTUALIZAR GRAFICA
            # ==========================================

            line_ref.set_data(plot_t, plot_ref)
            line_real.set_data(plot_t, plot_real)

            ax.relim()
            ax.autoscale_view()

            plt.draw()
            plt.pause(0.001)

        except:
            pass

except KeyboardInterrupt:

    print("\nGuardando CSV...")

    df = pd.DataFrame({
        'time_ms': times,
        'theta_ref': theta_ref_list,
        'theta_real': theta_real_list,
        'pwm': pwm_list
    })

    filename = 'pid_response.csv'

    df.to_csv(filename, index=False)

    print(f"Datos guardados en: {filename}")

    ser.close()