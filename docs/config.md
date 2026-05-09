# config.md - Proyecto Brazo Levitado

## Estructura del proyecto

```
├── src/main.cpp          # Código PID (PlatformIO)
├── platformio.ini        # Configuración PlatformIO
├── conexiones.md         # Documentación de hardware
├── control_PID/
│   ├── pid.ino            # Original Arduino
│   └── hmi.py            # HMI Python (cambiar PORT)
├── step_response/
│   ├── step_response.ino
│   └── step_response.py  # (cambiar PORT)
└── calibraciones/
    └── mpu_calib.ino
```

## Comandos PlatformIO

| Acción | Comando            |
| ------- | ------------------ |
| Build   | `Ctrl + Alt + B` |
| Upload  | `Ctrl + Alt + U` |
| Monitor | `Ctrl + Alt + S` |

## Configuración previa

1. **Puerto Arduino**: Editar `platformio.ini` y agregar `upload_port = COMX` (X = tu puerto)
2. **Puerto Python**: Editar `hmi.py` y `step_response.py` - cambiar variable `PORT`
3. **Dependencias Python**: `pip install pandas matplotlib pyserial`

## Notas importantes

- Los scripts Python usan puertos COM específicos (COM5, COM21)
- Puerto serie: 115200 baudios
- Datos CSV: `time_ms,theta_ref,theta_real,pwm`
- MPU6050 usa I2C en A4/A5 (SDA/SCL)
- ESC conectado en pin D9
