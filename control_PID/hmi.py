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

setpoint = 90.0
angle = 90.0
pwm = 1000

running = True

# =====================================================
# DATOS GRAFICA
# =====================================================

time_data = []
sp_data = []
angle_data = []
pwm_data = []

MAX_POINTS = 500

# =====================================================
# DATOS CSV
# =====================================================

csv_time = []
csv_sp = []
csv_angle = []
csv_pwm = []

# =====================================================
# HILO SERIAL
# =====================================================

def serial_thread():

    global setpoint
    global angle
    global pwm
    global running

    while running:

        try:

            line = (
                ser.readline()
                .decode(errors="ignore")
                .strip()
            )

            parts = line.split(",")

            if len(parts) == 3:

                setpoint = float(parts[0])
                angle = float(parts[1])
                pwm = int(float(parts[2]))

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
    "Propeller Arm HMI"
)

layout = QVBoxLayout()

# =====================================================
# TITULO
# =====================================================

title = QLabel(
    "Propeller Arm Autoestabilizador"
)

title.setAlignment(Qt.AlignCenter)

title.setStyleSheet("""
font-size: 20px;
font-weight: bold;
padding: 10px;
""")

layout.addWidget(title)

# =====================================================
# LABELS
# =====================================================

label_sp = QLabel()
label_angle = QLabel()
label_error = QLabel()
label_pwm = QLabel()

for lbl in [
    label_sp,
    label_angle,
    label_error,
    label_pwm
]:

    lbl.setStyleSheet("""
    font-size: 16px;
    padding: 5px;
    """)

layout.addWidget(label_sp)
layout.addWidget(label_angle)
layout.addWidget(label_error)
layout.addWidget(label_pwm)

# =====================================================
# SLIDER
# =====================================================

slider_layout = QHBoxLayout()

slider_label = QLabel(
    "Setpoint:"
)

slider_label.setStyleSheet("""
font-size: 16px;
""")

slider = QSlider(Qt.Horizontal)

slider.setMinimum(30)
slider.setMaximum(90)

slider.setValue(90)

slider.setTickInterval(5)
slider.setTickPosition(
    QSlider.TicksBelow
)

slider_layout.addWidget(slider_label)
slider_layout.addWidget(slider)

layout.addLayout(slider_layout)

# =====================================================
# BOTONES RAPIDOS
# =====================================================

button_layout = QHBoxLayout()

btn30 = QPushButton("30°")
btn45 = QPushButton("45°")
btn60 = QPushButton("60°")
btn75 = QPushButton("75°")
btn90 = QPushButton("90°")

buttons = [
    (btn30, 30),
    (btn45, 45),
    (btn60, 60),
    (btn75, 75),
    (btn90, 90)
]

for btn, value in buttons:

    btn.setStyleSheet("""
    font-size: 14px;
    padding: 8px;
    """)

    btn.clicked.connect(
        lambda checked,
        v=value: slider.setValue(v)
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

plot_angle.addLegend()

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

curve_sp = plot_angle.plot(
    name="Setpoint"
)

curve_angle = plot_angle.plot(
    name="Medido"
)

layout.addWidget(plot_angle)

# =====================================================
# GRAFICA PWM
# =====================================================

plot_pwm = pg.PlotWidget()

plot_pwm.setTitle(
    "PWM ESC"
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
# ENVIAR SETPOINT
# =====================================================

def send_setpoint():

    value = slider.value()

    try:

        ser.write(
            f"{value}\n".encode()
        )

    except:
        pass

slider.valueChanged.connect(
    send_setpoint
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

    error =setpoint - angle

    # =================================================
    # LABELS
    # =================================================

    label_sp.setText(
        f"Setpoint: {setpoint:.2f} deg"
    )

    label_angle.setText(
        f"Angle: {angle:.2f} deg"
    )

    label_error.setText(
        f"Error: {error:.2f} deg"
    )

    label_pwm.setText(
        f"PWM: {pwm}"
    )

    # =================================================
    # DATOS
    # =================================================

    time_data.append(current_time)
    sp_data.append(setpoint)
    angle_data.append(angle)
    pwm_data.append(pwm)

    if len(time_data) > MAX_POINTS:

        time_data.pop(0)
        sp_data.pop(0)
        angle_data.pop(0)
        pwm_data.pop(0)

    # =================================================
    # GRAFICAS
    # =================================================

    curve_sp.setData(
        time_data,
        sp_data
    )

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
    csv_sp.append(setpoint)
    csv_angle.append(angle)
    csv_pwm.append(pwm)

# =====================================================
# TIMER
# =====================================================

timer = pg.QtCore.QTimer()

timer.timeout.connect(update_gui)

timer.start(20)

# =====================================================
# CERRAR APP
# =====================================================

def close_event(event):

    global running

    running = False

    # =================================================
    # GUARDAR CSV
    # =================================================

    df = pd.DataFrame({

        "time_s": csv_time,
        "setpoint_deg": csv_sp,
        "angle_deg": csv_angle,
        "pwm": csv_pwm
    })

    filename = time.strftime(
        "propeller_arm_%Y%m%d_%H%M%S.csv"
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