# Investigación para Jzare DAW 0.8.0

Cómo implementan los DAW profesionales sus funciones centrales y qué agregar
después de la 0.7.0. Investigación clean-room a partir de documentación
pública (manuales de Ableton Live, FL Studio, Cakewalk, documentación de
JUCE y referencias de DSP). No se copia código, assets ni textos
propietarios; las técnicas se describen con palabras propias para una
implementación original de Jzare.

Contexto: Jzare DAW es un DAW de Windows en JUCE 8 / C++17, de un solo
desarrollador, con ecosistema teléfono/web/PC. La 0.7.0 ya cubre layout
tipo Cakewalk, modos Ableton/FL, grabación real, temas detallados,
plugins nativos, importación/exportación, ondas y envíos a retornos.

---

## 1. Arquitectura del motor de audio

### Grafo de procesamiento

Los DAW profesionales modelan el proyecto como un **grafo dirigido
acíclico (DAG)**: fuentes (clips, instrumentos, entradas), nodos
(inserts, faders, paneos, envíos, buses, master) y aristas (rutas de
audio, sidechains, dependencias). Un nodo se procesa cuando todas sus
entradas están listas; el orden es topológico.

Reglas del hilo de audio: nada de asignaciones de memoria, mutex que
bloqueen, disco/red/logs, creación de plugins ni excepciones dentro del
callback. Todo buffer se reserva en `prepareToPlay()`. La edición nunca
modifica el grafo en uso: la interfaz construye una versión nueva
completa, la entrega por intercambio atómico de puntero o cola lock-free,
y el grafo viejo se destruye en otro hilo. Los parámetros simples viajan
por `std::atomic`, FIFOs SPSC o snapshots inmutables (el patrón que la
0.6.0 ya usa con su foto inmutable del proyecto).

Conviene desacoplar el buffer del dispositivo de un **quantum interno
fijo** (64–128 muestras): automatización, sidechain y limitadores se
comportan igual aunque el usuario cambie el buffer ASIO/WASAPI
(64–128 para grabar, 256–512 para mezclar, 1024+ para render).

### PDC (compensación de latencia de plugins)

Cada procesador declara su latencia en muestras; el motor suma la
latencia de cada ruta hasta el master y retrasa las rutas cortas con
líneas de retardo hasta igualar la más larga. Debe incluir inserts,
buses, envíos, retornos, sidechains y rutas paralelas. Si un plugin
cambia su latencia (preset/modo), el plan se reconstruye fuera del hilo
de audio. En bypass, el plugin debe seguir aportando el mismo retardo.
Para monitorización en vivo se ofrece un modo de latencia reducida que
no compensa del todo la pista armada. Los ciclos de realimentación no se
pueden compensar perfectamente: exigen al menos un bloque de retardo.

### Multicore

Las ramas independientes (varias pistas hacia un bus) se reparten entre
workers persistentes; el límite es la **ruta crítica** (cadena serie más
larga), no la suma del proyecto. Una cadena de inserts sigue siendo
serial. El `ThreadPool` de JUCE no es un pool de tiempo real con deadline
por bloque: para multicore en vivo hace falta pool propio con tareas
preasignadas. En Windows, prioridad MMCSS y no más hilos que núcleos
útiles.

### JUCE

`AudioDeviceManager`, `AudioIODeviceCallback`, `AudioProcessor`,
`AudioProcessorGraph` (útil como referencia o subgrafo de plugins, pero
un DAW necesita grafo propio para PDC, sidechain, automatización
sample-accurate, multicore y freeze), `getLatencySamples()` /
`setLatencySamples()`, `AbstractFifo`, `dsp::DelayLine`,
`dsp::AudioBlock`. Ojo: el grafo de JUCE tiene limitaciones conocidas de
compensación interna y no recalcula PDC si un plugin cambia su latencia
sin reconstruir el grafo.

**Dificultad:** alta. Recomendación: primero grafo inmutable + PDC
monohilo verificable; después paralelizar por ramas.

Fuentes:
- https://edwloef.github.io/posts/real-time-safe-multi-threaded-daw-audio/
- https://forum.juce.com/t/audioprocessorgraph-pdc-and-changing-latency/18121
- https://forum.juce.com/t/bug-incorrect-internal-latency-compensation-in-juce-audio-graph/66385
- https://tonalux.org/blog/plugin-delay-compensation-latency-daw

## 2. Warp / time-stretch

Los DAW ofrecen modos según el material: **Repitch** (remuestrear, cambia
duración y tono), **Beats/slicing** (cortar en transitorios y recolocar,
ideal para batería), **Tones** (WSOLA/PSOLA, voz e instrumentos
monofónicos), **Complex** (phase vocoder, mezclas polifónicas) y modos
pro con preservación de transitorios y separación tonal/transitorio/ruido.

Para Jzare lo práctico es **renderizar el warp offline y cachear** el
resultado al cambiar tempo, marcadores o modo; la reproducción lee audio
ya procesado, sin coste impredecible en el hilo de audio.

- **WSOLA:** segmentos solapados de 20–40 ms colocados en la nueva línea
  temporal, buscando por correlación cruzada normalizada el desplazamiento
  que mejor continúa el segmento anterior, con crossfades. Conserva
  ataques en voz/mono; en acordes una sola alineación no sirve para todas
  las frecuencias y al alargar puede duplicar transitorios (flam).
- **Phase vocoder:** STFT, magnitud/fase por bin, frames reubicados y
  fase propagada según la frecuencia real estimada. El básico suena
  "phasiness" y difumina transitorios. Mejoras: **phase locking**
  (relaciones de fase entre bins vecinos y picos), **reset de fase en
  transitorios** detectados, copia temporal alrededor del ataque,
  separación de componentes y ventanas multirresolución. Los motores
  modernos (tipo Rubber Band) combinan análisis espectral, seguimiento de
  picos/fases y tratamiento especial de transitorios.

JUCE aporta `dsp::FFT`, `dsp::WindowingFunction`, `LagrangeInterpolator`,
`ResamplingAudioSource`, pero no un time-stretcher completo. Opciones
externas: **Signalsmith Stretch** (header-only, MIT, polifónico, con
compensación de formantes y reporte de latencia; la más atractiva por
licencia), **Rubber Band** (calidad de referencia, GPL-2.0+ o licencia
comercial), **SoundTouch** (WSOLA, LGPL-2.1).

**Dificultad:** WSOLA propio media; phase vocoder con phase locking alta;
integrar Signalsmith + marcadores/caché media y mejor relación
calidad/tiempo.

Fuentes:
- https://signalsmith-audio.co.uk/code/stretch/
- https://github.com/Signalsmith-Audio/signalsmith-stretch
- https://github.com/breakfastquay/rubberband
- https://dreyandersson.com/music-production-terms/time-stretching/

## 3. Corrección de pitch (autotune) y editor vocal

Cadena en tiempo real: detección de f0 monofónica → decisión
voiced/unvoiced (silencio y consonantes no se corrigen) → cuantización a
escala con histéresis → suavizado según *retune speed* (0 ms robótico,
50–150 ms natural) → pitch shifting → preservación o desplazamiento de
formantes.

- **Detección:** la autocorrelación tiende a errores de octava. **YIN**
  usa función de diferencia cuadrática, normalización por media
  acumulada, primer mínimo bajo umbral e interpolación parabólica.
  Añadir filtro mediano, continuidad temporal (Viterbi sobre candidatos),
  penalización de saltos imposibles, rango vocal, puerta de nivel y
  medida de confianza.
- **Resíntesis TD-PSOLA:** marcas sincrónicas con el pitch, granos de
  ~2 periodos recolocados con otra separación (menor = tono más alto).
  El contenido del grano se conserva, así que los formantes se preservan
  de forma natural. Formantes independientes: remuestrear el grano o
  corregir la envolvente espectral (cepstrum/LPC). Alternativa: Signalsmith
  Stretch con compensación de formantes, más simple pero menos nítido en
  voz y con más latencia.
- **Latencia:** ligada al periodo más grave; implementaciones en vivo
  ~10–30 ms. Debe declararse al motor para PDC; modo de baja latencia con
  rango vocal reducido para monitorizar.
- **Editor vocal tipo piano-roll (Melodyne):** análisis offline de f0,
  segmentación en notas (onsets, estabilidad, silencios, consonantes),
  bloques editables en tono/tiempo, curva de ratio al mover una nota y
  render offline con caché. Es otro producto dentro del DAW.

JUCE no trae YIN ni PSOLA: se implementan sobre `AudioBuffer`,
`dsp::FFT`, `dsp::IIR::Filter`, `LagrangeInterpolator`, `SmoothedValue`.

**Dificultad:** YIN + cuantización + PSOLA básico alta; natural en voces
reales muy alta; editor offline muy alta (después de warp y caché).

Fuentes:
- https://timothy.place/TapTools/machine/pitch.html
- https://tonalux.org/blog/yin-pitch-detection-algorithm-explained
- https://github.com/gptmadeit/helixtune/blob/HEAD/README.md

## 4. Loudness LUFS y limitador true-peak

**LUFS / BS.1770:** K-weighting por canal (shelf alto + paso alto),
media cuadrática en bloques de 400 ms con salto de 100 ms, suma ponderada
por canal, gate absoluto (−70 LUFS) y gate relativo (−10 LU). Ventanas:
momentary 400 ms, short-term 3 s, integrated con gating, LRA por
percentiles (EBU Tech 3342). Los coeficientes publicados son para 48 kHz;
a otros sample rates hay que recalcular los filtros.

**True peak:** la onda reconstruida entre muestras puede superar 0 dBFS
aunque ningún sample lo haga; BS.1770 lo estima con **oversampling 4×**
polifásico. El medidor muestra dBTP, nunca bajo el pico de sample.

**Limitador true-peak:** detector con oversampling 4× enlazado entre
canales, ganancia objetivo por muestra, **lookahead** de 1–5 ms con
mínimo deslizante y rampa de ataque finita que termina antes del pico
(un suavizado exponencial simple deja overshoot), release exponencial o
dependiente del programa, techo típico −1 dBTP para streaming. La
latencia total se reporta para PDC.

JUCE: `dsp::Oversampling` (2×–16× con compensación de latencia),
`dsp::IIR::Filter` para K-weighting; `dsp::Limiter` no es true-peak
completo, conviene detector y envolvente propios. **libebur128** (C, MIT)
mide integrated, LRA y true peak sin reinventar el estándar.

**Dificultad:** medidor LUFS media (baja-media con libebur128); limitador
true-peak transparente media-alta.

Fuentes:
- https://www.audiosignalnotes.com/articles/lufs-true-peak-calculator
- https://docs.juce.com/master/classjuce_1_1dsp_1_1Oversampling.html
- https://github.com/exargon/libebur128
- https://infinitedevices.org/blog/zero-overshoot-true-peak-limiter-lookahead-dsp.html

## 5. Sidechain

Un sidechain es una entrada de control: la señal "key" alimenta el
detector (compresor, gate, ducker, filtro) sin sonar. Modelo por insert:
fuente (pista/bus/retorno/entrada), punto de toma (pre-FX, post-FX/pre-fader
—el defecto más útil—, post-fader), ganancia y filtro del key, escucha del
key, y detector interno si no hay fuente.

En el grafo es una dependencia real: la fuente se procesa antes que el
destino aunque no haya ruta audible. Afecta orden topológico, multicore,
detección de ciclos (A→B y B→A exige prohibir o retardo explícito) y,
sobre todo, **PDC local del key**: ruta principal y key deben llegar
alineados al detector, no solo al master; es el fallo histórico de muchos
DAW.

En VST3 el plugin declara un bus de entrada auxiliar; en JUCE,
`BusesProperties().withInput(...)` adicional desactivado por defecto,
validación en `isBusesLayoutSupported()` y acceso con
`getBusBuffer(buffer, true, 1)`. El host negocia el layout, entrega
principal y key alineados en el mismo bloque y, sin key, entrega silencio.
Los plugins internos de Jzare deberían usar la misma abstracción.

**Dificultad:** básico interno media; correcto con PDC local, ciclos,
multicore y VST3 alta (depende del grafo de la sección 1).

Fuentes:
- https://mediacoding.dev/library/add-sidechain-input-to-a-compressor
- https://andrewh.github.io/JUCE/tutorials/08-plugin-basics.html
- https://ableton.onefootstep.us/fundamentals/routing-resampling.html


## 6. Generadores y transformaciones MIDI

Live 12 separa efectos MIDI en tiempo real de herramientas que escriben o
reescriben notas en el clip. Los generadores trabajan sobre selección/loop
y tonalidad/escala; las transformaciones actúan sobre notas seleccionadas y
el resultado queda como MIDI normal, editable y deshacible.

MVP con modelo propio `Note {startPPQ, lengthPPQ, pitch, velocity,
probability, muted}` (no depender de `MidiBuffer` para editar):

- **Rhythm:** pasos por compás, densidad, acentos, semilla reproducible.
- **Seed/melodía:** paseo aleatorio ponderado en escala, rango, duración y
  silencios; grados estables en tiempos fuertes.
- **Stacks/acordes:** progresión por grados, voicing, inversión, spread y
  voice-leading de movimiento mínimo.
- **Euclidiano:** repartir k golpes en n pasos (Bjorklund o
  `(i*k)%n<k`) más rotación.
- **Strum:** agrupar notas casi simultáneas, ordenar por altura/dirección
  y desplazar progresivamente, con rampa de velocidad opcional.
- **Humanize:** desplazamiento gaussiano truncado en tiempo/velocidad/
  duración con semilla.
- **Probability:** 0..1 por nota, decisión por vuelta con RNG sembrado por
  clip+nota+iteración (estable al hacer seek).
- Preview en copia y aplicación como transacción de undo.

JUCE: `MidiMessage`, `MidiBuffer` al reproducir, `MidiFile`,
`juce::Random`, `ValueTree` + `UndoManager`. **Dificultad baja-media**;
de lo más rentable para 0.8.0.

Fuentes:
- https://wearethemusicmakers.co/learn/midi-generators-in-your-daw
- https://www.attackmagazine.com/technique/tutorials/getting-started-with-ableton-lives-generative-midi-tools/
- https://docs.juce.com/master/classjuce_1_1MidiBuffer.html

## 7. Groove, swing y extracción

Un groove es una plantilla reutilizable de desviaciones temporales y
acentos respecto a una rejilla. El pool ajusta cuantización previa,
cantidad de timing, aleatoriedad y velocidad; "commit" escribe el
resultado en notas o marcadores de warp.

Algoritmo: longitud de patrón (1–2 compases) y base 1/8 o 1/16. En MIDI,
cada nota al slot más cercano guardando `offset` y velocidad normalizada.
En audio, onsets por flujo espectral e intensidad por energía tras el
onset. Varios eventos por slot: mediana. Aplicar: cuantizar con fuerza q y
luego `inicio += offsetSlot * timingAmount`; velocidad interpolada.
Swing = retrasar subdivisiones impares según porcentaje. Aplicar groove a
audio exige warp; al principio, extraer plantilla o cortar por transitorios.

JUCE: `dsp::FFT`, `dsp::WindowingFunction`, `AudioFormatReader`.
**Dificultad:** media en MIDI, alta con warp de audio.

Fuentes:
- https://www.ableton.com/en/manual/using-grooves/
- https://pulsia.studio/en/blog/swing-shuffle-ableton-live/

## 8. Freeze y flatten

Freeze renderiza la pista a archivos de audio y los reproduce desactivando
instrumentos/efectos; unfreeze vuelve al estado editable. Flatten sustituye
definitivamente clips y dispositivos por el audio.

Algoritmo: clonar estado (clips, plugins, parámetros, automatización,
routing, tempo), render offline en hilo de fondo por bloques grandes con
`setNonRealtime(true)`, compensación de latencia y cola de reverb/delay
hasta umbral o máximo. Guardar WAV float/24-bit con metadatos (sample
rate, inicio, longitud, hash de dependencias, versión del motor).
**Invalidación por hash** de notas, estado de plugins, automatización,
tempo, sample rate, sidechains y orden de cadena: si cambia, "freeze
obsoleto". Sidechain externo: renderizar dependencias o prohibir con
aviso; hardware externo implica tiempo real.

JUCE: `AudioProcessorGraph`, `setNonRealtime/isNonRealtime`,
`getLatencySamples`, `getTailLengthSeconds`, `WavAudioFormat`,
`AudioFormatWriter`, `Thread` propio, `AudioThumbnail`.
**Dificultad media-alta**; muy valioso si el render offline ya existe.

Fuentes:
- https://www.ableton.com/en/manual/computer-audio-resources-and-strategies/
- https://www.audeobox.com/learn/ableton/how-to-freeze-and-flatten-tracks/
- https://forum.juce.com/t/offline-rendering/8023

## 9. Lanzamiento de clips, cuantización y follow actions

Session View usa cuantización global o por clip, modos
Trigger/Gate/Toggle/Repeat, legato y follow actions temporizadas con dos
acciones y probabilidades.

Algoritmo: scheduler central en el hilo de audio con posición en samples
y PPQ. Al pulsar se encola `pendingLaunch` y se calcula el siguiente
límite `ceil(ppq / quantize) * quantize`. Una pista, un clip activo; el
anterior se detiene en el mismo límite con micro-fade y note-offs. Legato:
el nuevo clip entra en la posición equivalente del anterior módulo su
longitud. Follow action: temporizador en beats, elección A/B por
probabilidad y encolado de Next/Previous/Any/Play Again/Stop respetando
cuantización. Escenas: todas las pistas al mismo límite. La UI solo envía
comandos por cola lock-free; nunca decide tiempos desde el message thread.

JUCE: motor propio, `MidiBuffer` con offsets de sample, `AbstractFifo`.
**Dificultad media** con transporte PPQ sample-accurate; alta si el
transporte depende de timers de UI. Infraestructura clave: hacerla bien
una vez.

Fuentes:
- https://www.ableton.com/en/live-manual/12/launching-clips/
- https://www.soundonsound.com/techniques/creative-clip-launching-ableton-live?amp

## 10. Automatización y modulación

Envolventes por breakpoints en línea de tiempo o dentro de clips,
segmentos rectos/curvos, dibujo por pasos o libre, formas insertables
(seno, triángulo, sierra, cuadrada, rampas) y simplificación de puntos.
La modulación añade LFO, envelope follower y macros.

Algoritmo: `AutomationLane {targetId, points[]}` ordenada por PPQ, punto
con valor normalizado y tensión del segmento siguiente; evaluación por
búsqueda binaria y curva `pow(t, exp(tension))`, smoothstep o Bézier.
Aplicar en sub-bloques (32/64 samples) con suavizado one-pole anti-zipper.
Matriz de modulación `valor = base + Σ fuente * profundidad` con clamp.
LFO libre en Hz o bloqueado a PPQ; envelope follower peak/RMS con
ataque/release; macros 0..1 a varios destinos con rango, curva e inversión.
Distinguir automatización de arreglo, de clip y modulación en vivo, con
prioridad y override temporal al tocar un control.

JUCE: `AudioProcessorParameter`, `NormalisableRange`, `SmoothedValue`,
`dsp::Oscillator` como base de LFO, `ValueTree`/`UndoManager`. Evaluar LFO
una vez por bloque grande produce aliasing de control: sub-bloques fijos.
**Dificultad media** (la UI y los targets estables cuestan más que la curva).

Fuentes:
- https://www.ableton.com/en/live-manual/12/automation/
- https://www.ableton.com/en/manual/automation-and-editing-envelopes/

## 11. Comping y take lanes

Cakewalk usa take lanes bajo la pista padre: swipe sobre una toma aísla
esos tramos y silencia solapados, con crossfades automáticos y flatten.
Logic usa take folders con lane superior de comp.

Modelo recomendado: sin copiar audio; `TakeLane {clips}` y
`CompSegment {start, end, takeId, sourceOffset}` como mapa de intervalos
sin solapes. Swipe parte segmentos en los límites del gesto, sustituye el
intervalo y fusiona adyacentes de la misma toma. Solo suena el comp, con
crossfade equal-power de 5–20 ms ajustable. Grabación en loop: cada pasada
crea lane y pasa a ser el comp. Flatten crea clips sobre las fuentes o
renderiza WAV. En MIDI, mismo modelo sin crossfade, cortando note-offs en
los límites.

JUCE: `AudioThumbnail`/`AudioThumbnailCache`, `ValueTree` + `UndoManager`.
**Dificultad media** (modelo sencillo; la UI de swipe es el trabajo).

Fuentes:
- http://legacy.cakewalk.com/Documentation?product=SONAR&language=3&help=Arranging.42.html
- https://support.apple.com/en-sg/guide/logicpro/lgcp317d758e/10.7/mac/11.0

## 12. Audio a MIDI y detección de tempo

**Audio a MIDI:** (1) monofónico DSP: YIN/pYIN por frames + onsets +
segmentación; viable para voz, bajo y melodías. (2) Batería: onsets por
bandas y clasificación heurística kick/snare/hat. (3) Polifónico con ML:
modelo abierto tipo Basic Pitch ejecutado local con ONNX Runtime en C++
(mono remuestreado, salida notas y pitch bends; revisar licencia, tamaño).
Entrenar modelo propio: no viable para un solo desarrollador.

**Tempo:** STFT (FFT 2048, hop 512), envolvente de onsets por flujo
espectral, autocorrelación (acelerable con FFT), prior log-normal centrado
~120 BPM para resolver octavas (60/120/240) con botones ×2/÷2, y
programación dinámica tipo Ellis para posiciones de beat. Tempo variable:
tempograma en ventanas deslizantes.

JUCE: `dsp::FFT`, `dsp::WindowingFunction`, interpoladores de remuestreo;
ONNX Runtime como dependencia externa, siempre en hilo de fondo.
**Dificultad:** audio-a-MIDI mono/batería media, polifónico media-alta;
tempo global media-baja, beat tracking robusto alta.

Fuentes:
- https://huggingface.co/spotify/basic-pitch/blob/main/README.md
- https://github.com/sevagh/basicpitch.cpp
- https://deepwiki.com/librosa/librosa/5.2-onset-detection

## 13. Chord track, arranger, marcadores y letra

Pistas globales tipo Cubase/Studio One: la chord track guarda eventos de
acorde/escala que transforman notas; la arranger define secciones
(intro, verso, coro) que se mueven como bloques o se encadenan en otro
orden y luego se aplanan.

Datos en `ValueTree`: `ChordEvent {ppq, root, quality, extensions, bass}`,
`Section {start, end, name, color}`, `Marker {ppq, text}`,
`Lyric {ppq, text, duration}`. Chord follow MIDI: cuantizar cada nota a
la nota de acorde/escala más cercana (modos solo acordes, escala, bajo
sigue fundamental), preservando ritmo y velocidad. Detección de acordes
opcional: cromagrama de 12 clases desde STFT/CQT, plantillas mayor/menor/7ª
por similitud coseno y suavizado temporal/HMM ligero. Arranger en dos
modos: edición ripple (mover/copiar/borrar sección desplaza clips,
automatización, marcadores y tempo de todas las pistas) y cadena de
reproducción (el scheduler salta entre secciones sin mover datos; flatten
materializa el orden). Marcadores/letra: navegación, importar/exportar y
resaltado karaoke por PPQ.

JUCE: `ValueTree`, `UndoManager`, `dsp::FFT` para cromagrama.
**Dificultad:** marcadores/letra baja; chord track manual media-baja;
arranger ripple media; detección de acordes media.

Fuentes:
- https://archive.steinberg.help/cubase_pro/v12/en/
- https://www.soundonsound.com/node/4923606
- https://aiunderstanding.org/ur/learn/audio-chord-recognition


## 14. Separación de stems

Proceso offline: trocear en segmentos solapados, el modelo estima
voces/batería/bajo/otros, reconstrucción overlap-add y pistas nuevas. No
es tiempo real.

- **HTDemucs:** mejor calidad abierta. Export ONNX de un modelo ~316 MB,
  entrada estéreo ~7,8 s, 4 stems; RTF ~0,20 en CPU potente, RAM alta
  (1,1 GB a varios GB en fp32). La variante fine-tuned (4 modelos,
  ~1,26 GB) no es para 0.8.
- **Spleeter 4 stems:** U-Net sobre espectrograma con máscaras ratio +
  Wiener; exports ONNX fp16 ~20 MB por stem, rápido, calidad inferior.
  Modo "rápido/ligero" para PC modestos.
- **Licencias:** código y pesos de Demucs y Spleeter MIT según sus autores
  (documentar atribución); ONNX Runtime MIT. Evitar pesos comunitarios sin
  licencia clara.

Implementación: descargar el modelo bajo demanda (no empaquetar 316 MB),
verificar SHA-256, hilo de trabajo con progreso/cancelación,
`Ort::Env/Session/SessionOptions` (CPU por defecto, DirectML en Windows si
está disponible), pre/post con `AudioFormatManager` y resampleo a 44,1 kHz
si el modelo lo exige. Stems como WAV en la carpeta del proyecto.

**Dificultad media** (2–4 semanas con modelo ONNX ya exportado); riesgo:
memoria y segmentación sin clics.

Fuentes:
- https://huggingface.co/adowu/htdemucs-onnx
- https://huggingface.co/Best-Practice/spleeter-4stems-onnx
- https://github.com/marvinbaudach/reprise/blob/HEAD/docs/research/stem-separation-runtime.md

## 15. MPE

Cada nota en su propio canal miembro; pitch bend, presión (Z) y CC74/timbre
(Y) por nota. Zona inferior: master canal 1, miembros desde 2; superior:
master 16, miembros descendiendo desde 15. Bend por nota ±48 semitonos,
master ±2; configuración con RPN 6 (MCM) y rango con RPN 0.

JUCE lo da casi hecho: `MPEZoneLayout::setLowerZone(15, 48, 2)`,
`MPEMessages::setLowerZone(...)`, `MPEInstrument` + Listener
(`noteAdded`, `notePitchbendChanged`, `notePressureChanged`,
`noteTimbreChanged`), `MPENote::getFrequencyInHertz()` con bend aplicado,
`MPESynthesiser`/`MPESynthesiserVoice`, `enableLegacyMode()` para MIDI
normal. En el DAW: guardar eventos con canal en el clip, grabar
bend/presión/CC74 por nota, reenviar canales tal cual a VST3 y enviar el
MCM al inicio en pistas MPE; curvas por nota en el piano roll.

**Dificultad baja-media** (días entrada/síntesis; 1–2 semanas con
grabación/edición por nota).

Fuentes:
- https://docs.juce.com/develop/classjuce_1_1MPEInstrument.html
- https://andrewh.github.io/JUCE/tutorials/07-midi-and-mpe.html

## 16. Superficies de control y sincronía tipo Link

**MCU (Mackie Control Universal)** y HUI: MIDI bidireccional, bancos de 8
faders motorizados (pitch bend de 14 bits), V-Pots (CC relativos), botones
como notas, LCD por SysEx, medidores por channel pressure, transporte y
banking. JUCE no trae MCU: se implementa sobre `MidiInput`/`MidiOutput`/
`MidiMessage` con tabla de mapeo y capa abstracta `ControlSurface`
(fader/pan/mute/solo/select/transport) para añadir MIDI Learn genérico.
Feedback con throttling (medidores 20–30 Hz) fuera del hilo de audio.

**Link:** sincroniza tempo, beat y fase (y start/stop opcional) entre apps
en red local; cualquiera cambia el tempo y los demás siguen; el quantum
define la unidad alineada. Librería header-only C++ con Asio.
**Licencia dual GPLv2+ / propietaria:** si Jzare se distribuye cerrado hay
que pedir licencia propietaria; si es GPL, se usa bajo GPL. Integración:
capturar estado en el callback de audio, mapear tiempo de sistema ↔ beat,
compensar latencia de salida y no secuestrar el tempo al unirse.

**Dificultad:** MCU básico media (1–2 semanas); Link media técnica, la
licencia puede ser el bloqueo.

Fuentes:
- https://docs.rs/crate/ableton-link/0.1.0/source/ableton/link/README.md
- https://en.wikipedia.org/wiki/Human_User_Interface_Protocol

## 17. Formato de proyecto, autosave y recuperación

Patrón tipo REAPER: proyecto = carpeta con documento legible/versionado +
audio inmutable referenciado (trim = offset/longitud en el clip, nunca se
modifica el archivo). Diseño para Jzare:

- `project.json` o XML de `ValueTree` con `formatVersion` y migraciones
  paso a paso; IDs estables nunca reutilizados; clips en muestras `int64`,
  referencia por nombre + hash.
- Estado de plugin: blob de `getStateInformation()` en base64 o archivo
  por plugin.
- **Escritura atómica:** temporal + flush + renombrar
  (`juce::TemporaryFile` ayuda); un corte deja la versión vieja o la nueva.
- **Autosave:** cada X minutos o N ediciones a `autosave/` con timestamp,
  rotando las últimas K copias, sin sobrescribir el guardado manual.
- **Journal** append-only de comandos desde el último guardado; marca de
  "sesión no cerrada limpiamente" para ofrecer recuperación al arrancar.
- Bloqueo de un solo escritor, verificación de hashes, blobs de audio
  content-addressed (SHA-256) para deduplicar y sincronizar.

**Dificultad media**, infraestructura que conviene antes de crecer; de lo
más rentable para 0.8.

Fuentes:
- https://github.com/signalsandsorcery/tapestry-session-model
- https://sabespro.com/blog/reaper-rpp-bak-autosave-recovery

## 18. Sandboxing de plugins

Bitwig/REAPER aíslan por niveles: en proceso; un host externo para todos;
por plugin; por instancia. Si un plugin cae, se marca offline con recarga
y el resto sigue sonando.

JUCE carga VST3 **en tu proceso** (`AudioPluginFormatManager::
createPluginInstance()`) y no ofrece hosting out-of-process. Construirlo:
ejecutable helper propio, control por `ChildProcessCoordinator`/
`InterprocessConnection` (no aptos para audio RT) y audio/MIDI por memoria
compartida (`MemoryMappedFile` + ring buffers lock-free con eventos de
Windows), con un bloque de latencia extra. Lo más duro: editor HWND de otro
proceso reparentado, parámetros/automatización, estado, playhead, PDC y
recuperación tras crash.

Estrategia solo dev: en 0.8, **escaneo de plugins en proceso hijo
desechable** (un plugin malo no tumba el DAW al escanear) + watchdog y
guardado frecuente. Sandbox de audio completo: meses; aplazar.

**Dificultad muy alta.**

Fuentes:
- https://sabespro.com/blog/bitwig-studio-crash-recovery-sandboxing
- https://docs.juce.com/master/classjuce_1_1AudioPluginFormatManager.html

## 19. Edición sample-accurate y edición espectral

**Sample-accurate:** modelo todo en muestras `int64` (posición, offset,
longitud, fades, automatización con timestamp en muestras), zoom hasta
muestras individuales, snap a cruces por cero opcional, fades anti-clic y
render offline que respeta esos límites. JUCE: `AudioSampleBuffer`,
`AudioThumbnail` para vistas generales + dibujo directo al hacer zoom,
`AudioFormatReader::read()` por rangos.

**Espectral (tipo RX):** STFT Hann con hop = FFT/4, espectrograma
tiempo×frecuencia (color = magnitud), selección rectangular/lazo/pincel
sobre bins y operaciones de atenuar, reemplazar/interpolar desde el
entorno o filtrar la selección. FFT grande = detalle frecuencial (1024–2048
para clics, 4096–8192 para tonos). Reconstrucción overlap-add. Procesar
offline sobre copia y crear clip nuevo (no destructivo). Empezar por vista
espectrograma + selección + ganancia espectral; la reparación por
interpolación viene después.

JUCE: `dsp::FFT` + `dsp::WindowingFunction<float>`.
**Dificultad:** sample-accurate baja-media si el modelo ya es en muestras;
espectral básico media (2–3 semanas); reparación tipo RX alta.

Fuentes:
- https://audiodev.blog/fft-processing/
- https://soundforgepro.com/izotope-rx-spectral-repair/

## 20. Pista de vídeo

`juce::VideoComponent` envuelve el reproductor del SO: códecs limitados
(H.264 problemático en Windows sin códecs de terceros), no se dibuja
encima, no se intercepta audio ni frames y su reloj es independiente
(sincronía aproximada, nunca sample-accurate).

Los DAW JUCE separan vídeo y audio al importar: el audio va a una pista
normal y el vídeo se convierte con FFmpeg a Motion JPEG indexado, con hilo
que precarga frames; manda el playhead del DAW. Alternativa: enlazar
libavformat/libavcodec/libswscale y decodificar a `juce::Image`
sincronizando contra la posición en muestras. Licencia FFmpeg: LGPL 2.1 o
GPL según opciones; ejecutar `ffmpeg.exe` como proceso externo simplifica
licencia y empaquetado.

Alcance 0.8 realista: pista de vídeo de referencia (sin edición):
importar, extraer audio, miniaturas, ventana que sigue al transporte,
offset en frames, timecode quemado opcional. **Dificultad media-alta**
(sincronía y códecs, no la UI).

Fuentes:
- https://forum.juce.com/t/video-clip/60389
- https://github.com/cle3000/ffmpegvideocomponent-for-juce

## 21. Surround e inmersivo

Layouts por canales (5.1, 7.1, 7.1.4) frente a objetos con metadatos
X/Y/Z que un renderer reparte según la sala. Paneo con ley de potencia
constante (sin/cos); LFE solo graves con gestión aparte; downmix a estéreo
con coeficientes fijos.

JUCE: `AudioChannelSet::create5point1()`, `create7point1()`,
`create7point1point2()`, `getWaveChannelMask()` para WAV multicanal,
negociación de buses VST3. El motor debe generalizar de estéreo a N
canales por pista/bus, medidores multicanal y paneador surround.

**Atmos:** renderer y marca de Dolby; los DAW lo integran licenciado o
delegan en la app Dolby Atmos Renderer exportando ADM BWF. Sin licencia no
se puede prometer "Dolby Atmos". Sí cabe "inmersivo propio": beds
5.1/7.1.4, objetos internos con paneo 3D, binaural con HRTF genérica y
export multicanal/ADM BWF básico sin la marca.

**Dificultad:** 5.1/7.1 media-alta (toca todo el motor); objetos+binaural
alta; Atmos certificado bloqueado por licencia.

Fuentes:
- https://professional.dolby.com/Dolby-Atmos-for-content-creators/
- https://professional.dolby.com/gaming/gaming-getting-started/dolby-atmos-documentation/

## 22. Mastering/mezcla asistida por IA sin nube

Viable como análisis + reglas DSP, sin red neuronal:

1. **Análisis:** espectro medio en bandas de tercio de octava (FFT 8192,
   ignorando silencios), LUFS integrado BS.1770/EBU R128, true peak 4×,
   crest factor/PLR, correlación estéreo y energía lateral bajo ~120 Hz.
2. **Objetivo:** curva de género o pista de referencia; la diferencia
   espectral se convierte en EQ correctiva suave con límites (cortes
   máx. ~3,5 dB, realces ~2,5 dB, no realzar donde no hay contenido).
3. **Cadena:** HPF → EQ por mínimos cuadrados a filtros minimum-phase →
   compresión bus/multibanda suave (1,5–3 dB GR) → ancho estéreo/mono en
   graves → limitador true-peak a −1 dBTP y ganancia a objetivo
   (streaming ≈ −14 LUFS; club/DJ configurable).
4. **Mezcla asistida:** sugerencias por pista (HPF según contenido,
   balance de ganancia, enmascaramiento entre pistas por bandas), siempre
   como propuesta editable.

JUCE: `dsp::FFT`, `dsp::IIR::Filter`/`StateVariableTPTFilter`,
`dsp::Compressor`, `dsp::Oversampling`; LUFS propio o libebur128. Offline
en segundos por canción. **Dificultad media** (2–4 semanas v1 honesta con
A/B igualado en loudness); el riesgo es de gusto, no técnico.

Fuentes:
- https://www.freeaimastering.com/how-ai-mastering-works
- https://www.muzeme.io/learn/mastering/ai-mastering-explained

## 23. Colaboración y sincronización teléfono/web/PC

Por capas, de menor a mayor:

1. **Sync de proyecto (0.8 realista):** local-first; carpeta con documento
   + blobs de audio inmutables por hash SHA-256. Subir solo blobs nuevos
   (deduplicación) + nueva versión del documento; manifiesto con historial
   tipo commits. Conflicto = dos versiones divergentes: conservar ambas
   como ramas/copias y dejar elegir, nunca sobrescribir en silencio.
2. **Edición concurrente asíncrona:** operaciones con ID único, autor y
   versión base en log append-only, aplicación idempotente, borrados como
   tombstones; el servidor ordena y guarda, los clientes hacen rebase.
3. **Tiempo real multiusuario:** CRDT (Automerge/Yjs, como los DAW web
   abiertos) como documento verdad, undo por usuario y reconciliación
   determinista de invariantes; presencia por WebSocket efímera.

Para el ecosistema Jzare: definir primero formato de proyecto y de comandos
común (sección 17) compartido por teléfono/web/PC; audio pesado como
blobs, documento ligero. Los plugins de terceros no existen en
teléfono/web: guardar su estado y renderizar freeze/stems para que suene
igual en todas partes.

**Dificultad:** sync con versiones media-alta; CRDT en tiempo real muy
alta. En 0.8, solo diseño de formato + backup/sync simple.

Fuentes:
- https://www.sourdaw.studio/learn/reference/architecture/crdt-collaboration
- https://deepwiki.com/andremichelle/openDAW/6-collaboration-and-cloud

---

## Funciones adicionales para 0.8.0, priorizadas (valor/esfuerzo, solo dev)

Más allá del alcance de la 0.7.0, en orden recomendado:

| # | Función | Por qué | JUCE / técnica | Dificultad |
|---|---------|---------|----------------|------------|
| 1 | Formato de proyecto versionado + autosave/journal/recuperación | Protege todo lo demás; base del sync | `ValueTree`, `TemporaryFile`, hashes SHA-256 | Media |
| 2 | Grafo inmutable + PDC completo + sidechain como dependencia | Base de warp, freeze, autotune y multicore | Grafo propio, `getLatencySamples`, `AbstractFifo`, `dsp::DelayLine` | Alta |
| 3 | Generadores/transformaciones MIDI + probability | Muy visible, acotado, sin DSP | Modelo de notas propio, `ValueTree`, `UndoManager` | Baja-media |
| 4 | Marcadores, letra, chord track manual + follow MIDI, arranger | Composición rápida | `ValueTree`, cromagrama con `dsp::FFT` | Baja-media |
| 5 | Medidores LUFS/true-peak + limitador true-peak | Profesional y medible | libebur128 (MIT), `dsp::Oversampling` | Media |
| 6 | MPE entrada/grabación/edición por nota | JUCE lo da casi hecho | `MPEInstrument`, `MPESynthesiser` | Baja-media |
| 7 | Scheduler de clips con cuantización + follow actions | Corazón del modo Ableton | PPQ sample-accurate, colas lock-free | Media |
| 8 | Automatización con curvas + modulación (LFO, follower, macros) | Esperado en todo DAW | `SmoothedValue`, sub-bloques | Media |
| 9 | Comping / take lanes con swipe | Grabación vocal seria | Mapa de intervalos, `AudioThumbnail` | Media |
| 10 | Warp offline con caché (Repitch, slicing, Signalsmith) | Loops y tempo sin artefactos | Signalsmith Stretch (MIT), caché por hash | Media |
| 11 | Freeze/flatten reutilizando render offline | CPU y portabilidad entre dispositivos | `setNonRealtime`, `WavAudioFormat` | Media-alta |
| 12 | Groove pool MIDI + extracción (MIDI y audio→plantilla) | Swing con identidad | Flujo espectral con `dsp::FFT` | Media |
| 13 | Detección de tempo global + candidatos ×2/÷2 | Importar loops alineados | Autocorrelación de envolvente de onsets | Media-baja |
| 14 | Stems HTDemucs ONNX offline (descarga opcional) | Gran valor visible, acotado | ONNX Runtime (MIT), hilo de trabajo | Media |
| 15 | Mastering asistido offline con referencia | DSP conocido, sin nube | `dsp::FFT`, filtros, limitador propio | Media |
| 16 | Espectrograma + atenuación espectral | Reutiliza FFT del mastering | `dsp::FFT`, overlap-add | Media |
| 17 | Audio a MIDI monofónico y de batería | Voz/bajo a notas | YIN + onsets | Media |
| 18 | Autotune en vivo YIN + PSOLA | Plugin interno estrella | DSP propio, latencia declarada | Alta |
| 19 | MCU básico + MIDI Learn genérico | Hardware real de usuarios | `MidiInput`/`MidiOutput` | Media |
| 20 | Escaneo de plugins en proceso hijo desechable | Estabilidad sin sandbox completo | `ChildProcessCoordinator` | Media |
| 21 | Vídeo de referencia vía FFmpeg externo | Scoring, si hay demanda | Proceso externo, frames indexados | Media-alta |
| 22 | Multicore por ramas del grafo | Proyectos grandes | Pool RT propio, MMCSS | Alta |

### Aplazar más allá de 0.8.0

- Editor vocal offline tipo piano-roll de pitch (tras warp y caché).
- Audio a MIDI polifónico (solo reutilizando modelo abierto con licencia
  revisada, p. ej. Basic Pitch + ONNX).
- Sandbox de audio completo por plugin/instancia (meses).
- Surround 5.1/7.1.4 y objetos/binaural propios; Atmos certificado
  bloqueado por licencia Dolby.
- Colaboración en tiempo real CRDT; en 0.8 solo formato + sync simple.
- Link si Jzare se distribuye cerrado (licencia GPLv2+/propietaria).
- Reparación espectral tipo RX completa.

### Licencias a verificar antes de publicar

Link (GPLv2+/propietaria), Rubber Band (GPL/comercial; preferir Signalsmith
MIT), SoundTouch (LGPL), FFmpeg (LGPL/GPL según build), Dolby (marca y
renderer), atribuciones MIT de Demucs/Spleeter/ONNX Runtime/libebur128/
Signalsmith Stretch.
