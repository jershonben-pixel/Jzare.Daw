# Investigación para Jzare DAW 1.0

Diseño de audio, ajuste y manipulación de audio, y edición MIDI profunda:
cómo lo resuelve un DAW profesional genérico y cómo implementarlo en Jzare
(C++/JUCE 8, app de un solo archivo, Windows), con algoritmos propios o de
licencia permisiva (MIT/BSD), identidad visual Jzare y texto en español.

## Punto de partida (0.9.1)

Ya existe y no se repite salvo para profundizar: estiramiento básico
(repitch/WSOLA/corte), comping por menú, corrección de tono YIN/PSOLA,
audio a MIDI, espectrograma con atenuación, sonoridad LUFS/true-peak,
congelado/aplanado, bounce/consolidar, extracción de groove, sampler y
multimuestra básicos, wavetable/FM/cuerda básicos, caja de ritmos,
convolución con impulso procedural, de-esser/EQ dinámica/multibanda,
efectos MIDI, probabilidad/ratchet/condiciones, captura retrospectiva,
cuantización de entrada y MPE parcial.

## Principios comunes para las tres áreas

- **No destructivo:** la fuente grabada/importada es inmutable; todo ajuste
  es metadato del clip o un derivado con caché por hash. Deshacer nunca
  destruye audio.
- **Transacciones:** cada gesto (arrastre, corte, pincelada) es una
  transacción con delta; se registra antes de mutar y se confirma al soltar.
- **Hilo de audio:** solo lee una foto inmutable publicada con intercambio
  atómico; nada de asignaciones, bloqueos, archivos ni UI en el callback.
  Lo pesado (estirar, restaurar, analizar) va fuera de línea con progreso y
  cancelación, y el resultado se publica de golpe.
- **Persistencia:** formato de proyecto con migración desde 0.9.1; campos
  nuevos con valor por defecto neutro, de modo que un proyecto viejo suena
  igual al abrirse.
- **Licencias:** código propio o MIT/BSD. Evitar motores de estiramiento y
  librerías GPL/LGPL en un binario cerrado, bancos de muestras y respuestas
  de impulso de terceros, y nombres/marcas de productos de referencia en
  código, interfaz y documentación pública.
- **Interfaz:** botones de solo símbolo con tooltip en español (excepto
  Archivo/Insertar/Opciones), blanco minimalista con líneas turquesa,
  estados con color consistente (rojo solo grabar/armar, ámbar solo,
  coral mute, azul hielo congelado, turquesa activo) y pie de crédito.

## Parte 1 — Edición y ajuste de audio

### Alcance y punto de partida

- Objetivo: edición de audio precisa y creativa, no destructiva, rápida con ratón y teclado.
- Base ya existente en 0.9.1 que no se repite aquí: warp básico, comping por menú, corrección de tono, espectrograma con atenuación, medición de sonoridad, congelado/aplanado, rebote/consolidación básicos, extracción de groove y audio a MIDI.
- Esta sección profundiza esa base hasta nivel de DAW profesional genérico.
- Stack asumido: C++ con JUCE 8, archivo único, aplicación de escritorio.
- Regla de licencias: algoritmos propios; cualquier biblioteca externa solo MIT/BSD verificada en su repositorio, sin copiar código de licencias copyleft.
- Regla de oro: la fuente de audio original nunca se modifica; todo ajuste es metadato o derivado en caché.
- Toda operación debe poder deshacerse, guardarse, reabrirse y sonar igual tras reabrir.
- Toda operación frecuente debe funcionar sin diálogo modal: arrastrar, tecla, rueda, doble clic.
- Las operaciones caras se calculan fuera del hilo de audio y se sustituyen atómicamente al terminar.

### Modelo común para todos los grupos

- `AudioSource`: archivo o grabación inmutable, con id estable, frecuencia de muestreo, canales, duración en muestras y hash de contenido.
- `Clip`: id, pista, playlist, carril de toma, inicio en línea de tiempo en muestras `int64`, desplazamiento en fuente, longitud, bucle y repeticiones.
- `ClipEdit`: ganancia, polaridad, modo de canal, DC, fades, crossfades, envolventes, marcadores de estiramiento, estado de reversa y grupo de edición.
- Posiciones siempre en muestras enteras internamente; compases, segundos y milisegundos son solo vistas de conversión.
- Rangos semiabiertos `[inicio, fin)` para evitar solapes de una muestra al cortar, pegar y consolidar.
- Identidades estables: cortar crea ids nuevos pero conserva `parentClipId` para sanar separaciones y auditar historial.
- Grupos de edición: clips enlazados comparten desplazamiento temporal, cortes y warp cuando el usuario activa el enlace.
- Caché derivada: clave por hash de fuente + parámetros + versión del algoritmo; nunca se guarda como verdad del proyecto.
- Picos de forma de onda: pirámide multirresolución por fuente y por derivado, calculada en hilo trabajador.
- Undo: transacciones con nombre visible, delta de clips afectados, agrupación de arrastres en una sola acción y redo simétrico.
- Undo no debe copiar audio: solo metadatos y referencias a fuentes o derivados ya existentes.
- Persistencia: `schemaVersion` por proyecto y por clip; campos nuevos con valor por defecto neutro al migrar desde 0.9.1.
- Migración: leer viejo, completar neutros, guardar nuevo solo al guardar el proyecto; nunca reescribir audio en la migración.
- Hilo de audio: lee una foto inmutable del arreglo mediante puntero compartido intercambiado atómicamente.
- Hilo de audio prohibido: asignar memoria, bloquear mutex de UI, leer disco, calcular FFT grandes o crear objetos.
- Render en tiempo real: solo mezclar, aplicar ganancia/fade/envolvente ya interpolables y leer derivados precalculados.
- Offline: trabajador con progreso, cancelación, prioridad baja y publicación atómica del resultado; si cancela, queda el estado anterior.
- CPU: medir por operación con audio de prueba fijo; latencia declarada en muestras y compensada en mezcla cuando aplique.
- Pruebas comunes: ida y vuelta guardar/abrir, undo/redo, render nulo contra referencia y edición en los bordes de clip.

---

### 1. Corte, recorte, ripple, nudge, slip/slide/roll y playlist

- Referencia profesional: un DAW profesional separa selección, cursor de reproducción y clip activo; cortar no depende de seleccionar primero.
- Cortar en cursor: divide todos los clips seleccionados o el clip bajo el cursor en la muestra exacta del playhead.
- Cortar en selección: crea clips en ambos bordes de la selección sin mover el resto, salvo modo ripple activo.
- Recortar bordes: arrastrar inicio/fin cambia desplazamiento en fuente y longitud, con límite en fuente o extensión con silencio si se permite.
- Recortar a selección: conserva solo la selección dentro del clip y descarta metadatos fuera de rango, ajustando envolventes y marcadores.
- Ripple por pista: al borrar/recortar, lo posterior de esa pista se desplaza; ripple global desplaza todas las pistas y marcadores.
- Ripple debe mostrar vista previa fantasma de cuánto se moverá el material antes de soltar el ratón.
- Nudge: desplazar por 1 muestra, 10 muestras, 1 ms, 10 ms, subdivisión de rejilla o valor personalizado, con teclas repetibles.
- Slip: el contenido se mueve dentro de una ventana fija; cambian desplazamiento en fuente, no inicio ni longitud.
- Slide: el clip se mueve y empuja/recorta vecinos para abrir hueco, manteniendo el resto de la línea de tiempo.
- Roll: el borde compartido entre dos clips se mueve; uno crece y el otro encoge, conservando crossfade si existe.
- Duplicar: copia con ids nuevos; duplicar en bucle extiende repitiendo el clip o su región de bucle hasta el punto soltado.
- Extensión de bucle: arrastrar esquina repite el material; cada repetición puede compartir edición o separarse al editarla.
- Cerrar huecos: elimina silencios entre clips seleccionados conservando orden; shuffle reordena clips pegándolos sin huecos.
- Sanar separaciones: si dos clips vecinos vienen de la misma fuente y son contiguos en fuente, se fusionan recuperando envolventes compatibles.
- Playlist editing: cada pista tiene playlists alternativas completas; cambiar playlist no destruye la anterior y se puede promover un rango a la principal.
- Algoritmo: aritmética entera de intervalos, ordenación por inicio, detección de solapes y resolución según modo de edición elegido.
- UI: herramientas de selección, corte, recorte y slip con iconos de tijera, corchetes, flechas internas y mano; barra superior y menú Editar.
- Atajos propuestos: `S` cortar en cursor, `Ctrl+T` recortar a selección, `,`/`.` nudge, `Alt+,`/`.` nudge fino, `R` alternar ripple.
- Datos: `startSample`, `sourceOffset`, `lengthSamples`, `loopStart`, `loopLength`, `playlistId`, `parentClipId`, `editGroupId`.
- Undo: una transacción por gesto; ripple guarda delta de todos los clips desplazados, no solo del clip tocado.
- Persistencia/migración: clips 0.9.1 entran en playlist principal con bucle desactivado y sin grupo de edición.
- Tiempo real/offline: todo metadato, audible al instante; sin render salvo que el clip ya tenga derivado warp.
- CPU/latencia: despreciable; coste principal en recalcular picos visibles tras mover muchos clips.
- Hilo de audio: nueva foto del arreglo; nunca mutar clips que el render está leyendo.
- Pruebas: cortar en muestra 0, en fin de clip, con ripple y marcadores; sanar tras cortar; duplicar bucle parcial.
- Prioridad/esfuerzo: P0, M. Es la base de casi todo lo demás.

### 2. Crossfades, fades, micro-fades y paso por cero

- Referencia profesional: el crossfade es un objeto editable entre dos clips solapados, no un fundido pintado sin retorno.
- Curvas: lineal en ganancia, igual potencia, igual ganancia, S suave, exponencial, logarítmica y curva personalizada por puntos.
- Igual potencia: `g1=cos(x·π/2)`, `g2=sin(x·π/2)`; ideal para material no correlacionado.
- Igual ganancia: `g1=1-x`, `g2=x`; ideal para tomas correlacionadas del mismo instrumento o voz.
- Fade de entrada/salida por clip con la misma familia de curvas y longitud en muestras, ms o fracción de compás.
- Auto-crossfade: al solapar clips en modo de edición adecuado se crea crossfade de longitud por defecto configurable.
- Reglas auto: no crear si el solape es menor que el micro-fade; limitar a la longitud del clip más corto; no cruzar marcadores protegidos.
- Al mover bordes, el crossfade sigue al solape; al separar clips, se convierte en fade-out más fade-in conservando curvas.
- Edición directa: arrastrar centro desplaza el punto de cruce, arrastrar bordes cambia longitud, doble clic abre editor de curva.
- Micro-fades anti-click: 0,5–5 ms por defecto en cortes, inicios, finales y empalmes, desactivables por clip o globalmente.
- Zero-crossing snap: al cortar/recortar, buscar paso por cero cercano dentro de ventana configurable, por canal o común a ambos.
- Si no hay paso por cero, usar mínimo de energía local o micro-fade más largo; nunca saltar lejos sin avisar visualmente.
- Algoritmo: tablas de curva precalculadas por longitud, interpolación lineal entre puntos de control, búsqueda de signo en ventana.
- UI: zona de crossfade sombreada con curva dibujada; iconos de curvas en menú contextual; ajuste global en Preferencias de edición.
- Atajos propuestos: `F` crear/ajustar crossfade en selección, `Alt+F` alternar igual potencia/igual ganancia, `Z` alternar snap a cero.
- Datos: `fadeIn{len,curve,points}`, `fadeOut{...}`, `crossfade{leftClip,rightClip,len,curve,bias}`.
- Undo: crear, mover y cambiar curva son transacciones separadas; arrastrar agrupa en una.
- Persistencia/migración: clips viejos reciben micro-fade por defecto solo si no tenían fade explícito; marcar origen auto/manual.
- Tiempo real/offline: tiempo real, multiplicación por muestra con coeficientes precalculados por bloque.
- CPU/latencia: muy baja; sin latencia añadida.
- Hilo de audio: coeficientes en la foto inmutable; nada de calcular cosenos por muestra si se puede tabular.
- Pruebas: suma de potencia constante con ruido no correlacionado, suma de ganancia constante con señal idéntica, clicks en corte a mitad de ciclo.
- Prioridad/esfuerzo: P0, M. Sin esto, cada corte suena amateur.

### 3. Ganancia por clip, normalización, DC, polaridad, canales y gain staging

- Referencia profesional: ganancia de clip antes de insertos, visible como línea o número sobre el clip, distinta del fader de pista.
- Envolvente de ganancia por clip: puntos con curva lineal o suave, arrastrar segmento sube/baja todo el tramo entre puntos.
- Normalizar por pico: llevar el pico absoluto del rango a objetivo en dBFS, típicamente −0,3 o −1 dB.
- Normalizar por RMS: objetivo de nivel medio; útil para igualar tomas sin aplastar transitorios.
- Normalizar por LUFS integrado del clip: objetivo de sonoridad percibida, con puerta de silencio para no inflar pausas.
- Normalizar en lote: mismo criterio a clips seleccionados, con opción de conservar diferencias relativas aplicando un solo desplazamiento.
- DC offset: estimar media por canal en ventana larga y restarla; mostrar valor detectado antes de aplicar.
- Polaridad: invertir signo por clip o por canal, con indicador visible; esencial en multimicrofonía.
- Modos de canal: estéreo normal, mono suma, solo izquierdo, solo derecho, intercambiar L/R, mid, side, mid/side con balance.
- Balance mid/side por clip permite abrir o cerrar imagen sin plugin; codificación `M=(L+R)/2`, `S=(L−R)/2`.
- Gain staging: medidor pre-inserto por pista, aviso si el clip satura tras ganancia y herramienta de bajar todos los clips X dB.
- Recorte suave opcional no debe esconderse en normalizar: si se ofrece, es efecto explícito con su propio bypass.
- Algoritmo: análisis en trabajador sobre rango exacto, con sobremuestreo para pico verdadero si se normaliza a techo seguro.
- UI: línea de ganancia sobre el clip, menú Clip con normalizar/DC/polaridad/canales, insignias pequeñas `Ø`, `L`, `R`, `M/S`.
- Atajos propuestos: `Ctrl+↑/↓` ganancia de clip ±1 dB, `Alt+↑/↓` ±0,1 dB, `Ctrl+Shift+N` normalizar selección.
- Datos: `clipGainDb`, `gainEnvelope[]`, `polarity`, `channelMode`, `dcOffset[canal]`, `normalizeInfo{modo,objetivo,medido}`.
- Undo: normalizar guarda ganancia anterior, no re-analiza al deshacer.
- Persistencia/migración: neutros por defecto: 0 dB, polaridad normal, estéreo, sin DC.
- Tiempo real/offline: aplicar en tiempo real; analizar normalización y DC fuera del hilo de audio.
- CPU/latencia: baja en reproducción; análisis proporcional a longitud del clip.
- Hilo de audio: multiplicadores y matriz de canales precalculados en la foto; envolvente interpolada por bloque.
- Pruebas: normalizar silencio no debe explotar, LUFS de tono conocido, DC de señal desplazada, mid/side ida y vuelta.
- Prioridad/esfuerzo: P0, S/M. Barato y se usa en cada sesión.

### 4. Estiramiento temporal, tono/formante, reversa y marcadores

- Referencia profesional: estirar y transponer son operaciones independientes con calidades elegibles según material.
- Niveles de calidad: borrador rápido para arrastrar, estándar para mezcla, alta para render final, con nombre por uso y no por marca.
- Modos por material: percusivo con preservación de transitorios, melódico suave, voz con formante, polifónico denso.
- Base existente WSOLA y slicing se conserva como nivel borrador/estándar; el nivel alto añade vocoder de fase multirresolución propio.
- Vocoder de fase: FFT con ventana, avance de fase coherente, bloqueo de fase por picos y recombinación con solape-suma.
- Preservación de transitorios: detectar ataques, no estirarlos igual que el sustain y reinyectarlos en su nueva posición.
- Tono independiente: desplazar semitonos y cents sin cambiar duración, con rango útil declarado y degradación audible fuera de él.
- Formante independiente: envolvente espectral estimada por cepstrum y desplazada aparte del tono, clave en voz.
- Reversa: clip invertido no destructivo; reversa con cola de reverberación como derivado offline opcional.
- Marcadores de estiramiento: puntos ancla en fuente y destino; entre marcadores se estira por segmentos con ratio local.
- Cuantizar warp: mover marcadores detectados o manuales a la rejilla, con fuerza porcentual y límite máximo de desplazamiento.
- Aplicar groove a audio: los destinos de marcadores siguen la plantilla de groove ya extraíble, con fuerza y aleatoriedad controladas.
- Algoritmo: mapa tiempo fuente→destino monótono, interpolado suave; ratios extremos se limitan y se avisan.
- UI: marcadores como rombos sobre el clip, arrastrar mueve destino, doble clic crea/borra, menú de calidad en cabecera del clip.
- Atajos propuestos: `W` mostrar marcadores, `Ctrl+W` cuantizar marcadores, `Alt+arrastrar` crear marcador, `Shift+R` reversa.
- Datos: `stretchMode`, `qualityTier`, `pitchSemitones`, `pitchCents`, `formantRatio`, `reversed`, `warpMarkers[]{src,dst,locked}`.
- Undo: mover marcador agrupa arrastre; cambiar calidad no borra marcadores.
- Persistencia/migración: warp 0.9.1 se convierte a marcadores con calidad estándar y formante neutro.
- Tiempo real/offline: borrador en tiempo real con latencia declarada; alta calidad como derivado offline en caché.
- CPU/latencia: alta; FFT y solape-suma dominan, por eso caché por hash y render anticipado al soltar el ratón.
- Hilo de audio: solo reproduce derivado o motor ligero con buffers preasignados; nunca FFT grande en el callback.
- Pruebas: tono senoidal estirado sin cambio de tono, click percusivo sin eco previo, voz transpuesta con formante fijo, ratios 0,5 y 2,0.
- Prioridad/esfuerzo: P1, L. El salto de calidad es grande pero el coste también.

### 5. Elástico multitrack con fase bloqueada para batería

- Referencia profesional: varias pistas de batería se estiran como un solo instrumento para no romper la fase entre micrófonos.
- Grupo elástico: pistas enlazadas comparten mapa de tiempo, marcadores y detecciones de transitorios.
- Detección conjunta: transitorios se detectan sumando energía ponderada del grupo, no pista a pista.
- Fase bloqueada: todos los canales usan idénticas ventanas, saltos y decisiones de slicing en cada instante.
- En modo slicing, los cortes caen en la misma muestra en todas las pistas y los huecos se rellenan igual.
- En modo espectral, la fase se bloquea entre canales para conservar imagen y relación entre micros cercanos y ambiente.
- Cuantizar batería: mover golpes a rejilla o groove con fuerza parcial, protegiendo redobles y golpes fantasma por umbral.
- Corrección manual: marcador maestro en la pista de referencia arrastra a todo el grupo; marcador local solo con desbloqueo explícito.
- Algoritmo: un solo mapa fuente→destino por grupo; render por pista con parámetros idénticos y semilla determinista.
- UI: marco de grupo con color, icono de candado de fase, vista de marcadores maestros sobre la pista superior del grupo.
- Atajos propuestos: `Ctrl+G` agrupar elástico, `Ctrl+Shift+G` desagrupar, `L` bloquear/desbloquear fase del grupo seleccionado.
- Datos: `elasticGroupId`, `phaseLocked`, `masterMarkers[]`, `quantizeStrength`, `grooveId`, `detectWeights[pista]`.
- Undo: operación de grupo es una transacción que toca todas sus pistas.
- Persistencia/migración: sin grupo por defecto; al agrupar clips viejos se crea mapa identidad.
- Tiempo real/offline: previsualización con slicing ligero; render final offline por pista en paralelo controlado.
- CPU/latencia: multiplica por pistas; limitar hilos trabajadores y reutilizar análisis conjunto.
- Hilo de audio: reproduce derivados alineados por muestra; ningún cálculo elástico en callback.
- Pruebas: dos senoidales en fase estiradas siguen en fase, golpe conjunto no se duplica, cuantización parcial respeta fuerza.
- Prioridad/esfuerzo: P2, L. Muy valorado en batería real, innecesario para loops simples.

### 6. Transitorios, corte a rejilla/MIDI y strip silence

- Referencia profesional: detectar ataques una vez y reutilizarlos para cortar, cuantizar, crear marcadores y disparar notas.
- Detección: flujo espectral o envolvente de energía con umbral adaptativo, distancia mínima entre ataques y sensibilidad ajustable.
- Clasificación simple: golpe fuerte/débil, banda dominante grave/media/aguda para mapear a notas distintas.
- Cortar a rejilla: crear clips en transitorios y moverlos a subdivisión elegida, con crossfades automáticos entre vecinos.
- Cortar a MIDI: cada segmento genera nota con velocidad según pico, duración hasta siguiente ataque y nota por banda o fija.
- Rebanadas como instrumento: segmentos ordenados tocables por teclado, conservando mapa a clip y posición original.
- Strip silence: partir o recortar donde la señal cae bajo umbral durante un mínimo de tiempo.
- Parámetros strip: umbral de apertura, umbral de cierre menor para histéresis, silencio mínimo, sonido mínimo, pre-roll y post-roll.
- Histéresis evita parpadeo en colas de reverberación; pre/post-roll conserva ataques y colas naturales.
- Modos strip: recortar extremos, partir en clips, borrar silencios con ripple o sustituirlos por huecos sin mover el resto.
- Algoritmo: envolvente RMS corta, máquina de estados con histéresis, fusión de segmentos demasiado cercanos y poda de microsegmentos.
- UI: marcadores de transitorio como triángulos, panel de detección con sensibilidad y vista previa antes de aplicar.
- Atajos propuestos: `Ctrl+Shift+T` detectar, `Ctrl+Shift+S` strip silence, `Tab` saltar al siguiente transitorio.
- Datos: `transients[]{sample,strength,band}`, `stripSettings{openDb,closeDb,minSilence,minSound,preRoll,postRoll}`.
- Undo: aplicar cortes es una transacción; la detección sola no ensucia el historial hasta aplicarse.
- Persistencia/migración: transitorios se pueden guardar como caché validada por hash, no como verdad si cambia la fuente.
- Tiempo real/offline: análisis offline rápido; resultado audible como clips normales.
- CPU/latencia: FFT o envolvente lineal según modo; sin latencia en reproducción.
- Hilo de audio: ninguno, solo lee clips resultantes.
- Pruebas: clicks conocidos a tempo fijo, cola con reverberación, silencio digital, señal con DC, ataques muy juntos.
- Prioridad/esfuerzo: P1, M. Alimenta warp, groove, batería y diseño sonoro.

### 7. Comping con swipe en carriles de tomas

- Referencia profesional: se pinta sobre las tomas para elegir tramos; la pista principal refleja el comp al instante.
- Base 0.9.1 por menú se mantiene como acceso alternativo; 1.0 añade gesto directo de barrido.
- Swipe: arrastrar sobre un carril selecciona ese rango como activo, con snap a transitorios, rejilla o paso por cero.
- Bordes del comp se ajustan arrastrando; crossfades automáticos cortos entre tomas vecinas.
- Audición: reproducir solo carril bajo cursor, solo comp o alternar toma en el mismo punto sin perder posición.
- Promover/descartar: rango de carril a playlist principal, crear playlist desde comp, archivar tomas no usadas sin borrarlas.
- Carriles con nombre, color, mute/solo, ganancia propia y bloqueo para no pintar encima por accidente.
- Grabación en bucle crea carril nuevo por pasada y deja el último o el mejor marcado según preferencia.
- Algoritmo: mapa de intervalos activos por rango, resolución de solapes por último gesto y crossfade en cada frontera.
- UI: carriles desplegables bajo la pista, zona activa resaltada, icono de brocha y de candado por carril.
- Atajos propuestos: `C` herramienta comp, `↑/↓` cambiar carril activo en selección, `Ctrl+C` no se reutiliza para no romper copiar.
- Datos: `takeLanes[]`, `compSegments[]{laneId,start,end}`, `laneGain`, `laneLocked`, `compCrossfadeMs`.
- Undo: cada barrido es una transacción; barridos continuos del mismo gesto se agrupan.
- Persistencia/migración: tomas por menú se convierten a segmentos de comp equivalentes.
- Tiempo real/offline: tiempo real, conmutación por muestra entre fuentes ya abiertas.
- CPU/latencia: baja; precargar bordes de carril para evitar lectura tardía al conmutar.
- Hilo de audio: lee mapa de segmentos inmutable; cambios durante reproducción entran en el siguiente bloque seguro.
- Pruebas: comp con huecos, solapes, crossfade en frontera, undo de barrido largo, guardar/abrir.
- Prioridad/esfuerzo: P1, M. Es el gesto que más tiempo ahorra grabando voz e instrumentos.

### 8. Alineación vocal de tiempo y tono contra referencia

- Referencia profesional: una voz doblada se alinea a la principal en tiempo y, opcionalmente, en contorno de tono.
- Entrada: clip referencia y clip objetivo, rango opcional, fuerza de tiempo y fuerza de tono separadas.
- Extracción de rasgos: envolvente de energía, centroide espectral, MFCC ligeros propios y tono por autocorrelación/YIN ya disponible.
- DTW: alineación temporal dinámica con banda de Sakoe-Chiba para limitar desviación máxima y coste cuadrático.
- Camino DTW se suaviza y se convierte en marcadores de estiramiento monótonos, sin saltos bruscos entre sílabas.
- Protección: consonantes y respiraciones se detectan y se estiran menos; silencios se alinean por bordes, no por contenido.
- Tono: contorno objetivo se acerca al de referencia con fuerza parcial, conservando vibrato propio si se elige.
- Límite de seguridad: desplazamiento máximo configurable en ms y aviso si la referencia no se parece al objetivo.
- Algoritmo: rasgos por trama de 5–10 ms, DTW con banda, suavizado Savitzky-Golay propio o media móvil ponderada.
- UI: diálogo con dos formas de onda, líneas de correspondencia, controles de fuerza y previsualización A/B.
- Atajos propuestos: menú Clip > Alinear a referencia; sin atajo global para evitar aplicar por error.
- Datos: `alignJob{refClipId,timeStrength,pitchStrength,maxShiftMs}`, resultado como `warpMarkers` y curva de tono editables.
- Undo: aplicar crea una transacción; los marcadores resultantes se pueden retocar a mano después.
- Persistencia/migración: se guarda el resultado editable, no la matriz DTW; la referencia se guarda solo como procedencia.
- Tiempo real/offline: offline con progreso; previsualización con derivado temporal.
- CPU/latencia: DTW con banda es viable en segundos para frases; frases largas se procesan por rangos entre silencios.
- Hilo de audio: ninguno durante el cálculo; reproduce derivado al terminar.
- Pruebas: misma voz desplazada 80 ms, doblada real con diferencias, referencia distinta debe avisar, tono alineado sin robotizar.
- Prioridad/esfuerzo: P2, L. Diferenciador fuerte, pero depende de warp de calidad.

### 9. Restauración: de-click, de-crackle, de-hum y de-noise

- Referencia profesional: restauración por rangos con escucha de solo lo eliminado y mezcla de intensidad.
- De-click: detectar impulsos cortos por predicción lineal o mediana y sustituir por interpolación autorregresiva.
- De-crackle: impulsos densos de baja amplitud tratados con umbral adaptativo y límite de muestras reparadas por segundo.
- De-hum: detectar fundamental de red y armónicos, aplicar muescas estrechas o resta espectral solo en esos bins.
- De-noise espectral: perfil de ruido aprendido de un rango, ganancia por bin con suelo, suavizado temporal y frecuencial.
- Escucha de residuo: oír solo lo retirado para comprobar que no se está comiendo voz o platillos.
- Intensidad mezclable 0–100 % y bypass por rango; nunca aplicar a todo el archivo sin vista previa.
- Algoritmo: STFT propia con ventana Hann, solape 75 %, estimador de ruido por percentiles y ganancia tipo Wiener acotada.
- Artefactos a vigilar: musical noise, pre-eco, voz acuosa; mitigar con suelo de ganancia y suavizado.
- UI: panel de restauración con pestañas, medidor de reducción, botón de residuo y aplicar a selección o clip.
- Atajos propuestos: menú Clip > Restaurar; `Alt+bypass` en el panel para comparar sin cerrar.
- Datos: `restoreOps[]{type,range,params,strength}`, resultado como derivado con procedencia y parámetros.
- Undo: cada aplicación es transacción; cambiar intensidad regenera derivado sin apilar degradación.
- Persistencia/migración: guardar parámetros y rango; el derivado se regenera o se cachea por hash.
- Tiempo real/offline: previsualización por bloques con latencia declarada; aplicación final offline.
- CPU/latencia: STFT media-alta; latencia de ventana compensada en previsualización.
- Hilo de audio: previsualización solo con buffers preasignados; la aplicación final nunca corre en callback.
- Pruebas: clicks sintéticos contados, hum a 50/60 Hz con armónicos, ruido rosa sobre voz, residuo sin voz inteligible.
- Prioridad/esfuerzo: P2, L. Valioso, pero exige oído y pruebas con material real.

### 10. Edición espectral con brocha, lazo y armónicos

- Referencia profesional: seleccionar tiempo-frecuencia directamente sobre el espectrograma y atenuar, borrar o copiar esa zona.
- Base 0.9.1 de atenuación espectral se amplía a selección libre y operaciones por región.
- Brocha: pintar atenuación con tamaño en tiempo/frecuencia, dureza y caída suave; borrador restaura.
- Lazo: región cerrada arbitraria; rectángulo tiempo-frecuencia como modo rápido.
- Armónicos: clic en una fundamental selecciona su serie armónica con tolerancia en cents y número de parciales.
- Operaciones: atenuar X dB, silenciar, filtrar paso banda de la selección, copiar/pegar región espectral a otro punto.
- Pegado espectral respeta fase del destino o mezcla magnitudes para evitar artefactos metálicos.
- Zoom espectral independiente: rango de frecuencias visible, escala logarítmica, brillo y contraste ajustables.
- Algoritmo: STFT con máscara de ganancia por bin, bordes suavizados en tiempo y frecuencia, reconstrucción solape-suma.
- UI: editor espectral acoplable bajo el arreglo, herramientas brocha/lazo/armónicos con iconos propios.
- Atajos propuestos: `B` brocha en editor espectral, `H` selección armónica, `Ctrl+rueda` zoom de frecuencia.
- Datos: `spectralMask` dispersa por regiones `{t0,t1,f0,f1,gainDb,feather}` más trazos de brocha vectorizados.
- Undo: cada trazo completo es una transacción; no guardar la máscara completa por trazo si se puede guardar el delta.
- Persistencia/migración: regiones guardadas en segundos y Hz, no en píxeles ni bins, para sobrevivir a cambios de FFT.
- Tiempo real/offline: previsualización con STFT de latencia declarada; consolidar a derivado al aplicar.
- CPU/latencia: alta según tamaño FFT; limitar región recalculada a la zona tocada más márgenes.
- Hilo de audio: solo derivado o motor STFT preasignado con latencia compensada.
- Pruebas: quitar un silbido sin tocar voz, atenuar un parcial, pegar región, bordes sin clicks.
- Prioridad/esfuerzo: P3, L. Potente para reparación fina, nicho frente a edición básica.

### 11. Envolventes de clip: ganancia, panorama, tono y filtro

- Referencia profesional: automatización dentro del clip que viaja con él al moverlo, copiarlo o cambiar de playlist.
- Ganancia ya cubierta en el grupo 3; aquí se unifica el editor para todas las envolventes de clip.
- Panorama por clip: ley de panorama constante en potencia, con puntos y segmentos arrastrables.
- Tono por clip: curva en semitonos/cents que modula el motor de transposición; útil para caídas y subidas creativas.
- Filtro por clip: frecuencia de corte y resonancia de un paso bajo/alto simple, con tipo elegible por clip.
- Puntos: crear con doble clic, borrar con Alt-clic, curvas lineal/suave/escalón, arrastrar segmento ajusta ambos extremos.
- Copiar envolvente entre clips y pegar con adaptación a distinta longitud por estiramiento proporcional o recorte.
- Mostrar una envolvente cada vez sobre el clip con color propio; insignia si hay envolventes ocultas activas.
- Algoritmo: interpolación por bloque con suavizado de parámetros para evitar zipper noise; filtro biquad propio estable.
- UI: selector de envolvente en cabecera del clip o menú contextual; iconos de onda, altavoces L/R, flecha de tono y curva de filtro.
- Atajos propuestos: `E` ciclar envolvente visible, `Alt+clic` borrar punto, `Shift+arrastrar` ajuste fino.
- Datos: `envelopes{pan[],pitch[],filterCutoff[],filterRes[]}` con puntos `{offsetSamples,value,curve}` relativos al clip.
- Undo: gesto completo una transacción; pegar envolvente otra.
- Persistencia/migración: ausentes equivalen a neutro; puntos relativos sobreviven a mover el clip.
- Tiempo real/offline: panorama y filtro en tiempo real; tono sigue la calidad de estiramiento elegida.
- CPU/latencia: baja salvo tono; filtro sin latencia apreciable.
- Hilo de audio: coeficientes biquad recalculados por bloque fuera de asignaciones, con estado por clip activo.
- Pruebas: panorama extremo sin pérdida rara, barrido de filtro sin clicks, curva de tono en clip movido y copiado.
- Prioridad/esfuerzo: P1, M. Creatividad inmediata con coste contenido.

### 12. Consolidar y bounce-in-place con cola de efectos

- Referencia profesional: convertir clips y efectos en audio nuevo sin perder la versión editable si se pide conservarla.
- Base 0.9.1 de consolidación/rebote se profundiza con cola, rango exacto y procedencia.
- Consolidar selección: un solo archivo desde el primer al último clip, incluyendo huecos, fades, ganancia y envolventes de clip.
- Bounce-in-place: renderiza pista o clip con insertos, envíos opcionales y automatización, sustituyendo o creando pista nueva.
- Cola de efectos: extender render más allá del fin hasta que la cola caiga bajo umbral o por duración fija elegida.
- Pre-roll de render: calentar efectos con material anterior para que reverberaciones y compresores entren en régimen.
- Formato de derivado: flotante 32 bits interno para no perder nivel; normalización opcional solo si el usuario la pide.
- Conservar original: muteado y oculto, en playlist alternativa o eliminado solo con confirmación explícita.
- Algoritmo: render offline por bloques con compensación de latencia de plugins y detección de cola por RMS móvil.
- UI: menú Clip/Pista con opciones de cola, incluir envíos, conservar original y destino del resultado.
- Atajos propuestos: `Ctrl+Shift+B` bounce-in-place de selección, `Ctrl+Shift+K` consolidar selección.
- Datos: `derivedFrom[]{clipIds,fxChainHash,range,tailSamples}`, nuevo `AudioSource` con procedencia completa.
- Undo: deshacer restaura clips originales; el archivo derivado queda en caché hasta limpiar proyecto.
- Persistencia/migración: procedencia nueva opcional; proyectos viejos sin ella se abren igual.
- Tiempo real/offline: offline siempre, con progreso y cancelación segura.
- CPU/latencia: depende de efectos; render más rápido que tiempo real cuando los plugins lo permitan.
- Hilo de audio: no participa; el render usa su propio grafo y no bloquea la reproducción si se limita la CPU.
- Pruebas: cola de reverberación completa, latencia compensada a la muestra, bounce sin efectos idéntico al original.
- Prioridad/esfuerzo: P1, M. Cierra el ciclo entre edición y mezcla.

### 13. Alineación de fase entre pistas y retardo por muestra

- Referencia profesional: corregir desfases de micrófonos con retardo fino por pista y ayuda automática por correlación.
- Retardo por pista/clip en muestras, con signo, visible en cabecera y editable numéricamente.
- Auto-align: correlación cruzada entre pista referencia y objetivo en ventana elegida, buscando pico dentro de rango máximo.
- Correlación normalizada y ponderada por banda para no alinearse a un eco o a un golpe equivocado.
- Resultado sugerido con confianza; aplicar solo tras confirmación o con previsualización A/B.
- Alineación por clip para tomas movidas; alineación por pista para desfase constante de microfonía.
- Polaridad sugerida si el pico de correlación es negativo dominante, sin aplicarla en silencio.
- Algoritmo: FFT de correlación o búsqueda directa acotada, interpolación parabólica del pico para fracción de muestra opcional.
- UI: campo de retardo en muestras/ms en cabecera, menú Alinear fase con referencia elegida y medidor de confianza.
- Atajos propuestos: `Alt+←/→` retardo ±1 muestra en pista seleccionada, `Shift+Alt+←/→` ±10 muestras.
- Datos: `trackDelaySamples`, `clipDelaySamples`, `alignInfo{refTrack,offset,confidence}` como procedencia.
- Undo: aplicar sugerencia es una transacción; teclear retardo agrupa por confirmación.
- Persistencia/migración: retardo cero por defecto en proyectos 0.9.1.
- Tiempo real/offline: retardo en tiempo real con línea de retardo preasignada; análisis offline instantáneo.
- CPU/latencia: baja; el retardo negativo se compensa retrasando el resto en la compensación global.
- Hilo de audio: buffer circular preasignado, sin asignaciones al cambiar retardo durante reproducción.
- Pruebas: dos copias desplazadas 37 muestras se detectan exactas, polaridad invertida se sugiere, eco fuerte no engaña.
- Prioridad/esfuerzo: P1, S/M. Pequeño, preciso y muy profesional.

### 14. Zoom a muestra, forma de onda y vista general/detalle

- Referencia profesional: zoom continuo desde canción entera hasta muestras individuales editables.
- Zoom a muestra: al máximo se dibujan puntos de muestra unidos por línea y se puede arrastrar una muestra o rango mínimo.
- Edición de muestra: lápiz para redibujar clicks manualmente, siempre sobre derivado, nunca sobre la fuente.
- Snap a muestra, a paso por cero y a rejilla coexisten con prioridad configurable según zoom.
- Forma de onda rectificada: solo mitad positiva para leer envolvente y nivel medio de un vistazo.
- Escala logarítmica de amplitud: revela colas y ruidos bajos; escala lineal para juzgar picos.
- Color por nivel o por frecuencia dominante opcional, calculado en caché y desactivable para vista limpia.
- Vista general: minimapa de la canción con ventana visible arrastrable y marcadores de secciones.
- Vista detalle: editor inferior del clip seleccionado sincronizado con el arreglo, con su propio zoom horizontal.
- Regla de tiempo dual: compases/tiempos y minutos:segundos:muestras según zoom, sin cambiar el modelo interno.
- Algoritmo: pirámide de picos min/max y RMS por nivel; dibujo solo de columnas visibles con caché por zoom.
- UI: botones de zoom, minimapa superior, editor detalle acoplable, iconos de lupa y de onda rectificada.
- Atajos propuestos: `Ctrl+rueda` zoom horizontal, `Alt+rueda` zoom vertical, `Ctrl+0` zoom a selección, `Ctrl+9` zoom total.
- Datos: preferencias de vista por proyecto `{waveMode,ampScale,overviewOn,detailClipId}`; no afectan al audio.
- Undo: la vista no entra en undo; redibujar muestra sí, como derivado con procedencia.
- Persistencia/migración: preferencias nuevas con valores por defecto de la vista actual.
- Tiempo real/offline: dibujo en UI con picos precacheados; redibujo de muestra offline inmediato.
- CPU/latencia: dibujo acotado a píxeles visibles; prohibido recorrer el archivo entero por fotograma.
- Hilo de audio: ninguno; la UI nunca espera al callback para pintar.
- Pruebas: zoom extremo en clip largo sin tirones, lápiz sobre click, rectificado/log coherentes con medidores.
- Prioridad/esfuerzo: P1, M. La precisión que no se ve no se puede editar.

---

### Orden recomendado de implementación

| Orden | Entrega | Prioridad | Esfuerzo | Dependencia |
|---|---|---|---|---|
| 1 | Corte/recorte/ripple/nudge/slip/roll/playlist | P0 | M | modelo de intervalos |
| 2 | Crossfades, micro-fades, paso por cero | P0 | M | grupo 1 |
| 3 | Ganancia de clip, normalizar, DC, polaridad, canales | P0 | S/M | análisis offline |
| 4 | Zoom a muestra, rectificado/log, overview/detalle | P1 | M | pirámide de picos |
| 5 | Transitorios, strip silence, corte a rejilla/MIDI | P1 | M | grupo 1 |
| 6 | Comp swipe en carriles | P1 | M | crossfades |
| 7 | Envolventes pan/tono/filtro de clip | P1 | M | editor de envolventes |
| 8 | Retardo por muestra y auto-align por correlación | P1 | S/M | análisis offline |
| 9 | Consolidar/bounce con cola y procedencia | P1 | M | render offline |
| 10 | Marcadores, cuantizar warp y groove a audio | P1 | M/L | warp 0.9.1 |
| 11 | Calidad alta de estiramiento y formante | P1 | L | grupo 10 |
| 12 | Elástico multitrack fase bloqueada | P2 | L | grupos 5, 10, 11 |
| 13 | Alineación vocal DTW tiempo/tono | P2 | L | grupos 10, 11 |
| 14 | Restauración de-click/hum/noise | P2 | L | STFT propia |
| 15 | Edición espectral brocha/lazo/armónicos | P3 | L | grupo 14 |

### Criterios de aceptación transversales

- Ninguna edición destruye la fuente; todo resultado creativo es metadato o derivado con procedencia.
- Undo/redo y guardar/abrir reproducen exactamente el mismo audio renderizado.
- El hilo de audio nunca asigna, bloquea ni lee disco por una edición.
- Toda operación offline muestra progreso, se puede cancelar y no deja estados a medias.
- Cada función nueva llega con prueba de borde: clip vacío, selección vacía, rango en silencio y proyecto migrado.
- La ayuda dentro de la app nombra la función por lo que hace, con su atajo, sin referencias a productos ajenos.

## Parte 2 — Diseño de audio

### Alcance y principios

- Esta sección profundiza sobre la base 0.9.1; no repite sampler básico, osciladores simples, pads, reverberación por convolución con impulso procedural, dinámica avanzada, amplificador básico ni automatización simple.
- Objetivo 1.0: que diseñar un sonido sea un flujo completo dentro del DAW: crear fuente, modularla, procesarla, combinar capas, capturar el resultado y volver a tocarlo como instrumento, sin salir del proyecto.
- Todo instrumento y efecto comparte el mismo motor de parámetros: valor, rango, curva, unidad, suavizado, modulación, automatización, aleatoriedad bloqueable y destino de macro.
- Todo parámetro audible debe poder automatizarse salvo acciones discretas como cargar archivo, cambiar de capa o disparar una captura.
- La edición visual nunca bloquea el hilo de audio: la interfaz prepara una instantánea inmutable y el motor la adopta en un límite de bloque.
- Ningún preset, tabla de onda, impulso, muestra ni curva incluida debe provenir de una librería comercial; todo contenido de fábrica será generado proceduralmente o grabado/creado para Jzare con derechos claros.
- Código propio en C++ sobre el framework actual. Dependencias externas solo con licencia permisiva tipo MIT/BSD, registradas con versión y aviso.
- Trampa de licencias general: mucho código DSP publicado en foros, libros y repositorios es GPL, sin licencia o con licencia incompatible; se estudia la matemática, se escribe implementación propia y se documenta la fuente conceptual sin copiar código, coeficientes de presets ni interfaces.
- Prioridades: P0 imprescindible para 1.0, P1 muy deseable, P2 posterior.
- Esfuerzo: S días, M una a tres semanas, L más de tres semanas o riesgo alto.

### Arquitectura común previa

- Cómo lo hacen las herramientas profesionales genéricas: separan voz, modulación, efectos y preset; cada voz recibe eventos con marca temporal dentro del bloque y rinde a frecuencia de control por subbloques.
- Algoritmo base: subbloques de 16 o 32 muestras para modulación, audio por muestra donde importe, suavizado exponencial por parámetro y detección de valores denormales con limpieza periódica.
- Modelo de datos: `Instrumento { capas[], moduladores[], matriz[], macros[], efectos[], metadatos }`, todo con identificador estable y versión de esquema.
- Deshacer: transacciones por gesto; arrastrar un control genera una sola entrada al soltar, con valor inicial y final.
- Persistencia: estado en el proyecto y preset reutilizable comparten el mismo serializador; rutas relativas primero, absolutas como respaldo y huella del archivo para detectar sustituciones.
- Tiempo real: sin asignaciones, bloqueos, lectura de disco ni registros en el hilo de audio; comunicación por colas sin bloqueo y contadores atómicos.
- CPU/latencia: presupuesto por pista visible en el medidor; sobremuestreo solo donde aporte y con latencia declarada al motor de compensación.
- Pruebas comunes: render determinista con semilla fija, prueba de silencio, barrido de aliasing, estrés de voces, cambio de preset durante reproducción y comparación nula entre render en vivo y exportación.
- Prioridad/esfuerzo: P0 / M. Sin esta base, cada módulo inventará su propio sistema y el coste de mantenimiento se multiplica.

### 1. Sampler profundo

#### Cómo lo hacen los DAW profesionales genéricos

- Organizan muestras en zonas por nota y velocidad, con selección cíclica o aleatoria entre tomas equivalentes y articulaciones conmutables por notas graves fuera del rango tocable.
- Permiten legato real con muestras de transición o legato simulado con fundido y desplazamiento de inicio, además de disparos al soltar la tecla.
- El bucle se ajusta con fundido cruzado para evitar clics y con puntos de inicio alternativos según velocidad o aleatoriedad.

#### Algoritmo propio

- Zonas multimuestra: rectángulo nota mínima/máxima y velocidad mínima/máxima, raíz, afinación fina, ganancia, panorama, curva de velocidad y fundidos en bordes de nota y velocidad para mezclar capas vecinas.
- Round robin: grupos con índice por nota; modos secuencial, aleatorio sin repetición inmediata y aleatorio libre; reinicio opcional al parar transporte.
- Capas de velocidad: selección por umbral más fundido cruzado corto entre capas adyacentes para evitar saltos tímbricos.
- Keyswitches: notas de control con nombre y color que fijan articulación; también conmutación por controlador continuo, velocidad o última nota.
- Legato: si la nota nueva llega con la anterior activa, fundido de 20-80 ms, salto a un punto de ataque suavizado y portamento opcional de afinación.
- Portamento: tiempo constante o proporcional al intervalo, curva exponencial, solo en modo monofónico/legato y con límite de intervalo.
- Bucle con fundido cruzado: precálculo de la zona fundida fuera del hilo de audio; modos hacia adelante, ping-pong y bucle solo en sostenido.
- Modo granular: granos con ventana Hann propia, tamaño, densidad, dispersión de posición, afinación independiente y congelación de posición.
- Disparos de liberación: muestra al soltar, escalada por velocidad de liberación y duración de la nota, con retardo y filtro propios.
- Estiramiento temporal por resíntesis de granos para tocar sin cambiar tono dentro de un rango prudente, y modo clásico de velocidad variable.
- Licencias: no incluir muestras de terceros sin cesión escrita; el formato de zonas se define propio y cualquier importador se escribe desde la especificación pública del formato, verificando su licencia de uso.

#### Interfaz en Jzare

- Icono: onda con tres capas escalonadas. Menú: Insertar > Instrumento > Sampler profundo. Atajo: `Ctrl+Mayús+M` con pista de instrumento seleccionada.
- Editor en panel inferior ampliable: mapa nota/velocidad arrastrable, lista de zonas, forma de onda con bucle y fundidos, pestañas Articulación, Legato, Granular y Liberación.
- Arrastrar archivos al mapa crea zonas por nombre de nota detectado solo como sugerencia editable, nunca como decisión silenciosa.

#### Datos, deshacer y persistencia

- Datos: `Zona { archivo, huella, notaRaiz, rangoNota, rangoVelocidad, grupoRoundRobin, articulacion, inicio, fin, bucle, fundido, ajustes }`.
- Deshacer: mover zonas, cambiar bucle y asignar articulaciones son transacciones; importar muchas muestras es una sola transacción.
- Persistencia: opción de incrustar muestras en el proyecto o referenciarlas; al guardar preset se avisa si quedan referencias externas.

#### Tiempo real, CPU y seguridad

- Precarga en memoria o lectura anticipada por hilo de disco con anillo por voz; el hilo de audio solo lee memoria ya residente.
- CPU baja en modo clásico, media en granular; latencia cero salvo estiramiento con ventana, que declara su retardo.
- Cambiar zonas durante reproducción crea instantánea nueva; las voces viejas terminan con la instantánea anterior hasta su liberación.

#### Pruebas y prioridad

- Pruebas: bordes de zona sin clic, round robin sin repeticiones indebidas, legato sin doble ataque, bucle largo sin deriva, liberación tras nota corta.
- Prioridad/esfuerzo: P0 / L para zonas, round robin, keyswitches y bucle; P1 / M para granular y legato con transiciones.

### 2. Editor de tablas de onda

#### Cómo lo hacen los DAW profesionales genéricos

- Una tabla contiene muchos ciclos; la posición se recorre con envolvente o modulador y el resultado cambia de timbre sin cambiar la nota.
- El editor permite dibujar un ciclo, importar audio y trocearlo en ciclos, o generar ciclos desde armónicos y fórmulas.

#### Algoritmo propio

- Tabla de, por ejemplo, 256 ciclos de 2048 muestras, con versiones limitadas en banda por octava generadas por FFT propia o de licencia permisiva.
- Dibujo: pincel, línea, curva, suavizado, simetría, normalización y edición de armónicos con amplitud y fase por parcial.
- Importación: troceo por tamaño fijo, por detección de paso por cero o por rejilla de compás; reordenar, invertir y fundir ciclos vecinos.
- Morfología entre ciclos: interpolación lineal, espectral por magnitud/fase y por armónicos; modos de barrido continuo o por pasos cuantizados.
- Unísono: hasta 16 voces por oscilador con desafinación en cents, dispersión estéreo, fase aleatoria con semilla y compensación de ganancia.
- FM/AM/modulación en anillo entre osciladores: índice modulable, seguimiento de nota, relación de frecuencia libre o por armónicos y retroalimentación.
- Modelado de onda: curva de transferencia dibujable, pliegue de onda, rectificación, cuantización suave y saturación, con sobremuestreo x2/x4.
- Suboscilador y ruido como fuentes mezclables antes del filtro.
- Licencias: las tablas de fábrica se generan por fórmula; importar tablas ajenas es responsabilidad del usuario y no se redistribuyen en presets.

#### Interfaz en Jzare

- Icono: ciclo de onda con flecha de barrido. Menú: Instrumento > Oscilador > Tabla de onda. Atajo: `W` dentro del editor de instrumento.
- Vista principal grande del ciclo, tira de ciclos debajo, controles de posición, morfología, unísono y mezcla; editor modal para dibujar.

#### Datos, deshacer y persistencia

- Datos: ciclos como datos binarios comprimidos en preset, origen y semilla; parámetros de oscilador separados de la tabla para reutilizarla.
- Deshacer: cada trazo es transacción; importar y generar crean versión nueva sin destruir la anterior hasta confirmar.
- Persistencia: tabla incrustada en preset y proyecto; deduplicación por huella.

#### Tiempo real, CPU y seguridad

- Generación de versiones por octava fuera del hilo de audio; intercambio por puntero atómico y liberación diferida de la tabla vieja.
- CPU media; unísono alto y sobremuestreo son el coste principal. Latencia cero sin sobremuestreo, declarada con él.
- Pruebas: barrido sin aliasing audible en agudos, morfología sin clics, unísono con ganancia estable, FM con índice extremo sin explosión numérica.
- Prioridad/esfuerzo: P0 / L. Es la fuente principal de diseño moderno.

### 3. Síntesis sustractiva, FM, aditiva y distorsión de fase

#### Cómo lo hacen los DAW profesionales genéricos

- Combinan varias familias en un mismo instrumento para no obligar a cambiar de plugin según el timbre: osciladores clásicos con filtro, operadores FM, parciales aditivos y lectura de fase deformada.

#### Algoritmo propio

- Sustractiva: dos o tres osciladores con formas limitadas en banda por integración de pulso polinómica, sincronía dura, modulación de ancho y mezcla con ruido y suboscilador.
- FM: 4-6 operadores con matriz de algoritmos propia, envolvente por operador, relaciones armónicas o libres, retroalimentación limitada y escala por nota.
- Aditiva: hasta 128 parciales con amplitud, desafinación y envolvente por grupos; edición por curva espectral y aleatoriedad controlada de fases.
- Distorsión de fase: lectura de ciclo con fase deformada por ventana y resonancia simulada, implementada desde la descripción matemática general.
- Filtros compartidos con la sección de efectos, dos en serie/paralelo.
- Licencias: los algoritmos FM y de distorsión de fase tienen patentes históricas ya expiradas en gran parte, pero se verificará el estado antes de publicar y no se copiarán algoritmos con nombre comercial ni presets.

#### Interfaz en Jzare

- Icono: selector de familia con cuatro símbolos. Menú: Instrumento > Motor. Atajo: `1-4` dentro del editor para cambiar de familia sin perder mezcla.
- Cada familia comparte envolventes, filtro y modulación para que cambiar de motor no obligue a rehacer el sonido completo.

#### Datos, deshacer y persistencia

- Datos: bloque por familia dentro del mismo preset; al cambiar de familia se conserva el bloque anterior para poder volver.
- Deshacer: cambio de familia y de algoritmo FM son transacciones únicas.
- Persistencia: versión por familia; migración con valores por defecto seguros.

#### Tiempo real, CPU y seguridad

- Aditiva y FM con muchos operadores se rinden por subbloques y se limitan parciales por encima de Nyquist según la nota.
- CPU media-alta; latencia cero. Sin asignaciones por voz: bancos fijos.
- Pruebas: afinación por nota, estabilidad con retroalimentación máxima, parciales sin aliasing, cambio de familia sin clic ni notas colgadas.
- Prioridad/esfuerzo: P0 / M sustractiva y FM; P1 / M aditiva y fase.

### 4. Modelado físico

#### Cómo lo hacen los DAW profesionales genéricos

- Simulan el objeto que suena: cuerda excitada, placa golpeada, tubo con boquilla o membrana, con controles de material, tamaño y excitación.

#### Algoritmo propio

- Cuerda: línea de retardo con filtro de pérdidas, excitación por ruido, púa o arco simulado, rigidez, amortiguación por frecuencia y simpatía entre cuerdas afinadas.
- Placa/membrana: red de guías de onda o banco modal de resonadores con frecuencias calculadas por geometría simplificada y decaimiento por modo.
- Tubo: línea de retardo bidireccional simplificada con reflexión, embocadura no lineal suave, soplo con ruido filtrado y vibrato de presión.
- Excitación común: golpe, frotado, soplo y punteo con velocidad y posición.
- Cuerpo resonante: banco de resonadores ajustable compartido por familias.
- Licencias: se implementa desde principios acústicos generales; no se usan respuestas impulsivas ni coeficientes medidos de instrumentos comerciales.

#### Interfaz en Jzare

- Icono: cuerda vibrando sobre caja. Menú: Instrumento > Modelado físico. Atajo: `Ctrl+Mayús+F`.
- Controles con nombres físicos: longitud, tensión, material, posición de excitación, amortiguación y resonancia del cuerpo.

#### Datos, deshacer y persistencia

- Datos: familia, geometría, material, excitación y cuerpo; semilla de ruido.
- Deshacer/persistencia: igual que el resto de instrumentos, con migración de parámetros físicos si cambia el modelo interno.

#### Tiempo real, CPU y seguridad

- Líneas de retardo preasignadas por voz con tamaño máximo; coeficientes limitados para garantizar estabilidad ante automatización extrema.
- CPU media, mayor en placa modal; latencia cero salvo cuerpo por convolución.
- Pruebas: afinación estable en todo el rango, decaimiento monótono sin autooscilación no deseada, excitación repetible con semilla fija.
- Prioridad/esfuerzo: P1 / L. Diferencia de catálogo, no bloquea 1.0 básico.

### 5. Sintetizador de batería por voz

#### Cómo lo hacen los DAW profesionales genéricos

- Cada pieza es un sintetizador pequeño con su propio motor, no una muestra: el bombo es un oscilador con caída de tono, la caja mezcla tono y ruido, los charles son ruido metálico filtrado y la palmada es ruido con ráfagas.

#### Algoritmo propio

- Bombo: oscilador senoidal con envolvente de tono, clic de ataque, saturación, caída, tono final y mezcla de subgrave.
- Caja: dos tonos de cuerpo más ruido con envolventes separadas, resonancia de bordonera simulada por ruido modulado y filtro.
- Charles cerrado/abierto: banco de osciladores cuadrados desafinados o ruido metálico por resonadores, paso alto, caída y ahogo mutuo entre abierto y cerrado.
- Palmada: ruido filtrado en banda con tres o cuatro ráfagas y cola difusa.
- Toms, percusión afinada, cencerro y golpe de aro con variantes del mismo motor.
- Por voz: afinación, caída, ataque, filtro, saturación, panorama, envío a efectos, grupo de ahogo, probabilidad y humanización de tiempo/velocidad.
- Capas: muestra opcional mezclada con síntesis por voz, con fundido y tono.
- Licencias: recetas de síntesis propias; ninguna muestra de caja comercial.

#### Interfaz en Jzare

- Icono: rejilla de pads con onda. Menú: Insertar > Batería sintetizada. Atajo: `Ctrl+Mayús+B`.
- Pads a la izquierda, editor de la voz seleccionada a la derecha, secuenciador por pasos integrado con probabilidad y desplazamiento fino.

#### Datos, deshacer y persistencia

- Datos: `VozBateria { tipo, parametros, muestraOpcional, grupoAhogo, salidas }` y patrón separado del kit para reutilizar patrones con otro kit.
- Deshacer: editar voz, patrón y kit son ámbitos separados.
- Persistencia: kit como preset, patrón en el clip; muestra incrustable.

#### Tiempo real, CPU y seguridad

- Voces monofónicas por pad con robo de voz suave; ahogo con rampa de 3-5 ms.
- CPU baja-media; latencia cero. Ruido con generador propio y semilla por voz.
- Pruebas: ahogo sin clic, caída repetible, nivel estable al cambiar tono, patrón con probabilidad determinista en exportación.
- Prioridad/esfuerzo: P0 / M. Complementa los pads actuales sin sustituirlos.

### 6. Efectos creativos

#### 6.1 Granular, espectral, vocoder y formantes

- Cómo lo hacen: trocean el audio en granos o en espectro y lo reordenan, congelan o deforman conservando inteligibilidad o destruyéndola a propósito.
- Algoritmo: nube granular en vivo con tamaño, densidad, dispersión, tono y dirección; congelación espectral por FFT con solape y suma; morfología espectral entre dos fuentes por magnitud; vocoder de bandas con portadora interna o de otra pista; armonizador por desplazamiento con voces en intervalos y escala; desplazador de formantes por envolvente espectral.
- Interfaz: icono de nube de puntos; menú Efectos > Creativos; atajo `G` en el navegador de efectos. Vista espectral simplificada cuando aplique.
- Datos/deshacer/persistencia: parámetros y fuente portadora por identificador de pista; cambios de fuente son transacción y se validan al cargar proyecto.
- Tiempo real: búfer circular preasignado, FFT con planes creados fuera del hilo de audio; latencia declarada según ventana.
- CPU alta en espectral; modo económico con ventana menor. Seguridad: sin asignaciones en proceso, límites de ganancia tras morfología.
- Pruebas: congelación sin artefactos de fase excesivos, vocoder inteligible, armonizador afinado, latencia compensada en mezcla.
- Prioridad/esfuerzo: P1 / L espectral y vocoder; P0 / M nube granular.

#### 6.2 Distorsión, reducción y modelado de onda

- Cómo lo hacen: ofrecen varios caracteres de saturación y un editor de curva para diseñar la transferencia, además de degradación digital controlada.
- Algoritmo: saturación suave, recorte duro, pliegue, rectificación, distorsión por realimentación limitada y emulación genérica de etapa de válvulas por función propia; curva dibujable con puntos y suavizado; reducción de bits con tramado opcional y reducción de frecuencia de muestreo con o sin filtro antialiasing según intención.
- Interfaz: icono de onda recortada; menú Efectos > Distorsión; editor de curva con rejilla y lectura de entrada/salida.
- Datos: tipo, curva como puntos, sobremuestreo y mezcla; deshacer por trazo.
- Persistencia: curva dentro del preset, sin dependencias externas.
- Tiempo real/CPU: sobremuestreo x2/x4 seleccionable, latencia declarada; limitador de seguridad opcional a la salida.
- Pruebas: aliasing medido con barrido, curva monótona opcional, nivel compensado al subir ganancia.
- Prioridad/esfuerzo: P0 / M.

#### 6.3 Filtros creativos

- Cómo lo hacen: además del filtro clásico ofrecen peine, formantes vocales, escalera resonante y variable de estado con salidas simultáneas.
- Algoritmo: peine con retroalimentación afinable a nota; banco de formantes con vocales interpolables; escalera no lineal simplificada propia; variable de estado con paso bajo/banda/alto/muesca y mezcla continua; seguimiento de nota y de envolvente para la frecuencia de corte.
- Interfaz: icono de curva con pico; menú Efectos > Filtros; selector de vocal con recorrido bidimensional.
- Datos/deshacer: tipo y parámetros en el bloque de efecto; cambio de tipo conserva frecuencia, resonancia y mezcla cuando sea posible.
- Tiempo real/CPU: coeficientes suavizados, estabilidad con resonancia alta, CPU baja-media, latencia cero.
- Pruebas: autooscilación controlada, barrido sin explosión, vocal reconocible.
- Prioridad/esfuerzo: P0 / M.

#### 6.4 Modulación, retardo y reverberación creativa

- Cómo lo hacen: coro por conjuntos de voces, phaser y flanger con retroalimentación, retardos rítmicos y reverberaciones con trucos de tono o de puerta para efectos imposibles en una sala real.
- Algoritmo: coro conjunto de 3-8 líneas con fases repartidas; phaser de etapas paso-todo; flanger con retroalimentación y mezcla negativa; retardo ping-pong, de cinta con saturación y fluctuación, multitoma con patrón de tiempos/ganancias/panorama; reverberación con desplazamiento de tono en la retroalimentación, inversa por envolvente creciente y con puerta por envolvente o por disparador de otra pista.
- Interfaz: iconos de ondas desfasadas, ecos y sala; menú Efectos por familia; retardo sincronizable a tempo con divisiones y puntillo/tresillo.
- Datos: patrón multitoma como lista de tomas; deshacer por edición de toma.
- Persistencia: sincronía a tempo guardada como división, no como milisegundos.
- Tiempo real/CPU: líneas preasignadas al máximo; CPU media; latencia cero salvo desplazamiento de tono interno, que se declara.
- Seguridad: retroalimentaciones limitadas y detección de nivel excesivo con atenuación suave antes de que sature la mezcla.
- Pruebas: ping-pong alterna canales, multitoma respeta tempo al cambiarlo, reverberación con puerta corta sin clic final.
- Prioridad/esfuerzo: P0 / M retardo y modulación; P1 / M reverberación creativa.

### 7. Matriz de modulación

#### Cómo lo hacen los DAW profesionales genéricos

- Cualquier modulador puede mover cualquier parámetro con cantidad positiva o negativa, y el destino muestra un anillo de color con el recorrido real.

#### Algoritmo propio

- Fuentes: LFO con formas básicas, dibujable y por pasos; envolvente multietapa dibujable (MSEG) con bucle; secuenciador de pasos de modulación; aleatorio por muestreo y retención (S&H) o suave interpolado; seguidor de envolvente de audio; velocidad, nota, presión y macros.
- Destinos: todo parámetro registrado, con cantidad bipolar, curva de respuesta, suavizado y rango limitado a la zona útil del destino.
- Modulación de moduladores: un LFO puede mover velocidad o cantidad de otro, con detección de ciclos y orden de cálculo fijo por subbloque.
- Polifonía: modulación por voz para tono/filtro y global para efectos; reinicio por nota, libre o sincronizado a transporte.
- Visualización: valor base más desplazamiento animado en cada control.

#### Interfaz en Jzare

- Icono: matriz de puntos unidos. Menú: Instrumento > Modulación. Atajo: `M`.
- Arrastrar desde una fuente hasta un control crea la ruta; panel de matriz lista origen, destino, cantidad y curva con edición numérica.

#### Datos, deshacer y persistencia

- Datos: `Ruta { fuente, destino, cantidad, curva, bipolar, suavizado }` con identificadores estables; rutas a destinos eliminados se marcan, no se pierden.
- Deshacer: crear, borrar y ajustar cantidad; arrastrar cantidad se agrupa.
- Persistencia: matriz dentro del preset; macros exportables con nombre y rango.

#### Tiempo real, CPU y seguridad

- Cálculo por subbloques con interpolación; coste proporcional a rutas activas.
- Sin asignaciones: tabla de rutas en instantánea inmutable.
- Pruebas: bipolar recorre ambos sentidos, ciclo de moduladores rechazado, cantidad cero equivale a sin ruta, render determinista con semilla.
- Prioridad/esfuerzo: P0 / L. Es el pegamento de todo el diseño de audio.

### 8. Morfología y aleatoriedad de presets

- Cómo lo hacen: mezclan dos estados completos con un mando y generan variantes aleatorias respetando lo que el usuario bloquea.
- Algoritmo: interpolación por tipo de parámetro, lineal en ganancia, logarítmica en frecuencia/tiempo, por pasos en selectores; aleatoriedad con rangos seguros por parámetro, intensidad global y semilla reproducible.
- Bloqueos: por parámetro, por sección y por tipo; restricciones como mantener afinación, nivel de salida y carácter rítmico.
- Interfaz: icono de dos círculos que se funden; menú Preset > Morfología; atajo `Ctrl+Mayús+R` para variante aleatoria con vista previa.
- Datos: estados A/B completos, posición de mezcla automatizable, semilla y bloqueos guardados en el preset.
- Deshacer: aplicar variante es una transacción; la vista previa no ensucia el historial hasta confirmar.
- Persistencia: A/B viajan con el proyecto aunque no se guarde preset nuevo.
- Tiempo real: la mezcla calcula parámetros en subbloques; cambiar de tabla o muestra entre A y B hace fundido corto en vez de salto.
- CPU baja salvo fundidos de fuente; latencia cero.
- Pruebas: extremos A/B exactos, bloqueos intactos tras aleatorizar, misma semilla produce mismo resultado.
- Prioridad/esfuerzo: P1 / M. Gran valor creativo con coste contenido.

### 9. Remuestreo, congelación y captura

- Cómo lo hacen: convierten una cadena de instrumento y efectos en audio o en un nuevo instrumento tocable, para liberar CPU y para diseñar con el resultado.
- Algoritmo: render fuera de línea de una nota, rango de notas o frase con colas de efecto; creación automática de zonas por nota y velocidad; normalización opcional y recorte de silencios con umbral.
- Congelación a audio: pista renderizada con efectos y automatización, con opción de conservar la cadena editable oculta y descongelar sin perderla.
- Captura en vivo: búfer retrospectivo de la salida de una pista para rescatar lo que acaba de sonar y enviarlo al sampler o a un clip.
- Interfaz: icono de onda con flecha circular; menú Pista > Capturar como instrumento; atajo `Ctrl+Mayús+C`. Congelar con clic derecho en cabecera.
- Datos: origen, rango, velocidad, semilla y ajustes de render guardados para poder repetir la captura si cambia la cadena.
- Deshacer: crear instrumento y congelar son transacciones; descongelar no destruye el audio congelado hasta confirmar.
- Persistencia: audio capturado dentro de la carpeta del proyecto con huella.
- Tiempo real: render en hilo de trabajo con progreso y cancelación; nunca en el hilo de audio. La captura retrospectiva lee un anillo ya grabado.
- CPU: coste puntual de render; después, CPU de sampler. Latencia no aplica fuera de línea; la pista congelada compensa como audio normal.
- Pruebas: captura idéntica al render de exportación, colas no cortadas, descongelar recupera estado exacto, cancelación sin archivos a medias.
- Prioridad/esfuerzo: P0 / M. Cierra el ciclo de diseño.

### 10. Capas, cadena lateral creativa y actuación

#### Capas de instrumentos

- Cómo lo hacen: apilan instrumentos con rangos de nota/velocidad, fundidos y probabilidad por capa para timbres compuestos.
- Algoritmo: contenedor de capas con mezcla, panorama, transposición, retardo de ataque, probabilidad de disparo y condición de alternancia.
- Interfaz: icono de capas; menú Instrumento > Añadir capa; atajo `Ctrl+L`.
- Datos/deshacer/persistencia: capas con identificador propio y preset por capa o del conjunto; reordenar es transacción.
- Tiempo real/CPU: suma de costes, con medidor por capa y apagado rápido.
- Pruebas: fundidos de rango sin saltos, probabilidad determinista al exportar.
- Prioridad/esfuerzo: P0 / M.

#### Cadena lateral creativa

- Cómo lo hacen: una señal controla filtro, ganancia, tono o probabilidad de otra, no solo el compresor, para bombeo rítmico y diálogo entre pistas.
- Algoritmo: seguidor con ataque/liberación y curva, enrutado a cualquier destino de la matriz, inversión y cuantización rítmica opcional.
- Interfaz: selector de fuente en la matriz; icono de flecha lateral.
- Datos: fuente por identificador de pista y punto de toma antes/después de efectos; validación al cargar si la pista desapareció.
- Tiempo real: lectura del búfer de la fuente en el mismo bloque con orden de grafo garantizado; latencia declarada si hay desplazamiento.
- CPU baja; seguridad: sin ciclos de enrutado, detección al conectar.
- Pruebas: bombeo sincronizado, inversión correcta, sin realimentación.
- Prioridad/esfuerzo: P1 / M.

#### Glitch, repetición y anulación de búfer

- Cómo lo hacen: repiten fragmentos diminutos, invierten, frenan o sustituyen el tamaño de búfer para ritmos imposibles y texturas digitales.
- Algoritmo: repetición por divisiones de tempo con probabilidad, inversión por fragmento, reducción temporal de velocidad, anulación de búfer con tamaño y mezcla, y parada de cinta con curva de tono.
- Interfaz: icono de onda fragmentada; menú Efectos > Glitch; disparos asignables a notas o teclas para actuación en vivo.
- Datos: patrón de disparos y semilla; deshacer por patrón completo.
- Persistencia: sincronía guardada como división de tempo.
- Tiempo real: búfer circular preasignado, lectura sin bloqueos, CPU baja.
- Pruebas: repeticiones alineadas al tempo, sin clics al entrar/salir, semilla reproducible en exportación.
- Prioridad/esfuerzo: P1 / M.

#### Tono y tempo independientes en actuación

- Cómo lo hacen: desplazan tono sin cambiar duración y estiran tiempo sin cambiar tono, asignables a rueda, macro o envolvente para tocar el timbre.
- Algoritmo: desplazamiento por granos o por vocoder de fase según calidad, con formante conservado opcional; estiramiento con marcadores de transitorio.
- Interfaz: controles en clip e instrumento; atajo `Mayús+flechas` para semitonos en clip seleccionado.
- Datos: tono y factor de tiempo separados del audio fuente.
- Persistencia: ajustes en clip/preset; render de alta calidad al exportar.
- Tiempo real/CPU: modo en vivo económico y modo estudio fuera de línea; latencia declarada y compensada.
- Pruebas: tono exacto en octava, transitorios sin duplicar, latencia nula tras compensación.
- Prioridad/esfuerzo: P0 / M en clips; P1 / M como efecto tocable.

#### Acordes y arpegios como herramienta de diseño

- Cómo lo hacen: convierten una nota en acorde, arpegio o patrón rítmico con escala, inversión y probabilidad, útil para probar timbres en contexto.
- Algoritmo: generador de acordes por escala y grado, arpegio por orden, octavas, puerta, velocidad y ratcheting ya existente como base; humanización con semilla y congelación del resultado a notas editables.
- Interfaz: icono de notas en escalera; menú MIDI > Generar; atajo `A` en el editor de instrumento. Vista previa audible antes de aplicar.
- Datos: ajustes del generador separados de las notas resultantes.
- Deshacer/persistencia: aplicar y congelar a notas son transacciones únicas.
- Tiempo real: generación de eventos con antelación en el hilo de control; el hilo de audio solo consume eventos ya calculados.
- CPU despreciable; latencia cero.
- Pruebas: notas dentro de escala, arpegio alineado a tempo, congelar produce exactamente lo escuchado.
- Prioridad/esfuerzo: P1 / S-M.

### Orden recomendado para 1.0

1. Arquitectura común y matriz de modulación: sin esto, lo demás se fragmenta.
2. Sampler profundo y editor de tablas de onda: las dos fuentes principales.
3. Batería sintetizada, filtros creativos, distorsión y retardo: identidad sonora.
4. Captura/remuestreo y capas: cierran el flujo de diseño dentro del DAW.
5. Morfología de presets y glitch: alto valor creativo, coste medio.
6. Espectral/vocoder, modelado físico y cadena lateral creativa: diferenciación para 1.1 si el calendario aprieta, con huecos ya previstos en datos e interfaz.

## Parte 3 — Edición MIDI profunda

### Alcance y base común

Esta sección parte de lo ya presente en 0.9.1 y no lo repite: profundiza en
herramientas de transformación, edición fina por nota y composición asistida,
tal como las resuelve un DAW profesional. Piano roll, editor por pasos,
partitura y tablatura deben ser vistas del mismo dato, nunca copias paralelas.

#### Modelo de datos recomendado

- Tiempo en pulsos enteros (`int64`) a 960 PPQ. Nunca guardar posiciones en
  segundos ni en compases decimales: cambiar tempo o compás no mueve notas.
- `Nota { id, inicio, duracion, altura, velocidad, probabilidad, canal,
  articulacionId, micro, mpe }`, con `mpe` opcional y perezoso.
- `EventoControl { id, tick, tipo, valor, curva }` para CC, inflexión de tono,
  presión de canal y presión polifónica; `tipo` identifica el carril.
- `Clip { id, origenId, desplazamiento, longitud, bucle, notas, controles,
  envolventes, mapaBateriaId, escalaId, progresion }`.
- Índices derivados no persistidos: notas ordenadas por inicio, intervalos por
  rango visible y mapa `id -> posicion` para editar en O(1).
- Identidad estable: mover, cuantizar o transponer conserva el `id`; solo
  dividir, duplicar o pegar crea ids nuevos. Sin esto se rompen selección,
  deshacer fino y alias enlazados.

#### Reglas transversales

- Toda operación es una transacción con su delta (creadas, borradas,
  modificadas con estado previo), no una copia del clip. Deshacer restaura
  también ids y selección.
- El hilo de audio nunca lee la estructura editable: al confirmar se publica
  una foto inmutable (copia al escribir) que el motor adopta en el siguiente
  bloque. Editar durante la reproducción debe ser seguro.
- Vista previa audible opcional al arrastrar, a la velocidad resultante, con
  interruptor global. Confirmar un gesto es una sola transacción.
- Persistencia: `versionEsquema` por proyecto y por clip; todo campo nuevo con
  defecto neutro, para abrir proyectos 0.9.1 sin conversión visible.
- CPU: transformaciones O(n) u O(n log n) sobre la selección, nada por
  muestra. El coste real es redibujar: invalidar solo el rango tocado.

---

### 1. Herramientas de dibujo del piano roll

- **Profesional:** además de dibujar y borrar nota a nota, pintar arrastrando
  crea notas en cada celda cruzada; línea y curva interpolan altura, velocidad
  o duración entre dos puntos; un pincel estampa acordes o grados de escala, y
  pinceles rítmicos pintan arpegio, rasgueo o flam al arrastrar en el tiempo.
- **Algoritmo/datos:** muestrear el trazo por celdas de rejilla sin duplicar
  notas existentes; línea/curva genera pasos con altura interpolada (Bézier
  cuadrática en la curva) y redondeo a escala si el ajuste está activo.
- **Algoritmo/datos:** pincel de acorde = plantilla de intervalos sobre la raíz
  bajo el cursor, con inversión y extensión; pincel de escala = grado y vecinos
  según patrón; pincel arpegio aplica orden (sube, baja, sube-baja, aleatorio
  con semilla) al acorde pincel; rasgueo desplaza inicios según dirección y
  dispersión; flam añade nota de gracia anterior, más suave y enlazada.
- **UI Jzare:** barra del editor con iconos de lápiz, pincel, borrador, línea,
  curva, acorde y arpegio; menú contextual del pincel para plantilla y patrón;
  atajos `B` pintar, `E` borrar, `L` línea, `Mayús+L` curva, `C` acorde; la
  barra de estado muestra plantilla, división y velocidad del trazo.
- **Deshacer/persistencia/RT/CPU:** un trazo = una transacción aunque genere
  cientos de notas, con semilla guardada para rehacer idéntico; plantillas en
  preferencias, no en el proyecto; generación en interfaz, vista previa al
  soltar; limitar a 10 000 notas por trazo.
- **Pruebas:** trazo guionizado produce la lista exacta esperada; repintar
  sobre notas existentes es idempotente. **Prioridad alta, esfuerzo M.**

### 2. Carril de velocidad: rampas, curvas y dinámica

- **Profesional:** dibujar rampa o curva sobre las barras, escalar un rango,
  comprimir o expandir el contraste alrededor de un pivote, fijar valor
  absoluto y aplicar formas acotadas solo a la selección.
- **Algoritmo/datos:** rampa/curva interpola según la posición temporal de cada
  nota dentro del rango, no según su índice; escala `v' = clamp(v*factor)`;
  compresión/expansión `v' = pivote + (v-pivote)*factor`; aleatorio acotado con
  semilla. Rango 1–127: llegar a 0 desactiva, nunca borra en silencio.
- **UI Jzare:** al elegir Velocidad en el carril inferior aparecen iconos de
  rampa, curva y forma; menú Editar > Velocidad (escalar, comprimir, expandir,
  fijar); `Ctrl+↑/↓` escala ±10 %; arrastrar con `Alt` dibuja la rampa; el
  valor bajo el cursor se muestra junto a la barra.
- **Deshacer/persistencia/RT/CPU:** una transacción por gesto, confirmada al
  soltar; sin campos nuevos; vista previa de la primera nota afectada; O(n).
- **Pruebas:** pivotes en 1 y 127, factor extremo, selección vacía, rampa que
  no depende del orden de selección. **Prioridad alta, esfuerzo S.**

### 3. Carriles de control, envolventes y conversión

- **Profesional:** cada CC, la inflexión de tono y la presión tienen carril
  propio con formas periódicas (seno, triángulo, sierra, cuadrada, aleatoria),
  líneas y curvas; después se suaviza, se adelgaza y se convierte entre
  automatización de clip y eventos de control.
- **Algoritmo/datos:** la forma genera puntos cada `paso` ticks con fase y
  amplitud; la inflexión usa rango con signo y centro en cero; la presión
  polifónica se ata a su nota. Suavizado por media móvil o filtro de un polo
  conservando extremos; adelgazamiento por simplificación de distancia
  perpendicular con tolerancia en unidades de valor.
- **Algoritmo/datos:** envolvente de clip y automatización de pista comparten
  tipo de dato con distinto ámbito y bucle propio. Convertir a CC muestrea la
  envolvente en la rejilla de eventos; convertir a automatización ajusta curva
  por tramos. Al reproducir se interpola según `curva` (escalón, lineal,
  suave) en vez de exigir eventos densos grabados.
- **UI Jzare:** selector de carril con buscador por nombre y número, iconos de
  forma en la cabecera, menú Carril > Suavizar / Adelgazar / Convertir; con el
  pincel de forma activo, `S` seno, `T` triángulo, `R` aleatorio; fantasma
  semitransparente del carril equivalente.
- **Deshacer/persistencia/RT/CPU:** transacción por gesto u operación sobre el
  rango; `curva` por punto es campo nuevo con defecto lineal; interpolación en
  reproducción por evento, coste mínimo; adelgazar antes de guardar si el
  carril supera un umbral configurable.
- **Pruebas:** ida y vuelta CC -> automatización -> CC dentro de tolerancia;
  suavizar no desplaza extremos; adelgazar conserva picos.
  **Prioridad alta, esfuerzo M.**

### 4. Dividir, unir, cortar y pegar con compás

- **Profesional:** dividir en el cursor o en la rejilla, unir notas contiguas
  de igual altura, y pegar respetando la firma de compás: lo copiado conserva
  su desfase dentro del compás, con modos fusionar, reemplazar e insertar.
- **Algoritmo/datos:** dividir crea dos ids nuevos, hereda velocidad y marca la
  segunda como continuación (sin ataque real) para un glue posterior; unir exige
  misma altura y canal y hueco bajo umbral, con velocidad de la primera. El
  portapapeles guarda origen en ticks y desfase de compás del primer evento.
- **Algoritmo/datos:** reemplazar borra lo que solape el rango pegado; insertar
  desplaza notas y controles posteriores y alarga el clip; fusionar no borra.
  Pegar entre clips de distinta escala o mapa de batería avisa, no convierte.
- **UI Jzare:** menú Editar > Dividir en cursor, Unir, Pegado especial con los
  tres modos; iconos de tijera y pegamento; `Ctrl+E` dividir, `Ctrl+J` unir,
  `Ctrl+Mayús+V` pegado especial; vista previa fantasma siguiendo al cursor.
- **Deshacer/persistencia/RT/CPU:** insertar es una transacción que incluye el
  desplazamiento; marca de continuación con defecto falso; todo fuera de
  línea, O(n) con el índice de intervalos; portapapeles válido entre pistas.
- **Pruebas:** pegar cruzando un cambio de compás, insertar al final del clip,
  unir con hueco, deshacer un insertar restaura la longitud.
  **Prioridad alta, esfuerzo M.**

### 5. Cuantización avanzada y humanización con semilla

- **Profesional:** fuerza parcial hacia la rejilla, swing por paridad de
  subdivisión, plantillas de groove extraídas de otro clip, cuantización de
  finales y humanización reproducible mediante semilla.
- **Algoritmo/datos:** `inicio' = inicio + (destino-inicio)*fuerza`, igual para
  el fin si se cuantizan finales, con duración mínima; swing desplaza las
  subdivisiones impares un porcentaje de su duración; groove = desfases por
  posición en el compás más curva de velocidad, extraído promediando desfases.
- **Algoritmo/datos:** humanizar usa ruido determinista `hash(semilla, idNota)`
  en tiempo, velocidad y duración: misma semilla, mismo resultado. La
  cuantización parcial puede ignorar notas demasiado lejanas a la rejilla.
- **UI Jzare:** panel Cuantizar con fuerza, swing, plantilla, ámbito
  (inicios/finales/ambos) y extracción de groove desde la selección; `Q`
  repite el último ajuste, `Ctrl+Q` abre el panel, `H` humaniza; fantasma de
  posiciones resultantes antes de confirmar.
- **Deshacer/persistencia/RT/CPU:** transacción con parámetros guardados, así
  repetir es determinista; la plantilla se incrusta en el proyecto además de
  vivir en la biblioteca, para portabilidad; fuera de línea, O(n).
- **Pruebas:** fuerza 0 % no cambia nada, 100 % cae en rejilla, semilla
  repetida idéntica, groove extraído y reaplicado reproduce el original.
  **Prioridad alta, esfuerzo M.**

### 6. Ligado, longitud fija y transformaciones melódicas

- **Profesional:** legato extiende cada nota hasta la siguiente con solape o
  hueco ajustable, longitud fija iguala duraciones, y el conjunto se puede
  transponer diatónicamente, invertir, reflejar en el tiempo, retrogradar y
  estirar su contorno en altura o en tiempo.
- **Algoritmo/datos:** legato: fin = siguiente inicio + solape (negativo =
  hueco), con referencia al siguiente ataque global o por voz; transposición
  diatónica mueve por grados de la escala conservando la alteración relativa
  de notas ajenas; inversión `altura' = 2*eje - altura`; espejo y retrógrado
  reflejan inicios dentro del rango conservando duraciones.
- **Algoritmo/datos:** contorno en altura escala las desviaciones respecto a un
  pivote (comprime o expande intervalos); contorno en tiempo escala posiciones
  respecto a un ancla. Todo conserva ids y probabilidad; si una altura sale de
  0–127 se avisa en vez de recortar en silencio.
- **UI Jzare:** menú Transformar (altura, tiempo, duración), iconos de espejo
  horizontal y vertical, diálogo breve de pivote/solape/ámbito; `Alt+↑/↓`
  diatónico, `Mayús+I` invertir, `Mayús+R` retrógrado.
- **Deshacer/persistencia/RT/CPU:** una transacción por operación; escala del
  clip persistida con defecto «sin escala»; fuera de línea, O(n), con vista
  previa audible opcional de la frase resultante.
- **Pruebas:** inversión y retrógrado dobles = identidad; legato en acorde;
  diatónico dentro y fuera de escala. **Prioridad media, esfuerzo M.**

### 7. Acordes, escala plegada, fantasmas y progresión

- **Profesional:** nombrar el acorde bajo el cursor, plegar el piano roll a las
  alturas de la escala o a las usadas, ver notas de otras pistas como
  fantasmas, tocar almohadillas de acordes y editar una progresión con
  inversiones y conducción de voces asistida.
- **Algoritmo/datos:** detección por conjunto de clases de altura en la ventana
  contra tabla de plantillas (tríadas, séptimas, extensiones, inversión según
  el bajo), con desempate por la tonalidad. El plegado solo cambia el eje
  vertical de la vista: cromático, escala, usadas o mapa de batería.
- **Algoritmo/datos:** fantasmas de solo lectura por pista vecina, con salto a
  editarla mediante modificador. Almohadillas = acordes de la tonalidad con
  voicings guardados que se insertan como notas normales. La progresión genera
  o reescribe notas guía por compás; inversiones y conducción minimizan el
  movimiento total entre acordes (asignación de voces de coste mínimo) y se
  avisan saltos grandes y quintas/octavas paralelas sin corregir a la fuerza.
- **UI Jzare:** nombre del acorde en la cabecera y sobre la regla de compases;
  botón de plegado junto al zoom vertical; selector de pistas fantasma; panel
  inferior de almohadillas y progresión conmutable con el carril de control;
  `Mayús+P` almohadillas.
- **Deshacer/persistencia/RT/CPU:** insertar desde almohadilla o progresión es
  una transacción normal; voicings y progresión se guardan en el clip;
  fantasmas no se persisten; detección y conducción fuera de línea y pequeñas.
- **Pruebas:** acordes conocidos con inversiones, conducción de coste mínimo en
  casos de libro, plegar no altera ninguna nota.
  **Prioridad alta, esfuerzo L.**

### 8. Mapa de batería y pasos con parámetros por nota

- **Profesional:** un mapa asigna nombre, color y orden a cada altura de
  percusión, y el secuenciador por pasos expone carriles por nota:
  probabilidad, repeticiones, microdesplazamiento, velocidad y longitud.
- **Algoritmo/datos:** `MapaBateria { altura -> nombre, color, orden, grupo }`
  como recurso reutilizable referenciado por el clip. Cada paso es una nota
  normal: probabilidad, ratchet y microtiempo son campos de la nota, sin
  formato paralelo. El ratchet se expande al reproducir subdividiendo la
  duración con curva de velocidad; editar el paso edita sus repeticiones.
- **Algoritmo/datos:** microtiempo en ticks con signo, acotado a medio paso
  para no invadir vecinos. El carril inferior edita el parámetro de la fila
  activa y arrastrar pinta valores paso a paso.
- **UI Jzare:** vista de pasos con filas según el mapa y nombres a la
  izquierda, botón de editar mapa, selector de carril (velocidad,
  probabilidad, ratchet, micro); `1–5` eligen carril; rueda sobre un paso
  ajusta su valor; filas sin uso ocultables.
- **Deshacer/persistencia/RT/CPU:** pintar un carril es una transacción por
  trazo; mapas versionados, sin mapa se usan nombres genéricos; expansión de
  ratchet por evento en reproducción; microtiempo con defecto cero.
- **Pruebas:** ratchet de 3 en corchea cae en tercios exactos; el microtiempo
  no reordena pasos; renombrar el mapa no mueve notas.
  **Prioridad alta, esfuerzo M.**

### 9. Editor expresivo por nota (MPE)

- **Profesional:** cada nota lleva curvas propias de deslizamiento, presión y
  timbre; el editor las muestra sobre la nota o en carriles al seleccionarla, y
  permite dibujar, escalar y copiar la expresión entre notas.
- **Algoritmo/datos:** `mpe { deslizamiento, presion, timbre }` con puntos en
  tiempo relativo al inicio, para que mover la nota mueva su expresión. Al
  reproducir se asigna un canal por nota activa dentro del rango configurado y
  se libera al terminar, con apagado y reinicio de controles.
- **Algoritmo/datos:** escalar multiplica desviaciones respecto al centro;
  copiar a la selección conserva la forma relativa a cada duración. La captura
  parcial de 0.9.1 se completa con edición, sin reescribir la captura.
- **UI Jzare:** al seleccionar una nota con expresión aparecen tres
  mini-carriles bajo el piano roll; icono de onda en la nota; menú Nota >
  Copiar/Pegar/Borrar expresión; `X` alterna mostrarla sobre las notas.
- **Deshacer/persistencia/RT/CPU:** editar una curva es una transacción y
  borrar expresión no borra la nota; campo perezoso, los clips sin expresión no
  crecen; interpolación por nota activa, vigilar polifonía alta.
- **Pruebas:** mover la nota desplaza su expresión; los canales se liberan sin
  notas colgadas; copiar entre duraciones conserva la forma.
  **Prioridad media, esfuerzo L.**

### 10. Mapas de expresión y articulaciones

- **Profesional:** un mapa define articulaciones (legato, staccato,
  pizzicato…) y su activación por tecla de cambio, CC o cambio de programa;
  las notas llevan articulación y un carril de llaves muestra los cambios.
- **Algoritmo/datos:** `MapaExpresion { id, nombre, color, activacion }` como
  recurso por pista referenciado por id y versión. La nota guarda
  `articulacionId`; el carril de llaves es vista derivada de los cambios, no
  eventos sueltos que puedan desincronizarse.
- **Algoritmo/datos:** al reproducir o exportar se genera la activación solo
  cuando cambia la articulación en ese canal, con antelación configurable en
  ticks para instrumentos lentos; articulaciones momentáneas restauran la
  anterior al terminar la nota, las fijas persisten.
- **UI Jzare:** carril de articulaciones con bloques de color y nombre, paleta
  para pintar sobre la selección, editor de mapa en diálogo, franja de color en
  cada nota; atajos numéricos con modificador para las primeras.
- **Deshacer/persistencia/RT/CPU:** pintar articulación es una transacción;
  editar el mapa no toca notas; el mapa se incrusta en el proyecto para
  portabilidad; activaciones generadas en la foto de reproducción, coste por
  nota; `articulacionId` con defecto «ninguna».
- **Pruebas:** un cambio inserta una sola activación; la momentánea restaura;
  exportar y reimportar conserva asignaciones. **Prioridad media, esfuerzo L.**

### 11. Editor lógico de transformación

- **Profesional:** reglas de condición y acción: si altura, velocidad, posición
  en el compás, duración o probabilidad cumplen un criterio, entonces
  transponer, escalar, borrar, seleccionar o fijar valores; guardables como
  preajustes reutilizables.
- **Algoritmo/datos:** `Regla { condiciones, acciones }` con Y/O y negación por
  condición. Se evalúa sobre una foto de la selección: las acciones no alteran
  la evaluación de otras notas en la misma pasada. Campos: altura, clase de
  altura, velocidad, inicio en compás, duración, probabilidad, canal,
  articulación, acento, pertenencia a la escala.
- **Algoritmo/datos:** acciones fijar, sumar, multiplicar, aleatorizar con
  semilla, borrar, seleccionar y mover a otra pista, con vista previa del
  recuento de notas afectadas antes de aplicar.
- **UI Jzare:** diálogo con filas de condición y acción y biblioteca de
  preajustes; menú Editar > Editor lógico, `Ctrl+L`; preajustes de fábrica:
  acentos a velocidad fija, borrar notas muy cortas, humanizar contratiempos,
  octava arriba lo que esté bajo el do central.
- **Deshacer/persistencia/RT/CPU:** aplicar es una transacción; el preajuste
  vive en la biblioteca del usuario; fuera de línea, O(n) por regla; sin
  campos nuevos ni migración.
- **Pruebas:** condiciones compuestas con negación; la acción no se
  realimenta; el recuento previo iguala las notas modificadas.
  **Prioridad media, esfuerzo M.**

### 12. Partitura guía y tablatura básicas

- **Profesional:** pentagrama simplificado para leer y corregir alturas, con
  cifrado de acordes sobre el sistema a modo de hoja guía, y tablatura con
  cuerda y traste editables para instrumentos de cuerda.
- **Algoritmo/datos:** cuantización solo visual: inicios y duraciones se
  redondean a figuras legibles sin tocar el dato, con figura mínima y
  tratamiento de tresillos configurables. Ortografía de alturas según la
  tonalidad, con corrección manual persistida por nota. El cifrado reutiliza
  la detección del grupo 7 por compás.
- **Algoritmo/datos:** tablatura con afinación configurable y asignación
  cuerda/traste de coste mínimo de desplazamiento de mano; la edición manual
  fija la asignación. Editar en cualquier vista escribe en las mismas notas.
- **UI Jzare:** pestañas Notas, Pasos, Partitura y Tablatura con cursor y
  selección compartidos; iconos de clave y mástil; menú Vista > Cifrado; clic
  selecciona la nota y arrastrar en vertical cambia su altura.
- **Deshacer/persistencia/RT/CPU:** transacciones normales; preferencia de
  escritura como campo opcional; dibujar partitura es lo más caro, cachear por
  compás e invalidar al editar; sin preferencias, ortografía automática.
- **Pruebas:** ortografía en tonalidades con bemoles, tresillo legible,
  tablatura sin cuerdas imposibles, editar en una vista se refleja en otra.
  **Prioridad baja, esfuerzo L.**

### 13. Repetición, rasgueo fino y probabilidad editable

- **Profesional:** la repetición de nota subdivide según división y curva de
  velocidad al tocar o pintar; rasgueo y flam se ajustan con dispersión,
  dirección y humanización; la probabilidad se edita como carril y como
  condición por pasada, anticipando qué sonará.
- **Algoritmo/datos:** repetición genera notas hijas al pintar o se expande al
  reproducir, con velocidad interpolada entre valor inicial y final. Rasgueo
  fino: desfase por cuerda con dispersión con semilla y acento inicial; flam:
  nota de gracia con distancia y velocidad relativas, enlazada a su principal.
- **Algoritmo/datos:** probabilidad como campo por nota con carril de pintado y
  condiciones por pasada (cada N, solo la primera…) evaluadas con contador de
  bucle determinista. La vista de pasada atenúa lo que no sonaría, calculado
  con la misma semilla que usará el motor: `hash(semilla, id, pasada)`.
- **UI Jzare:** carril Probabilidad junto a Velocidad, panel Rasgueo con
  dirección, dispersión y semilla, icono de repetición en la barra; `Ctrl+R`
  repetición sobre la selección, `Mayús+F` flam; selector de pasada junto al
  transporte del editor.
- **Deshacer/persistencia/RT/CPU:** condición por pasada como campo nuevo con
  defecto «siempre»; decisión probabilística O(1) por nota y reproducible, sin
  estado compartido; rasgueo y flam aplicados son transacciones.
- **Pruebas:** misma semilla y pasada, misma decisión; el flam sigue a su nota
  al moverla; la curva de repetición llega al valor final exacto.
  **Prioridad media, esfuerzo M.**

### 14. Bucles de clip y alias enlazados

- **Profesional:** un clip se repite en bucle con longitud propia y existe como
  alias: varias apariciones comparten contenido, editar una edita todas, hasta
  romper el enlace para independizar una copia.
- **Algoritmo/datos:** la aparición guarda `origenId` y solo difiere en
  posición, desplazamiento, transposición y velocidad global opcionales.
  Editar escribe en el origen e invalida todas las apariciones; romper el
  enlace hace copia profunda con ids nuevos; convertir en alias descarta el
  contenido local avisando antes.
- **Algoritmo/datos:** bucle con longitud y repeticiones o hasta el fin de la
  aparición, repitiendo también controles y expresión; desplazamiento de fase
  para empezar dentro del bucle sin mover notas.
- **UI Jzare:** arrastrar el borde con modificador crea repeticiones; icono de
  enlace en la esquina del alias y menú contextual Romper enlace / Hacer alias
  de…; `Ctrl+Mayús+L` alterna el bucle; aviso discreto de apariciones
  afectadas al editar un alias.
- **Deshacer/persistencia/RT/CPU:** editar el origen y romper el enlace son
  transacciones reversibles; se persiste el origen una vez y apariciones
  ligeras; huérfanos al cargar se convierten en copia con aviso; en
  reproducción todas leen la misma foto; miniatura del origen reutilizada.
- **Pruebas:** editar un alias se refleja en todos; romper aísla; la fase suena
  desde el punto correcto; un origen borrado no pierde contenido al cargar.
  **Prioridad alta, esfuerzo M.**

---

### Orden recomendado de implementación

1. Grupos 4, 2 y 5: pegar con modos, velocidad y cuantización avanzada. Base
   diaria que reutiliza los datos existentes.
2. Grupos 1 y 3: pinceles del piano roll y carriles de control con formas.
3. Grupos 14 y 8: alias enlazados y mapa de batería con carriles por paso.
4. Grupo 7 primero sin progresión completa; progresión y conducción después.
5. Grupos 6, 11 y 13: transformaciones, editor lógico y probabilidad fina.
6. Grupos 9 y 10: expresión por nota y articulaciones.
7. Grupo 12 al final, primero lectura legible y luego edición completa.

### Riesgos a vigilar

- Dos fuentes de verdad: cualquier vista con formato propio acabará
  desincronizada. Una nota, un dato, muchas vistas.
- Azar sin semilla: humanizar, probabilidad y pinceles aleatorios deben ser
  reproducibles para deshacer, compartir y probar con fiabilidad.
- Editar durante la reproducción sin fotos inmutables: fuente clásica de
  cuelgues y notas colgadas; la publicación atómica lo evita desde el diseño.
- Crecimiento del archivo: expresión por nota y controles densos deben ser
  perezosos y adelgazables, o los proyectos se vuelven inmanejables.

## Oleadas priorizadas

### 1.0 — edición que se usa todos los días (base sólida)

1. **Audio P0:** corte/recorte en cabezal y selección, ripple, nudge en
   muestras/ms/rejilla, slip/slide/roll, crossfades igual potencia/ganancia
   con reglas automáticas, micro-fades anti-click y snap a paso por cero,
   ganancia por clip, normalizar pico/RMS/LUFS, DC, polaridad, modos de
   canal y gain staging. (M)
2. **MIDI P0:** pegar fusionar/reemplazar/insertar respetando compás,
   carril de velocidad con rampas/curvas y compresión/expansión,
   cuantización con fuerza/swing/groove/parcial/de finales, pinceles de
   acorde/escala/arpegio/rasgueo/flam, carriles CC con formas. (M)
3. **Diseño P0:** arquitectura común de parámetros + matriz de modulación,
   sampler profundo (zonas, round robin, capas, llaves, bucle con fundido),
   editor de tablas de onda, batería sintetizada por voz, filtros y
   distorsión creativos, retardo ping-pong/cinta/multitoma, captura y
   remuestreo a sampler, capas de instrumentos. (L)
4. **Cierre 1.0:** zoom a muestra con overview/detalle, transitorios y
   quitar silencios, comp con barrido visual, envolventes de clip
   (pan/tono/filtro), retardo por muestra con auto-alineación por
   correlación, bounce con cola de efectos, alias MIDI enlazados y mapa
   de batería con carriles por paso. (M)

### 1.1 — profundidad creativa

1. **Audio:** estiramiento por niveles de calidad con formante
   independiente, marcadores cuantizables y groove aplicado a audio,
   elástico multitrack con fase bloqueada para batería, alineación vocal
   por DTW contra referencia, restauración de-click/crackle/hum/ruido y
   edición espectral con brocha/lazo/armónicos. (L)
2. **Diseño:** morfología y aleatoriedad de presets con bloqueos, glitch/
   stutter/repetición, congelación y morfología espectral, vocoder y
   armonizador, modelado físico placa/tubo, cadena lateral creativa,
   reverberación shimmer/inversa/con puerta. (L)
3. **MIDI:** editor de progresión con inversiones y conducción de voces,
   editor lógico condición→acción, editor MPE por nota, mapas de
   expresión/articulaciones, partitura guía y tablatura básicas. (L)

## Iconos nuevos (vectoriales, rejilla 24×24, trazo turquesa)

| Herramienta | Dibujo con Path (idea) |
|---|---|
| Cortar en cabezal | tijera: dos círculos pequeños + dos líneas cruzadas |
| Recortar | corchetes `[ ]` con flechas hacia dentro |
| Ripple | clip con flechas empujando clips vecinos |
| Slip | clip fijo, onda desplazándose dentro (flecha doble) |
| Crossfade | dos curvas que se cruzan en X suave |
| Fade | triángulo curvo ascendente |
| Ganancia de clip | onda con flecha vertical y línea de nivel |
| Normalizar | onda pequeña con flechas hasta dos líneas techo |
| Polaridad | onda y su espejo bajo una línea |
| Quitar silencios | onda con huecos tachados |
| Transitorios | onda con marcas verticales en los ataques |
| Brocha espectral | pincel sobre rejilla de frecuencias |
| Alinear fase | dos ondas desfasadas con flecha de ajuste |
| Sampler profundo | teclado con zonas de colores |
| Tabla de onda | ciclo dibujado con puntos de control |
| Matriz de modulación | rejilla de puntos con uno activo |
| Aleatorizar preset | dados con candado de bloqueo |
| Glitch | onda cortada en bloques repetidos |
| Pincel de acordes | pincel dejando tres notas apiladas |
| Carril CC | curva seno sobre línea de carril |
| Cuantizar | notas desalineadas con flechas a la rejilla |
| Humanizar | notas en rejilla con pequeñas desviaciones |
| Inversión/espejo | notas y su reflejo sobre eje horizontal |
| Editor lógico | embudo con condición y acción |
| Articulaciones | nota con símbolo de acento y llave |
| Partitura | pentagrama con dos notas y cifrado |

Reglas: trazo 1.6 px en rejilla 24, extremos redondeados, sin rellenos
salvo estado activo, tooltip en español con atajo, y el mismo icono en
menú, paleta de comandos y ayuda.

## Límites honestos

- La calidad de estiramiento/formante propia (WSOLA/PSOLA/vocoder de fase)
  no igualará a un motor comercial licenciado; se ofrece por niveles y se
  declara en la interfaz.
- Restauración y edición espectral reducen artefactos, no recuperan audio
  perdido; la alineación vocal automática necesita revisión manual.
- Partitura/tablatura son guía básica, no edición editorial completa.
- MPE y articulaciones dependen de que el instrumento destino los entienda;
  con instrumentos internos se garantiza, con externos se envía el estándar.
- Todo lo pesado es fuera de línea con caché; en tiempo real solo ajustes
  de metadato y DSP ligero, para no romper la grabación en portátiles.
