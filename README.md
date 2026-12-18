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
- Mezclador: faders, paneo, mute, solo, inserts nativos, envíos a
  retornos A Reverb / B Delay con nivel y paneo, y master.
- Suite nativa en todos los modos (4 ranuras por pista): afinador,
  compresor óptico, compresor digital, EQ, delay, reverb, chorus,
  saturación, limitador, puerta de ruido y filtro, procesando en vivo.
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

Versión 0.8.0. Novedades de esta versión (según la investigación
en `docs/INVESTIGACION-0.8.md`):

- Formato de proyecto versionado v3 con migración desde v1/v2,
  escritura atómica (temporal + renombrar), autosave con rotación
  de 5 copias en `autosave/`, journal append-only con hash SHA-256
  por guardado y marca de sesión para detectar cierre inesperado
  y recuperar la copia rotada más reciente válida.
- Render en dos pasadas sobre la foto inmutable del proyecto:
  PDC (compensación de latencia) por pista según la latencia
  declarada de su cadena nativa, con retardo también en la ruta
  de retornos, y sidechain real: una pista puede escuchar a otra
  como key y el compresor/ducking se alinea en el detector.
- Generadores y transformaciones MIDI ampliados: ritmo
  euclidiano, melodía con semilla reproducible, probabilidad por
  nota sembrada, inversiones/spread, además de humanizar, ajustar
  a escala, acordes, progresión, strum, ornamentos, stutter y
  dividir/unir notas.
- Marcadores, letra, secciones (arranger con rotación de bloques)
  y pista de acordes manual con chord follow: las notas se
  cuantizan al acorde vigente en cada paso. Tira visual de
  marcadores sobre el arreglo y navegación siguiente/anterior.
- Medidores LUFS BS.1770 (K-weighting, bloques de 400 ms, gates
  absoluto y relativo; momentáneo e integrado) y true-peak con
  detector interpolado 4x en el master, más limitador true-peak
  con lookahead de 128 muestras y techo -1 dBTP.
- MPE por pista: grabación de notas desde teclado MIDI real con
  canal por nota y expresión (presión/CC74) sobre la última nota;
  MIDI Learn genérico (volumen de pista, master, tempo) y
  superficie de control tipo MCU (faders por pitch bend,
  mute/solo y transporte con feedback).
- Lanzamiento de clips con cuantización por pista, micro-fades
  en los límites y follow actions (siguiente, anterior, repetir,
  parar, aleatorio) por compases.
- Automatización aplicada al audio (volumen y envíos de la pista
  seleccionada, curvas suaves por muestra) y modulación en vivo:
  LFO, envelope follower (sidechain) y macro.
- Comping por tomas: cada pasada de grabación crea una toma,
  swipe por mitades para mezclar tomas por paso y aplanado del
  comp a un clip. Las tomas se guardan como WAV junto al proyecto.
- Warp offline con caché por hash: repitch, WSOLA propio
  (estirar sin cambiar el tono) y slicing por transitorios.
- Freeze reutilizando el render offline con hash de dependencias
  (detecta freeze obsoleto) y descongelar sin perder las notas.
- Groove pool: extracción de groove desde el clip/notas de una
  pista (mediana por paso) y aplicación al render.
- Detección de tempo global por autocorrelación de la envolvente
  de onsets con prior centrado en 120 BPM y candidatos x2/2.
- Mastering asistido offline sin nube: análisis LUFS/true-peak,
  EQ correctiva suave, ganancia hacia -14 LUFS con techo
  -1 dBTP y exportación `*_master.wav`.
- Espectrograma de la pista seleccionada (FFT propia) y
  atenuación espectral offline por banda (STFT overlap-add, no
  destructivo).
- Audio a MIDI monofónico (YIN + segmentación) y de batería
  (onsets clasificados por banda: bombo/caja/charles).
- Autotune en vivo: detección YIN, cuantización a escala con
  retune según cantidad y resíntesis granular tipo TD-PSOLA que
  preserva formantes; latencia declarada al PDC.
- Escaneo de plugins en proceso hijo desechable (este mismo
  ejecutable con bandera): un plugin que truene al escanear no
  tumba el DAW.
- Vídeo de referencia vía FFmpeg externo si está instalado:
  miniatura en el master y audio extraído a la pista; sin FFmpeg
  se guarda la referencia y se avisa, sin fallar.

Pendiente conocido (honesto): separación de stems no incluida
(requiere modelo externo grande; no se simula), multicore por
ramas no incluido (el render sigue monohilo con foto inmutable),
el plugin VST3 sigue siendo un solo insert global además de la
suite nativa, el clip grabado se repite en bucle sobre el patrón
de 16 pasos en vez de vivir en una región de arreglo con
inicio/fin propios, y la automatización se aplica a la pista
seleccionada (volumen/envíos), no a todos los parámetros.

## Compilar

Requiere CMake y un compilador de C++ para Windows (Visual Studio).
JUCE se descarga automáticamente con CMake (FetchContent).

```text
cmake -B build
cmake --build build --config Release
```
