# Estación de tierra: seguimiento de tareas

## Hecho
- [x] Versión de consola: recibir, guardar CSV y enviar comandos (probada solo con radio simulada).
- [x] Boceto: distribución C, cajas de datos, fondo claro, colores y logo Ad Astra.
- [x] DLDLDL quitado del firmware y de Python.

## Pendiente del equipo
- [x] Capturas del CAD (modelo simplificado: cuatro brazos a 90°)
- [ ] Comprobar con el satélite real que pitch, roll y yaw giran el modelo en el sentido correcto
- [ ] Número de equipo (ahora `0000`, en `board_config.h` y en `--equipo`)
- [ ] Probar con el Wio-E5 real
- [ ] Antes de volar: `PARACHUTE_OPENS_IN_FSM` a 0 y alturas reales en `board_config.h`
- [ ] Volver a los valores de competición (ver abajo)

## Valores del prototipo (solo paracaídas, ~2 m/s)
| Qué | Prototipo | Competición |
|---|---|---|
| Alarma de descenso (`PAYLOAD_RATE_MIN` / `MAX`) | 1–3 m/s | 8–10 m/s (el requisito 9 dice 6–8: confirmar) |
| Fallo del paracaídas (`diagnosis.py`) | más de 5 m/s | más de 14 m/s |
| Aviso de fallo de brazos | quitado | recuperar |
| Alarma de paracaídas en pantalla | "desplegado", sin sirena | alarma roja |
