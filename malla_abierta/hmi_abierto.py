import sys
import serial
import threading
import time
import pandas as pd

from PyQt5.QtWidgets import (
    QApplication,
    QWidget,
    QVBoxLayout,
    QLabel,
    QSlider,
    QPushButton,
    QHBoxLayout
)

from PyQt5.QtCore import Qt

import pyqtgraph as pg

# =====================================================
# SERIAL
# =====================================================

SERIAL_PORT = "COM21"
BAUDRATE = 115200

ser = serial.Serial(
    SERIAL_PORT,
    BAUDRATE,
    timeout=1
)

# =====================================================
# VARIABLES
# =====================================================

pwm = 1000
angle = 90.0

running = True

# =====================================================
# DATOS
# =====================================================

time_data = []
pwm_data = []
angle_data = []

MAX_POINTS = 500

# =====================================================
# CSV
# =====================================================

csv_time = []
csv_pwm = []
csv_angle = []

# =====================================================
# HILO SERIAL
# =====================================================

def serial_thread():

    global pwm
    global angle
    global running

    while running:

        try:

            line = (
                ser.readline()
                .decode(errors="ignore")
                .strip()
            )

            parts = line.split(",")

            if len(parts) == 2:

                pwm = int(float(parts[0]))
                angle = float(parts[1])

        except:
            pass

threading.Thread(
    target=serial_thread,
    daemon=True
).start()

# =====================================================
# APP
# =====================================================

app = QApplication(sys.argv)

window = QWidget()

window.setWindowTitle(
    "Propeller Arm Open Loop"
)

layout = QVBoxLayout()

# =====================================================
# TITULO
# =====================================================

title = QLabel(
    "Malla Abierta - Propeller Arm"
)

title.setAlignment(Qt.AlignCenter)

title.setStyleSheet("""
font-size: 22px;
font-weight: bold;
padding: 10px;
""")

layout.addWidget(title)

# =====================================================
# LABELS
# =====================================================

label_pwm = QLabel()
label_angle = QLabel()

for lbl in [
    label_pwm,
    label_angle
]:

    lbl.setStyleSheet("""
    font-size: 16px;
    padding: 5px;
    """)

layout.addWidget(label_pwm)
layout.addWidget(label_angle)

# =====================================================
# SLIDER PWM
# =====================================================

slider_layout = QHBoxLayout()

slider_label = QLabel(
    "PWM:"
)

slider_label.setStyleSheet("""
font-size: 16px;
""")

slider = QSlider(Qt.Horizontal)

slider.setMinimum(1000)
slider.setMaximum(2000)

slider.setValue(1000)

slider.setTickInterval(50)

slider_layout.addWidget(slider_label)
slider_layout.addWidget(slider)

layout.addLayout(slider_layout)

# =====================================================
# BOTONES RAPIDOS
# =====================================================

button_layout = QHBoxLayout()

values = [
    1000,
    1200,
    1400,
    1600,
    1800,
    2000
]

for val in values:

    btn = QPushButton(f"{val}")

    btn.setStyleSheet("""
    font-size: 14px;
    padding: 8px;
    """)

    btn.clicked.connect(
        lambda checked,
        v=val: slider.setValue(v)
    )

    button_layout.addWidget(btn)

layout.addLayout(button_layout)

# =====================================================
# GRAFICA ANGULO
# =====================================================

plot_angle = pg.PlotWidget()

plot_angle.setTitle(
    "Angulo"
)

plot_angle.setLabel(
    'left',
    'Angulo',
    units='deg'
)

plot_angle.setLabel(
    'bottom',
    'Tiempo',
    units='s'
)

curve_angle = plot_angle.plot()

layout.addWidget(plot_angle)

# =====================================================
# GRAFICA PWM
# =====================================================

plot_pwm = pg.PlotWidget()

plot_pwm.setTitle(
    "PWM"
)

plot_pwm.setLabel(
    'left',
    'PWM'
)

plot_pwm.setLabel(
    'bottom',
    'Tiempo',
    units='s'
)

curve_pwm = plot_pwm.plot()

layout.addWidget(plot_pwm)

# =====================================================
# ENVIAR PWM
# =====================================================

def send_pwm():

    value = slider.value()

    try:

        ser.write(
            f"{value}\n".encode()
        )

    except:
        pass

slider.valueChanged.connect(
    send_pwm
)

# =====================================================
# UPDATE GUI
# =====================================================

start_time = time.time()

def update_gui():

    current_time = (
        time.time()
        - start_time
    )

    # =================================================
    # LABELS
    # =================================================

    label_pwm.setText(
        f"PWM: {pwm}"
    )

    label_angle.setText(
        f"Angle: {angle:.2f} deg"
    )

    # =================================================
    # DATOS
    # =================================================

    time_data.append(current_time)
    pwm_data.append(pwm)
    angle_data.append(angle)

    if len(time_data) > MAX_POINTS:

        time_data.pop(0)
        pwm_data.pop(0)
        angle_data.pop(0)

    # =================================================
    # GRAFICAS
    # =================================================

    curve_angle.setData(
        time_data,
        angle_data
    )

    curve_pwm.setData(
        time_data,
        pwm_data
    )

    # =================================================
    # CSV
    # =================================================

    csv_time.append(current_time)
    csv_pwm.append(pwm)
    csv_angle.append(angle)

# =====================================================
# TIMER
# =====================================================

timer = pg.QtCore.QTimer()

timer.timeout.connect(update_gui)

timer.start(20)

# =====================================================
# CERRAR
# =====================================================

def close_event(event):

    global running

    running = False

    df = pd.DataFrame({

        "time_s": csv_time,
        "pwm": csv_pwm,
        "angle_deg": csv_angle
    })

    filename = time.strftime(
        "open_loop_%Y%m%d_%H%M%S.csv"
    )

    df.to_csv(
        filename,
        index=False
    )

    print()
    print("CSV guardado:")
    print(filename)

    try:
        ser.close()
    except:
        pass

    event.accept()

window.closeEvent = close_event

# =====================================================
# WINDOW
# =====================================================

window.setLayout(layout)

window.resize(1200, 800)

window.show()

sys.exit(app.exec_())