# Jzare DAW

**Jzare DAW** es la versión completa de escritorio (Windows) del ecosistema Jzare:
un DAW de producción musical original, inspirado en las funciones de los grandes
DAWs pero con nombre, diseño e interfaz propios.

Forma parte de tres productos conectados por la misma cuenta, como BandLab con
Cakewalk:

- **Jzare Web** — el DAW en el navegador, sin instalar.
- **Jzare App** — la app de celular (repositorio `Jzare.app`).
- **Jzare DAW** — esta versión completa para Windows.

Los proyectos y archivos de audio (WAV, MP3, FLAC) se pasan entre celular,
web y PC. Incluye los dos plugins VST3 de la casa:

- **Jzare Pack** — paquete de instrumentos y efectos.
- **Jzare VST Granular** — efecto granular.

## Funciones

- Vista de clips en vivo (lanzar loops y escenas) y vista de arreglo en línea
  de tiempo, con vista intermedia de crecimiento.
- Modo patrones: rack de canales paso a paso y rollo de notas (piano roll)
  con velocidad, notas fantasma, acordes prehechos y cuantización con swing.
- Transporte completo: play, stop, grabar, loop, tempo en BPM, compás,
  metrónomo con cuenta de entrada.
- Pistas de audio y MIDI: agregar, duplicar, borrar; grabación eligiendo
  entrada y canal, monitoreo, punch-in, overdub y tomas.
- Entrada de teclado MIDI externo con selección de dispositivo y canal.
- Mezclador: faders, paneo, mute, solo, medidores, inserts, envíos/retornos,
  buses y master.
- Efectos nativos en todos los modos: ecualizador, compresor (con sidechain),
  limitador, puerta de ruido, reverb, delay, chorus, saturación y filtro.
- Instrumentos nativos: sintetizador, sampler y caja de ritmos.
- Automatización de volumen, paneo y parámetros de efectos.
- Edición de audio: cortar, recortar, fundidos, warp (estirar sin cambiar el
  tono) y cambio de tono.
- Importar WAV/MP3/FLAC, exportar mezcla WAV y pistas WAV (stems),
  guardar y abrir proyectos `.jzare` y sincronizarlos con Jzare App y
  Jzare Web.
- Barra de menú: Archivo, Editar, Ver, Insertar, Pista, Opciones, Acciones,
  Ayuda. Deshacer/rehacer y guardado automático.

## Diseño y temas

La interfaz predeterminada es **Blanco turquesa VST3**: blanca con líneas y
acentos turquesa, como Jzare Pack y Jzare VST Granular.

Temas detallados incluidos (ver `docs/TEMAS.md`):

- Blanco turquesa VST3 (predeterminado)
- Bosque (naturaleza)
- Océano
- Atardecer
- Neón
- Dorado
- Minimalista
- Estudio realista (cuarto de estudio de fondo, consola con tornillos)

## Estado

Versión 0.6.0. Novedades de esta versión:

- Reproducción real de patrones y notas del piano roll (antes solo sonaba
  el metrónomo): la interfaz publica una foto del proyecto y el hilo de
  audio la renderiza sin tocar las pistas vivas.
- Limitador de seguridad en el master (después del plugin VST3) y
  protección contra muestras no finitas.
- Abrir proyectos `.jzare` (Archivo o Ctrl+O), exportar la mezcla
  completa a WAV y stems con el sonido real de cada pista.
- El autoguardado se recupera al abrir el DAW; guardar versión ya no
  sobrescribe versiones anteriores tras reiniciar.
- Cuenta de entrada real de un compás al grabar, duplicar pista
  (Ctrl+D) y atajos: Espacio reproducir/parar, Ctrl+S guardar,
  Ctrl+O abrir, Ctrl+Z / Ctrl+Y / Ctrl+Shift+Z deshacer/rehacer.
- Guardado completo del proyecto (tempo, master, metrónomo, tema,
  automatización y todos los campos de pista) con valores validados
  al cargar.
- Correcciones de seguridad: plugin VST3 re-preparado al cambiar
  muestreo/bloque, cargas asíncronas sin punteros colgantes y
  deshacer que ya no registra el estado después del cambio.

Pendiente conocido: la grabación de audio/MIDI todavía no captura
señal (el dispositivo se abre sin entradas) y el plugin VST3 es un
solo insert global; son la siguiente etapa.

## Compilar

Requiere CMake y un compilador de C++ para Windows (Visual Studio).
JUCE se descarga automáticamente con CMake (FetchContent).

```text
cmake -B build
cmake --build build --config Release
```
