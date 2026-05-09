import serial
import time
import pandas as pd
import matplotlib.pyplot as plt
from collections import deque

# =====================================================
# SERIAL
# =====================================================

PORT = 'COM21'     # CAMBIAR
BAUD = 115200

ser = serial.Serial(PORT, BAUD)

time.sleep(2)

# =====================================================
# DATOS
# =====================================================

times = []
pwms = []
angles = []

buffer_size = 500

plot_t = deque(maxlen=buffer_size)
plot_pwm = deque(maxlen=buffer_size)
plot_theta = deque(maxlen=buffer_size)

# =====================================================
# GRAFICA
# =====================================================

plt.ion()

fig, ax = plt.subplots()

line_pwm, = ax.plot([], [], label='PWM')
line_theta, = ax.plot([], [], label='Theta')

ax.set_xlabel('Tiempo [ms]')
ax.set_ylabel('Respuesta')

ax.legend()

# =====================================================
# LOOP
# =====================================================

try:

    while True:

        line = ser.readline().decode().strip()

        if "time_ms" in line:
            continue

        try:

            data = line.split(',')

            t = float(data[0])
            pwm = float(data[1])
            theta = float(data[2])

            # guardar

            times.append(t)
            pwms.append(pwm)
            angles.append(theta)

            # buffers

            plot_t.append(t)
            plot_pwm.append(pwm)
            plot_theta.append(theta)

            # actualizar

            line_pwm.set_data(plot_t, plot_pwm)
            line_theta.set_data(plot_t, plot_theta)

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
        'pwm': pwms,
        'theta': angles
    })

    filename = 'plant_step_response.csv'

    df.to_csv(filename, index=False)

    print(f"Datos guardados en: {filename}")

    ser.close()