# Jzare — Investigación: necesidades de producción y comodidad

Documento vivo. Se va ampliando poco a poco y cada hallazgo se convierte
en función por etapas (app, DAW y web), mostrando solo versiones con
cambios grandes.

## Lo que un productor necesita, por momento

### 1. Capturar la idea (los primeros 60 segundos mandan)
- Abrir y sonar ya: plantilla de inicio con pistas listas, sin configurar.
- Botón de "idea rápida": grabar con cuenta de entrada y metrónomo en un toque.
- Guardado automático con versiones: nunca perder una idea por un cierre.
- En celular: todo con el pulgar, botones grandes, sin menús escondidos.

### 2. Componer sin fricción
- Candado de escala y acordes sugeridos para quien no sabe teoría.
- Notas fantasma en el rollo de notas (ver las demás pistas de fondo).
- Cuantizar con un toque y humanizar (que no suene a robot).
- Deshacer con historial visible, no solo Ctrl+Z a ciegas.

### 3. Arreglar
- Botón vertical/horizontal estilo Ableton: Semilla (clips en vivo) ⇄
  Río (arreglo a lo largo), ya implementado en la app.
- Secciones con nombre (intro, coro, puente) y marcadores.
- Desplazar y acercar con gestos en celular, rueda y atajos en PC.

### 4. Sonido y plugins
- Buscador de plugins y presets con etiquetas y favoritos, con vista
  previa antes de cargar.
- Los plugins que fallan no deben tumbar el DAW: lista negra automática
  y, a futuro, plugins en proceso separado (aislados).
- Congelar pistas para computadoras y celulares modestos.

### 5. Mezclar
- Medidor de volumen real (LUFS) y pista de referencia A/B para comparar
  con canciones conocidas.
- Ganancia ordenada desde el inicio (que nada sature sin avisar).
- Buses y envíos claros, sidechain visible.

### 6. Exportar y compartir
- Exportar en un toque con destinos listos: streaming, video, WhatsApp.
- WAV/MP3/FLAC entre celular, web y PC con la misma cuenta.
- Portada y datos de la canción dentro del archivo.

### 7. Comodidad general
- Interfaz en el idioma del usuario, temas detallados y personalización.
- Ayuda dentro de la app, sin salir a buscar tutoriales.
- Atajos de teclado en PC y gestos en celular, equivalentes entre sí.
- Que la app, la web y el DAW se sientan el mismo programa.

## Plugins: VST3, VST2 y demás formatos (la verdad por plataforma)

### Jzare DAW (Windows, JUCE)
- **VST3: sí, real.** JUCE trae anfitrión VST3; se puede escanear,
  cargar y guardar plugins de terceros, incluidos Jzare Pack y
  Jzare VST Granular.
- **VST2: no se puede ofrecer de fábrica.** Steinberg cerró las
  licencias del SDK de VST2 en 2018; un producto nuevo no puede
  incluir anfitrión VST2 legalmente. Los plugins viejos VST2 se usan
  hoy mediante puentes de terceros que instala el propio usuario.
- **CLAP: sí, y conviene.** Formato abierto y moderno, sin licencias;
  cada vez más plugins lo traen. Sumarlo junto a VST3.
- AU solo aplica en macOS (etapa futura si hay versión Mac).

### Jzare App (Android)
- VST3/VST2 son binarios de escritorio: **no corren en Android**.
- Lo realista: módulos propios equivalentes (Jzare Pack y Jzare VST
  Granular como módulos premium), efectos nativos y presets que viajan
  entre app, web y DAW con la cuenta.
- Formatos móviles emergentes (AAP, LV2) se vigilan para etapas futuras.

### Jzare Web
- En el navegador el estándar es **WAM (Web Audio Modules)**; los VST
  no corren en web. Módulos premium equivalentes, como ya están.

## Gestor de plugins pensado para comodidad
- Escaneo automático de carpetas conocidas al primer inicio.
- Categorías (instrumentos, efectos, mezcla, mastering) y buscador.
- Favoritos y recientes arriba; presets con vista previa.
- Si un plugin truena al escanear, queda en lista negra y el DAW sigue.
- Avisos claros en español cuando un plugin no carga y por qué.

## Orden sugerido de etapas
1. DAW: anfitrión VST3 real + gestor de plugins (escaneo, buscador).
2. DAW: CLAP junto a VST3; lista negra de plugins que fallan.
3. App/web: módulos premium con presets que viajan por la cuenta.
4. Todos: plantillas por género, idea rápida, exportar en un toque,
   medidor LUFS y referencia A/B.
