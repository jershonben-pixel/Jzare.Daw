# Investigación para Jzare DAW 0.9.0

Segunda investigación (2026-12-17), a petición de Capuchino: más funciones y
cómo las implementan los DAW profesionales, símbolos/iconos, código de cómo
hacerlo y cosas para que el usuario se sienta más cómodo en Jzare DAW.

Método: manuales y artículos públicos de Ableton, FL Studio, Cakewalk,
Cubase, Logic, Studio One, Bitwig, REAPER y Elektron, más documentación de
JUCE. Descripciones *clean-room* con palabras propias: no se copia código,
textos ni arte propietario. Los fragmentos de código son bocetos originales
para Jzare. La investigación 0.8 (motor/PDC, warp, autotune, LUFS, groove,
freeze, comping, stems, MPE…) no se repite; esto es la capa siguiente.

**Idea central de confort:** un **registro único de comandos** (id, nombre
ES/EN, categoría, atajo, descripción, disponibilidad según contexto) que
alimente a la vez menús, clic derecho, tooltips, paleta `Ctrl+K`, editor de
atajos, ayuda contextual y tutoriales. Es la inversión que más comodidad
compra por línea de código.

**Escala:** dificultad para un desarrollador solo: 1 = días, 2 = 1–2 semanas,
3 = varias semanas, 4 = 1–3 meses, 5 = proyecto mayor. Valor: ★ a ★★★★★.

---

## 1. Funciones nuevas: grabación y edición de tomas

### 1.1 Captura retrospectiva MIDI — "Capturar lo que toqué"
- **Qué es:** recuperar notas tocadas sin haber pulsado grabar. El DAW
  escucha siempre las pistas armadas/monitorizadas y, al pulsar Capturar,
  reconstruye un clip con lo último tocado, infiere longitud en compases,
  cierra notas colgadas y, si el proyecto está vacío, estima el tempo
  (rango típico 80–160 BPM) y empieza a reproducir el bucle.
- **Implementación:** buffer circular permanente por pista monitorizada con
  marcas de tiempo musicales (PPQ + muestras); guardar nota, pedal, pitch
  bend y CC. Al capturar: normalizar inicio al compás anterior, longitud a
  potencia de dos compases, conservar material previo antes del inicio del
  clip para poder mover bordes. El buffer se limpia tras ~30 s de silencio
  seguidos de material nuevo.
- **JUCE:** anillo de eventos en el hilo MIDI, sin asignaciones; la
  reconstrucción del clip ocurre en el hilo de mensajes.
- **Dificultad 2 · Valor ★★★★★.** Función "salvavidas" muy visible.

### 1.2 Bounce in place / consolidar — "Convertir a audio", "Unir clips"
- Imprimir pista/clip con efectos a un archivo nuevo (en el sitio o pista
  nueva, con cola de reverb/delay, original silenciado/oculto, grupos con
  sus efectos). Consolidar une los clips de una selección por pista.
- **Implementación:** render offline reutilizando el mismo grafo que el
  tiempo real, bloques grandes, WAV 32-bit float en carpeta del proyecto,
  cola extra configurable con detección de silencio, operación deshacible.
- **Dificultad 2–3 · Valor ★★★★★.** Depende de que offline = tiempo real.

### 1.3 Punch in/out, bucle, overdub e input quantize
- Grabar solo dentro de una zona, repetir pasadas creando tomas, decidir si
  lo nuevo suma (overdub), reemplaza o crea capa; cuantizar al entrar.
- Los DAW guardan también pre/post-roll aunque el clip visible se recorte a
  la zona punch, para desplazar bordes y hacer crossfades (5–20 ms).
- MIDI: cuantización no destructiva guardando tiempo original + cuantizado,
  fuerza 0–100 % y swing.
- **Dificultad 2 · Valor ★★★★★.** Flujo básico de estudio.

### 1.4 Editor de tono nota a nota (tipo VariAudio/Flex Pitch)
- Analizar voz monofónica, segmentarla en notas sobre un piano roll y
  arrastrar cada nota en tono/tiempo, enderezar vibrato, formante, ganancia.
- Requiere: detección F0 (YIN), segmentación, resíntesis PSOLA/phase
  vocoder propia y caché de render por segmento.
- **Dificultad 5 · Valor ★★★★★.** En 0.9 solo prototipo: análisis +
  mover ±2 semitonos con PSOLA. Formante/vibrato después.

### 1.5 Marcadores flexibles de tiempo (Flex Time)
- Anclas dentro del clip para adelantar/atrasar un golpe sin cortar la
  región; entre anclas se comprime/expande (monofónico, polifónico,
  rítmico, slicing sin estirar).
- Modelo: lista ordenada de pares (tiempo origen, tiempo destino); render
  por segmentos con crossfades. El modo slicing cubre batería y es barato.
- **Dificultad 4 (slicing 2) · Valor ★★★★.**

## 2. MIDI FX e instrumentos

### 2.1 Arpegiador, acordes, strum y eco de notas
- Cadena MIDI FX antes del instrumento: arpegio (orden/ritmo/octavas/
  latch), una tecla dispara un acorde, strum escalona el acorde como
  rasgueo, note echo repite con retardo, caída de velocidad y transposición.
- Se pueden encadenar (acorde → arpegio) e **imprimir a clip** editable.
- **JUCE:** interfaz común `MidiFxProcessor::process(MidiBuffer&, playhead)`
  con notas sostenidas, reloj PPQ y cola de eventos futuros con muestra
  exacta. Strum también como herramienta offline de selección.
- **Dificultad 2 · Valor ★★★★★.**

### 2.2 Caja de ritmos con efectos por pad
- Cada pad es una mini-pista: muestra/síntesis, filtro, envolvente, pitch,
  pan, envíos, cadena de efectos propia, grupos de choke (charles
  abierto/cerrado) y salidas separadas al mezclador. Capas por velocidad.
- **JUCE:** `DrumPad { capas; cadena de efectos; chokeGroup; salida }`,
  voces con robo de voz, choke con fade de 3 ms, efectos solo cuando suena.
- **Dificultad 3 · Valor ★★★★★.**

### 2.3 Sampler con slicing — "Cortar en golpes"
- Trocear un loop por transitorios, divisiones iguales o manual; cada corte
  en una tecla y patrón MIDI que reproduce el loop original.
- Detección de onsets por energía + flujo espectral (`dsp::FFT`) offline,
  snap a cruce por cero, voz propia con interpolación cúbica.
- **Dificultad 3 · Valor ★★★★★.** Muy alineado con beats y DJ.

### 2.4 Multisample por zonas
- Muestras mapeadas por nota×velocidad, raíz, loop, crossfades,
  round-robin. Editor visual nota×velocidad. Importar SFZ básico es un
  extra abierto y valioso. En 0.9 cargar en RAM con límite y aviso.
- **Dificultad 3 · Valor ★★★★.**

### 2.5 Sintetizadores: wavetable, FM, modelado físico
- **Wavetable:** pila de ciclos, posición que morfea entre marcos modulada
  por envolvente/LFO; tabla 2048×64, mipmaps por octava anti-aliasing,
  unison. Dificultad 3 · ★★★★★.
- **FM:** operadores senoidales modulando fase; ratio/índice/algoritmos,
  4 operadores, feedback suave, oversampling opcional. Dificultad 2–3 · ★★★★.
- **Físico:** Karplus-Strong (línea de retardo de un periodo excitada con
  ruido y filtrada en el bucle) para cuerda pulsada; cuerpo por convolución
  corta. Cuerda dificultad 2; viento/arco creíbles 5. Valor ★★★ distintivo.

## 3. Efectos de mezcla y master

### 3.1 Reverb de convolución con IR propias
- Cargar la respuesta a impulso de un espacio/equipo: pre-delay, longitud,
  fades, EQ, mezcla; capturar IR propias con barrido senoidal.
- **JUCE:** `dsp::Convolution` ya hace convolución particionada estéreo de
  baja latencia; cargar WAV, normalizar, recortar/estirar offline, crossfade
  al cambiar IR, reportar latencia. Incluir IR generadas proceduralmente
  propias (salas sintéticas) para no depender de librerías ajenas.
- **Dificultad 2 · Valor ★★★★★.** Gran salto de calidad por poco código.

### 3.2 Amplificador y pantalla (guitarra/bajo)
- Cadena pedal → previo saturado → etapa → pantalla/micrófono por
  convolución. Versión propia y honesta: ganancia + tonos entre etapas +
  `WaveShaper` asimétrico con oversampling 4×–8× + IR de pantalla propias.
  Nombres propios ("Limpio cálido", "Crujiente", "Metal Jzare"), nunca
  marcas reales. **Dificultad 3 jugable · Valor ★★★★** si graba guitarra.

### 3.3 De-esser, EQ dinámica, multibanda, transitorios, mid/side
Familia con detector + biquads compartidos:
- **De-esser:** detecta sibilancia (~4–10 kHz) y reduce solo esa banda;
  escucha de banda para encontrar la frecuencia. Dif. 2 · ★★★★★ voces.
- **EQ dinámica:** cada banda comprime/expande al superar umbral; detector
  `BallisticsFilter`, lookahead por retardo. Dif. 2–3 · ★★★★.
- **Multibanda:** 3–5 bandas con `LinkwitzRileyFilter` en árbol,
  `dsp::Compressor` por banda, solo/bypass por banda. Dif. 3 · ★★★★.
- **Transitorios:** ataque y cola independientes con doble seguidor de
  envolvente rápido/lento. Dif. 2 · ★★★★ batería.
- **Mid/Side:** M=(L+R)/2, S=(L−R)/2; procesar centro/lados por separado
  (EQ, compresión, ancho, graves en mono); reversible sin pérdida.
  Modo por banda en el EQ Jzare: Estéreo/Centro/Lados. Dif. 1–2 · ★★★★.

### 3.4 Pista de referencia A/B — "Comparar con…"
- Alternar al instante entre tu mezcla y una referencia **al mismo volumen
  percibido**, sin que la referencia pase por tu master ni se exporte.
- Bus de monitorización separado; ajuste automático de ganancia por LUFS
  del fragmento en bucle; crossfade de 10 ms; atajo de teclado.
- **Dificultad 2 · Valor ★★★★★.** Clave: igualar volumen.

### 3.5 Exportación: presets de loudness, dither y lote
- Destinos: streaming ≈ −14 LUFS/−1 dBTP, podcast −16 LUFS/−1 dBTP,
  TV −23 LUFS. Dither TPDF al bajar a 16 bits. Cola de tareas (mezcla,
  instrumental, stems, previa MP3) con tokens de nombre
  `{proyecto}_{seccion}_{fecha}`, rangos por sección, progreso y cancelación.
- Render en dos pasadas: medir LUFS/true-peak, ajustar ganancia/limitador,
  re-medir el resultado. `ThreadPool` para el lote.
- **Dificultad 2–3 · Valor ★★★★★.** Cierra el ciclo "terminar y publicar".

## 4. Secuenciador generativo y tiempo musical

### 4.1 Probabilidad, ratchet y condiciones por paso
- Cada paso: probabilidad X %, repeticiones dentro del paso (ratchet) con
  curva de velocidad, o condiciones lógicas evaluadas cada vuelta:
  1ST (primera vuelta), A:B (cada A de B vueltas), PRE (si el anterior
  sonó), NEI (si sonó la pista vecina), FILL (modo relleno).
- **JUCE:** campos en la nota/paso `{probabilidad, repeticiones, curvaVel,
  condicion, a, b}`; contador de vueltas por pista; RNG con semilla del
  clip (misma semilla = mismo resultado al exportar); botón "Congelar azar"
  que imprime el resultado a notas.
- **Dificultad 2 · Valor ★★★★★.** Beats vivos con loops cortos.

### 4.2 Polirritmia y ritmos euclidianos
- Longitud/división por pista (12 contra 16 pasos); generador euclidiano:
  repartir K golpes lo más uniformemente posible en N pasos, con rotación
  (algoritmo de Björklund, pocas líneas). Vista de cuándo coinciden (mcm).
- **Dificultad 1–2 · Valor ★★★★.**

### 4.3 Microtiming y swing por pista
- Desplazar pasos/notas fuera de rejilla (offset en PPQ, no en muestras,
  para seguir cambios de tempo); swing retrasa pasos pares en % por pista
  (50 % recto, 55–65 % groove típico): hats con swing, bombo recto.
- **Dificultad 1 · Valor ★★★★★.** El groove es identidad.

### 4.4 Cambios de tempo, compás y tonalidad
- Mapa de tempo (saltos o rampas), firma de tiempo por sección, pista de
  tonalidad que transpone clips que "siguen" la armonía.
- Exige función invertible PPQ↔muestras integrando el tempo por segmentos;
  todo el motor debe usarla, no un BPM fijo.
- **Dificultad 3 (4 si el motor asume BPM fijo) · Valor ★★★★.**

## 5. Hardware externo y monitorización
- **Instrumento externo con ping:** enviar clic/nota, medir retorno por
  correlación cruzada, compensar offset; re-medir al cambiar buffer.
  Dif. 3 · ★★★ (alto solo con hardware).
- **Insert de hardware / reamping:** nodo del grafo que escribe a salidas
  físicas y lee entradas, latencia medida reportada al PDC, protección
  anti-feedback, "Imprimir retorno". Dif. 4 · ★★★, tras PDC sólido.
- **Talkback, cue y auriculares:** sala de control separada de la mezcla,
  mezclas cue pre/post-fader por pista, talkback con dim automático, clic
  solo en algunos auriculares, inserts solo de escucha, todo excluido del
  render. Dif. 3 · ★★★★ si graba con otra persona.

## 6. Modos de uso: directo, DJ y podcast
- **Setlist/directo:** lista de canciones con backing, instrumentos y
  presets por canción que cambian solos, precarga de la siguiente sin corte,
  pantalla Perform grande y simple, metrónomo solo en cue, letras por
  sección. Dif. 3 · ★★★★.
- **Modo DJ:** pistas asignables a A/B, crossfader con curvas (igual
  potencia cos/sin, corte DJ, lineal), cue PFL a salida 3/4, EQ de 3 bandas
  con kill y filtro por canal, grabación de sesión. Sin beatmatching
  completo en 0.9: sync por BPM marcado del clip. Dif. 2 · ★★★★, muy en
  la identidad DJ Capuchino/Jzare.
- **Podcast:** plantilla de voz (paso alto, de-esser, compresor,
  limitador), recorte de silencios largos deshacible, capítulos exportables,
  preset de lote −16 LUFS/MP3 con metadatos. Dif. 2 · ★★★★.


---

## 7. Símbolos e iconografía

Investigación *clean-room*: símbolos genéricos y ampliamente conocidos
(triángulo de reproducción, círculo de grabación, tijeras, lupa, engranaje)
dibujados con geometría original Jzare. No copiar arte ni proporciones
distintivas de ningún DAW.

### Convención de estados (para todos)
- **Normal:** trazo grafito sobre blanco/gris muy claro.
- **Hover:** fondo turquesa al 10–14 %; el glifo no cambia.
- **Activo/seleccionado:** fondo turquesa sólido, glifo blanco (salvo
  excepciones semánticas: grabación, solo, mute).
- **Armado:** rojo sólido; esperando al compás, borde rojo grueso y centro
  blanco. Sin parpadeo rápido.
- **Deshabilitado:** 32–38 % de opacidad, sin hover; no depender solo del
  color (también desaparece el fondo activo).
- **Foco de teclado:** anillo turquesa oscuro de 2 px separado 2 px.
- **Herramienta activa:** fondo turquesa + marca inferior o borde grueso,
  reconocible en escala de grises.
- Tooltips con atajo: `Reproducir (Espacio)`.

### Tabla de símbolos

**Transporte**

| Función | Símbolo | Tooltip |
|---|---|---|
| Reproducir | Triángulo relleno a la derecha, desplazado 0,5–1 px a la derecha (centro óptico) | Reproducir |
| Detener | Cuadrado de esquinas apenas redondeadas | Detener |
| Grabar | Círculo relleno, anillo fino opcional; listo = hueco/rojo suave, grabando = rojo sólido con anillo | Grabar |
| Bucle | Dos arcos opuestos en óvalo abierto con puntas de flecha | Repetir región en bucle |
| Metrónomo | Trapecio truncado con péndulo diagonal y contrapeso | Metrónomo |
| Cuenta previa | Metrónomo pequeño con `1·2·3·4` o cuatro puntos que se rellenan | Cuenta previa antes de grabar |

**Herramientas de edición**

| Función | Símbolo | Tooltip |
|---|---|---|
| Seleccionar | Flecha de cursor inclinada | Seleccionar y mover |
| Dibujar | Lápiz diagonal con punta triangular | Dibujar notas o clips |
| Borrar | Goma inclinada con franja | Borrar |
| Cortar | Tijeras: dos asas circulares, hojas cruzadas; sobre clip, línea vertical de corte | Cortar en este punto |
| Unir clips | Dos rectángulos unidos por puente curvo/gota | Unir clips |
| Silenciar clip | Altavoz con X o barra diagonal; activo = fondo coral | Silenciar clip |
| Zoom | Lupa con `+` / `−`; selección = lupa con rectángulo punteado | Acercar / Alejar |
| Estirar | Clip con flechas horizontales hacia fuera | Estirar o comprimir en el tiempo |
| Fundidos | Clip con curva ascendente y descendente en esquinas | Crear fundidos de entrada y salida |

**Botones de pista**

| Función | Símbolo | Tooltip |
|---|---|---|
| Armar | Círculo compacto; desarmado contorno gris, armado rojo sólido | Armar pista para grabar |
| Monitor | Altavoz con ondas o auriculares; aviso ámbar si hay riesgo de feedback | Escuchar la entrada |
| Mute | **M** negrita; activo fondo coral, M blanca, pista atenuada | Silenciar pista (M) |
| Solo | **S** negrita; activo fondo ámbar | Escuchar solo esta pista (S) |
| Fase | **Ø** u onda con flecha de inversión | Invertir fase |
| Congelar | Copo de nieve de seis brazos; congelada fondo azul hielo | Congelar pista para ahorrar CPU |
| Bloquear | Candado; arco abierto = desbloqueado | Bloquear pista |
| Carpeta | Carpeta con pestaña y flecha expandir/contraer; punto rojo si contiene pista armada | Abrir o cerrar carpeta de pistas |

**Mezclador**

| Función | Símbolo | Tooltip |
|---|---|---|
| Fader | Línea vertical con cápsula horizontal | Volumen |
| Panorama | Arco semicircular con marcador, o `L—●—R` | Panorama izquierda/derecha |
| Envíos | Flecha de un canal a otro rectángulo, o bifurcación en Y | Envíos a efectos o buses |
| Inserciones | Rectángulos apilados con `+`; bypass = pila atenuada tachada | Efectos insertados |
| EQ | Curva suave sobre ejes con nodos | Ecualizador |
| Compresor | Curva entrada/salida que se dobla | Compresor |

**Vistas**

| Función | Símbolo | Tooltip |
|---|---|---|
| Sesión | Cuadrícula de rectángulos, algunos rellenos | Vista de sesión |
| Arreglo | Tres carriles con clips desplazados y línea de reproducción | Vista de arreglo |
| Piano roll | Teclas a la izquierda, notas rectangulares a la derecha | Editor de notas |
| Mezclador | Tres faders a distinta altura | Mezclador |
| Explorador | Carpeta con lupa o lista con nota | Explorador de sonidos y archivos |
| Inspector | Panel lateral con líneas y deslizador | Inspector de pista o clip |

**Edición musical**

| Función | Símbolo | Tooltip |
|---|---|---|
| Deshacer / Rehacer | Flecha curva a izquierda / derecha | Deshacer / Rehacer |
| Duplicar | Dos rectángulos/notas superpuestas desplazadas | Duplicar selección |
| Dividir | Clip atravesado por línea vertical discontinua | Dividir en el cursor |
| Cuantizar | Notas desalineadas con flechas a la rejilla, o **Q** con rejilla | Cuantizar al ritmo |
| Humanizar | Notas ligeramente desplazadas sobre rejilla con curva suave | Humanizar notas |
| Transponer | Nota con flechas arriba/abajo | Transponer notas |

**Archivo** (mantener también texto en el menú Archivo: acciones poco
frecuentes y con consecuencias)

| Función | Símbolo | Tooltip |
|---|---|---|
| Nuevo | Hoja con esquina doblada y `+` | Proyecto nuevo |
| Abrir | Carpeta abierta u hoja con flecha entrando | Abrir proyecto |
| Guardar | Disquete estilizado u hoja sobre bandeja; punto turquesa/ámbar si hay cambios | Guardar proyecto |
| Exportar | Clip con flecha saliendo arriba/derecha; arco de progreso al exportar | Exportar audio |
| Importar | Clip con flecha entrando abajo/izquierda | Importar audio o MIDI |

**Dispositivos**

| Función | Símbolo | Tooltip |
|---|---|---|
| Sintetizador | Onda con dos perillas, o teclado mínimo con onda | Instrumentos sintetizadores |
| Sampler | Forma de onda en rectángulo con marcadores inicio/fin | Sampler |
| Batería | Cuatro pads redondeados 2×2 | Batería y percusión |
| Reverb | Altavoz/onda con arcos concéntricos decrecientes | Reverberación |
| Delay | Nota/onda repetida con opacidad decreciente | Eco / Delay |
| Chorus | Dos ondas casi iguales desfasadas | Chorus y modulación |
| Distorsión | Senoidal que se aplana en extremos | Distorsión y saturación |
| Filtro | Curva pasa-bajos que cae suavemente | Filtro |
| Puerta | Onda con puerta vertical que bloquea la parte baja | Puerta de ruido |
| Limitador | Onda tocando línea horizontal de techo | Limitador |
| Corrección de tono | Nota con flecha curva hacia línea de afinación | Corrección de tono |

**Varios**

| Función | Símbolo | Tooltip |
|---|---|---|
| Afinador | Diapasón o aguja sobre arco con marca central | Afinador |
| Tempo | Nota negra con `=` o metrónomo mínimo junto a BPM | Tempo en BPM |
| Tonalidad/escala | Nota con sostenido y rejilla/círculo de notas | Tonalidad y escala |
| Automatización | Línea quebrada con nodos sobre carril | Automatización |
| Modulación | Onda LFO con flecha a una perilla | Modulación |
| MIDI | Conector DIN circular con cinco puntos, o teclado mínimo | MIDI |
| Audio | Barras verticales simétricas de distinta altura | Audio |
| Favorito | Estrella; favorito = relleno ámbar | Marcar como favorito |
| Buscar | Lupa sin signo (no confundir con zoom) | Buscar |
| Ajustes | Engranaje de 6–8 dientes | Ajustes |
| Ayuda | `?` dentro de círculo | Ayuda |

### Implementación en JUCE
- Rejilla maestra **24×24**, área viva 20×20; escalar el `Path` al tamaño
  real con `AffineTransform`. Iconos con relleno+trazo: devolver
  `IconGeometry { Path stroke; Path fill; }`.
- Letras **M/S/Q/Ø** con una sola fuente/peso/tamaño óptico.
- **Vector propio > fuente de iconos:** identidad total, multicolor por
  estado, simplificación a 14–16 px, sin licencia externa. Mantener el
  sistema vectorial de 0.7 y ampliarlo; no mezclar familias.
- Tamaños: 14–16 px indicadores, 18–20 herramientas, 22–24 transporte,
  28–32 botones grandes. Área clicable ≥28×28 (transporte 32×32, táctil
  ~40×40). Coordenadas lógicas; no multiplicar por DPI a mano. Probar
  100/125/150/200 % en Windows.
- Caché: geometría `Path` siempre; imagen renderizada solo si hay cientos
  de iconos repintándose, con clave (id, tamaño físico, estado, versión de
  tema, color). Hover/foco se dibujan encima, no se cachean.
- Accesibilidad: nombre accesible = acción, no forma ("Silenciar pista",
  no "icono M"); estado en la descripción; roles botón/interruptor/grupo;
  notificar cambios de mute/solo/armar. Orden Tab lógico:
  menús → transporte → herramientas → pistas → mezclador → inspector.
- Diseño: trazo 1,8 uds. (2,1–2,3 a 14–16 px), terminaciones redondeadas,
  radio exterior 2 uds., huecos ≥2 uds., alineación óptica (play a la
  derecha, círculos mayores que cuadrados). Paleta semántica: grafito
  normal, turquesa selección, rojo solo grabar/armar, ámbar solo/favorito,
  coral mute, azul hielo congelar. Contraste iconos ≥3:1, texto ≥4,5:1;
  turquesa oscuro sobre claro o fondo turquesa con glifo blanco.
- Temas detallados: la geometría funcional **no cambia** entre temas;
  cambian paleta/fondo/ornamento fuera del área clicable. Bosque: hojas y
  madera en cabeceras/fondos, nunca convertir cada icono en hoja. Océano:
  peces/ballenas/algas/burbujas decorativos con opacidad baja. Estudio:
  mesa analógica grande clicable que abre el mezclador, pero botones reales
  planos y legibles; tornillos/texturas solo en marcos grandes.
- Pruebas: hoja de contacto a 14/16/18/24/32 px, escala de grises, DPI,
  solo teclado, Narrador de Windows, prueba con persona nueva sin tooltips.

Boceto original de dibujo (ver sección 8.1 para el sistema completo).


---

## 8. Código: cómo hacerlo (bocetos originales JUCE)

Estructura, no implementaciones completas. Regla de oro: nada de asignaciones,
bloqueos ni E/S en el hilo de audio; la UI publica fotos inmutables y el
callback solo lee atómicos/punteros intercambiados.

### 8.1 Sistema de iconos vectoriales
```cpp
enum class IconId { play, stop, record, loop, scissors, eq, folder };

juce::Path makeIconPath (IconId id)   // rejilla de diseño 24x24
{
    juce::Path p;
    switch (id)
    {
        case IconId::play:   // centro óptico: desplazado a la derecha
            p.addTriangle ({7.5f,5.0f}, {7.5f,19.0f}, {18.5f,12.0f}); break;
        case IconId::stop:
            p.addRoundedRectangle (6.0f, 6.0f, 12.0f, 12.0f, 1.5f); break;
        case IconId::record:
            p.addEllipse (6.0f, 6.0f, 12.0f, 12.0f); break;
        case IconId::loop:
            p.addArc (5.0f, 6.0f, 14.0f, 12.0f, -2.45f, 2.15f, true);
            p.startNewSubPath (18.2f, 5.2f);
            p.lineTo (19.4f, 9.0f); p.lineTo (15.7f, 8.2f); break;
        case IconId::scissors:
            p.addEllipse (4.5f, 15.0f, 5.0f, 5.0f);
            p.addEllipse (14.5f, 15.0f, 5.0f, 5.0f);
            p.startNewSubPath (7.0f, 15.5f);  p.lineTo (17.5f, 4.5f);
            p.startNewSubPath (17.0f, 15.5f); p.lineTo (6.5f, 4.5f); break;
        case IconId::eq:
            p.startNewSubPath (3.5f, 16.0f);
            p.cubicTo (7.0f,16.0f, 8.0f,7.0f, 12.0f,7.0f);
            p.cubicTo (16.0f,7.0f, 17.0f,13.0f, 20.5f,13.0f);
            p.addEllipse (10.7f, 5.7f, 2.6f, 2.6f); break;
        case IconId::folder:
            p.startNewSubPath (3.5f, 7.0f);
            p.lineTo (9.0f, 7.0f);  p.lineTo (11.0f, 9.0f);
            p.lineTo (20.5f, 9.0f); p.lineTo (20.5f, 18.0f);
            p.lineTo (3.5f, 18.0f); p.closeSubPath(); break;
    }
    return p;
}

void drawIcon (juce::Graphics& g, IconId id,
               juce::Rectangle<float> area, juce::Colour colour, bool filled)
{
    const auto path  = makeIconPath (id);
    const auto scale = juce::jmin (area.getWidth(), area.getHeight()) / 24.0f;
    const auto xf = juce::AffineTransform::scale (scale)
        .translated (area.getCentreX() - 12.0f * scale,
                     area.getCentreY() - 12.0f * scale);
    g.setColour (colour);
    if (filled) g.fillPath (path, xf);
    else g.strokePath (path,
             juce::PathStrokeType (area.getWidth() <= 16.0f ? 2.15f : 1.8f,
                 juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
             xf);
}
```
Botón accesible: derivar de `juce::Button`, `setTitle/setDescription/
setHelpText/setTooltip` con nombre + atajo; foco con anillo en `paint()`.

### 8.2 Registro único de comandos + paleta Ctrl+K
```cpp
struct Comando {
    juce::String id, nombreEs, nombreEn, categoria, descripcion;
    juce::KeyPress atajoPorDefecto;
    std::function<bool()> disponible;   // según contexto/selección
    std::function<void()> ejecutar;
};
// El registro alimenta: menús, clic derecho, tooltips, paleta, editor de
// atajos, ayuda contextual y tutoriales. Paleta: overlay con TextEditor +
// lista, búsqueda difusa sobre comandos/pistas/marcadores/presets/recientes,
// flechas + Enter, Esc cierra, atajo visible a la derecha.
```
JUCE: `ApplicationCommandManager`, `KeyPressMappingSet`,
`KeyMappingEditorComponent` con LookAndFeel propio; aviso de conflicto con
intercambio; exportar/importar XML. Dificultad media · valor altísimo.

### 8.3 Captura retrospectiva MIDI
```cpp
struct EventoCaptura { double ppq; juce::MidiMessage mensaje; };
// Anillo fijo por pista monitorizada (p. ej. 16384 eventos), escrito en el
// hilo MIDI sin asignar; la UI lo lee al pulsar Capturar.
class CapturaRetrospectiva {
    std::array<EventoCaptura, 16384> anillo;
    std::atomic<int> escritura {0};
public:
    void registrar (double ppq, const juce::MidiMessage& m) noexcept {
        anillo[(size_t) (escritura.fetch_add(1) & 16383)] = {ppq, m};
    }
    // En hilo de mensajes: reconstruir clip, cerrar notas colgadas,
    // longitud a potencia de dos compases, conservar pre-inicio.
};
```

### 8.4 Condiciones/probabilidad/ratchet por paso
```cpp
enum class Condicion { siempre, primeraVuelta, cadaAB, siAnterior,
                       siVecina, fill, noFill };
struct PasoGenerativo {
    float probabilidad = 1.0f;      // 0..1, se tira cada vuelta
    int repeticiones = 1;           // ratchet dentro del paso
    float curvaVelocidad = 0.0f;    // -1..1
    Condicion condicion = Condicion::siempre;
    int a = 1, b = 2;               // para cadaAB
};
// Evaluar con contador de vueltas por pista y RNG con semilla del clip:
// hash(semilla, pista, paso, vuelta) -> [0,1). Exportar = mismo resultado.
```
Euclidiano (Björklund): repartir K golpes en N pasos lo más uniforme
posible + rotación; ~20 líneas propias. Microtiming: offset en PPQ por
nota. Swing por pista: retraso = f(índice de paso) al programar eventos.

### 8.5 MIDI FX (arpegio/acorde/strum/eco)
```cpp
struct MidiFx {
    virtual ~MidiFx() = default;
    // Recibe notas del clip/entrada y emite eventos con muestra exacta.
    virtual void procesar (const juce::MidiBuffer& entrada,
                           juce::MidiBuffer& salida,
                           double ppqInicio, double ppqPorMuestra) = 0;
};
// Cadena: acorde -> arpegio -> eco. "Imprimir a clip" = procesar offline
// todo el clip y sustituir notas (deshacible).
```

### 8.6 Reverb de convolución y pantalla de ampli
```cpp
juce::dsp::Convolution convolucion;
void preparar (const juce::dsp::ProcessSpec& spec, const juce::File& ir)
{
    convolucion.prepare (spec);
    convolucion.loadImpulseResponse (ir, juce::dsp::Convolution::Stereo::yes,
        juce::dsp::Convolution::Trim::yes, 0,
        juce::dsp::Convolution::Normalise::yes);
}
// En audio: convolucion.process (ProcessContextReplacing) sobre bloque
// temporal; mezcla wet/dry fuera. Cargar/cambiar IR fuera del hilo de audio.
```

### 8.7 De-esser / EQ dinámica / mid-side
```cpp
// Detector: paso-banda 4-10 kHz -> BallisticsFilter (ataque/release)
// -> ganancia de reducción aplicada a peaking dinámico o split crossover.
// Mid/Side por muestra envolviendo cualquier efecto estéreo:
inline void aMidSide (float& l, float& r) noexcept {
    const float m = 0.5f * (l + r), s = 0.5f * (l - r); l = m; r = s;
}
inline void deMidSide (float& m, float& s) noexcept {
    const float l = m + s, r = m - s; m = l; s = r;
}
```
Multibanda: árbol `LinkwitzRileyFilter` + `dsp::Compressor` por banda.
Transitorios: seguidores rápido/lento, ganancia diferencial suavizada.

### 8.8 Referencia A/B y export con loudness
```cpp
// Bus de monitor separado del master; referencia excluida de export.
// Igualar por LUFS integrado del bucle: ganancia = objetivo - medido.
// Export dos pasadas: render -> medir LUFS/true-peak (oversampling 4x)
// -> ajustar ganancia/limitador -> re-render -> dither TPDF si 16 bits.
inline float ditherTpdf (juce::Random& rng) noexcept {
    return rng.nextFloat() - rng.nextFloat(); // triangular en [-1,1] LSB
}
```

### 8.9 Slicing y caja de ritmos
```cpp
// Análisis offline: flujo espectral con dsp::FFT + energía -> onsets con
// umbral/sensibilidad -> snap a cruce por cero -> zonas {inicio, fin}.
// Pad: capas por velocidad, cadena de efectos, grupo de choke (fade 3 ms),
// salida propia al mezclador; efectos solo cuando el pad suena.
```

### 8.10 Sintetizadores
```cpp
// FM por modulación de fase (estable): salida = sin(fase + indice * mod);
// 4 operadores, algoritmos propios, envolvente por operador.
// Wavetable: tabla[marco][muestra], mipmaps por octava, interpolación
// lineal entre marcos y muestras, unison con desafinación.
// Karplus-Strong: DelayLine de un periodo + ruido inicial + filtro en bucle.
```

### 8.11 Bounce/consolidar y punch
```cpp
// Render offline con el mismo grafo: bloques grandes, ThreadPool,
// AudioFormatWriter WAV float, cola de efectos + recorte por silencio,
// UndoManager. Punch: grabar continuo a temporal con pre-roll y recortar
// la vista a la zona; crossfade 5-20 ms en bordes.
```

### 8.12 CPU por pista, latencia y buffer rápido
```cpp
// Medir tiempo de proceso por pista con reloj monótono en el callback,
// publicar atómicos suavizados (cero asignaciones). Panel ordenable con
// Congelar/Apagar efectos junto a la pista cara.
// Barra de estado: "128 muestras · 48 kHz · ≈6 ms ida y vuelta" +
// semáforo en lenguaje llano. Menú de buffer 64..1024, presets
// Grabar/Mezclar; nunca cambiar en mitad de una toma.
```

### 8.13 Navegador con preescucha en tempo/tono
```cpp
// Panel con pestañas Sonidos/Efectos/Loops/Plantillas, filtro al escribir,
// AudioThumbnail para la onda, bus Preview propio (no pasa por master),
// flechas cambian y suenan al instante, Enter/arrastrar inserta.
// BPM/tonalidad de metadatos o nombre de archivo con distintivo "estimado";
// interruptor "Ajustar al proyecto" estira/transpone solo la preescucha.
// Favoritos/valoración/etiquetas/colecciones inteligentes = consulta
// guardada sobre índice JSON construido en hilo de fondo.
```

### 8.14 Historial de deshacer visible
```cpp
// UndoManager no expone la pila cómodamente: lista sombra propia
// {nombre en español, hora} alimentada al ejecutar cada acción;
// clic en un punto = repetir undo/redo hasta llegar. Exige que toda
// edición pase por acciones con nombre: "Dividir clip", no "Edit".
```

### 8.15 Layouts, paneles desacoplables y multimonitor
```cpp
// Layouts con nombre (Grabar/Editar/Mezclar/Letras), Alt+1..4: paneles
// visibles, tamaños, zoom, scroll; guardado automático + "Bloquear layout".
// Panel acoplado o DocumentWindow propia; guardar posición por monitor con
// Desktop::Displays; si el monitor desaparece, recolocar en pantalla
// visible. Botón "Traer todas las ventanas aquí".
// Responsive: puntos de corte por ancho; en portátil navegador/Info se
// pliegan a iconos con overlay, mixer como cajón inferior, scrollbars
// siempre que algo no quepa, nunca controles recortados.
```

---

## 9. Comodidad de uso (UX)

### Primera vez
- **Asistente saltable** de 4 pasos: idioma + Principiante/Avanzado, salida
  de audio con tono de prueba y medidor de micrófono, MIDI detectado,
  plantilla. Botón "Saltar y empezar"; reabrible desde Ayuda.
- **Pantalla de inicio:** recientes fijables con búsqueda, miniatura, tempo
  y fecha; archivos movidos en gris con "Localizar…", nunca borrar en
  silencio. Plantillas, demos y avisos en la misma pantalla.
- **Plantillas:** Vacío, Voz y pista, Beat, Guitarra, Podcast; "Guardar
  como plantilla" copia sin clips; en Principiante, 3 pasos guía cada una.
- **Guía principiante:** etiquetas de texto junto a iconos (nunca solo
  símbolos), panel Info inferior que explica lo que hay bajo el ratón con
  atajo y modificadores, menos densidad. Avanzado: iconos compactos, Info
  ocultable. F1 abre ayuda local en la sección exacta.
- **Estados vacíos que guían:** sin pistas "Arrastra un audio aquí o pulsa
  + Añadir pista"; sin resultados "Quitar filtros". Una acción principal.
- **Tutorial interactivo:** proyecto demo + pasos que se marcan al hacer la
  acción real, anillo turquesa sobre el control objetivo, salir sin perder.
  Empezar con "Tu primera canción en 5 pasos".
- **Consejo del día:** tarjeta en inicio, nunca popup; "Pruébalo" enlaza a
  la acción. **Actualizaciones:** JSON de versión en hilo de fondo, aviso
  no modal con novedades (changelog en la app) y enlace; no auto-instalar.
- **Idioma ES/EN:** `LocalisedStrings` + `TRANS()` en todo texto desde ya,
  aunque 0.9 salga solo en español; anchos de botón variables.

### Navegación y búsqueda
- **Paleta `Ctrl+K`** sobre el registro de comandos (ver 8.2).
- **Añadir pista rápido:** `+` siempre visible, `Ctrl+T` audio,
  `Ctrl+Shift+T` instrumento; la pista nueva nace armada con nombre editable.
- **Zoom:** `Ctrl+rueda` horizontal centrado en cursor, `Alt+rueda` altura
  de pistas, `Z` selección, `Shift+Z` todo, zoom suave animado.
- **Seguir cabezal:** Apagado/Página/Continuo; scroll manual lo pausa y
  aparece pastilla "Volver al cabezal" (no pelear con el usuario).
- **Mini-mapa:** tira sobre la regla con clips como bloques y rectángulo de
  vista arrastrable; en portátil compensa la falta de espacio.
- **Rueda/trackpad:** rueda scroll, `Shift+rueda` horizontal, `Ctrl+rueda`
  zoom garantizado (el pellizco no siempre llega como `mouseMagnify` en
  Windows/JUCE).
- **Editor de atajos** con conflictos y esquemas exportables (ver 8.2).
- **Versiones:** línea de tiempo sobre el autosave de 0.8: hora, tamaño,
  nota, "Abrir copia" (nunca sobrescribir el actual).
- **Nube:** diferir servidor propio; paso honesto: detectar carpeta
  sincronizada (OneDrive/Drive/Dropbox), estado visible, aviso de conflicto
  si el archivo cambió en disco. Comentarios locales anclados a
  compás/pista con resuelto/no resuelto, exportables en el proyecto.

### Edición
- **Historial de deshacer visible** (8.14) e **indicador de guardado**:
  pastilla ● Sin guardar / Guardando… / ✓ Guardado 19:42, clic abre
  Versiones. Nunca modal ni robar foco.
- **Arrastrar y soltar en todas partes:** archivos del Explorador, clips,
  reordenar pistas/efectos, presets sobre hueco crean pista; indicador
  turquesa, auto-scroll en bordes, Esc cancela.
- **Clic derecho** contextual desde el registro de comandos; nada importante
  *solo* en clic derecho en Principiante.
- **Doble clic consistente:** clip → editor; hueco → crear clip; cabecera →
  renombrar; regla → marcador; knob/fader → restablecer; valor → escribir.
- **Confirmar solo lo destructivo:** borrar clip/pista vacía sin
  confirmación + toast con Deshacer; confirmar pista con clips, sobrescribir,
  revertir, borrar preset propio, cerrar con cambios. Verbos claros:
  "Borrar pista y sus 4 clips".
- **Macros:** 8 por pista/grupo con rango/inversión por destino, renombrar,
  automatizables; en Principiante pre-mapeadas: Brillo, Espacio, Pegada.
- **Letras/teleprompter:** ventana separable para segunda pantalla, línea
  actual turquesa, siguiente gris, tamaño ajustable.
- **Afinador:** nota, cents con aguja, referencia 440 ajustable, sobre la
  entrada armada sin grabar.
- **Metrónomo completo:** sonidos (Click, Madera, Voz 1-2-3-4), acento en
  el 1, volumen/pan propios, cuenta atrás 0/1/2 compases con números
  grandes, solo grabando/solo cuenta/siempre, nunca en la mezcla exportada.

### Navegador y presets
Ver 8.13. Preescucha segura por bus propio con volumen recordado y parada
al insertar; favoritos/valoración/etiquetas/colecciones inteligentes.

### Rendimiento y dispositivos
Ver 8.12. **Configuración rápida de audio:** tarjeta con salida, entrada,
frecuencia, prueba de sonido y medidor de micrófono en la misma vista;
selector propio estilo Jzare; recordar dispositivo por nombre y caer a la
salida por defecto avisando si desaparece. **Autodetección MIDI:** toast
"Teclado detectado: ¿usarlo para tocar?"; al desconectar, marcar "no
conectado" sin perder la asignación.

### Accesibilidad
- **Escala de interfaz** 90/100/115/130/150 % sobre tokens de diseño;
  probar 1366×768 al 130 %. **Texto grande** separado, objetivos 36–40 px
  en Principiante.
- **Alto contraste** dentro de la identidad blanco/turquesa: bordes marcados,
  foco grueso, estados con icono+texto (● + "REC"), respetar contraste de
  Windows.
- **Lector de pantalla:** `createAccessibilityHandler()` con rol/nombre/
  valor/acciones en español, anuncios de cabezal al reproducir/parar/grabar
  desactivables; empezar por transporte, pistas y diálogos; probar con
  Narrador. Trabajo continuo, no un interruptor.
- **Táctil/lápiz:** objetivos grandes, long-press = clic derecho, un dedo
  mueve clip, dos scroll/zoom, lápiz para automatización con presión.
  Ninguna función exclusiva de gesto.

### Layouts y ventanas
Ver 8.15: layouts Grabar/Editar/Mezclar/Letras, paneles desacoplables,
multimonitor con rescate de ventanas, responsive portátil/escritorio.

---

## 10. Lista priorizada para 0.9.0

**Hacer primero (alto valor, riesgo bajo):**
1. Registro único de comandos + paleta `Ctrl+K` + tooltips con atajo +
   panel Info contextual
2. Pantalla de inicio (recientes fijables, plantillas) + asistente saltable
3. Indicador de guardado + historial de deshacer visible + versiones UI
4. Captura retrospectiva MIDI
5. Bounce/consolidar + punch/bucle/overdub/input quantize
6. MIDI FX (arpegio, acorde, strum, eco) con imprimir a clip
7. Probabilidad/ratchet/condiciones + euclidiano/polirritmia +
   microtiming/swing por pista
8. Reverb de convolución con IR propias
9. De-esser + EQ dinámica + mid/side
10. Referencia A/B igualada en volumen
11. Export por lote con presets LUFS y dither
12. Modo DJ crossfader + cue
13. Clic derecho/doble clic consistentes, confirmar solo lo destructivo,
    estados vacíos, zoom/seguir cabezal/mini-mapa, añadir pista rápido
14. Latencia visible + buffer rápido + autodetección MIDI
15. Escala de interfaz + ES/EN preparado + actualizaciones/novedades

**Segunda oleada:** navegador con preescucha en tempo/tono y
favoritos/etiquetas/colecciones · CPU por pista con congelar · layouts y
paneles desacoplables · editor de atajos · metrónomo completo · afinador ·
letras/teleprompter · macros · caja de ritmos por pad · slicing ·
multisample · wavetable · FM · multibanda · transitorios · mapa de
tempo/compás/tonalidad · setlist · podcast · talkback/cue · consejo del
día · un tutorial interactivo.

**Prototipo o aplazar con honestidad:** editor de tono nota a nota y flex
polifónico completos (calidad difícil) · amplificador fiel a circuitos ·
insert de hardware/reamping e instrumento externo (dependen de hardware y
PDC impecable) · modelado físico más allá de cuerda pulsada · nube propia y
colaboración en tiempo real (0.9: carpeta sincronizada + comentarios
locales) · lector de pantalla completo (empezar por transporte/pistas/
diálogos) · detección automática perfecta de tempo/tono (empezar por
metadatos).

**Reglas de oro 0.9:** toda función nueva debe poder deshacerse, guardarse
en el proyecto y renderizarse igual offline que en tiempo real; el azar del
secuenciador lleva semilla; todo texto pasa por traducción desde el primer
día; la geometría de iconos no cambia entre temas.

---

## Fuentes

Funciones y cómo las implementan:
- Captura retrospectiva: https://edu.garnishmusicproduction.com/capture-with-push/ · https://good-looking-out.github.io/tutorials/ableton-live/midi-creation-recording-and-editing/how-to-capture-midi-in-ableton-live/
- Bounce/consolidar: https://isotonikstudios.com/creative-bouncing-in-ableton-live-techniques-that-open-up-your-workflow/
- Punch/bucle: http://taylor.cakewalk.com/Documentation?product=SONAR%20X3&language=3&help=Recording.26.html
- Editor de tono: https://www.steinberg.help/r/cubase-pro/14.0/en/cubase_nuendo/topics/sample_editor_variaudio/sample_editor_variaudio_segments_segmenting_monophonic_audio_t.html
- Flex time: https://support.apple.com/en-ca/guide/logicpro/lgcp15968647/mac
- MIDI FX: https://music-prod.com/tutorials/logic-pro/how-to-use-midi-fx-in-logic-pro · https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/pianoroll_menu.htm
- Batería/sampler/slicing: https://www.bitwig.com/userguide/latest/synth/ · https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/generator_plugins.htm
- Síntesis: https://wearethemusicmakers.co/learn/fm-synthesis-explained · https://en.wikipedia.org/wiki/Karplus-Strong_string_synthesis
- Convolución/IR: https://www.manua.ls/presonus/studio-one-5/manual?p=355 · https://brendanjameslynskey.github.io/Plugin_Example_Reverb/
- Mezcla/master: https://support.apple.com/en-au/guide/logicpro-ipad/lpip252cc9d2/ipados · https://majormixing.com/what-is-mid-side-encoding/ · https://help.cakewalk.com/hc/en-us/articles/60835077901977-Export-Projects-in-Cakewalk-Sonar
- Condiciones/probabilidad: https://www.manual.nz/elektron/digitakt/manual?p=38 · https://www.knobwerk.com/en/synthesis/plocks-and-conditions · https://www.bitwig.com/userguide/latest/operators/
- Hardware/monitorización: https://www.reaper.fm/guides/ReaEffectsGuide.pdf · https://musictech.com/tutorials/the-control-room-in-cubase-9-5/
- Directo/DJ/podcast: https://www.soundonsound.com/techniques/studio-one-show-page-revisited · https://www.ableton.com/en/manual/mixing/ · https://www.hanna-eng.com/guides/podcast-loudness/

Símbolos e iconos:
- FL Playlist/herramientas: https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/playlist.htm
- Cakewalk controles de pista: https://legacy.cakewalk.com/Documentation?product=SONAR&language=3&help=Tutorial1.6.html
- REAPER Quick Start: https://www.reaper.fm/guides/REAPER%20Quick%20Start.pdf
- JUCE Graphics/Path: https://docs.juce.com/develop/classjuce_1_1Graphics.html · https://docs.juce.com/master/classjuce_1_1Path.html
- JUCE accesibilidad: https://docs.juce.com/master/namespacejuce.html
- Microsoft iconografía: https://learn.microsoft.com/windows/apps/design/style/iconography/app-icon-design

Comodidad/UX:
- Ableton primeros pasos/Info: https://www.ableton.com/es/manual/first-steps/
- Studio One inicio/plantillas: https://support.presonus.com/hc/en-us/articles/210050353-Studio-One-3-Start-Page · https://pae-web.presonusmusic.com/downloads/products/pdf/Studio_One_6_Quick_Start_Guide_EN.pdf
- Cakewalk Quick Start/screensets: https://taylor.cakewalk.com/Documentation?product=CakewalkSonar&language=3&help=Views.02.html · http://taylor.cakewalk.com/Documentation?product=Cakewalk&language=4&help=WindowManagement.08.html
- Bitwig comandos/navegador: https://muted.io/bitwig-keyboard-shortcuts/ · https://www.BITWIG.com/userguide/latest/common_browser_elements/
- FL Browser: https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/browser.htm
- Cubase historial/autosave/metrónomo: https://steinberg.help/cubase_ai/v11/en · https://www.steinberg.help/r/cubase-pro/16.0/en/cubase_nuendo/topics/settings_dialog/settings_dialog_transport_metronome_tab_r.html?contentId=Dmb19~v00J6mT_u07p94vw
- REAPER historial/rendimiento: https://hoard.reaperaccessibility.com/Documentation%20and%20Product%20Layouts/reaper-manual-text-v1.0.htm
- Ableton macros: https://www.Ableton.com/en/live-manual/11/instrument-drum-and-effect-racks/
- Logic accesibilidad/metrónomo: https://support.apple.com/en-ca/guide/logicpro/lgcpefb6766e/mac · https://support.apple.com/en-ca/guide/logicpro/lgcpe1d6118e/mac
- JUCE: https://docs.juce.com/master/classjuce_1_1TooltipWindow.html · https://docs.juce.com/master/juce__LocalisedStrings_8h.html · https://docs.juce.com/master/classjuce_1_1AudioDeviceManager.html · https://docs.juce.com/master/classjuce_1_1MouseInputSource.html · https://docs.juce.com/develop/namespacejuce_1_1dsp.html
