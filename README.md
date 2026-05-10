# Propeller Arm Stabilizer

PID-controlled propeller arm using Arduino Uno, MPU6050, and ESC A2212 1000KV.

## Repository Structure

```
├── control_PID/        # Main PID controller firmware + HMI
│   ├── pid.ino         # PID loop with gravity compensation
│   └── hmi.py          # PyQt5/pyqtgraph real-time dashboard
├── step_response/      # Step response test firmware + logger
│   ├── step_response.ino
│   └── step_response.py
├── malla_abierta/      # Open-loop characterisation
│   ├── pid_abierto.ino
│   └── hmi_abierto.py
├── calibraciones/
│   └── mpu_calib.ino   # MPU6050 offset calibration
├── analisis-step/      # Step response analysis & PID tuning
│   ├── analisis.py     # Curve fitting + PID derivation
│   └── analisis_pid.md # Full tuning methodology
├── csv_funcional/      # Experimental CSV data
├── graficas/           # Generated plots
├── src/main.cpp        # PlatformIO alternate main
├── docs/               # Documentation
│   ├── conexiones.md   # Hardware wiring guide
│   ├── config.md       # Build & run instructions
│   ├── modelo_matematico.md  # Physical model, linearization, difference equations
│   └── rubrica.md      # Course rubric
└── platformio.ini
```

## Getting Started

### Hardware
- Arduino Uno (or compatible) on COM port
- MPU6050 connected via I2C (A4=SDA, A5=SCL)
- ESC 30A + Brushless Motor A2212 on D9
- Power supply 7.4-12V for the ESC

See [docs/conexiones.md](docs/conexiones.md) for detailed wiring.

### Firmware
```bash
# Upload PID controller (PlatformIO)
pio run --target upload

# Or use Arduino IDE: open control_PID/pid.ino
```

### Python Scripts
```bash
pip install pyserial matplotlib pandas PyQt5 pyqtgraph
```

Edit `PORT` in the Python scripts to match your COM port, then run:
```bash
python control_PID/hmi.py          # Real-time HMI
python step_response/step_response.py  # Step response logger
```

## PID Tuning

The controller uses PID with gravity compensation:

```
control = Kp·error + Ki·∫error·dt - Kd·gyroY
pwm = PWM_BASE + 140·sin(angle) + control
```

Current gains (derived from step response analysis):
- **Kp = 5.5** — proportional (modified ZN +14% for ESC deadzone)
- **Ki = 1.8** — integral (Ti ≈ 3.06 s)
- **Kd = 1.2** — derivative (reduced for gyro noise immunity)

See [analisis-step/analisis_pid.md](analisis-step/analisis_pid.md) for the full derivation.
