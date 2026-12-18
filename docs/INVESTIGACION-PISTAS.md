# Investigación: cabecera de pista y menús de pista

Qué hace cada botón y cada opción de las capturas de referencia (arreglo,
cabecera de pista en detalle y dos menús contextuales de pista), sin
excepción, y cómo implementarlo en Jzare DAW (C++/JUCE 8, un solo
`Main.cpp`, Windows) con identidad propia: blanco minimalista, líneas
turquesa, botones de solo símbolo con tooltip en español (excepto
Archivo/Insertar/Opciones) y pie de crédito. Texto original; los nombres
de la referencia se describen de forma genérica ("el DAW profesional de
referencia") y las etiquetas propuestas para Jzare van en español.

## Principios de comodidad (aplican a todo)

- **Área de toque generosa:** ningún botón de cabecera mide menos de
  22×22 px lógicos; los críticos (activador, solo, armar) 26×22. El
  símbolo se dibuja centrado con margen, el área clicable es toda la
  celda, no solo el glifo.
- **Estados por color, siempre los mismos:** turquesa = activo/encendido,
  ámbar = solo, rojo = armar/grabar (solo eso es rojo), coral =
  silenciado, azul hielo = congelado, gris = apagado/inactivo. El número
  de pista activador usa el color de la pista atenuado cuando está
  apagada y pleno cuando está encendida; nunca naranja fijo de marca.
- **Tooltip en español con atajo:** cada botón muestra al pasar el ratón
  "Nombre — qué hace (atajo)". El panel Info inferior repite el mismo
  texto para quien no espera el tooltip.
- **Gestos uniformes:** clic = acción; Alt+clic = exclusivo o reiniciar
  valor según el control; Ctrl+clic = añadir a la selección o armar/solo
  varias; Shift+clic = rango; doble clic = editar texto/valor o reiniciar;
  clic derecho = menú contextual; rueda sobre un valor = ajuste fino;
  arrastrar vertical = valor, con Shift = fino (×0.1), con Ctrl = pasos.
- **Edición numérica:** doble clic en cualquier valor abre un editor en
  línea (acepta "-12", "-12.5", "0", "inf"/"-inf", "27L"/"27R"/"C" en
  paneo); Enter confirma, Esc cancela, Tab salta al siguiente campo.
  Todo arrastre es una transacción de deshacer registrada antes de mutar.
- **Nada modal para lo frecuente:** menús desplegables propios (no
  diálogos del sistema) que se cierran con Esc o clic fuera y recuerdan
  la última posición.
- **Persistencia:** cada estado descrito aquí se guarda en el proyecto
  con migración y valor por defecto neutro; deshacer/rehacer cubre cada
  gesto, incluidos color, rutas y agrupaciones.

## Anatomía de la cabecera de pista (foto 2)

La cabecera vive a la derecha del arreglo en la referencia; en Jzare va
a la izquierda o derecha según el modo, pero el orden interno se
mantiene. Tres columnas:

1. **Identidad (ancha, color de pista):** triángulo de plegar, nombre,
   selector de dispositivo/mezclador, selector de parámetro de
   automatización, botón + de carril.
2. **Rutas (media):** entrada, canal de entrada, monitoreo
   In/Auto/Off, salida.
3. **Mezcla (estrecha):** activador con número, S de solo, círculo de
   armar, valor de volumen, paneo, envíos, medidor vertical.

### Dimensiones y colapso responsivo

- Ancho completo: 340–420 px. Identidad 150, rutas 120, mezcla 90.
- Ancho medio (260–340): rutas se colapsan a iconos con tooltip y el
  selector de automatización se oculta (queda en el menú contextual).
- Ancho estrecho (<260, laptop pequeña): solo identidad + activador,
  solo, armar y medidor; rutas y envíos pasan a una fila desplegable con
  el botón de plegar. Nunca se recorta un botón a la mitad: se oculta la
  columna entera.
- Alto por pista: 68 px con automatización visible, 44 sin ella, 26
  plegada (solo nombre y activador). Arrastrar el borde inferior cambia
  el alto; doble clic en el borde alterna plegada/expandida; Alt+arrastrar
  aplica el mismo alto a todas.
- En Jzare: `TrackHeaderComponent` con `resized()` por columnas y tres
  niveles según `getWidth()`; el nivel se recalcula sin recrear hijos
  (solo `setVisible`), para no perder foco ni estado.

## Botón por botón — cabecera

### Triángulo de plegar (▾/▸)

- **Qué hace:** pliega/despliega la pista: oculta carriles de
  automatización y de tomas, deja la cabecera en una línea. En una pista
  de grupo, pliega además todas las pistas hijas.
- **Estados:** ▾ desplegada, ▸ plegada. Si la pista tiene automatización
  oculta, el triángulo lleva un punto turquesa.
- **Atajo referencia:** `U` pliega/despliega la selección; `+`/`-`
  muestra/oculta las pistas de un grupo. Win y Mac igual.
- **Gestos:** clic alterna; Alt+clic pliega/despliega todas; Shift+clic
  aplica a la selección.
- **Jzare:** `Path` triángulo relleno que rota 90° con animación de
  120 ms; guarda `plegada` por pista; el arreglo recalcula alturas sin
  tocar el audio.

### Nombre de pista y color de fondo

- **Qué hace:** identifica la pista; el fondo lleva su color. Clic
  selecciona la pista (y su carril en el arreglo); es el asa para
  arrastrar y reordenar pistas y para el menú contextual.
- **Atajos:** `Ctrl+R` / `Cmd+R` renombrar (Tab salta a la siguiente
  pista para renombrar en serie). Flechas arriba/abajo mueven la
  selección de pista; `Ctrl+↑/↓` mueve la pista.
- **Gestos:** clic selecciona; Ctrl+clic añade/quita de la selección;
  Shift+clic selecciona rango; doble clic renombra en línea; arrastrar
  vertical reordena (con línea guía turquesa); arrastrar a un grupo la
  mete dentro; clic derecho abre el menú de pista (foto 3/4).
- **Jzare:** `Label` editable propio; el color se guarda como índice de
  paleta Jzare (no RGB libre) para que los temas lo recoloreen; nombre
  vacío vuelve al automático "Audio 3"/"MIDI 2" según tipo y posición.

### Selector "Mixer" (dispositivo / mezclador)

- **Qué hace:** elige qué se muestra en el carril de automatización y
  qué cadena se inspecciona: el mezclador de la pista o uno de sus
  dispositivos (instrumento o efecto), incluidos los parámetros del
  dispositivo elegido.
- **Estados:** texto del elemento elegido con flecha ▾; si el elemento
  tiene automatización, un punto marca la entrada en el menú.
- **Gestos:** clic abre menú con "Mezclador" primero y luego cada
  dispositivo de la cadena en orden; rueda sobre el selector cambia de
  elemento sin abrir el menú.
- **Jzare:** menú propio alimentado por la cadena de insertos de la
  pista; al cambiar, el segundo selector se repuebla. Sin atajo en la
  referencia; en Jzare se registra en el registro de comandos para
  poder asignarlo.

### Selector de parámetro de automatización ("Track Volume")

- **Qué hace:** elige el parámetro cuya envolvente se dibuja y edita en
  el carril bajo la pista: volumen, paneo, envíos, encendido del
  dispositivo o cualquier parámetro del dispositivo elegido arriba.
- **Estados:** nombre del parámetro; los que ya tienen envolvente llevan
  punto; "Ninguno" oculta el carril sin borrar datos.
- **Gestos:** clic abre menú agrupado (Mezclador / dispositivo); el
  botón + de la derecha añade otro carril para otro parámetro sin
  cambiar este.
- **Jzare:** cada carril guarda `{fuente, parametro}`; la envolvente se
  evalúa en el hilo de audio desde la foto inmutable; editar puntos es
  transacción de deshacer por gesto.

### Botón + (añadir carril)

- **Qué hace:** añade un carril de automatización adicional bajo la
  pista para ver/editar dos parámetros a la vez.
- **Gestos:** clic añade carril con el siguiente parámetro sin mostrar;
  clic derecho sobre un carril lo quita (no borra la envolvente).
- **Jzare:** lista de carriles por pista persistida; límite suave de 8
  carriles con aviso, no error.

### Entrada: "All Ins" / "Ext. In" (ruta de entrada)

- **Qué hace:** elige de dónde recibe la pista: todas las entradas MIDI,
  un dispositivo MIDI concreto, entrada externa de audio, otra pista,
  un retorno, remuestreo de la salida principal o sin entrada.
- **Estados:** nombre de la fuente; si la fuente desaparece (dispositivo
  desconectado) se muestra en coral con tooltip de aviso, sin perder el
  ajuste.
- **Gestos:** clic abre menú por categorías; en pistas de audio incluye
  punto de toma (antes de efectos / después de efectos / después del
  mezclador) cuando la fuente es otra pista.
- **Atajo referencia:** mostrar/ocultar sección de rutas
  `Ctrl+Alt+I` / `Cmd+Option+I`.
- **Jzare:** modelo `RutaEntrada {tipo, idFuente, puntoToma}`; el grafo
  de audio se reconstruye fuera del callback y se publica atómicamente;
  ciclos de realimentación se detectan y se avisan antes de aplicar.

### Canal de entrada: "All Channels" / "5"

- **Qué hace:** segundo selector dependiente: canal MIDI (todos o 1–16)
  o canal/pareja de la interfaz de audio (mono 1, 2… o estéreo 1/2…).
- **Estados:** "Todos los canales" o el número/pareja; deshabilitado si
  la fuente no tiene canales.
- **Jzare:** se repuebla al cambiar la entrada; si el canal guardado ya
  no existe, se conserva el ajuste y se marca en coral.

### Monitoreo: In / Auto / Off

- **Qué hace:** decide cuándo se escucha la entrada a través de la
  pista. **In:** siempre, e ignora los clips de la pista. **Auto:** la
  entrada suena con la pista armada y sin clip sonando; al reproducir
  clips, suenan los clips. **Off:** nunca; graba en silencio (útil con
  monitoreo directo de la interfaz o remuestreo).
- **Estados:** tres segmentos; el activo en turquesa (en la referencia
  Auto va en ámbar/naranja). Con In activo, el activador cambia de tono
  para avisar de que la pista está en paso directo.
- **Gestos:** clic en un segmento; Alt+clic en In/Off vuelve a Auto.
- **Jzare:** `enum Monitoreo {Entrada, Auto, Apagado}` evaluado por
  bloque en el callback desde la foto; el medidor muestra entrada
  cuando se monitorea y salida en caso contrario. Aviso de posible
  realimentación si In + micrófono + altavoces sin auriculares
  detectados: solo aviso, nunca bloqueo.

### Salida: "Master" / grupo / retorno / externa

- **Qué hace:** destino de la pista: salida principal, su grupo, otra
  pista, solo envíos, o salida externa de la interfaz (con segundo
  selector de canal).
- **Estados:** nombre del destino; si el destino es un grupo, las hijas
  heredan y el selector lo indica.
- **Jzare:** `RutaSalida` simétrica a la entrada; cambiarla recalcula
  compensación de latencia de la cadena completa.

### Activador con número de pista (1, 2, 3… naranja)

- **Qué hace:** enciende/apaga la pista entera (equivalente a mute de
  salida) sin borrar clips ni dispositivos. Apagada: no suena, no
  consume CPU de dispositivos, los clips se atenúan.
- **Estados:** encendido = fondo pleno (color de pista en Jzare);
  apagado = gris con número atenuado; en monitoreo In, tono distinto.
- **Atajos:** `0` activa/desactiva la selección; `F1`–`F8` activan/
  desactivan las pistas 1–8 (mantener = solo mientras se mantiene).
- **Gestos:** clic alterna; Alt+clic = solo esta encendida (apaga las
  demás); Ctrl+clic aplica a la selección.
- **Jzare:** rampa de ganancia de 5 ms al conmutar para evitar clics;
  el estado entra en la foto de audio; deshacer lo cubre.

### S — Solo

- **Qué hace:** aísla la pista: suena solo ella (y las demás en solo);
  el resto se silencia pero sigue procesando si alimenta envíos en solo.
- **Estados:** ámbar encendido; las pistas silenciadas por solo ajeno
  muestran el activador atenuado con un punto ámbar.
- **Atajos:** `S` solo de la selección (mantener = momentáneo). Opción
  de solo exclusivo en ajustes; Ctrl+clic añade varias aunque el modo
  exclusivo esté activo.
- **Jzare:** el solo se resuelve en la foto (conjunto de pistas
  audibles calculado fuera del callback); solo de grupo incluye hijas;
  solo de retorno incluye las pistas que le envían si así se ajusta.

### Círculo de armar (grabar)

- **Qué hace:** arma la pista para grabar: recibe la entrada, con Auto
  la monitorea, y al pulsar grabar captura en clips/carril de tomas.
- **Estados:** círculo vacío = desarmada; rojo relleno = armada;
  parpadeo suave solo mientras se graba de verdad en esa pista.
- **Atajos:** `C` arma la selección. Armado exclusivo opcional en
  ajustes; Ctrl+clic arma varias siempre.
- **Gestos:** clic alterna; Alt+clic arma solo esta.
- **Jzare:** armar abre entradas MIDI/audio si hace falta y avisa si no
  hay dispositivo (sin mentir: si no hay entrada, no se arma y se dice
  por qué). Rojo reservado a esto y al botón de grabar del transporte.

### Valor de volumen (-15.0, 1.7, -10.2)

- **Qué hace:** ganancia de salida de la pista en dB; es el mismo valor
  que el fader del mezclador, editable aquí como número.
- **Gestos:** arrastrar vertical (Shift fino); rueda; doble clic escribe
  el valor; Alt+clic o doble clic en el fader reinicia a 0.0 dB.
  Rango típico -inf a +6 dB con ley de fader suave cerca de 0.
- **Jzare:** campo numérico propio con sufijo dB en tooltip; el valor se
  suaviza en el callback (rampa por bloque) y la automatización de
  volumen, si existe, se suma visualmente con un indicador de
  desplazamiento.

### Paneo: C, 27L, 27R

- **Qué hace:** posición estéreo; C = centro, número+L/R = desplazamiento
  (la referencia usa 1–50 por lado; Jzare puede usar el mismo rango
  para que el usuario se sienta en casa).
- **Gestos:** arrastrar horizontal o vertical; doble clic centra;
  Alt+clic centra; clic derecho ofrece modo paneo dividido (L y R por
  separado) en pistas estéreo.
- **Jzare:** ley de paneo de igual potencia; el texto se genera desde
  un float -1..1 (`C`, `27L`, `27R`) y acepta escribirlo igual.

### Envíos (-49.0, -inf, -20.0)

- **Qué hace:** nivel que la pista manda a cada retorno (A reverberación,
  B retardo…), post-fader por defecto; cada retorno puede conmutarse a
  pre-fader desde su cabecera.
- **Estados:** valor en dB; -inf = cerrado (se dibuja atenuado). Solo se
  muestran los retornos existentes; crear un retorno añade una fila.
- **Gestos:** arrastrar/rueda/doble clic como volumen; clic derecho:
  pre/post, activar envío a sí mismo en retornos (realimentación, con
  aviso), reiniciar.
- **Jzare:** envíos como ganancias en la foto; el retorno procesa su
  cadena y suma a su salida; compensación de latencia incluye el camino
  de envío más largo.

### Medidor de nivel vertical

- **Qué hace:** nivel de salida de la pista (o de entrada si monitorea):
  pico rápido + RMS más lento en el mismo medidor, con marca de pico
  retenido y testigo de saturación.
- **Estados:** verde hasta -12, amarillo hasta -3, rojo sobre 0; el
  testigo de clip queda encendido hasta hacer clic en él.
- **Jzare:** balística: ataque instantáneo, caída ~20 dB/s en pico y
  ~8 dB/s en RMS; retención de pico 1.5 s y luego caída; dibujo a
  30 fps solo de pistas visibles; valores atómicos escritos por el
  callback, leídos por la UI sin bloqueos.

### Indicadores superiores: lápiz, Key, MIDI, % CPU

- **Lápiz (modo dibujo):** alterna edición por dibujo en el arreglo
  (crear clips/notas pintando). Atajo referencia: `B`.
- **Key:** modo de asignación de teclas del ordenador a controles.
  Atajo: `Ctrl+K` / `Cmd+K`. En Jzare la paleta de comandos ya usa
  Ctrl+K: se propone `Ctrl+Alt+K` para asignar teclas y dejar Ctrl+K
  para buscar comandos, documentado en el tooltip.
- **MIDI:** modo de asignación MIDI (tocar un control físico lo asigna
  al parámetro elegido). Atajo: `Ctrl+M` / `Cmd+M`. Parpadea al recibir
  MIDI sin asignar.
- **% CPU:** carga total del motor de audio; clic abre el detalle por
  pista. En Jzare se muestra solo si supera el 70 % o si el usuario lo
  fija, para no distraer; el detalle por pista ya existe.
- **Jzare:** tres botones de símbolo (lápiz, tecla, conector MIDI) con
  estado turquesa; el modo activo tiñe el borde de la ventana de forma
  sutil para que nunca se olvide que está activo.

### Set (marcador) y flechas ◀ ▶, candado

- **Set:** crea un localizador/marcador en la posición actual; con
  texto si se escribe. **◀ ▶:** salta al marcador anterior/siguiente.
  **Candado:** bloquea los marcadores para que no se muevan al editar
  el tiempo (ripple).
- **Jzare:** marcadores ya existen; se añade el candado como bandera
  del proyecto y las flechas como botones de símbolo junto a Set.

### H y W

- **H:** mostrar/ocultar la ayuda contextual (panel Info). **W:** en la
  referencia, conmutar la vista de detalle/clip. En Jzare: H = panel
  Info, W = alternar detalle inferior (clip/dispositivo), ambos con
  tooltip y atajo registrado.

## Menú contextual de pista (fotos 3 y 4), opción por opción

Se abre con clic derecho sobre el nombre/cabecera. En Jzare el menú es
propio, en español, con símbolo a la izquierda de cada opción, atajo a
la derecha, separadores por grupo y opciones deshabilitadas atenuadas
con el motivo en el tooltip (nunca desaparecen: el usuario aprende dónde
están). Actúa sobre la selección si la pista clicada forma parte de
ella; si no, selecciona solo esa pista primero.

### Cortar / Copiar / Duplicar / Eliminar

- **Cortar** `Ctrl+X` / `Cmd+X`: quita las pistas seleccionadas con sus
  clips, dispositivos, rutas y automatización, y las deja en el
  portapapeles interno para pegar como pistas nuevas.
- **Copiar** `Ctrl+C` / `Cmd+C`: igual sin quitarlas.
- **Duplicar** `Ctrl+D` / `Cmd+D`: copia inmediata debajo, con nombre
  "X copia"; los clips comparten fuente (no se duplica audio en disco).
- **Eliminar** `Supr` / `Del`: borra las pistas; si tienen grabaciones
  sin guardar en otro sitio, avisa una vez con opción de conservar los
  archivos. Deshacer lo restaura todo, incluidos archivos de toma.
- **Jzare:** portapapeles de pistas serializado igual que el proyecto
  (mismo formato, ids nuevos al pegar); duplicar registra historial
  antes de mutar; eliminar bloqueado mientras se graba en esa pista,
  con aviso (ya corregido en 0.9.1).

### Renombrar

- `Ctrl+R` / `Cmd+R`: edición en línea del nombre; Tab pasa a la
  siguiente pista, Shift+Tab a la anterior, Enter termina. Nombres
  duplicados se permiten pero se sugiere numerar.

### Editar texto de información

- Texto libre por pista (notas: micrófono usado, afinación, letra…).
  Se muestra en el panel Info al seleccionar la pista y como tooltip
  largo sobre el nombre si existe (punto indicador en la cabecera).
- **Jzare:** campo `info` por pista persistido; editor en el panel
  Info, no diálogo modal.

### Congelar pista

- Renderiza la pista con sus dispositivos a un archivo temporal y
  reproduce eso, liberando CPU; los dispositivos quedan bloqueados
  (visibles pero no editables) y la pista se tiñe azul hielo. Descongelar
  vuelve al estado vivo exacto. Atajo referencia:
  `Ctrl+Alt+Shift+F` / `Cmd+Option+Shift+F`.
- Límites honestos: no congela si la pista recibe entrada en vivo
  (monitoreo In) o si un dispositivo depende de entrada lateral de otra
  pista que sigue viva; se explica el motivo en vez de fallar en silencio.
- **Jzare:** ya existe congelar/aplanar; se añade el bloqueo visual de
  la cadena y la detección de entrada lateral.

### Congelar y aplanar pistas

- Congela y convierte el resultado en clips de audio normales,
  eliminando dispositivos e instrumento. Es destructivo para la cadena
  (deshacer lo revierte en la sesión). Solo aparece si la pista puede
  congelarse.
- **Jzare:** reutiliza el render de congelado; los clips resultantes
  conservan fades y envolventes de clip.

### Rebotar pista en el sitio (Bounce in Place)

- Renderiza la pista a través de su cadena y sustituye sus clips por el
  audio resultante en la misma pista (o en pista nueva según ajuste),
  conservando la original silenciada si se pide. Atajo de rebote a pista
  nueva en la referencia: `Ctrl+B` / `Cmd+B`; pegar audio rebotado:
  `Ctrl+Alt+V` / `Cmd+Option+V`.
- Opciones al rebotar: incluir cola de efectos (segundos), normalizar,
  conservar automatización de mezclador fuera del render.
- **Jzare:** render fuera de línea compartido con bounce/consolidar ya
  existente; resultado como fuente nueva con hash, nunca sobrescribe la
  grabación original.

### Insertar pista de audio / MIDI / de retorno

- **Audio** `Ctrl+T` / `Cmd+T`: pista nueva debajo de la selección,
  entrada externa por defecto, monitoreo Auto.
- **MIDI** `Ctrl+Shift+T` / `Cmd+Shift+T`: pista MIDI con instrumento
  vacío y entrada "todas".
- **Retorno** `Ctrl+Alt+T` / `Cmd+Option+T`: pista de retorno (sin
  clips) que añade un envío nuevo a todas las pistas; se nombra por
  letra (A, B, C…) y se puede renombrar.
- **Jzare:** insertar respeta la plantilla por defecto si existe (ver
  abajo); el foco queda en el nombre para renombrar al instante.

### Agrupar pistas

- `Ctrl+G` / `Cmd+G` agrupa la selección en una pista de grupo que
  funciona como submezcla: las hijas salen al grupo, el grupo tiene su
  cadena, volumen, paneo, envíos y se pliega. `Ctrl+Shift+G` desagrupa
  devolviendo las salidas a principal. Grupos dentro de grupos
  permitidos con límite de profundidad razonable y aviso.
- Al agrupar, el color del grupo se propone como promedio/atenuado de
  las hijas; clic derecho en el grupo ofrece "dar su color a las hijas".
- **Jzare:** árbol de pistas con `padreId`; el orden de render es
  topológico; solo/mute/activador de grupo afectan a las hijas según
  reglas de solo ya descritas; plegar grupo oculta hijas sin detenerlas.

### Seleccionar contenido de la pista

- Selecciona todos los clips de la pista (y el rango de tiempo que
  ocupan) para copiar, mover, consolidar o exportar. Con Shift añade a
  la selección actual.
- **Jzare:** selección de clips ya existente; se registra como comando
  con atajo asignable.

### Carriles de tomas: insertar / mostrar / borrar todos / borrar sin usar

- **Insertar carril de toma** `Shift+Alt+T` / `Shift+Option+T`: carril
  vacío bajo la pista para grabar o pegar una toma alternativa.
- **Mostrar carriles** `Ctrl+Alt+U` / `Cmd+Option+U`: alterna la
  visibilidad de los carriles de la pista seleccionada.
- **Borrar todos los carriles:** elimina carriles y sus clips (con
  confirmación si contienen la única copia de una grabación; deshacer
  lo revierte).
- **Borrar carriles sin usar:** quita solo los que no aportan nada al
  comp principal; es la limpieza segura tras compilar la toma buena.
- Compañeros de teclado del comping: `T` audiciona el carril elegido,
  `Enter` sube el área elegida al carril principal, `Ctrl+↑/↓` cambia
  la toma principal por la anterior/siguiente.
- **Jzare:** comping por menú ya existe; esta versión añade carriles
  dibujados con swipe de selección y estas cuatro opciones exactas.

### Enlazar / desenlazar pistas

- Enlazar dos o más pistas hace que editar clips en una (mover, cortar,
  recortar, fades) se replique en las enlazadas manteniendo su
  desplazamiento relativo: pensado para grabaciones multipista (batería,
  estéreo doble) que deben seguir en fase.
- Estados: las cabeceras enlazadas muestran un eslabón turquesa y un
  color de grupo de enlace; desenlazar no mueve nada, solo deja de
  replicar. Enlazar pistas con clips desalineados pide confirmar el
  desplazamiento base.
- **Jzare:** `grupoEnlaceId` por pista; las operaciones de clip se
  aplican como una sola transacción a todo el grupo; el audio no cambia,
  solo la edición.

### Guardar como pista de audio por defecto

- Guarda la configuración de la pista (cadena de dispositivos, rutas,
  monitoreo, color, alto) como plantilla: cada pista de audio nueva
  nace así. Equivalente para MIDI y retorno en su propio menú. Opción
  hermana: "restablecer plantilla por defecto".
- **Jzare:** plantilla serializada en la carpeta de usuario
  (`Documentos/JzareDAW/plantillas`), versionada; si un dispositivo de
  la plantilla ya no existe, la pista nace sin él y se avisa.

### Paleta de colores

- Rejilla de colores para la pista; clic aplica al instante (vista
  previa al pasar el ratón, Esc revierte). La referencia muestra ~70
  colores; Jzare usa su paleta propia de 48 tonos pensada para fondo
  blanco y para daltonismo (separación por luminosidad además de tono).
- **Asignar color de pista a los clips:** recolorea todos los clips de
  la pista con su color; a partir de ahí los clips nuevos heredan el
  color de la pista salvo que se les dé uno propio.
- **Jzare:** color como índice de paleta; clips con `colorPropio`
  opcional; temas recolorean por índice sin tocar el proyecto.

## Símbolos: bocetos de dibujo (rejilla 24×24, trazo turquesa 1.8)

Todos se dibujan con `juce::Path`, nunca glifos de fuente (causa de los
"?" históricos). Coordenadas en rejilla 24, origen arriba-izquierda.

- **Plegar:** triángulo (7,9)-(17,9)-(12,16) relleno; rota para ▸.
- **Activador:** rectángulo redondeado con el número centrado en texto.
- **Solo:** letra S en texto seminegrita (única excepción tipográfica,
  junto al número de pista y C/L/R de paneo).
- **Armar:** círculo trazo; relleno rojo al armar.
- **Monitoreo:** tres segmentos de texto corto In/Auto/Off (etiquetas
  funcionales, permitidas como los menús Archivo/Insertar/Opciones).
- **Entrada/salida:** flecha entrando a una caja / saliendo de una caja.
- **Añadir carril (+):** cruz (12,6)-(12,18), (6,12)-(18,12).
- **Lápiz:** diagonal con punta triangular y borrador.
- **Tecla (Key):** rectángulo con una tecla menor dentro.
- **MIDI:** conector circular con 5 puntos en arco.
- **Set/marcador:** bandera triangular sobre mástil.
- **Candado:** arco superior + cuerpo con punto central.
- **Cortar:** tijeras, dos círculos y dos líneas cruzadas.
- **Copiar:** dos rectángulos solapados. **Duplicar:** dos rectángulos
  con +. **Eliminar:** papelera con tapa.
- **Renombrar:** lápiz sobre línea. **Info:** i en círculo.
- **Congelar:** copo de seis brazos. **Aplanar:** copo con flecha a
  línea plana. **Rebotar:** flecha que baja, toca una línea y sube.
- **Insertar audio:** onda en rectángulo con +. **Insertar MIDI:**
  teclas de piano con +. **Insertar retorno:** flecha curva que vuelve.
- **Agrupar:** tres rectángulos dentro de uno mayor. **Seleccionar
  contenido:** rectángulo punteado sobre clips.
- **Carril de toma:** tres líneas horizontales con una resaltada.
- **Enlazar:** dos eslabones diagonales. **Plantilla por defecto:**
  estrella sobre rectángulo. **Color:** gota o círculo mitad relleno.

## Modelo de datos y persistencia (resumen)

Por pista: `id, tipo (audio/midi/retorno/grupo/principal), padreId,
grupoEnlaceId, nombre, info, colorIndice, plegada, alto, activada,
solo, armada, monitoreo, rutaEntrada, canalEntrada, rutaSalida,
volumenDb, paneo, envios[], carrilesAutomatizacion[], carrilesToma[],
congelada, plantillaOrigen`. Todo con migración: campos ausentes toman
el neutro (activada, Auto, principal, 0 dB, centro, envíos cerrados).
Cada mutación de UI registra historial antes de aplicar y publica una
foto inmutable al hilo de audio; rutas y grupos reconstruyen el grafo
fuera del callback.

## Plan de implementación (versión siguiente a la 1.0.0)

1. **Cabecera completa** con tres columnas y colapso responsivo,
   activador numerado, solo, armar, volumen/paneo/envíos editables,
   medidor con balística y testigo de clip. (Base de todo lo demás.)
2. **Rutas y monitoreo** In/Auto/Off con selectores dependientes,
   destinos grupo/retorno/externa y avisos de fuente perdida.
3. **Menú contextual completo** en español con símbolos y atajos,
   incluidos color/paleta y asignar color a clips.
4. **Grupos plegables** con submezcla y color heredado; enlazar pistas
   para edición replicada.
5. **Carriles de tomas dibujados** con las cuatro opciones del menú y
   swipe de comping.
6. **Plantillas por defecto** por tipo de pista y texto de información
   en el panel Info.
7. **Indicadores superiores** lápiz/tecla/MIDI/CPU, Set con candado y
   H/W, todo registrado en el registro de comandos (buscable con
   Ctrl+K y asignable a tecla/MIDI).

Pruebas por fase: proyecto viejo abre y suena igual; cada gesto se
deshace y rehace; grabar con Auto/In/Off; solo de grupo y de retorno;
enlazar dos pistas y cortar; congelar con entrada lateral avisa;
plantilla con dispositivo ausente avisa; cabecera estrecha no recorta
botones; medidor no satura sin testigo.
