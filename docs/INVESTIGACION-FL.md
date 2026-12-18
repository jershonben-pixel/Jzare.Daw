# Investigación: lista de reproducción (playlist) y mezclador estilo FL

Qué hace cada función y cada elemento de las tres capturas de referencia
(playlist etiquetada A–I, mezclador anotado en detalle y mezclador
etiquetado A–K en diseño compacto), sin excepción: para qué sirve, por
qué está en esa posición, qué comandos ocupa, qué símbolo usa, qué
gestos acepta y cómo copiar la misma forma y distribución con el estilo
propio de Jzare DAW (C++/JUCE 8, un solo `Main.cpp`, Windows): blanco
minimalista, líneas turquesa, botones de solo símbolo con tooltip en
español (excepto Archivo/Insertar/Opciones), estados por color ya
definidos en la investigación de pistas (turquesa activo, ámbar solo,
rojo solo armar/grabar, coral silenciado, azul hielo congelado) y pie
de crédito. Texto original; la referencia se describe de forma genérica
("el DAW profesional de referencia") y las etiquetas de Jzare van en
español.

## Por qué este diseño funciona (la idea general)

Este DAW nació como secuenciador por pasos y creció a DAW completo, y su
interfaz conserva dos ideas madre que explican casi todas las posiciones:

1. **Ventanas libres y acoplables, no una sola pantalla fija.** Playlist,
   rack de canales, piano roll y mezclador son ventanas que se abren,
   cierran, redimensionan y acoplan. Por eso cada ventana lleva su propio
   menú, su barra de herramientas y sus botones de ventana: el usuario
   compone su escritorio (una pantalla: todo apilado; dos pantallas:
   playlist en una, mezclador en la otra). En Jzare esto se traduce en
   paneles desacoplables con rescate multimonitor (ya previsto en 0.9) y
   layouts guardados; el modo FL debe abrir playlist + mezclador como
   paneles hermanos, no como pestañas excluyentes.
2. **Todo es un clip en una rejilla, y todo canal suena por un insert.**
   La playlist no distingue pista de audio, MIDI o automatización: cualquier
   clip (patrón, audio, automatización) vive en cualquier fila. Y ningún
   instrumento suena "directo": cada canal del rack apunta a un canal
   insert del mezclador, donde vive su cadena de efectos. Por eso el
   mezclador tiene tantos inserts numerados (1–125 aprox.) y por eso los
   envíos se dibujan abajo como matriz: el ruteo es libre, no jerárquico.
   Copiar la forma sin copiar esta idea daría una foto bonita que no se
   siente igual; en Jzare el modo FL debe permitir clip de patrón, audio y
   automatización en la misma fila, y cada pista FL apunta a un insert.

Consecuencias de diseño que se repiten en ambas ventanas:

- **Controles pequeños y densos, pero con estado siempre visible:** punto
  encendido = activo. La densidad permite ver 20+ canales sin scroll; el
  precio es precisión de ratón, compensado con rueda, arrastre fino con
  Shift y edición numérica con doble clic.
- **La selección manda:** un canal seleccionado (resaltado) y los envíos,
  el panel de efectos y el inspector muestran siempre ese canal. No hay
  que abrir nada por canal: clic y todo el panel derecho cambia.
- **El color es información, no decoración:** verde = encendido/suena,
  amarillo/naranja = seleccionado o advertencia, rojo = grabar/clip.
  En Jzare se mapea a turquesa/ámbar/rojo-coral sin cambiar la lógica.

## Parte 1 — Playlist (captura A–I)

Anatomía: barra de título y herramientas arriba (A–D), cabeceras de fila
a la izquierda (E–F), rejilla de clips al centro (G–H) y regla de
compases arriba de la rejilla (I). Es la vista de arreglo: el tiempo va
de izquierda a derecha en compases, cada fila es una "pista" libre.

### A — Botón de menú de la playlist

- **Qué hace:** abre el menú propio de la ventana: archivo (abrir/guardar
  arreglo), edición (cortar/copiar/pegar clips, seleccionar todo),
  herramientas, vista (zoom, rejilla, mostrar/ocultar), opciones de
  ajuste (snap), marcadores, renderizar selección, etc.
- **Por qué ahí:** esquina superior izquierda, el primer sitio donde el
  ojo busca "menú" en Windows; cada ventana libre lleva el suyo porque no
  hay barra global que lo contenga todo.
- **Comando:** F5 abre/cierra la playlist en la referencia; el menú se
  abre con clic o Alt+F en su ventana. En Jzare: F5 en modo FL, y el
  menú se integra además en Archivo/Insertar/Opciones para no duplicar.
- **Símbolo:** triángulo/flecha pequeña de menú. Jzare: chevrón turquesa
  en botón 24×24 con tooltip "Menú de la lista (F5)".

### B — Barra de herramientas de edición

Fila de iconos que cambia el modo del ratón sobre la rejilla. Es el
corazón del flujo: en este DAW no se selecciona herramienta con menús,
se pulsa una tecla y se pinta. De izquierda a derecha en la captura:

1. **Dibujar (lápiz):** clic coloca un clip del patrón/audio elegido con
   ajuste a la rejilla; arrastrar lo extiende; clic derecho sobre un clip
   lo borra. Comando **P**. Es la herramienta por defecto porque el flujo
   principal es "pintar patrones en la línea de tiempo".
2. **Pintar (brocha):** arrastrar pinta clips repetidos seguidos, como
   pintar con brocha; ideal para repetir un patrón de batería 16 compases.
   Comando **B**. Diferencia con dibujar: dibujar coloca de uno en uno y
   permite redimensionar; pintar rellena.
3. **Borrar (goma):** clic o arrastrar elimina clips tocados. Comando
   **D**. Existe además del clic derecho porque borrar en masa con
   arrastre es mucho más rápido.
4. **Silenciar clip (altavoz tachado):** clic sobre un clip lo silencia
   sin borrarlo (se ve atenuado con X); otro clic lo reactiva. Comando
   **T**. Sirve para probar arreglos (quitar el coro sin perderlo).
5. **Deslizar / slip (flechas horizontales):** arrastrar un clip mueve su
   contenido interno sin mover su posición en la rejilla (cambia qué parte
   del audio/patrón suena dentro de la ventana del clip). Comando **S**.
   Imprescindible para ajustar el inicio de una toma grabada.
6. **Cortar / slice (cuchilla):** clic corta el clip en ese punto;
   arrastrar en diagonal corta varios clips a la vez siguiendo la línea.
   Comando **C**. El corte diagonal es firma de este DAW: permite cortar
   toda una sección con un gesto.
7. **Seleccionar (rectángulo punteado):** arrastrar marca una zona de
   tiempo y filas; todo lo dentro queda seleccionado para mover, copiar,
   borrar o renderizar. Comando **E**. Ctrl+arrastrar con cualquier
   herramienta también selecciona (atajo universal).
8. **Zoom (lupa):** arrastrar encuadra la zona a ampliar; clic amplía,
   Alt+clic reduce. Comando **Z**. Además rueda con Ctrl = zoom
   horizontal, Alt+rueda = zoom vertical en la referencia.
9. **Reproducir desde aquí (altavoz):** clic en la rejilla reproduce
   desde ese punto sin mover el cabezal de edición; arrastrar "scrubea"
   (escucha mientras se mueve). Comando **Y**. Sirve para auditar un
   punto concreto sin perder la posición de trabajo.

- **Por qué en fila arriba:** son modos excluyentes del ratón; verlos
  todos con el activo resaltado evita el error clásico de "pinté cuando
  quería borrar". Están pegados a la rejilla porque se cambian decenas de
  veces por minuto, casi siempre por teclado (P/B/D/T/S/C/E/Z/Y están
  bajo la mano izquierda si la derecha lleva el ratón).
- **Gestos comunes:** clic derecho con dibujar/pintar borra; Shift+
  arrastrar un clip lo copia; Alt+arrastrar ignora el ajuste a rejilla;
  Ctrl+arrastrar selecciona zona; doble clic en clip de patrón abre el
  piano roll/rack, en clip de audio abre sus propiedades.
- **En Jzare:** misma fila, iconos vectoriales turquesa, activo relleno
  turquesa suave, tooltip "Dibujar (P)" etc. Las teclas P/B/D/T/S/C/E/Z/Y
  solo actúan con la playlist enfocada para no chocar con comandos
  globales; se registran en el registro de comandos 0.9 y aparecen en
  Ctrl+K y en el editor de atajos.

### C — Indicadores de ajuste y vista (snap / stretch / foco)

Junto a las herramientas, la captura muestra controles de ajuste:
rejilla de snap (a qué fracción se pegan los clips: compás, 1/2, 1/4,
1/8, sin ajuste…), modo stretch (al redimensionar un clip de audio, se
estira en tiempo en vez de recortar), "zero-cross" (los cortes buscan el
cruce por cero para no hacer clic) y el nombre del clip/patrón activo.

- **Por qué ahí:** son modificadores de las herramientas B; deben verse
  antes de pintar, no escondidos en un menú. El snap es el ajuste que más
  se cambia (pintar a compás, luego afinar a 1/16).
- **Comandos:** en la referencia el snap se cambia con el menú y con
  Backspace para alternar ajuste sí/no en varios contextos; Shift+4/5/6
  cambian resolución en piano roll. En Jzare: menú desplegable de snap +
  tecla Q para alternar ajuste, documentado en tooltip.
- **En Jzare:** tres botones símbolo (imán = snap con valor, flechas
  opuestas = stretch, onda con punto = zero-cross) + selector del clip
  activo con su color. Estado persistente por proyecto.

### D — Título de la ventana y clip activo

- **Qué hace:** muestra "Playlist" y el nombre del patrón/clip que se
  pintará al dibujar; clic en el nombre abre el selector de patrones.
  A la derecha, minimizar/maximizar/cerrar de la ventana libre.
- **Por qué ahí:** en un sistema de ventanas libres, el título dice qué
  ventana es y, de paso, con qué "tinta" se pinta; evita pintar el patrón
  equivocado, el error más común del flujo por patrones.
- **En Jzare:** título "Lista" + pastilla con color y nombre del clip
  activo, clic abre buscador de clips/patrones (reutiliza el navegador
  0.9 con preescucha).

### E — Cabeceras de fila (Track 1, Track 2…)

- **Qué hace:** cada fila tiene nombre editable (doble clic), color,
  icono opcional y menú contextual (clic derecho): renombrar, color,
  agrupar con la fila de arriba, bloquear a un tipo de contenido
  (solo audio/solo patrón), insertar/borrar fila, altura, etc. Arrastrar
  la cabecera reordena filas; arrastrar su borde inferior cambia la
  altura de esa fila; Alt+rueda sobre cabeceras cambia altura de todas.
- **Por qué a la izquierda y anchas:** la fila es libre (no es "pista de
  batería", es un carril), así que el nombre y el color son la única
  identidad; el ancho da sitio al nombre completo y al punto de mute (F)
  sin tapar clips.
- **Agrupar filas:** las filas agrupadas se pliegan bajo la primera y se
  silencian/mueven juntas; es la forma de organizar un arreglo grande sin
  carpetas de pistas clásicas.
- **En Jzare:** cabecera 150–190 px, nombre + color de fila, menú
  contextual en español con las mismas opciones, reordenar arrastrando,
  altura por fila persistente, grupos plegables con triángulo.

### F — Punto de silencio de fila (mute dot)

- **Qué hace:** el punto verde a la derecha de la cabecera silencia o
  activa toda la fila; Alt+clic lo convierte en solo (silencia las demás);
  clic derecho abre opciones de solo/mute de grupo. Apagado = fila
  silenciada y clips atenuados.
- **Por qué un punto y no un botón M:** ocupa 10 px, se lee de un vistazo
  en columna (todas las filas alineadas forman una columna de luces), y
  el gesto es el mismo que en el rack de canales y el mezclador: un
  lenguaje único de "luz = suena". Esa consistencia entre ventanas es
  gran parte de la comodidad.
- **En Jzare:** punto 12 px turquesa encendido / gris apagado / ámbar en
  solo, área clicable 24×24, tooltip "Silenciar fila — Alt+clic: solo".
  Mismo punto en rack y mezclador del modo FL.

### G — Clip de audio (y clips en general)

- **Qué hace:** bloque con nombre y forma de onda; se mueve arrastrando,
  se recorta por los bordes, se estira con stretch, se corta con la
  cuchilla, se silencia con T, doble clic abre propiedades (tono, tiempo,
  envolvente de volumen/paneo, inversión, normalizar…). Los clips de
  patrón muestran mini-notas en vez de onda; los de automatización, su
  curva. Clic en la esquina superior abre su menú (hacer único, fusionar,
  renderizar, etc.). "Hacer único" clona el clip para editarlo sin tocar
  los demás que comparten fuente: clave en un sistema donde el mismo
  patrón se repite 32 veces.
- **Por qué la onda dentro del clip:** se edita viendo el contenido; el
  nombre en la cabecera del clip identifica la fuente compartida.
- **Gestos:** Shift+arrastrar copia; Alt+arrastrar sin snap; Ctrl+
  arrastrar el borde estira; rueda sobre el clip con Alt ajusta ganancia
  en algunas vistas; Delete borra selección; Ctrl+B duplica a la derecha
  (comando muy usado en la referencia para repetir secciones).
- **En Jzare:** mismo modelo (fuente compartida + "hacer único"), onda o
  mini-notas según tipo, menú de clip en español, Ctrl+B duplicar.

### H — Rejilla de clips

- **Qué hace:** lienzo tiempo × filas con líneas de compás y subdivisión
  según zoom y snap; fondo alterno por compás para leer secciones;
  marcadores de tiempo arriba (intro, coro…) que también sirven para
  saltar y para exportar por secciones.
- **Por qué rejilla visible siempre:** el flujo es pintar patrones
  alineados; la rejilla es la referencia visual del snap. Sin ella, el
  ajuste sería invisible y frustrante.
- **En Jzare:** rejilla turquesa muy suave sobre blanco, compás más
  marcado, subdivisión según snap, marcadores reutilizando los de 0.8.

### I — Regla de compases

- **Qué hace:** números de compás; clic coloca el cabezal, arrastrar crea
  selección de tiempo (bucle), clic derecho añade marcador; la zona
  seleccionada se tiñe y define bucle y exportación.
- **Por qué arriba:** es el eje tiempo compartido con piano roll y demás
  ventanas; mismo sitio en todas = memoria muscular.
- **Comandos:** espacio reproducir/parar, Ctrl+espacio desde el inicio en
  algunos contextos, L alterna bucle en la referencia según ventana.
  En Jzare se mantiene el transporte ya definido y se documenta en
  tooltip de la regla.

## Parte 2 — Mezclador (capturas anotada y A–K)

Anatomía: barra superior con menú y diseño (layout), canales insert en
columna estrecha repetida (master a la izquierda, inserts numerados,
envíos a la derecha), y panel derecho con la cadena de efectos del canal
seleccionado, inspector y entradas/salidas. La clave: **un solo canal
seleccionado manda**; el panel derecho siempre muestra ese canal.

### Barra superior del mezclador

- **Menú del mezclador:** opciones de la ventana: diseño (layout),
  acoplar, guardar estado, rutas, latencia, etc. Esquina superior
  izquierda, igual que en playlist (A). Comando **F9** abre/cierra el
  mezclador en la referencia.
- **Mostrar panel de efectos (Show FX panel):** alterna el panel derecho
  de slots; ocultarlo da más ancho a los canales. Por qué arriba: es un
  cambio de vista global de la ventana, no de un canal.
- **Menú de diseño (Mixer layout menu, "Compact"):** elige densidad:
  compacto (muchos canales estrechos, medidor fino), amplio (canales
  anchos con nombre completo), extra grande, etc. La captura A–K es el
  compacto. Por qué existe: con 125 inserts, o ves muchos o ves detalle;
  el usuario cambia según tarea (mezclar 8 canales vs buscar uno entre
  100). En Jzare: tres densidades (Compacto/Normal/Amplio) con el mismo
  orden de controles, solo cambia ancho y qué etiquetas se muestran.
- **Botones de ventana y título:** "Mixer – Insert 2" / "Mixer – Send
  FROM": el título dice qué canal está seleccionado o desde cuál se
  envía; refuerza la idea de selección única.

### Docks izquierdo y derecho (Left dock / Right dock)

- **Qué hacen:** zonas donde ciertos canales quedan fijos y no se mueven
  con el scroll horizontal: típicamente el master a la izquierda y los
  envíos (sends) a la derecha. En la captura, master + inserts 1–18 en
  el centro desplazable y 100–103 (envíos) a la derecha.
- **Por qué:** el master y las reverbs de envío se consultan siempre;
  si se fueran con el scroll, mezclar sería perseguir canales. Es el
  equivalente a "congelar paneles" de una hoja de cálculo.
- **Gestos:** arrastrar un canal a un dock lo fija; menú contextual del
  canal: "acoplar a la izquierda/derecha/centro". El separador entre
  docks se arrastra para dar más o menos sitio.
- **En Jzare:** master fijo a la izquierda siempre; envíos A/B y retornos
  fijos a la derecha; cualquier insert puede fijarse a un dock; scroll
  horizontal solo en el centro, con rueda sobre la barra de canales.

### Master (Master track)

- **Qué hace:** canal final por el que pasa todo; su cadena de efectos es
  la del bus master (limitador, etc.), su fader es el volumen general y
  su medidor es la referencia de clipping de la mezcla.
- **Por qué primero a la izquierda:** se lee como inicio de la cadena en
  el orden de lectura occidental y queda en el dock para no perderse.
  En otros DAW va a la derecha; aquí la convención es izquierda y copiarla
  importa para la memoria muscular del modo FL.
- **En Jzare:** master a la izquierda con logo Jzare, cadena propia,
  medidor con true-peak y LUFS de 0.8 integrados.

### Inserts numerados (Insert mixer tracks) — A, B, C, D, E

Cada columna es un canal insert idéntico; en la captura A–K: A = nombre/
número del canal, B = medidor, C = punto de mute/solo, D = paneo,
E = fader. De arriba abajo en la captura anotada:

1. **Nombre y número (A):** "Insert 2", renombrable con doble clic,
   color e icono propios; clic selecciona el canal (resaltado) y el panel
   derecho pasa a mostrarlo. Arrastrar el nombre reordena canales;
   Alt+flechas mueve el seleccionado. Por qué arriba: identidad primero,
   como la cabecera de pista.
2. **Medidor (B, Selected meter):** barra vertical de nivel con pico;
   en el canal seleccionado se ve más grande/detallado. Verde→amarillo→
   rojo; clic reinicia el indicador de pico/clip. Por qué junto al fader
   y vertical: se compara nivel entre canales de un vistazo en columna,
   igual que el fader que lo controla.
3. **Mute/solo (C):** punto verde = canal activo; clic silencia,
   Alt+clic solo, clic derecho menú de solo. Mismo lenguaje de punto que
   la playlist (F): consistencia entre ventanas.
4. **Paneo (D, Panning):** perilla pequeña; arrastrar vertical u
   horizontal según ajuste, Ctrl+clic o doble clic centra, rueda ajusta
   fino. Por qué encima del fader: es el segundo control más usado tras
   el volumen; agruparlos crea la "zona de mezcla" del canal.
5. **Fader de nivel (E, Level fader):** volumen del canal en dB; arrastrar,
   rueda para fino, doble clic o Ctrl+clic a 0 dB, clic derecho para
   escribir valor o enlazar a controlador/automatización. La altura del
   fader/medidor es ajustable arrastrando su borde (Fader/Meter height en
   la captura): más alto = más precisión y mejor lectura de niveles.
   Por qué fader vertical largo: es el control principal; la precisión
   de un fader largo no la da una perilla.
6. **Invertir fase (Invert phase):** botón que invierte la polaridad del
   canal; para corregir micrófonos enfrentados o capas que se cancelan.
   Por qué en el canal y no en un efecto: es corrección de señal, debe
   estar antes de la cadena y siempre a mano al grabar.
7. **Intercambiar estéreo (Swap stereo):** cruza L y R; para tomas con
   canales cruzados o diseño sonoro. Junto a fase porque ambos son
   "correcciones de canal" previas a efectos.
8. **Separación estéreo (Stereo sep):** perilla que estrecha (a mono) o
   ensancha la imagen estéreo del canal; en la referencia va de -100%
   (invertido/ensanchado extremo) a mono. Es mezcla, no efecto: por eso
   vive en el canal. En Jzare se conecta con el ensanchador nativo ya
   existente, como control de canal.
9. **Desactivar todos los efectos (Disable all FX):** interruptor que
   apaga la cadena completa del canal sin tocar cada slot; para comparar
   con/sin procesado (A/B) al instante. Estado visible con luz.
10. **Compensación de latencia (Latency comp):** muestra/ajusta la
    latencia que los efectos del canal añaden y que el motor compensa
    retrasando los demás canales (PDC). Clic abre el detalle por slot;
    permite desactivar la compensación de ese canal (útil en directo).
    Por qué visible: un efecto con latencia descoloca la mezcla si no se
    compensa; ver el número evita "suena raro y no sé por qué".
11. **Armar grabación (Record arm):** punto rojo que arma ese insert para
    grabar su entrada de audio a la playlist; varios inserts pueden
    grabar a la vez (multipista). Por qué en el mezclador: la entrada
    física se asigna al insert, así que armar vive donde vive la entrada.
12. **Interruptor de envío (Send switch) y matriz de envíos:** la fila
    inferior de puntos es la matriz de ruteo: con un canal seleccionado,
    clic en el punto bajo otro canal crea un envío desde el seleccionado
    hacia ese canal; la perilla que aparece (Audio send level) regula
    cuánto se envía; clic derecho sobre el punto lo convierte en
    sidechain (la señal no suena, solo controla efectos del destino,
    p. ej. el compresor que baja con el bombo) o lo elimina. La línea
    curva dibujada (Send link) muestra el envío activo del canal
    seleccionado. Por qué abajo y como matriz: con ruteo libre entre 125
    canales, una matriz de puntos es la única forma de ver y crear envíos
    sin abrir menús por canal; abajo porque es lo último de la cadena
    (salida del canal) y no estorba a fader/paneo.
13. **Canal seleccionado (Selected track):** resaltado con marco y nombre
    en el título; flechas izquierda/derecha o clic cambian la selección;
    todo el panel derecho y la matriz de envíos se refieren a él. Por qué
    selección única: el panel de efectos es uno solo y grande, en vez de
    125 mini-paneles ilegibles.

### Panel derecho: cadena de efectos (H, J, K)

- **Slots 1–10 (H):** diez ranuras en serie por canal; clic en una vacía
  abre el selector de efectos, clic en una ocupada abre su ventana,
  arrastrar reordena, clic derecho: reemplazar, guardar preset, copiar/
  pegar efecto, etc. Diez porque la cadena típica (EQ, comp, de-esser,
  saturación, delay, reverb…) cabe sin scroll y el límite obliga a
  ordenar; en Jzare se mantiene 10 en modo FL para copiar la forma,
  aunque el motor permita más internamente en otros modos.
- **Mezcla wet/dry por slot (FX wet mix, J):** perilla a la derecha de
  cada slot que mezcla efecto con señal seca; permite reverb en paralelo
  sin envío. Doble clic a 100%.
- **Activar/desactivar por slot (Disable FX, K):** punto verde por slot;
  clic apaga ese efecto sin quitarlo (A/B por efecto). Mismo lenguaje de
  punto.
- **Por qué panel derecho y no sobre el canal:** los nombres de efecto
  necesitan ancho; un panel único para el canal seleccionado da nombres
  completos, perillas wet y estado sin estrechar los canales.

### Inspector de canal (Track inspector / Track Properties)

- **Qué hace:** mini-EQ de 3 bandas (graves/medios/agudos) con curva
  dibujada y perillas, más propiedades del canal; "Hide faders" oculta
  los faders del inspector para ganar sitio. Es un EQ rápido de canal,
  previo/independiente de los slots.
- **Por qué ahí:** ajustar tono básico no debería costar un slot ni abrir
  una ventana; la curva visible enseña qué se está haciendo.
- **En Jzare:** mini-EQ turquesa con curva arrastrable (3 nodos), valores
  en dB, doble clic a plano; se guarda por canal y entra en la cadena
  antes de los slots, declarado en el tooltip.

### Entrada y salida de audio (Audio Input / Audio Output, I)

- **Entrada (arriba del panel):** selector de la entrada física de la
  interfaz que alimenta este insert (para grabar guitarra/voz por ese
  canal, con su cadena sonando en monitoreo). "(none)" = sin entrada.
- **Salida (abajo, I):** selector de salida física del canal (por defecto
  al master; puede ir a otra salida de la interfaz para monitores,
  auriculares o grabación externa), con botón Post (envío post-fader) y
  el indicador PDC junto a él.
- **PDC:** muestra la latencia compensada del canal en muestras/ms;
  clic permite ajustar/desactivar. Junto a la salida porque la
  compensación se aplica al salir del canal.
- **Por qué entrada arriba y salida abajo:** se lee el flujo de señal de
  arriba a abajo: entra → slots → inspector → sale. El panel entero es
  el diagrama del canal.
- **En Jzare:** selectores con nombres de dispositivo en español,
  entrada mono/estéreo por canal (conecta con la grabación corregida en
  0.9.1: todas las entradas habilitadas), salida a master o física,
  PDC visible en ms reutilizando el PDC de 0.8.

### F y G en la captura A–K (zona inferior del canal)

- **F — Armar / entrada:** el punto inferior con símbolo de grabación
  (record arm) y el selector de entrada del canal seleccionado en la
  zona baja del compacto.
- **G — Envío activo:** la perilla/punto de la matriz de envíos bajo el
  canal destino, con su nivel; es el mismo sistema de matriz descrito
  arriba, visto en compacto.

## Comandos de teclado (referencia y propuesta Jzare)

Ventanas: F5 playlist, F6 rack de canales (step sequencer), F7 piano
roll, F8 navegador, F9 mezclador, F10 ajustes, F11 pantalla completa,
F12 cerrar todo. Playlist: P dibujar, B pintar, D borrar, T silenciar
clip, S deslizar, C cortar, E seleccionar, Z zoom, Y reproducir desde
aquí, Ctrl+B duplicar selección a la derecha, Ctrl+arrastrar seleccionar
zona, Shift+arrastrar copiar clip, Alt+arrastrar sin snap, Delete borrar,
Ctrl+A seleccionar todo, Ctrl+Z/Y deshacer/rehacer, espacio reproducir,
Ctrl+espacio reproducir desde el inicio de la selección en varios
contextos. Mezclador: F9 abrir, flechas cambian canal seleccionado,
Alt+flechas mueven el canal, Ctrl+L enlaza el canal seleccionado del
rack al insert libre siguiente (gesto clave del flujo: instrumento →
insert en un comando), F2 renombrar canal, clic derecho en fader/perilla
para enlazar a controlador o crear clip de automatización.

En Jzare: se adoptan F5/F6/F7/F9 y P/B/D/T/S/C/E/Z/Y solo con la ventana
correspondiente enfocada (registrados en el registro de comandos, visibles
en Ctrl+K y editables en el editor de atajos 0.9); Ctrl+L "enlazar a
insert libre" se adopta tal cual por ser el gesto que define el flujo.
Donde choquen con comandos globales ya definidos (p. ej. Ctrl+K paleta),
manda el comando global y el tooltip lo documenta, como se decidió en la
investigación de pistas.

## Cómo copiar la forma con estilo Jzare

### Dimensiones y densidades

- Playlist: cabecera de fila 160 px (colapsa a 110 sin nombre completo),
  altura de fila 36 px por defecto (24–96 ajustable), regla 22 px,
  barra de herramientas 32 px con botones 26×26.
- Mezclador compacto: canal 34 px de ancho, fader 90 px de recorrido,
  medidor 6 px; normal: canal 52 px, fader 120 px, nombre completo;
  amplio: canal 72 px con valores numéricos visibles. Panel derecho
  280 px (colapsable). Master y envíos en docks fijos; centro con scroll
  horizontal y rueda.
- Todo blanco con líneas turquesa; canal seleccionado con fondo turquesa
  muy suave y marco turquesa; puntos de estado según la tabla de colores
  de pistas; medidores turquesa→ámbar→coral con pico retenido.

### Modelo de datos

- `FilaLista`: nombre, color, altura, grupo, bloqueo de tipo, silencio/
  solo. `ClipLista`: fuente compartida (patrón/audio/automatización),
  fila, inicio, duración, desplazamiento interno (slip), silenciado,
  ganancia, fundidos. "Hacer único" clona la fuente.
- `InsertMezclador`: nombre, color, dock, volumen, paneo, separación
  estéreo, fase invertida, intercambio L/R, cadena de 10 slots (efecto,
  encendido, wet), mini-EQ, entrada física, salida, armar, desactivar
  FX, latencia declarada. `Envio`: origen, destino, nivel, tipo
  (audio/sidechain), pre/post.
- Cada pista del rack/modo FL apunta a un `insertId`; Ctrl+L asigna el
  primer insert libre y lo nombra como la pista.

### Persistencia, deshacer y audio

- Todo lo anterior se guarda en el proyecto con migración y valores
  neutros; cada gesto (pintar, cortar, mover fader, crear envío) es una
  transacción de deshacer registrada antes de mutar, con coalescencia en
  arrastres.
- El hilo de audio recibe foto inmutable del grafo (inserts, envíos,
  sidechains) con intercambio atómico, como ya hace el motor 0.8; la
  matriz de envíos no crea ciclos: al crear un envío se comprueba que el
  destino no alimente al origen (directa o indirectamente) y se avisa.
- PDC: la latencia de cada insert se suma de sus slots y se compensa en
  la salida; el número mostrado es el mismo que usa el motor, en ms.
- Medidores: balística con caída suave, pico retenido 1,5 s, clip coral
  hasta clic; lectura fuera del callback con atómicos.

### Símbolos (rejilla 24×24, trazo turquesa, Path vectorial)

- Dibujar: lápiz diagonal. Pintar: brocha. Borrar: goma. Silenciar clip:
  altavoz con X. Deslizar: flechas ←→ dentro de un rectángulo. Cortar:
  cuchilla diagonal. Seleccionar: rectángulo punteado. Zoom: lupa.
  Reproducir desde aquí: altavoz con ondas. Snap: imán. Stretch: flechas
  opuestas horizontales. Zero-cross: onda cruzando una línea con punto.
- Mezclador: menú chevrón, panel de efectos rectángulo con lista, diseño
  tres columnas de distinto ancho, dock pin, fase círculo con Ø,
  intercambio L/R flechas cruzadas, separación dos flechas abriéndose,
  desactivar FX enchufe tachado, latencia reloj, armar círculo rojo,
  envío flecha curva a un punto, sidechain flecha curva a una perilla,
  entrada flecha entrando a una caja, salida flecha saliendo.

## Plan de implementación (versión tras 1.0.0, junto a pistas)

1. **Playlist FL:** filas libres con clips de patrón/audio/automatización,
   herramientas P/B/D/T/S/C/E/Z/Y, snap/stretch/zero-cross, punto de
   silencio de fila, grupos, hacer único, Ctrl+B.
2. **Mezclador FL:** inserts numerados con docks, densidades
   compacto/normal/amplio, selección única, fader/paneo/punto, medidores.
3. **Panel derecho:** 10 slots con wet y encendido, mini-EQ inspector,
   entrada/salida físicas, PDC visible.
4. **Matriz de envíos:** crear envío y sidechain desde la fila inferior,
   nivel por envío, línea de enlace, detección de ciclos.
5. **Correcciones de canal:** fase, intercambio L/R, separación estéreo,
   desactivar FX, armar grabación por insert, Ctrl+L enlazar a insert.
6. **Pulido:** layouts guardados, paneles desacoplables, tooltips con
   atajo, pruebas de cada gesto y de migración de proyecto.

Límites honestos: 10 slots es límite de la forma FL, no del motor; el
ruteo libre exige detección de ciclos que la referencia resuelve
prohibiendo ciertos envíos; la densidad compacta en pantallas pequeñas
necesita el colapso responsivo ya definido para cabeceras.
