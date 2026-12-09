# METAL by IIXA

Resonador de modelado físico (VST3, Windows + macOS universal: Intel y Apple
Silicon) para dar textura orgánica, metálica e inarmónica a bajos, house, riddim,
DnB, etc.

## Controles
| Control | Función |
|---|---|
| **Pitch / Fine** | Afinación del resonador (longitud del delay, compensada). 0 = A0 (27.5 Hz). Fine ±100 cents |
| **Feedback** | Ganancia del bucle (sustain / resonancia) |
| **Filter** | Paso bajo dentro del bucle (brillo) |
| **Grit** | Dispersión con 2 filtros allpass en el bucle → armónicos desplazados, sonido inarmónico y metálico |
| **Grunge** | Saturación `tanh` dentro del bucle (+ etapa de salida) → granulado, grueso |
| **Dry / Wet** | Niveles de señal seca y procesada |

Interacción: arrastra barras y chips; doble clic = valor por defecto.

## Compilar en GitHub (automático)
1. Crea un repo vacío en tu GitHub y sube esta carpeta (ver comandos abajo).
2. Pestaña **Actions** → "Build METAL by IIXA" → al terminar, descarga los artefactos
   `METAL-Windows-VST3` y `METAL-macOS-VST3` (universal para Intel y Apple Silicon).
3. Para publicar un Release: `git tag v1.0.0 && git push --tags`.

## Instalar
- **Windows:** copia `METAL by IIXA.vst3` a `C:\Program Files\Common Files\VST3\`
- **macOS:** copia a `/Library/Audio/Plug-Ins/VST3/` y ejecuta
  `xattr -cr "/Library/Audio/Plug-Ins/VST3/METAL by IIXA.vst3"` (quita la cuarentena).
- Ableton: Preferences → Plug-ins → activar VST3 → Rescan.

## Compilar en local
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target METAL_VST3
```

## Licencia
Usa JUCE 8 (AGPLv3 / licencia comercial). Si vas a distribuir comercialmente sin abrir el código, necesitas licencia JUCE.
