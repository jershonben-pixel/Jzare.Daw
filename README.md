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

Versión 0.7.0. Novedades de esta versión:

- Iconos vectoriales dibujados en toda la interfaz: ya no aparecen
  signos de interrogación por glifos ausentes. Los botones son
  símbolos puros (con su significado en el tooltip), excepto los
  menús Archivo, Insertar y Opciones, que conservan texto.
  Transporte estilo referencia: triángulo de reproducir, cuadrado
  de parar y círculo rojo de grabar.
- Distribución principal ordenada tipo Cakewalk en todos los modos:
  menú arriba, transporte, inspector a la izquierda, cabeceras de
  pista con botones funcionales (M, S, armar, monitor, fase y
  grupo) junto a la línea de tiempo, carpeta a la derecha y
  consola/automatización abajo. El modo Sesión conserva su
  cuadrícula con lanzador de escenas y canales verticales con
  paneo y envíos A/B; el modo Patrones conserva su rack de pasos,
  playlist y mezclador con ranuras de inserción 1-4. Todo con los
  colores y la identidad Jzare.
- Grabación de audio real: se abren las entradas, las pistas
  armadas capturan en clips (hasta 2 minutos por pista) con cuenta
  de entrada, monitoreo de baja latencia, onda real del clip en
  el arreglo y reproducción del clip en el proyecto. Los clips se
  guardan como WAV junto al proyecto y se recuperan al abrir.
- Suite nativa de efectos incluida al instalar (sin binarios de
  terceros), 4 ranuras por pista con editor propio, procesando en
  vivo y en la exportación: Afinador Jzare (corrección a escala
  para notas y desplazamiento de tono del clip), compresor
  óptico, compresor digital, EQ, delay sincronizado, reverb,
  chorus, saturación, limitador, puerta de ruido y filtro.
- Envíos y retornos tipo Ableton: cada pista envía a los canales
  de retorno A Reverb y B Delay (pre/post fader), con nivel y
  paneo propios en la franja de retornos del mezclador.
- Importar audio WAV/MP3/FLAC a la pista seleccionada (botón,
  Archivo o Insertar) y exportar mezcla/stems WAV. Botón para
  mostrar u ocultar las ondas de audio de los clips.
- Temas decorados en detalle: Bosque con troncos, hojas y
  luciérnagas; Océano con olas, burbujas, peces, una ballena y
  algas; Estudio realista como un cuarto de estudio con paneles,
  ventana con cortinas, monitores y una consola analógica con
  perillas, faders y tornillos que al hacer clic abre la ventana
  de mezcla (en la segunda pantalla si se detecta una; se puede
  ajustar, achicar y cerrar). Atardecer, Neón, Dorado,
  Minimalista, Turquesa y Negro arena también tienen su detalle.
  La ventana del mezclador sigue el tema actual y lleva el
  crédito "principito" en el pie.
- Adaptable a PC de escritorio y laptop: ventana redimensionable
  con límites, barras de desplazamiento donde el contenido no
  cabe y paneles que se estrechan sin esconder controles.

Pendiente conocido: la grabación MIDI de teclado externo todavía
no captura notas (la de audio sí), el plugin VST3 sigue siendo un
solo insert global además de la suite nativa, la automatización
todavía no se aplica al audio y el clip grabado se repite en
bucle sobre el patrón de 16 pasos en vez de vivir en una región
de arreglo con inicio/fin propios.

## Compilar

Requiere CMake y un compilador de C++ para Windows (Visual Studio).
JUCE se descarga automáticamente con CMake (FetchContent).

```text
cmake -B build
cmake --build build --config Release
```
