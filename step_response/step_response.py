import serial
import csv
import time

from collections import deque

import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation

# =====================================================
# CONFIG
# =====================================================

PORT = 'COM21'  
BAUD = 115200

CSV_FILE = 'step_response.csv'

# =====================================================
# SERIAL
# =====================================================

ser = serial.Serial(PORT, BAUD, timeout=1)

time.sleep(2)

# =====================================================
# CSV
# =====================================================

csv_file = open(CSV_FILE, 'w', newline='')

writer = csv.writer(csv_file)

writer.writerow([
    't_ms',
    'theta_deg',
    'pwm'
])

# =====================================================
# DATA
# =====================================================

x = deque(maxlen=2000)
y = deque(maxlen=2000)

# =====================================================
# PLOT
# =====================================================

fig, ax = plt.subplots()

line, = ax.plot([], [])

ax.set_title("Step Response")

ax.set_xlabel("Tiempo (ms)")
ax.set_ylabel("Angulo (deg)")

ax.grid(True)

# =====================================================
# UPDATE
# =====================================================

def update(frame):

    while ser.in_waiting:

        try:

            raw = ser.readline().decode().strip()

            if raw == "":
                continue

            if "FIN_TEST" in raw:
                print("TEST FINALIZADO")
                plt.close()
                return line,

            if "ERROR" in raw:
                print(raw)
                plt.close()
                return line,

            if raw.startswith("t_ms"):
                continue

            parts = raw.split(',')

            if len(parts) != 3:
                continue

            t = float(parts[0])
            theta = float(parts[1])
            pwm = float(parts[2])

            # CSV
            writer.writerow([t, theta, pwm])

            csv_file.flush()

            # Plot
            x.append(t)
            y.append(theta)

        except:
            pass

    line.set_data(x, y)

    ax.relim()
    ax.autoscale_view()

    return line,

# =====================================================
# ANIMATION
# =====================================================

ani = FuncAnimation(
    fig,
    update,
    interval=10,
    blit=True,
    cache_frame_data=False
)

plt.show()

# =====================================================
# CLOSE
# =====================================================

csv_file.close()

ser.close()