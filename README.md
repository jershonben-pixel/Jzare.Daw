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

Versión 1.0.0 (investigación en `docs/INVESTIGACION-1.0.md`:
edición de audio profunda, diseño sonoro y MIDI profundo, con
prioridad a la mejor calidad de audio posible).

- **Edición de audio:** cortar en cabezal con snap a paso por cero,
  recorte destructivo y no destructivo, ripple, nudge de clip y de
  notas, slip/slide/roll, duplicar bucle, cerrar huecos, sanar
  separaciones, playlists alternativas, crossfades con 5 curvas
  (igual potencia incluida), fades y micro-fades anti-click,
  ganancia de clip pre-insertos, normalizar por pico/RMS/LUFS y
  relativo entre pistas, DC offset, polaridad, modos de canal
  (mono/izq/der/swap/mid/side), transitorios a rejilla o a MIDI,
  strip silence con histéresis (con o sin ripple), rebanadas a
  sampler, marcadores warp desde transitorios con cuantización y
  groove a audio, elástico multitrack con fase bloqueada, comping
  swipe por pasos con aplanado, envolventes de clip
  (ganancia/panorama/tono/filtro), bounce-in-place con cola,
  reversa con cola, alineación de fase por correlación con
  sugerencia de polaridad, zoom a muestra con onda rectificada y
  escala log, lápiz de muestra, restauración de-click/de-crackle/
  de-hum 50-60 Hz/de-noise espectral con escucha del residuo,
  brocha y lazo espectral por bandas y alineación vocal por DTW.
- **Diseño sonoro:** sampler profundo (capas de velocidad con
  cruce, round robin, keyswitch, articulaciones, legato, bucle
  con fundido, modo granular), tabla de onda dibujable con morph,
  unison, FM/AM/anillo, moldeo, sub y ruido; síntesis sustractiva,
  aditiva, distorsión de fase, cuerda/placa/tubo físicos y batería
  sintetizada de 8 voces; 19 efectos creativos nuevos (nube
  granular, congelar espectral, vocoder, armonizador, formante,
  bitcrush, distorsión con curva, peine, vocal, phaser, flanger,
  coro conjunto, delays ping-pong/cinta/multitoma, reverbs
  shimmer/inversa/puerta, glitch), matriz de modulación (LFO
  dibujable, MSEG, pasos, S&H, follower, macros bipolares),
  presets con morph A/B, aleatorio con semilla y bloqueos,
  resample a sampler, capas enlazadas y sidechain creativa.
- **MIDI:** pinceles de acorde/escala/arpegio/strum/flam, líneas y
  curvas de notas, rampas y compresión de velocidad, carriles
  CC/bend/presión con formas, thinning y suavizado, dividir/unir
  notas, portapapeles con pegar fusionando/reemplazando/
  insertando, cuantizar con fuerza/swing/groove/finales,
  humanizar con semilla, legato y duración fija, transposición
  diatónica, inversión/retrogrado/espejo, detección de acorde,
  conducción de voces, escala plegada, pista fantasma, mapa de
  batería, carriles de probabilidad/ratchet/microtiming,
  expresión MPE por nota, articulaciones, editor lógico,
  partitura/tablatura en texto, alias enlazados y bucle MIDI.
  Atajos nuevos: Ctrl+E cortar, Ctrl+J unir, Q cuantizar,
  H humanizar, coma/punto nudge. Todo también en menús y en la
  paleta Ctrl+K (comandos 51-72).
- **Calidad de audio (prioridad):** procesamiento interno en
  float con margen (sin recorte entre etapas) y análisis
  LUFS/true-peak en doble precisión; exportación y sidecars WAV
  de 24 bits con dither TPDF al cuantizar; saturación
  sobremuestreada x2 con bloqueo de DC; distorsión con curva
  sobremuestreada; parámetros de efectos suavizados por bloque y
  coeficiente de filtro interpolado (sin zipper ni clicks);
  denormales expulsados en envolventes y filtro; limitador master
  true-peak con lookahead y techo -1 dBTP; micro-fades anti-click
  en bordes de clip y crossfades de igual potencia; gain staging
  y normalización relativa; alineación de fase por correlación.
  Límites honestos: el clip sigue siendo mono por pista (el modo
  de canal actúa sobre la salida estéreo), el sobremuestreo es x2
  con interpolación simple (no polifásico), la conversión de
  muestreo al importar usa la del lector de JUCE, y varias
  herramientas 1.0 se operan por paneles de acciones sobre el
  ciclo de 16 pasos (no hay selección libre con ratón ni carriles
  dibujables píxel a píxel todavía).
- Formato de proyecto v5 con migración desde versiones anteriores
  (valores neutros por defecto) y deshacer completo de las
  operaciones nuevas (sidecars únicos por derivado).

Base 0.9.1 (auditoría de grabación: clip ya no suena antes de su inicio ni deriva, punch en su sitio, entradas 1-8 reales, sidecars únicos atómicos guardados al terminar la toma, undo de tomas, monitoreo parado, aviso de clipping, compensación de latencia, MIDI con octava/duración/pedal/quantize correcto, retrospectiva con ventana y duración, hotplug MIDI, botones Grabar/Audio/MIDI sincronizados con modos separados, freeze real, sesión tras el limitador). Pendiente honesto: bucle de grabación por vueltas (hoy captura continua), estéreo In1/2 (grabación mono), editor de tono nota a nota, colaboración en tiempo real. Base 0.9.0: Novedades de esa versión (según la investigación
en `docs/INVESTIGACION-0.9.md`, todo lo implementable sin
excepción en esta etapa):

- Registro único de comandos (50 comandos) que alimenta la
  paleta buscable Ctrl+K, el menú contextual con clic derecho,
  los menús superiores, el editor de atajos personalizados y el
  tutorial. Panel Info inferior que describe el control bajo el
  ratón, tooltips en los controles y guía de estado vacío.
- Pantalla de inicio en la primera vez y desde Archivo:
  recientes con localización si se movieron, plantillas
  (Vacío, Voz y pista, Beat, Guitarra, Podcast), guardar
  plantilla propia, asistente de primera vez (idioma, modo,
  prueba de audio, detección MIDI, plantilla), consejo del día,
  novedades/changelog en la app y comprobación manual de
  actualizaciones (sin servidor configurado todavía: se avisa,
  no se finge).
- Indicador Guardado / Sin guardar con hora, historial de
  deshacer visible con acciones y hora, y UI de versiones:
  autoguardados rotados y archivos `_vNN` abiertos como copia
  sin sobrescribir el actual.
- Captura retrospectiva MIDI: el DAW escucha siempre las notas
  (anillo de 4096 eventos) y Ctrl+Shift+C recupera lo tocado sin
  grabar como notas en la pista, con longitud en compases.
- Bounce y consolidar pista a clip usando el mismo render
  offline que la exportación; punch in/out por pasos con
  recorte al finalizar, bucle de grabación como tomas para
  comping, overdub suma/reemplaza/capa e input quantize con
  microtiming residual guardado en la nota.
- MIDI FX por pista en vivo e imprimibles a clip: arpegio,
  acorde, strum y eco. Probabilidad, ratchet (1-8), condiciones
  por paso y por nota (1ST, A:B, PRE, NEI aproximado, FILL),
  euclidiano, polirritmia por longitud propia de patrón,
  swing y microtiming por pista, todo guardado en el proyecto
  (formato v4, compatible con v1-v3).
- Suite nativa ampliada: reverb de convolución con IR
  procedural propia (sala sintética con reflexiones tempranas,
  preparada fuera del callback, latencia declarada al PDC),
  de-esser, EQ dinámica, compresor multibanda de 3 bandas,
  transitorios (ataque/cola), mid/side con graves en mono y
  ampli/pantalla Jzare (previo, saturación asimétrica x2,
  pantalla). Cadena vocal y plantillas inteligentes de un toque.
- Referencia A/B igualada en LUFS aproximado (Ctrl+R): carga
  una canción, la iguala hacia -14 LUFS y alterna mezcla/
  referencia antes del master sin entrar en la exportación.
- Exportación por lote con presets LUFS (streaming -14,
  podcast -16, TV -23), dither TPDF y nombres con fecha.
  WAV; MP3 no se codifica sin codificador externo.
- Modo DJ: decks A/B con crossfader de igual potencia, cue PFL
  por pista, modo FILL y grabación de la sesión (master) a WAV.
- Confort de edición: clic derecho contextual, doble clic
  (renombrar; Shift+doble clic marcador), zoom con Ctrl+rueda
  y Z/Shift+Z, seguir cabezal (F), mini-mapa con marcadores,
  agregar pista rápido (Ctrl+T) y arrastrar y soltar audio,
  proyectos `.jzare` y SFZ sobre la ventana.
- Latencia visible en la barra de estado y panel de búfer
  rápido (64-1024) con ms estimados; autodetección MIDI con
  aviso al conectar/desconectar.
- Escala de interfaz 90-150%, texto grande, alto contraste
  blanco/turquesa, idioma ES/EN (inglés beta en paneles nuevos)
  y etiquetas de accesibilidad en transporte, pistas y
  diálogos para lector de pantalla; objetivos grandes y
  pulsación larga equivalente a clic derecho para táctil/lápiz.
- Navegador de sonidos con preescucha en bus propio (no entra
  en la mezcla), favoritos con estrellas, etiquetas y
  colecciones inteligentes por búsqueda; insertar a la pista
  desde el navegador. La preescucha en tempo/tonalidad del
  proyecto es parcial (reproducción a su muestreo original).
- CPU por pista medida en el render con atajo a congelar la
  pista que más consume. Layouts Grabar/Editar/Mezclar/Letras
  (Alt+1..4), paneles desacoplables (mezclador en segunda
  pantalla, letras, navegador) con rescate multimonitor.
- Metrónomo completo: sonidos click/madera/voz sintetizada
  1-2-3-4, cuenta de entrada 0/1/2 compases, paneo cue y
  solo al grabar; nunca entra en la mezcla exportada.
- Afinador YIN con nota, Hz y cents + tono de referencia;
  letras/teleprompter desde marcadores; 8 macros por pista
  (volumen y envíos); pads de actuación en escala; slicing
  por transitorios a pasos/teclas; multisample con zonas e
  importación SFZ básica (sample/lokey/pitch_keycenter);
  instrumentos por pista: clásico, wavetable, FM, cuerda
  pulsada tipo Karplus-Strong, caja de ritmos por pad con
  choke por paso y sampler/multisample por zona más cercana.
- Mapas de tempo, compás y tonalidad por paso aplicados en
  reproducción (las pistas que siguen la tonalidad se
  transponen). Setlist/modo directo con siguiente canción.
  Modo podcast: plantilla de voz, recorte de silencios largos,
  capítulos desde marcadores y lote -16 LUFS. Talkback con
  dim de la mezcla y niveles cue por pista. Insert de
  hardware/reamping con ping estimado por búfer.
- Tutorial interactivo "Tu primera canción en 5 pasos" con
  acciones reales y confirmación solo en acciones destructivas
  heredadas; foco/scroll consistentes con la barra de
  desplazamiento de laptop.

Parcial u honesto (no se finge): editor de tono por notas es
prototipo (análisis YIN a notas + warp/PSOLA del clip, no
edición nota a nota completa); colaboración en tiempo real no
incluida (sí comentarios anclados guardados en el proyecto y
detección de carpeta sincronizada OneDrive/Drive/Dropbox);
lector de pantalla completo no incluido (etiquetas y roles en
transporte/pistas/diálogos); cue PFL y talkback salen por la
salida principal si la interfaz no tiene salidas extra;
actualizaciones sin servidor (comprobación manual local);
separación de stems sigue fuera (modelo externo grande) y el
render sigue monohilo con foto inmutable.

## Compilar

Requiere CMake y un compilador de C++ para Windows (Visual Studio).
JUCE se descarga automáticamente con CMake (FetchContent).

```text
cmake -B build
cmake --build build --config Release
```
