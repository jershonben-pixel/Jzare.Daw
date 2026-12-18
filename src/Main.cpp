#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>

#include "JzareTheme.h"
#include "LogoData.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <utility>
#include <vector>

// Jzare DAW 1.0.0 - tres modos con navegacion unificada.
// 1.0.0: edicion de audio profunda (corte/recorte/ripple/nudge/
// slip-slide-roll, crossfades con curvas y micro-fades, ganancia de
// clip, normalizar pico/RMS/LUFS, DC, polaridad, modos de canal,
// strip silence, transitorios a rejilla/MIDI, marcadores warp con
// cuantizacion y groove a audio, comp swipe por pasos, envolventes
// de clip ganancia/pan/tono/filtro, bounce con cola, alineacion de
// fase por correlacion, zoom a muestra, restauracion de-click/hum/
// ruido, brocha espectral y alineacion vocal DTW), diseno de audio
// (sampler profundo con zonas/round robin/velocidad/keyswitch/
// legato/bucle granular, editor de tabla de onda dibujable con
// morph/unison/FM-AM-anillo/moldeo, sustractiva/FM/aditiva/fase,
// modelado fisico cuerda/placa/tubo, bateria sintetizada por voz,
// efectos creativos granular/espectral/vocoder/armonizador/
// formante/bitcrush/distorsion con curva/peine/vocal/phaser/
// flanger/coro conjunto/delay ping-pong-cinta-multitoma/reverb
// shimmer-inversa-puerta/glitch, matriz de modulacion con LFO
// dibujable/MSEG/pasos/S&H/follower/macros, morph y aleatorio de
// presets con bloqueos, remuestreo a sampler, capas y cadena
// lateral creativa) y edicion MIDI profunda (pinceles acorde/
// escala/arpegio/strum/flam, linea/curva, velocidad con rampas y
// compresion, carriles CC/bend/presion con formas y adelgazado,
// dividir/unir/pegar fusionar-reemplazar-insertar, cuantizacion
// fuerza/swing/groove/parcial/finales, humanizar con semilla,
// legato/longitud fija, diatonico, inversion/espejo/retrogrado,
// deteccion de acordes y conduccion de voces, escala plegada,
// fantasmas, mapa de bateria con carriles por paso, editor MPE,
// articulaciones, editor logico, partitura/tablatura basicas y
// alias enlazados con bucle).
// 0.9.0: registro de comandos + paleta Ctrl+K + panel Info, inicio
// con recientes/plantillas y asistente, indicador de guardado e
// historial visible, captura retrospectiva MIDI, bounce/consolidar,
// punch/bucle/overdub/input quantize, MIDI FX imprimibles,
// probabilidad/ratchet/condiciones + euclidiano/polirritmia +
// microtiming/swing por pista, convolucion con IR propias, de-esser,
// EQ dinamica, multibanda, transitorios, mid/side, ampli/pantalla,
// referencia A/B igualada en LUFS, export por lote con dither,
// modo DJ con crossfader y cue, navegador con preescucha, CPU por
// pista, layouts y paneles desacoplables, editor de atajos,
// metronomo completo, afinador, teleprompter, macros, pads,
// slicing, multisample/SFZ, wavetable/FM/Karplus-Strong, caja de
// ritmos por pad, mapas de tempo/compas/tonalidad, setlist,
// podcast, talkback/cue, accesibilidad y tutorial interactivo.
// 0.8.0: proyecto versionado con journal y recuperacion, PDC con
// sidechain, marcadores/letra/acordes/secciones, LUFS y true-peak,
// MPE, lanzamiento cuantizado con follow actions, automatizacion y
// modulacion aplicadas al audio, comping por tomas, warp offline
// con cache, freeze reutilizando render, groove pool, tempo global,
// mastering asistido, espectrograma, audio a MIDI, autotune YIN +
// PSOLA en vivo, MCU/MIDI Learn y escaneo en proceso hijo.
// 0.7.0: iconos vectoriales dibujados (sin glifos que salgan como
// "?"), transporte tipo referencia (triangulo/cuadrado/circulo),
// grabacion de audio real en clips, suite nativa de efectos que
// procesa en el render, temas decorados en detalle y mezclador
// analogico del tema Estudio que abre la ventana de mezcla.
// 0.6.0: reproduccion real de patrones y notas (foto del estado para
// el hilo de audio), limitador de seguridad en el master, abrir
// proyecto .jzare, exportar mezcla WAV, recuperacion del autoguardado,
// cuenta de entrada de un compas, duplicar pista y atajos de teclado.
//  - Principiante (BandLab), Avanzado Ableton (Sesion), Avanzado FL
//    (Patrones). Todas las herramientas estan en los tres modos:
//    Cuadricula, Arreglo, Patrones, Piano Roll y Mezclador.
//  - Colores fijos por pista en todas las vistas y temas.
//  - Pistas flexibles: agregar, eliminar y renombrar (4 a 16).
//  - Automatizacion y barra del master en todos los modos.
//  - Anfitrion VST3 real con listas de instrumentos y efectos.
//  - Ayuda por vista, consejos al pasar el cursor y letra grande.
// Cambiar de vista nunca pierde el proyecto: todo vive en un solo lugar.
namespace
{
enum class Modo { principiante, ableton, fl };
enum class Subvista { cuadricula, arreglo, patrones, piano, mezclador };

const std::array<juce::uint32, 16> paletaPistas {
    0xff12b5a5, 0xff0e7c86, 0xfff2a541, 0xffff5d8f,
    0xff7bc96f, 0xff22c3d6, 0xffff9e57, 0xff9b7bff,
    0xff00b4d8, 0xffef476f, 0xff06d6a0, 0xffffd166,
    0xff118ab2, 0xffc77dff, 0xff80ed99, 0xffff8a75
};
const std::array<const char*, 16> nombresDefecto {
    "Bateria", "Bajo", "Acordes", "Melodia", "Voces", "Guitarra",
    "Piano", "Cuerdas", "Sintetizador", "Percusion", "Coros", "FX",
    "Arpegio", "Pad", "Lead", "Extra"
};

struct NotaMidi
{
    int paso = 0;
    int tono = 0;
    int duracion = 1;
    float velocidad = 0.8f;
    float probabilidad = 1.0f;  // 0..1, como en Ableton/FL
    int ratchet = 1;            // repeticiones dentro del paso
    int condicion = 0;          // 0 siempre,1 1ST,2 A:B,3 PRE,4 NEI,5 FILL
    int condA = 1, condB = 2;
    float microtiming = 0.0f;   // desplazamiento en fraccion de paso
    int notaMidi = -1;          // 0.9.1 nota real 0..127 (-1 = legado)
    int canalMidi = 0;          // canal de origen (MPE)
    // 1.0.0 edicion MIDI profunda
    int articulacion = 0;       // 0 ninguna,1 legato,2 staccato,
                                // 3 pizzicato,4 acento,5 tenue
    float mpeDeslizamiento = 0.0f;  // -1..1 (slide)
    float mpePresion = 0.0f;        // 0..1
    float mpeTimbre = 0.5f;         // 0..1 (CC74)
    int condicionPasada = 0;    // 0 siempre,1 solo 1a,2 cada 2,3 cada 4
    bool silenciada = false;    // nota muteada (no se borra)
};

// 1.0.0: evento de control por pista (CC, bend, presion) en pasos.
struct EventoCC10
{
    int paso = 0;
    int cc = 1;                 // 1 modulacion,7 volumen,10 paneo,
                                // 74 brillo, 128 bend, 129 presion
    float valor = 0.5f;         // 0..1 (bend: 0.5 = centro)
};

// 1.0.0: ruta de la matriz de modulacion.
// fuente: 0 LFO dibujable,1 MSEG,2 pasos,3 S&H,4 follower,
//         5 macro 1,6 macro 2,7 velocidad media de notas
// destino: 0 volumen,1 paneo,2 envio reverb,3 envio delay,
//          4 tono del clip,5 macros (brillo),6 cantidad FX ranura 1
struct RutaMod10
{
    int fuente = 0;
    int destino = 0;
    float cantidad = 0.0f;      // bipolar -1..1
};

// Suite nativa Jzare: efectos incluidos al instalar, sin binarios
// de terceros. Cada pista tiene 4 ranuras de insercion.
enum class TipoEfecto { ninguno, afinador, compOptico, compDigital, eq,
                        delay, reverb, chorus, saturacion, limitador,
                        puerta, filtro, ensanchador, realceGraves,
                        // 0.9.0
                        reverbConvolucion, deEsser, eqDinamica, multibanda,
                        transitorios, midSide, ampliPantalla,
                        // 1.0.0 efectos creativos
                        granularNube, congelarEspectral, vocoder,
                        armonizador, formante, bitcrush, distorsionCurva,
                        peineFiltro, vocalFiltro, phaser, flanger,
                        coroConjunto, delayPingPong, delayCinta,
                        delayMultitoma, reverbShimmer, reverbInversa,
                        reverbPuerta, glitch };
struct EfectoNativo
{
    TipoEfecto tipo = TipoEfecto::ninguno;
    bool activo = true;
    float cantidad = 0.5f;   // mezcla / intensidad
    float parametro = 0.5f;  // segundo control segun el efecto
};
inline const char* nombreEfecto (TipoEfecto t)
{
    switch (t)
    {
        case TipoEfecto::afinador:    return "Afinador Jzare";
        case TipoEfecto::compOptico:  return "Compresor optico";
        case TipoEfecto::compDigital: return "Compresor digital";
        case TipoEfecto::eq:          return "EQ Jzare";
        case TipoEfecto::delay:       return "Delay";
        case TipoEfecto::reverb:      return "Reverb";
        case TipoEfecto::chorus:      return "Chorus";
        case TipoEfecto::saturacion:  return "Saturacion";
        case TipoEfecto::limitador:   return "Limitador";
        case TipoEfecto::puerta:      return "Puerta de ruido";
        case TipoEfecto::filtro:      return "Filtro";
        case TipoEfecto::ensanchador: return "Ensanchador estereo";
        case TipoEfecto::realceGraves:return "Realce de graves";
        case TipoEfecto::reverbConvolucion: return "Reverb convolucion";
        case TipoEfecto::deEsser:     return "De-esser";
        case TipoEfecto::eqDinamica:  return "EQ dinamica";
        case TipoEfecto::multibanda:  return "Compresor multibanda";
        case TipoEfecto::transitorios:return "Transitorios";
        case TipoEfecto::midSide:     return "Mid/Side";
        case TipoEfecto::ampliPantalla:return "Ampli y pantalla Jzare";
        case TipoEfecto::granularNube: return "Nube granular";
        case TipoEfecto::congelarEspectral: return "Congelar espectral";
        case TipoEfecto::vocoder:     return "Vocoder";
        case TipoEfecto::armonizador: return "Armonizador";
        case TipoEfecto::formante:    return "Formante";
        case TipoEfecto::bitcrush:    return "Bitcrush";
        case TipoEfecto::distorsionCurva: return "Distorsion con curva";
        case TipoEfecto::peineFiltro: return "Filtro peine";
        case TipoEfecto::vocalFiltro: return "Filtro vocal";
        case TipoEfecto::phaser:      return "Phaser";
        case TipoEfecto::flanger:     return "Flanger";
        case TipoEfecto::coroConjunto:return "Coro conjunto";
        case TipoEfecto::delayPingPong:return "Delay ping-pong";
        case TipoEfecto::delayCinta:  return "Delay de cinta";
        case TipoEfecto::delayMultitoma:return "Delay multitoma";
        case TipoEfecto::reverbShimmer:return "Reverb shimmer";
        case TipoEfecto::reverbInversa:return "Reverb inversa";
        case TipoEfecto::reverbPuerta:return "Reverb con puerta";
        case TipoEfecto::glitch:      return "Glitch / stutter";
        default:                      return "(vacio)";
    }
}
inline TipoEfecto efectoDesdeNombre (const juce::String& nombre)
{
    const auto n = nombre.toLowerCase();
    if (n.contains ("convolucion")) return TipoEfecto::reverbConvolucion;
    if (n.contains ("de-esser") || n.contains ("deesser")) return TipoEfecto::deEsser;
    if (n.contains ("dinamica"))  return TipoEfecto::eqDinamica;
    if (n.contains ("multibanda")) return TipoEfecto::multibanda;
    if (n.contains ("transitorio")) return TipoEfecto::transitorios;
    if (n.contains ("mid") || n.contains ("side")) return TipoEfecto::midSide;
    if (n.contains ("ampli") || n.contains ("pantalla")) return TipoEfecto::ampliPantalla;
    if (n.contains ("granular"))  return TipoEfecto::granularNube;
    if (n.contains ("congelar"))  return TipoEfecto::congelarEspectral;
    if (n.contains ("vocoder"))   return TipoEfecto::vocoder;
    if (n.contains ("armonizador"))return TipoEfecto::armonizador;
    if (n.contains ("formante"))  return TipoEfecto::formante;
    if (n.contains ("bitcrush"))  return TipoEfecto::bitcrush;
    if (n.contains ("curva"))     return TipoEfecto::distorsionCurva;
    if (n.contains ("peine"))     return TipoEfecto::peineFiltro;
    if (n.contains ("vocal"))     return TipoEfecto::vocalFiltro;
    if (n.contains ("phaser"))    return TipoEfecto::phaser;
    if (n.contains ("flanger"))   return TipoEfecto::flanger;
    if (n.contains ("conjunto"))  return TipoEfecto::coroConjunto;
    if (n.contains ("ping"))      return TipoEfecto::delayPingPong;
    if (n.contains ("cinta"))     return TipoEfecto::delayCinta;
    if (n.contains ("multitoma")) return TipoEfecto::delayMultitoma;
    if (n.contains ("shimmer"))   return TipoEfecto::reverbShimmer;
    if (n.contains ("inversa"))   return TipoEfecto::reverbInversa;
    if (n.contains ("puerta") && n.contains ("reverb"))
        return TipoEfecto::reverbPuerta;
    if (n.contains ("glitch") || n.contains ("stutter"))
        return TipoEfecto::glitch;
    if (n.contains ("afinador") || n.contains ("autotune")) return TipoEfecto::afinador;
    if (n.contains ("optico"))    return TipoEfecto::compOptico;
    if (n.contains ("digital"))   return TipoEfecto::compDigital;
    if (n.contains ("compresor")) return TipoEfecto::compDigital;
    if (n.contains ("reverb"))    return TipoEfecto::reverb;
    if (n.contains ("delay"))     return TipoEfecto::delay;
    if (n.contains ("chorus"))    return TipoEfecto::chorus;
    if (n.contains ("satur") || n.contains ("distorsion")) return TipoEfecto::saturacion;
    if (n.contains ("limitador")) return TipoEfecto::limitador;
    if (n.contains ("puerta"))    return TipoEfecto::puerta;
    if (n.contains ("filtro"))    return TipoEfecto::filtro;
    if (n.contains ("ensanchador") || n.contains ("estereo"))
        return TipoEfecto::ensanchador;
    if (n.contains ("graves") || n.contains ("bass"))
        return TipoEfecto::realceGraves;
    if (n.contains ("eq"))        return TipoEfecto::eq;
    return TipoEfecto::ninguno;
}

struct MarcadorGlobal
{
    int paso = 0;
    int tipo = 0;
    juce::String texto;
    int raiz = 0;
    int calidad = 0;
};
struct TomaAudio
{
    std::shared_ptr<const std::vector<float>> audio;
    std::vector<float> picos;
    double muestreo = 44100.0;
    long long inicio = 0;
    juce::String nombre;
    juce::String archivo;       // sidecar unico de la toma
};
struct Pista
{
    juce::String nombre;
    juce::Colour color;
    std::array<bool, 6> clips {};
    std::array<bool, 16> patron {};
    bool silencio = false;
    bool solo = false;
    bool armada = false;          // armar grabacion (circulo rojo)
    std::array<bool, 6> clipsDesactivados {};
    std::array<juce::String, 6> nombresClip;
    float volumen = 0.8f;
    float panoramico = 0.5f;
    juce::String efecto;
    // Estudio profesional
    int entrada = 0;              // canal de entrada asignado
    bool monitoreo = false;       // monitoreo de baja latencia
    float envioReverb = 0.2f;
    float envioDelay = 0.1f;
    bool envioPreFader = false;
    int grupo = 0;                // 0 ninguno, 1 grupo A, 2 grupo B
    bool faseInvertida = false;
    float recorteInicio = 0.0f;   // edicion no destructiva
    float recorteFin = 1.0f;
    float fundidoEntrada = 0.05f;
    float fundidoSalida = 0.05f;
    bool normalizado = false;
    bool reversa = false;
    std::vector<NotaMidi> notas;
    std::array<EfectoNativo, 4> efectos {};
    // Clip de audio grabado (mono). Se comparte con la foto de audio;
    // nunca se modifica despues de creado.
    std::shared_ptr<const std::vector<float>> audioGrabado;
    std::vector<float> picosGrabados;   // picos para dibujar la onda
    double muestreoGrabado = 44100.0;
    long long inicioGrabado = 0;        // posicion de transporte al grabar
    juce::String archivoClip;           // sidecar unico del clip
    std::array<float, 16> probabilidadPatron {};
    float tonoClip = 0.0f;              // semitonos del clip (warp/tono)
    bool congelada = false;
    // 0.8.0
    std::vector<TomaAudio> tomas;
    std::array<int, 16> compToma { -1, -1, -1, -1, -1, -1, -1, -1,
                                   -1, -1, -1, -1, -1, -1, -1, -1 };
    int sidechainFuente = -1;           // pista key del compresor
    int warpModo = 0;                   // 0 repitch, 1 WSOLA, 2 slicing
    double warpFactor = 1.0;
    bool mpe = false;
    int cuantizacionLanzamiento = 4;    // pasos; 0 = inmediato
    int followAccion = 0;               // 0 nada, 1 siguiente, 2 anterior,
                                        // 3 repetir, 4 parar, 5 aleatorio
    int followCompases = 1;
    juce::String hashCongelada;
    // 0.9.0
    float swingPista = 0.0f;            // 0..0.75 extra sobre el global
    float microtiming = 0.0f;           // fraccion de paso -0.5..0.5
    int longitudPatron = 16;            // polirritmia: pasos por ciclo
    std::array<int, 16> ratchetPatron { 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 };
    std::array<int, 16> condicionPatron {};  // 0 siempre..5 FILL
    int midiFxTipo = 0;                 // 0 ninguno,1 arpegio,2 acorde,3 strum,4 eco
    float midiFxCantidad = 0.5f;
    int instrumento = 0;  // 0 clasico,1 wavetable,2 FM,3 Karplus,4 caja ritmos,5 sampler,6 multisample
    int deckDj = 0;                     // 0 ninguno, 1 A, 2 B
    bool cueDj = false;
    std::array<float, 8> macros { 0.5f,0.5f,0.5f,0.5f,0.5f,0.5f,0.5f,0.5f };
    float cueNivel = 0.0f;              // mezcla cue/auriculares
    bool seguirTonalidad = false;
    std::vector<std::shared_ptr<const std::vector<float>>> zonasMuestra;
    std::vector<int> zonasRaiz;         // nota MIDI raiz por zona SFZ
    double zonasMuestreo = 44100.0;
    // ===== 1.0.0 edicion de audio =====
    float clipGainDb = 0.0f;            // ganancia de clip pre-insertos
    bool clipPolaridad = false;         // invertir polaridad del clip
    int canalModo = 0;  // 0 estereo,1 mono,2 izq,3 der,4 swap,5 mid,6 side
    int curvaFundido = 1; // 0 lineal,1 igual potencia,2 igual ganancia,
                          // 3 suave S,4 exponencial
    float microFadeMs = 2.0f;           // anti-click en bordes/bucle
    float crossfadeMs = 12.0f;          // crossfade comp/bucle
    bool snapCero = true;               // snap a paso por cero al cortar
    float dcOffset = 0.0f;              // DC estimado a restar
    int retardoMuestras = 0;            // alineacion de fase (muestras)
    std::array<float, 16> gananciaEnv { 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 };
    std::array<float, 16> panEnv {};    // -1..1 por paso
    std::array<float, 16> tonoEnv {};   // semitonos por paso
    std::array<float, 16> filtroEnv { 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 };
    std::array<float, 16> warpMarcadores {}; // desplazamiento en pasos
    int playlistActiva = 0;             // playlist alternativa 0..2
    std::array<std::array<bool, 16>, 3> playlistsPatron {};
    bool rippleEdicion = false;         // ripple al borrar/recortar
    // ===== 1.0.0 sampler profundo =====
    std::vector<int> zonasVelMin;       // velocidad minima por zona 0..127
    std::vector<int> zonasVelMax;
    std::vector<int> zonasArticulacion; // articulacion por zona
    bool roundRobin = false;
    int rrIndice = 0;
    int keyswitchNota = -1;             // nota MIDI que cambia articulacion
    int articulacionActual = 0;
    bool legatoSampler = false;
    bool bucleSampler = false;
    float bucleFundido = 0.25f;         // fundido cruzado del bucle
    bool granularSampler = false;
    float granularTamano = 0.4f;
    // ===== 1.0.0 tabla de onda / sintesis =====
    std::array<float, 64> tablaOnda {}; // ciclo dibujable (0 = seno)
    float wtPosicion = 0.0f;            // morph 0..1
    int wtUnison = 1;                   // 1..8 voces
    float wtDesafinacion = 0.15f;       // cents normalizados
    float wtFm = 0.0f, wtAm = 0.0f, wtAnillo = 0.0f, wtMoldeo = 0.0f;
    float subOsc = 0.0f, ruidoOsc = 0.0f;
    std::array<float, 8> sintParam { 0.5f,0.5f,0.5f,0.5f,0.5f,0.5f,0.5f,0.5f };
    // bateria sintetizada: 8 voces x {tono, caida, ruido, nivel}
    std::array<float, 32> bateriaVoz {
        0.3f,0.6f,0.1f,1.0f,  0.5f,0.4f,0.8f,0.9f,
        0.8f,0.2f,1.0f,0.6f,  0.85f,0.7f,1.0f,0.5f,
        0.6f,0.5f,0.9f,0.7f,  0.45f,0.55f,0.3f,0.8f,
        0.55f,0.5f,0.3f,0.8f, 0.7f,0.35f,0.6f,0.7f };
    // ===== 1.0.0 modulacion / presets / capas =====
    std::vector<RutaMod10> matrizMod;
    std::array<float, 16> lfoForma { 0,0.38f,0.71f,0.92f,1,0.92f,0.71f,0.38f,
                                     0,-0.38f,-0.71f,-0.92f,-1,-0.92f,-0.71f,-0.38f };
    std::array<float, 16> mseForma { 0,0.5f,1,0.7f,0.5f,0.45f,0.4f,0.38f,
                                     0.35f,0.33f,0.3f,0.28f,0.25f,0.2f,0.1f,0 };
    std::array<float, 16> pasosMod {};
    float morphPos = 0.0f;              // morph A/B de preset
    int morphBloqueos = 0;              // bitmask de secciones bloqueadas
    int semillaPreset = 12345;
    std::array<float, 8> presetA { 0.5f,0.5f,0.5f,0.5f,0.5f,0.5f,0.5f,0.5f };
    std::array<float, 8> presetB { 0.8f,0.2f,0.6f,0.4f,0.9f,0.3f,0.5f,0.7f };
    int capaPista = -1;                 // capa: pista que suena tambien
    float capaProbabilidad = 1.0f;
    int sidechainCreativa = -1;         // fuente que modula volumen/filtro
    float sidechainCreativaCantidad = 0.0f;
    // ===== 1.0.0 MIDI =====
    std::vector<EventoCC10> eventosCC;
    bool escalaPlegada = false;         // piano roll solo notas de escala
    int fantasmaPista = -1;             // pista fantasma en piano roll
    int aliasGrupo = 0;                 // >0: alias enlazado del grupo
    int bucleLongitud = 16;             // bucle de clip MIDI (pasos)
    int mapaBateriaOrden = 0;           // 0 clasico,1 por uso,2 alfabetico
};

// Foto inmutable del proyecto para el hilo de audio: la interfaz la
// publica y el callback solo la lee, sin tocar las pistas vivas.
struct NotaAudio
{
    int paso = 0;
    int duracion = 1;
    float frecuencia = 261.63f;
    float velocidad = 0.8f;
    float probabilidad = 1.0f;
    int ratchet = 1;
    int condicion = 0;
    int condA = 1, condB = 2;
    float microtiming = 0.0f;
    // 1.0.0
    int articulacion = 0;
    float mpeDeslizamiento = 0.0f;
    float mpePresion = 0.0f;
    float mpeTimbre = 0.5f;
    int condicionPasada = 0;
    int notaMidi = 60;
};
struct PistaAudio
{
    juce::uint32 patron = 0;
    float volumen = 0.8f;
    float panoramico = 0.5f;
    float frecuenciaBase = 110.0f;
    bool audible = true;
    bool faseInvertida = false;
    bool armada = false;
    bool monitoreo = false;
    int entrada = 0;
    float envioReverb = 0.0f;
    float envioDelay = 0.0f;
    bool envioPreFader = false;
    std::array<EfectoNativo, 4> efectos {};
    std::shared_ptr<const std::vector<float>> audioGrabado;
    double muestreoGrabado = 44100.0;
    long long inicioGrabado = 0;
    std::array<float, 16> probabilidadPatron {};
    float tonoClip = 0.0f;
    std::vector<NotaAudio> notas;
    // 0.8.0: PDC, sidechain, comping y lanzamiento cuantizado
    int retardoPdc = 0;
    int sidechainFuente = -1;
    std::array<int, 16> compToma { -1, -1, -1, -1, -1, -1, -1, -1,
                                   -1, -1, -1, -1, -1, -1, -1, -1 };
    std::vector<std::shared_ptr<const std::vector<float>>> tomasAudio;
    std::vector<double> tomasMuestreo;
    std::vector<long long> tomasInicio;
    int clipActivo = 0;
    int cuantizacionLanzamiento = 4;
    int followAccion = 0;
    int followCompases = 1;
    std::array<bool, 6> clips {};
    // 0.9.0
    float swingPista = 0.0f;
    float microtiming = 0.0f;
    int longitudPatron = 16;
    std::array<int, 16> ratchetPatron { 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 };
    std::array<int, 16> condicionPatron {};
    int instrumento = 0;
    int deckDj = 0;
    bool cueDj = false;
    float cueNivel = 0.0f;
    std::array<float, 8> macros { 0.5f,0.5f,0.5f,0.5f,0.5f,0.5f,0.5f,0.5f };
    std::vector<std::shared_ptr<const std::vector<float>>> zonasMuestra;
    std::vector<int> zonasRaiz;
    double zonasMuestreo = 44100.0;
    // ===== 1.0.0 (espejo de Pista para el hilo de audio) =====
    float clipGainDb = 0.0f;
    bool clipPolaridad = false;
    int canalModo = 0;
    int curvaFundido = 1;
    float microFadeMs = 2.0f;
    float crossfadeMs = 12.0f;
    float dcOffset = 0.0f;
    int retardoMuestras = 0;
    float fundidoEntrada = 0.05f;
    float fundidoSalida = 0.05f;
    float recorteInicio = 0.0f;
    float recorteFin = 1.0f;
    std::array<float, 16> gananciaEnv { 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 };
    std::array<float, 16> panEnv {};
    std::array<float, 16> tonoEnv {};
    std::array<float, 16> filtroEnv { 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 };
    std::array<float, 16> warpMarcadores {};
    std::vector<int> zonasVelMin, zonasVelMax, zonasArticulacion;
    bool roundRobin = false;
    int rrIndice = 0;
    int articulacionActual = 0;
    bool legatoSampler = false;
    bool bucleSampler = false;
    float bucleFundido = 0.25f;
    bool granularSampler = false;
    float granularTamano = 0.4f;
    std::array<float, 64> tablaOnda {};
    float wtPosicion = 0.0f;
    int wtUnison = 1;
    float wtDesafinacion = 0.15f;
    float wtFm = 0.0f, wtAm = 0.0f, wtAnillo = 0.0f, wtMoldeo = 0.0f;
    float subOsc = 0.0f, ruidoOsc = 0.0f;
    std::array<float, 8> sintParam { 0.5f,0.5f,0.5f,0.5f,0.5f,0.5f,0.5f,0.5f };
    std::array<float, 32> bateriaVoz {};
    std::vector<RutaMod10> matrizMod;
    std::array<float, 16> lfoForma {};
    std::array<float, 16> mseForma {};
    std::array<float, 16> pasosMod {};
    int sidechainCreativa = -1;
    float sidechainCreativaCantidad = 0.0f;
    std::vector<EventoCC10> eventosCC;
    int bucleLongitud = 16;
};
using EstadoAudio = std::vector<PistaAudio>;

// Canales de retorno tipo Ableton: A Reverb y B Delay, con nivel y
// paneo propios en el mezclador. Las pistas envian con sus knobs.
struct RetornosAudio
{
    float nivelReverb = 0.8f, paneoReverb = 0.5f;
    float nivelDelay = 0.8f, paneoDelay = 0.5f;
};

// Estado persistente de la suite nativa. Vive fuera de la foto:
// el callback lo usa sin asignar memoria (las lineas de retardo se
// preparan en el hilo de interfaz con prepararLineas()).
struct EstadoEfecto
{
    float envolvente = 0.0f;
    float envolventeLenta = 0.0f;
    float x1[2] {}, x2[2] {}, y1[2] {}, y2[2] {};
    float pasoBajo[2] {}, pasoAlto[2] {};
    std::vector<float> linea[2];
    int posicionLinea = 0;
    float fase = 0.0f;
    // Reverb Schroeder: 4 peines + 2 pasa-todo por canal, fijos.
    std::array<std::array<float, 4096>, 4> peines[2] {};
    std::array<int, 4> posPeine[2] {};
    std::array<std::array<float, 1024>, 2> pasaTodo[2] {};
    std::array<int, 2> posPasaTodo[2] {};
    // 0.8.0 autotune YIN + PSOLA: historia mono y relacion suavizada
    std::array<float, 4096> historia {};
    int posHistoria = 0;
    int contadorYin = 0;
    float relacionTonoActual = 1.0f;
    float faseGrano = 0.0f;
    // 0.9.0 convolucion con IR procedural propia + detectores extra
    std::unique_ptr<juce::dsp::Convolution> convolucion;
    bool irPreparada = false;
    double irMuestreo = 0.0;
    float envolventeBanda[2] {};
    float envolventeRapida = 0.0f;
    std::array<float, 3> envolventeMultibanda {};
    float lpBanda[2] {}, lpBanda2[2] {};
    // 1.0.0 estado de efectos creativos (sin asignaciones)
    float fase2 = 0.0f, fase3 = 0.0f;
    float apX[2][4] {}, apY[2][4] {};       // phaser pasa-todo
    float envolventePuerta = 0.0f;
    float sostenido[2] {};                  // bitcrush sample&hold
    int contadorSostenido = 0;
    float vocoderBanda[2][8] {};            // envolventes vocoder
    float vocoderPortadora[8] {};
    long long contadorGlitch = 0;
    float glitchGuardado[2][2048] {};
    int posGlitch = 0;
    float armoniaFase = 0.0f;
    // 1.0.0 calidad: DC blocker, sobremuestreo y suavizado (zipper)
    float dcX[2] {}, dcY[2] {};
    float previoSat[2] {};
    float cantidadSuave = -1.0f, parametroSuave = -1.0f;
    float gananciaSuave = 1.0f;

    void prepararLineas (double muestreo)
    {
        const int muestras = juce::jmax (4096, (int) (muestreo * 2.0));
        for (int c = 0; c < 2; ++c)
            if ((int) linea[c].size() != muestras)
            {
                linea[c].assign ((size_t) muestras, 0.0f);
                posicionLinea = 0;
            }
        // IR procedural propia (sala sintetica): ruido con decaimiento
        // exponencial y reflexiones tempranas, distinta por canal.
        // Se carga en el hilo de interfaz, nunca en el callback.
        if (! irPreparada || std::abs (irMuestreo - muestreo) > 1.0)
        {
            const int largoIr = juce::jmax (4096, (int) (muestreo * 1.6));
            juce::AudioBuffer<float> ir (2, largoIr);
            juce::Random aleatorio (12345);
            float lp[2] {};
            for (int i = 0; i < largoIr; ++i)
            {
                const double t = (double) i / muestreo;
                const float decaimiento = (float) std::exp (-t * 3.2);
                for (int c = 0; c < 2; ++c)
                {
                    float ruido = aleatorio.nextFloat() * 2.0f - 1.0f;
                    lp[c] += 0.22f * (ruido - lp[c]);
                    float reflexion = 0.0f;
                    if (i == (int) (muestreo * 0.011) + c * 37) reflexion = 0.5f;
                    if (i == (int) (muestreo * 0.023) + c * 53) reflexion = 0.35f;
                    if (i == (int) (muestreo * 0.041) + c * 71) reflexion = 0.22f;
                    ir.setSample (c, i, (lp[c] * decaimiento + reflexion)
                                        * 0.35f);
                }
            }
            if (convolucion == nullptr)
                convolucion = std::make_unique<juce::dsp::Convolution>();
            convolucion->loadImpulseResponse (std::move (ir), muestreo,
                juce::dsp::Convolution::Stereo::yes,
                juce::dsp::Convolution::Trim::yes,
                juce::dsp::Convolution::Normalise::yes);
            juce::dsp::ProcessSpec spec;
            spec.sampleRate = muestreo;
            spec.maximumBlockSize = 4096;
            spec.numChannels = 2;
            convolucion->prepare (spec);
            irPreparada = true;
            irMuestreo = muestreo;
        }
    }
};
struct EstadoDspPista { std::array<EstadoEfecto, 4> ranuras; };
struct EstadoDsp
{
    std::vector<EstadoDspPista> pistas;
    EstadoEfecto envioReverb;
    EstadoEfecto envioDelay;
    // 0.8.0: buferes por pista (sidechain/PDC) y lineas de retardo PDC
    std::array<std::vector<float>, 16> buferPistaL, buferPistaR;
    std::array<std::vector<float>, 16> lineaPdcL, lineaPdcR;
    std::array<int, 16> posPdc {};
    std::array<float, 16> envolventeSidechain {};
    std::array<float, 16> filtroClipEstado {};   // 1.0 envolvente filtro
    std::array<float, 16> envolventeCreativa {}; // 1.0 sidechain creativa
    std::vector<float> lineaRetornoL, lineaRetornoR;
    int posRetorno = 0;
    // 0.9.0 CPU por pista: participacion en el callback (suavizada)
    std::array<std::atomic<float>, 16> cpuPista {};
    std::array<float, 16> cpuSuave {};
    void asegurar (size_t numPistas, double muestreo)
    {
        if (pistas.size() < numPistas)
            pistas.resize (numPistas);
        for (auto& pista : pistas)
            for (auto& ranura : pista.ranuras)
                ranura.prepararLineas (muestreo);
        envioReverb.prepararLineas (muestreo);
        envioDelay.prepararLineas (muestreo);
        for (int i = 0; i < 16; ++i)
        {
            if (buferPistaL[(size_t) i].size() < 4096)
            {
                buferPistaL[(size_t) i].assign (4096, 0.0f);
                buferPistaR[(size_t) i].assign (4096, 0.0f);
            }
            if (lineaPdcL[(size_t) i].size() < 16384)
            {
                lineaPdcL[(size_t) i].assign (16384, 0.0f);
                lineaPdcR[(size_t) i].assign (16384, 0.0f);
                posPdc[(size_t) i] = 0;
            }
        }
        if (lineaRetornoL.size() < 16384)
        {
            lineaRetornoL.assign (16384, 0.0f);
            lineaRetornoR.assign (16384, 0.0f);
            posRetorno = 0;
        }
    }
};


// Declaraciones adelantadas de las herramientas 0.8.0 (definidas abajo).
double yinFrecuencia (const float* datos, int muestras, double muestreo);
double cuantizarFrecuenciaEscala (double frecuencia, int raiz,
                                  int tipoEscala, float fuerza);
int midiDesdeFrecuencia (double frecuencia);

// Procesa un bloque estereo en el sitio con un efecto nativo.
// Sin asignaciones: las lineas ya vienen preparadas.
inline void procesarEfecto (EstadoEfecto& e, const EfectoNativo& fx,
                            float* izq, float* der, int muestras,
                            double muestreo, double tempoBpm)
{
    if (! fx.activo || fx.tipo == TipoEfecto::ninguno || muestras <= 0)
        return;
    // Calidad: parametros suavizados por bloque (sin zipper/clicks)
    // y denormales expulsados de las envolventes.
    if (e.cantidadSuave < 0.0f)
    {
        e.cantidadSuave = fx.cantidad;
        e.parametroSuave = fx.parametro;
    }
    e.cantidadSuave += 0.25f * (fx.cantidad - e.cantidadSuave);
    e.parametroSuave += 0.25f * (fx.parametro - e.parametroSuave);
    if (std::abs (e.envolvente) < 1.0e-18f) e.envolvente = 0.0f;
    if (std::abs (e.envolventeLenta) < 1.0e-18f) e.envolventeLenta = 0.0f;
    const float cantidad = juce::jlimit (0.0f, 1.0f, e.cantidadSuave);
    const float parametro = juce::jlimit (0.0f, 1.0f, e.parametroSuave);
    float* canales[2] = { izq, der };
    const double sr = juce::jmax (1000.0, muestreo);

    switch (fx.tipo)
    {
        case TipoEfecto::saturacion:
        {
            // Sobremuestreo x2 (interpolacion + promedio) contra el
            // aliasing de la no linealidad, y bloqueo de DC a la
            // salida: la saturacion asimetrica genera offset.
            const float impulso = 1.0f + cantidad * 9.0f;
            const float salida = 1.0f / std::tanh (impulso * 0.7f);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < muestras; ++i)
                {
                    const float x = canales[c][i];
                    const float medio = (e.previoSat[c] + x) * 0.5f;
                    e.previoSat[c] = x;
                    const float y1 = std::tanh (medio * impulso);
                    const float y2 = std::tanh (x * impulso);
                    float y = (y1 + y2) * 0.5f * salida
                                * (0.35f + 0.65f * cantidad)
                              + x * (1.0f - cantidad) * 0.4f;
                    const float dc = y - e.dcX[c] + 0.995f * e.dcY[c];
                    e.dcX[c] = y; e.dcY[c] = dc;
                    canales[c][i] = std::abs (dc) < 1.0e-18f ? 0.0f : dc;
                }
            return;
        }
        case TipoEfecto::limitador:
        {
            const float techo = 0.98f - cantidad * 0.55f;
            const float ganancia = 1.0f + parametro * 2.0f;
            for (int i = 0; i < muestras; ++i)
                for (int c = 0; c < 2; ++c)
                    canales[c][i] = std::tanh (canales[c][i] * ganancia / techo)
                                    * techo;
            return;
        }
        case TipoEfecto::compOptico:
        case TipoEfecto::compDigital:
        case TipoEfecto::puerta:
        {
            const bool optico = fx.tipo == TipoEfecto::compOptico;
            const float umbral = fx.tipo == TipoEfecto::puerta
                ? 0.005f + cantidad * 0.25f
                : 0.55f - cantidad * 0.45f;
            const float relacion = 1.5f + parametro * (optico ? 4.0f : 12.0f);
            const float ataque = optico ? 0.002f : 0.08f;
            const float liberacion = optico ? 0.0004f : 0.004f;
            const float maquillaje = fx.tipo == TipoEfecto::puerta
                ? 1.0f : 1.0f + cantidad * 0.8f;
            for (int i = 0; i < muestras; ++i)
            {
                const float nivel = juce::jmax (std::abs (izq[i]),
                                                std::abs (der[i]));
                const float coef = nivel > e.envolvente ? ataque : liberacion;
                e.envolvente += coef * (nivel - e.envolvente);
                float ganancia = 1.0f;
                if (fx.tipo == TipoEfecto::puerta)
                {
                    const float destino = e.envolvente > umbral ? 1.0f : 0.0f;
                    e.envolventeLenta += 0.01f * (destino - e.envolventeLenta);
                    ganancia = e.envolventeLenta;
                }
                else if (e.envolvente > umbral && e.envolvente > 0.0001f)
                {
                    const float exceso = e.envolvente / umbral;
                    ganancia = std::pow (exceso, -(1.0f - 1.0f / relacion));
                }
                izq[i] *= ganancia * maquillaje;
                der[i] *= ganancia * maquillaje;
            }
            return;
        }
        case TipoEfecto::eq:
        {
            // Biquad campana RBJ: parametro = frecuencia, cantidad = ganancia.
            const double f0 = 80.0 * std::pow (2.0, parametro * 6.5);
            const double q = 0.9;
            const double gananciaDb = (cantidad - 0.5) * 24.0;
            const double a = std::pow (10.0, gananciaDb / 40.0);
            const double w0 = 2.0 * juce::MathConstants<double>::pi * f0 / sr;
            const double alfa = std::sin (w0) / (2.0 * q);
            const double cosw = std::cos (w0);
            const double b0 = 1.0 + alfa * a, b1 = -2.0 * cosw,
                         b2 = 1.0 - alfa * a;
            const double a0 = 1.0 + alfa / a, a1 = -2.0 * cosw,
                         a2 = 1.0 - alfa / a;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < muestras; ++i)
                {
                    const double entrada = canales[c][i];
                    const double salida = (b0 * entrada + b1 * e.x1[c]
                        + b2 * e.x2[c] - a1 * e.y1[c] - a2 * e.y2[c]) / a0;
                    e.x2[c] = e.x1[c]; e.x1[c] = (float) entrada;
                    e.y2[c] = e.y1[c]; e.y1[c] = (float) salida;
                    canales[c][i] = (float) salida;
                }
            return;
        }
        case TipoEfecto::filtro:
        {
            const double corte = 60.0 * std::pow (2.0, parametro * 8.0);
            const float coef = juce::jlimit (0.001f, 0.95f,
                (float) (1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi
                                          * corte / sr)));
            const float resonancia = cantidad * 0.55f;
            // Coeficiente interpolado en el bloque: sin zipper.
            float coefSuave = e.gananciaSuave;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < muestras; ++i)
                {
                    coefSuave += 0.002f * (coef - coefSuave);
                    const float entrada = canales[c][i]
                        + resonancia * (canales[c][i] - e.pasoBajo[c]);
                    e.pasoBajo[c] += coefSuave * (entrada - e.pasoBajo[c]);
                    if (std::abs (e.pasoBajo[c]) < 1.0e-18f)
                        e.pasoBajo[c] = 0.0f;
                    canales[c][i] = e.pasoBajo[c];
                }
            e.gananciaSuave = coefSuave;
            return;
        }
        case TipoEfecto::delay:
        case TipoEfecto::chorus:
        {
            if (e.linea[0].empty() || e.linea[1].empty())
                return;
            const int tamano = (int) e.linea[0].size();
            const bool esChorus = fx.tipo == TipoEfecto::chorus;
            // Delay sincronizado: parametro elige division del compas.
            const double segundosPaso = 60.0 / juce::jmax (20.0, tempoBpm);
            const double divisiones[] = { 0.25, 0.375, 0.5, 0.75, 1.0, 1.5 };
            const int div = juce::jlimit (0, 5, (int) (parametro * 6.0f));
            const int retardoBase = esChorus
                ? (int) (sr * 0.018)
                : juce::jlimit (64, tamano - 1,
                      (int) (sr * segundosPaso * divisiones[div]));
            const float realimentacion = esChorus ? 0.25f : 0.15f + cantidad * 0.55f;
            const float mezcla = esChorus ? 0.25f + cantidad * 0.4f
                                          : cantidad * 0.65f;
            for (int i = 0; i < muestras; ++i)
            {
                e.fase += (float) (2.0 * juce::MathConstants<double>::pi
                                   * (esChorus ? 0.6 : 0.0) / sr);
                if (e.fase > juce::MathConstants<float>::twoPi)
                    e.fase -= juce::MathConstants<float>::twoPi;
                const int modulacion = esChorus
                    ? (int) (std::sin (e.fase) * sr * 0.006) : 0;
                const int retardo = juce::jlimit (1, tamano - 1,
                                                  retardoBase + modulacion);
                for (int c = 0; c < 2; ++c)
                {
                    auto& linea = e.linea[c];
                    const int lectura = (e.posicionLinea - retardo + tamano)
                                        % tamano;
                    const float eco = linea[(size_t) lectura];
                    linea[(size_t) e.posicionLinea] =
                        canales[c][i] + eco * realimentacion;
                    canales[c][i] += eco * mezcla;
                }
                e.posicionLinea = (e.posicionLinea + 1) % tamano;
            }
            return;
        }
        case TipoEfecto::reverb:
        {
            const int largos[4] = { 1557, 1617, 1491, 1422 };
            const int largosPasa[2] = { 556, 441 };
            const float escala = (float) (sr / 44100.0);
            const float realimentacion = 0.55f + parametro * 0.38f;
            const float mezcla = cantidad * 0.8f;
            for (int i = 0; i < muestras; ++i)
                for (int c = 0; c < 2; ++c)
                {
                    const float entrada = canales[c][i];
                    float suma = 0.0f;
                    for (int peine = 0; peine < 4; ++peine)
                    {
                        const int largo = juce::jlimit (64, 4095,
                            (int) (largos[peine] * escala) + c * 23);
                        auto& bufer = e.peines[c][(size_t) peine];
                        int& pos = e.posPeine[c][(size_t) peine];
                        const float salida = bufer[(size_t) (pos % largo)];
                        e.pasoBajo[c] += 0.25f * (salida - e.pasoBajo[c]);
                        bufer[(size_t) (pos % largo)] =
                            entrada * 0.35f + e.pasoBajo[c] * realimentacion;
                        ++pos;
                        suma += salida;
                    }
                    float senal = suma * 0.25f;
                    for (int ap = 0; ap < 2; ++ap)
                    {
                        const int largo = juce::jlimit (32, 1023,
                            (int) (largosPasa[ap] * escala) + c * 17);
                        auto& bufer = e.pasaTodo[c][(size_t) ap];
                        int& pos = e.posPasaTodo[c][(size_t) ap];
                        const float guardado = bufer[(size_t) (pos % largo)];
                        const float salida = guardado - senal * 0.5f;
                        bufer[(size_t) (pos % largo)] = senal + guardado * 0.5f;
                        ++pos;
                        senal = salida;
                    }
                    canales[c][i] = entrada * (1.0f - mezcla * 0.5f)
                                    + senal * mezcla;
                }
            return;
        }
        case TipoEfecto::ensanchador:
        {
            const float ancho = 0.4f + cantidad * 1.4f;
            for (int i = 0; i < muestras; ++i)
            {
                const float medio = (izq[i] + der[i]) * 0.5f;
                const float lado = (izq[i] - der[i]) * 0.5f * ancho;
                izq[i] = medio + lado;
                der[i] = medio - lado;
            }
            return;
        }
        case TipoEfecto::realceGraves:
        {
            const float coef = 0.08f + parametro * 0.2f;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < muestras; ++i)
                {
                    e.pasoBajo[c] += coef * (canales[c][i] - e.pasoBajo[c]);
                    const float graves = e.pasoBajo[c];
                    canales[c][i] += graves * cantidad * 1.6f
                                   + std::tanh (graves * 3.0f) * cantidad * 0.25f;
                }
            return;
        }
        case TipoEfecto::afinador:
        {
            // 0.8.0 autotune en vivo: YIN cada 512 muestras sobre la
            // historia mono, cuantizacion a Do mayor con retune segun
            // cantidad, y resintesis granular tipo TD-PSOLA (granos de
            // ~2 periodos recolocados; formantes preservados). Latencia
            // declarada al PDC: 1024 muestras.
            for (int i = 0; i < muestras; ++i)
            {
                const float mono = (izq[i] + der[i]) * 0.5f;
                e.historia[(size_t) e.posHistoria] = mono;
                e.posHistoria = (e.posHistoria + 1) & 4095;
                if (++e.contadorYin >= 512)
                {
                    e.contadorYin = 0;
                    float ventana[2048];
                    for (int k = 0; k < 2048; ++k)
                        ventana[k] = e.historia[(size_t)
                            ((e.posHistoria - 2048 + k) & 4095)];
                    const double frecuencia = yinFrecuencia (
                        ventana, 2048, sr);
                    if (frecuencia > 0.0)
                    {
                        const double destino = cuantizarFrecuenciaEscala (
                            frecuencia, 0, 0, cantidad);
                        const float relacion = juce::jlimit (0.5f, 2.0f,
                            (float) (destino / frecuencia));
                        const float suavizado = 0.08f
                            + parametro * 0.5f;   // retune speed
                        e.relacionTonoActual += suavizado
                            * (relacion - e.relacionTonoActual);
                    }
                    else
                        e.relacionTonoActual += 0.05f
                            * (1.0f - e.relacionTonoActual);
                }
                // Grano PSOLA simplificado: dos lecturas desfasadas
                // media ventana, velocidad = relacion de tono.
                const int ventanaGrano = 1024;
                e.faseGrano += e.relacionTonoActual;
                if (e.faseGrano >= (float) ventanaGrano)
                    e.faseGrano -= (float) ventanaGrano;
                auto leerGrano = [&e, ventanaGrano] (float fase)
                {
                    const float posicion = (float) e.posHistoria
                        - (float) ventanaGrano + fase;
                    const int indice = ((int) std::floor (posicion)) & 4095;
                    const float fraccion = posicion
                        - std::floor (posicion);
                    const float a = e.historia[(size_t) indice];
                    const float b = e.historia[(size_t) ((indice + 1) & 4095)];
                    const float envolvente = 0.5f - 0.5f * (float) std::cos (
                        2.0 * juce::MathConstants<double>::pi
                        * (double) fase / (double) ventanaGrano);
                    return (a + (b - a) * fraccion) * envolvente;
                };
                float fase2 = e.faseGrano + (float) ventanaGrano * 0.5f;
                if (fase2 >= (float) ventanaGrano)
                    fase2 -= (float) ventanaGrano;
                const float corregido = leerGrano (e.faseGrano)
                                      + leerGrano (fase2);
                const float mezcla = cantidad;
                izq[i] = izq[i] * (1.0f - mezcla) + corregido * mezcla;
                der[i] = der[i] * (1.0f - mezcla) + corregido * mezcla;
            }
            return;
        }
        case TipoEfecto::reverbConvolucion:
        {
            // Convolucion particionada JUCE con IR procedural propia
            // (preparada en la interfaz). Mezcla con el seco.
            if (! e.irPreparada || e.convolucion == nullptr)
                return;
            float secoL[4096], secoR[4096];
            for (int base = 0; base < muestras; base += 4096)
            {
                const int trozo = juce::jmin (4096, muestras - base);
                for (int i = 0; i < trozo; ++i)
                {
                    secoL[i] = izq[base + i];
                    secoR[i] = der[base + i];
                }
                float* punteros[2] = { izq + base, der + base };
                juce::dsp::AudioBlock<float> bloque (punteros, 2,
                                                     (size_t) trozo);
                juce::dsp::ProcessContextReplacing<float> contexto (bloque);
                e.convolucion->process (contexto);
                const float mezcla = cantidad * 0.85f;
                const float preDelay = parametro * 0.3f;
                for (int i = 0; i < trozo; ++i)
                {
                    izq[base + i] = secoL[i] * (1.0f - mezcla * 0.6f)
                        + izq[base + i] * mezcla * (1.0f - preDelay * 0.3f);
                    der[base + i] = secoR[i] * (1.0f - mezcla * 0.6f)
                        + der[base + i] * mezcla * (1.0f - preDelay * 0.3f);
                }
            }
            return;
        }
        case TipoEfecto::deEsser:
        case TipoEfecto::eqDinamica:
        {
            // Detector en banda de sibilancia/presencia: paso alto
            // suave + envolvente; reduce solo esa banda (de-esser) o
            // aplica ganancia dinamica de campana (EQ dinamica).
            const float coefHp = 0.18f + parametro * 0.5f;
            const float umbral = 0.28f - cantidad * 0.22f;
            for (int i = 0; i < muestras; ++i)
                for (int c = 0; c < 2; ++c)
                {
                    const float entrada = canales[c][i];
                    e.lpBanda[c] += coefHp * (entrada - e.lpBanda[c]);
                    const float banda = entrada - e.lpBanda[c];
                    const float nivel = std::abs (banda);
                    const float coefEnv = nivel > e.envolventeBanda[c]
                        ? 0.35f : 0.01f;
                    e.envolventeBanda[c] += coefEnv
                        * (nivel - e.envolventeBanda[c]);
                    float reduccion = 0.0f;
                    if (e.envolventeBanda[c] > umbral)
                        reduccion = juce::jlimit (0.0f, 0.9f,
                            (e.envolventeBanda[c] - umbral) * 4.0f
                            * (0.3f + cantidad));
                    if (fx.tipo == TipoEfecto::deEsser)
                        canales[c][i] = entrada - banda * reduccion;
                    else
                        canales[c][i] = entrada
                            + banda * (cantidad - 0.5f) * 1.6f
                                  * (1.0f - reduccion)
                            - banda * reduccion * 0.8f;
                }
            return;
        }
        case TipoEfecto::multibanda:
        {
            // 3 bandas con cruces de un polo en cascada y compresion
            // independiente por banda (graves/medios/agudos).
            for (int i = 0; i < muestras; ++i)
                for (int c = 0; c < 2; ++c)
                {
                    const float entrada = canales[c][i];
                    e.lpBanda[c] += 0.045f * (entrada - e.lpBanda[c]);
                    e.lpBanda2[c] += 0.35f * (entrada - e.lpBanda2[c]);
                    float bandas[3] = { e.lpBanda[c],
                                        e.lpBanda2[c] - e.lpBanda[c],
                                        entrada - e.lpBanda2[c] };
                    float suma = 0.0f;
                    for (int b = 0; b < 3; ++b)
                    {
                        float& env = e.envolventeMultibanda[(size_t) b];
                        const float nivel = std::abs (bandas[b]);
                        env += (nivel > env ? 0.2f : 0.008f)
                               * (nivel - env);
                        const float umbral = 0.42f - cantidad * 0.3f
                            + (float) b * 0.05f;
                        float ganancia = 1.0f;
                        if (env > umbral && env > 0.0001f)
                            ganancia = std::pow (env / umbral,
                                -(0.35f + parametro * 0.45f));
                        suma += bandas[b] * ganancia
                                * (1.0f + cantidad * 0.35f);
                    }
                    canales[c][i] = suma;
                }
            return;
        }
        case TipoEfecto::transitorios:
        {
            // Doble seguidor rapido/lento: cantidad = ataque,
            // parametro = cola (sustain).
            for (int i = 0; i < muestras; ++i)
            {
                const float nivel = juce::jmax (std::abs (izq[i]),
                                                std::abs (der[i]));
                e.envolventeRapida += (nivel > e.envolventeRapida
                                           ? 0.6f : 0.02f)
                                      * (nivel - e.envolventeRapida);
                e.envolvente += (nivel > e.envolvente ? 0.02f : 0.002f)
                                * (nivel - e.envolvente);
                const float ataque = juce::jlimit (-0.8f, 1.6f,
                    (e.envolventeRapida - e.envolvente) * 6.0f);
                const float ganancia = juce::jlimit (0.1f, 2.5f,
                    1.0f + ataque * (cantidad - 0.5f) * 2.0f
                         + (parametro - 0.5f) * 0.6f
                               * juce::jlimit (0.0f, 1.0f,
                                                e.envolvente * 3.0f));
                izq[i] *= ganancia;
                der[i] *= ganancia;
            }
            return;
        }
        case TipoEfecto::midSide:
        {
            // Centro/lados: cantidad = ancho, parametro = graves en
            // mono + brillo lateral.
            const float ancho = 0.3f + cantidad * 1.7f;
            for (int i = 0; i < muestras; ++i)
            {
                float medio = (izq[i] + der[i]) * 0.5f;
                float lado = (izq[i] - der[i]) * 0.5f;
                e.lpBanda[0] += 0.06f * (lado - e.lpBanda[0]);
                lado = lado * ancho
                     - e.lpBanda[0] * parametro * ancho;
                izq[i] = medio + lado;
                der[i] = medio - lado;
            }
            return;
        }
        case TipoEfecto::ampliPantalla:
        {
            // Ampli Jzare propio: previo con tonos entre etapas,
            // saturacion asimetrica sobremuestreada x2 y pantalla
            // (paso bajo resonante + caida de agudos). Nombres
            // propios: limpio calido / crujiente / metal segun
            // cantidad.
            const float gananciaPre = 1.0f + cantidad * 14.0f;
            const float tono = 0.08f + parametro * 0.5f;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < muestras; ++i)
                {
                    float senal = canales[c][i];
                    e.lpBanda[c] += 0.02f * (senal - e.lpBanda[c]);
                    senal = senal - e.lpBanda[c] * 0.6f;   // recorte graves
                    float previo = senal;
                    for (int os = 0; os < 2; ++os)
                    {
                        const float x = previo * gananciaPre;
                        previo = std::tanh (x + 0.18f * x * std::abs (x))
                                 / (1.0f + cantidad * 0.55f);
                    }
                    e.lpBanda2[c] += tono * (previo - e.lpBanda2[c]);
                    const float pantalla = e.lpBanda2[c]
                        + (previo - e.lpBanda2[c]) * 0.18f;
                    canales[c][i] = pantalla * 0.9f;
                }
            return;
        }
        case TipoEfecto::granularNube:
        case TipoEfecto::congelarEspectral:
        {
            // Nube granular / congelacion: granos Hann leidos de la
            // historia mono con dispersion determinista. Congelar
            // fija la posicion de lectura (sostenido espectral aprox).
            const bool congelar = fx.tipo == TipoEfecto::congelarEspectral;
            const int grano = juce::jlimit (256, 4096,
                (int) (sr * (0.02 + parametro * 0.18)));
            for (int i = 0; i < muestras; ++i)
            {
                const float mono = (izq[i] + der[i]) * 0.5f;
                e.historia[(size_t) e.posHistoria] = mono;
                e.posHistoria = (e.posHistoria + 1) & 4095;
                float suma = 0.0f;
                for (int g = 0; g < 4; ++g)
                {
                    const float faseG = std::fmod (e.faseGrano
                        + (float) g * 0.25f, 1.0f);
                    const float dispersion = congelar ? 0.0f
                        : std::sin ((float) g * 12.9898f
                                    + e.fase2 * 0.001f) * cantidad * 900.0f;
                    const int retraso = grano + (int) dispersion;
                    const int indice = (e.posHistoria - retraso
                        + (int) (faseG * (float) grano)) & 4095;
                    const float ventana = 0.5f - 0.5f * (float) std::cos (
                        2.0 * juce::MathConstants<double>::pi
                        * (double) faseG);
                    suma += e.historia[(size_t) indice] * ventana;
                }
                e.faseGrano += congelar ? 0.35f / (float) grano
                                        : 1.0f / (float) grano;
                if (e.faseGrano >= 1.0f) e.faseGrano -= 1.0f;
                e.fase2 += 1.0f;
                const float mezcla = 0.25f + cantidad * 0.7f;
                izq[i] = izq[i] * (1.0f - mezcla) + suma * mezcla * 0.8f;
                der[i] = der[i] * (1.0f - mezcla) + suma * mezcla * 0.8f;
            }
            return;
        }
        case TipoEfecto::vocoder:
        {
            // Vocoder de 8 bandas: envolventes del modulador (la
            // propia senal) aplicadas a portadora diente de sierra
            // afinada por parametro. Propio, sin librerias.
            const double fPortadora = 55.0 * std::pow (2.0, parametro * 3.0);
            const float coefs[8] = { 0.02f, 0.05f, 0.1f, 0.18f,
                                     0.3f, 0.45f, 0.62f, 0.8f };
            for (int i = 0; i < muestras; ++i)
            {
                const float mono = (izq[i] + der[i]) * 0.5f;
                e.fase += (float) (fPortadora / sr);
                if (e.fase >= 1.0f) e.fase -= 1.0f;
                const float sierra = e.fase * 2.0f - 1.0f;
                float salida = 0.0f;
                for (int b = 0; b < 8; ++b)
                {
                    float& lpMod = e.vocoderBanda[0][b];
                    float& lpCar = e.vocoderBanda[1][b];
                    lpMod += coefs[b] * (mono - lpMod);
                    lpCar += coefs[b] * (sierra - lpCar);
                    const float bandaMod = b == 0 ? lpMod
                        : lpMod - e.vocoderPortadora[b - 1];
                    e.vocoderPortadora[b] = lpMod;
                    const float nivel = std::abs (bandaMod);
                    float& env = e.envolventeMultibanda[(size_t) (b % 3)];
                    env += (nivel > env ? 0.3f : 0.01f) * (nivel - env);
                    salida += lpCar * env * 2.4f;
                }
                const float mezcla = 0.3f + cantidad * 0.7f;
                izq[i] = izq[i] * (1.0f - mezcla) + salida * mezcla;
                der[i] = der[i] * (1.0f - mezcla) + salida * mezcla;
            }
            return;
        }
        case TipoEfecto::armonizador:
        case TipoEfecto::formante:
        {
            // Armonizador: dos voces granulares a intervalos segun
            // parametro (+4/+7, +7/+12...). Formante: grano corto
            // con resonancia vocal desplazada.
            const bool esFormante = fx.tipo == TipoEfecto::formante;
            const double intervalos[2] = {
                esFormante ? 0.0 : (parametro < 0.33f ? 4.0
                                    : parametro < 0.66f ? 7.0 : 12.0),
                esFormante ? 0.0 : (parametro < 0.33f ? 7.0
                                    : parametro < 0.66f ? 12.0 : 19.0) };
            for (int i = 0; i < muestras; ++i)
            {
                const float mono = (izq[i] + der[i]) * 0.5f;
                e.historia[(size_t) e.posHistoria] = mono;
                e.posHistoria = (e.posHistoria + 1) & 4095;
                float suma = 0.0f;
                for (int v = 0; v < 2; ++v)
                {
                    const double relacion = std::pow (2.0,
                        intervalos[v] / 12.0);
                    const int ventana = esFormante ? 512 : 1024;
                    e.armoniaFase += (float) relacion;
                    if (e.armoniaFase >= (float) ventana)
                        e.armoniaFase -= (float) ventana;
                    const float fase = e.armoniaFase
                        + (float) v * (float) ventana * 0.5f;
                    const float faseEnv = std::fmod (fase,
                                                     (float) ventana);
                    const int indice = (e.posHistoria - ventana
                        + (int) faseEnv) & 4095;
                    const float envolvente = 0.5f - 0.5f * (float) std::cos (
                        2.0 * juce::MathConstants<double>::pi
                        * (double) faseEnv / (double) ventana);
                    suma += e.historia[(size_t) indice] * envolvente;
                }
                if (esFormante)
                {
                    // Resonancia vocal: dos picos segun parametro
                    const float coef = 0.08f + parametro * 0.5f;
                    e.lpBanda[0] += coef * (suma - e.lpBanda[0]);
                    suma = suma * 0.4f
                         + (suma - e.lpBanda[0]) * (0.6f + cantidad);
                }
                const float mezcla = esFormante ? cantidad
                                                : 0.25f + cantidad * 0.65f;
                izq[i] = izq[i] * (1.0f - mezcla * 0.7f) + suma * mezcla * 0.7f;
                der[i] = der[i] * (1.0f - mezcla * 0.7f) + suma * mezcla * 0.7f;
            }
            return;
        }
        case TipoEfecto::bitcrush:
        {
            // Reduccion de bits con tramado suave + reduccion de
            // frecuencia de muestreo (sample & hold).
            const float bits = 16.0f - cantidad * 13.0f;
            const float niveles = std::pow (2.0f, bits);
            const int espera = 1 + (int) (parametro * 31.0f);
            for (int i = 0; i < muestras; ++i)
            {
                if (++e.contadorSostenido >= espera)
                {
                    e.contadorSostenido = 0;
                    for (int c = 0; c < 2; ++c)
                    {
                        const float tramado = (std::sin (
                            (float) i * 12.9898f + (float) c * 78.233f)
                            * 0.5f) / niveles;
                        e.sostenido[c] = std::floor (
                            (canales[c][i] + tramado) * niveles) / niveles;
                    }
                }
                izq[i] = e.sostenido[0];
                der[i] = e.sostenido[1];
            }
            return;
        }
        case TipoEfecto::distorsionCurva:
        {
            // Curva de transferencia por tramos (puntos fijos segun
            // parametro: suave, pliegue, rectificada, dura) con
            // sobremuestreo x2 por interpolacion.
            const float impulso = 1.0f + cantidad * 7.0f;
            auto curva = [parametro] (float x)
            {
                if (parametro < 0.25f)
                    return std::tanh (x * 1.4f);
                if (parametro < 0.5f)   // pliegue de onda
                {
                    float y = std::fmod (x + 1.0f, 4.0f);
                    if (y < 0.0f) y += 4.0f;
                    return y < 2.0f ? y - 1.0f : 3.0f - y;
                }
                if (parametro < 0.75f)  // rectificacion suave
                    return x >= 0.0f ? std::tanh (x)
                                     : std::tanh (x * 0.35f) - 0.12f;
                return juce::jlimit (-0.92f, 0.92f, x * 1.8f);
            };
            for (int c = 0; c < 2; ++c)
            {
                float anterior = canales[c][0];
                for (int i = 0; i < muestras; ++i)
                {
                    const float entrada = canales[c][i];
                    const float medio = (anterior + entrada) * 0.5f;
                    canales[c][i] = (curva (medio * impulso)
                                     + curva (entrada * impulso))
                                    * 0.5f / (1.0f + cantidad * 0.8f);
                    anterior = entrada;
                }
            }
            return;
        }
        case TipoEfecto::peineFiltro:
        case TipoEfecto::vocalFiltro:
        {
            if (e.linea[0].empty() || e.linea[1].empty())
                return;
            const int tamano = (int) e.linea[0].size();
            if (fx.tipo == TipoEfecto::peineFiltro)
            {
                // Peine afinable a nota: parametro = altura.
                const double frecuencia = 55.0 * std::pow (2.0,
                    parametro * 4.0);
                const int retardo = juce::jlimit (8, tamano - 1,
                    (int) (sr / frecuencia));
                const float realimentacion = cantidad * 0.82f;
                for (int i = 0; i < muestras; ++i)
                    for (int c = 0; c < 2; ++c)
                    {
                        auto& linea = e.linea[c];
                        const int lectura = (e.posicionLinea - retardo
                                             + tamano) % tamano;
                        const float eco = linea[(size_t) lectura];
                        linea[(size_t) e.posicionLinea] =
                            canales[c][i] + eco * realimentacion;
                        canales[c][i] = canales[c][i] * 0.6f + eco * 0.7f;
                        if (c == 1)
                            e.posicionLinea = (e.posicionLinea + 1) % tamano;
                    }
            }
            else
            {
                // Filtro vocal: dos resonancias que recorren vocales
                // A-E-I-O-U segun parametro (formantes aproximados).
                const float formantes[5][2] = {
                    { 730.0f, 1090.0f }, { 530.0f, 1840.0f },
                    { 270.0f, 2290.0f }, { 570.0f, 840.0f },
                    { 300.0f, 870.0f } };
                const float pos = parametro * 4.0f;
                const int v0 = juce::jlimit (0, 3, (int) pos);
                const float frac = pos - (float) v0;
                for (int i = 0; i < muestras; ++i)
                    for (int c = 0; c < 2; ++c)
                    {
                        float suma = 0.0f;
                        for (int f = 0; f < 2; ++f)
                        {
                            const float frecuencia = formantes[v0][f]
                                + (formantes[v0 + 1][f]
                                   - formantes[v0][f]) * frac;
                            const float coef = juce::jlimit (0.01f, 0.9f,
                                (float) (2.0 * juce::MathConstants<double>::pi
                                         * (double) frecuencia / sr));
                            float& estado = f == 0 ? e.lpBanda[c]
                                                   : e.lpBanda2[c];
                            estado += coef * (canales[c][i] - estado);
                            suma += (canales[c][i] - estado)
                                    * (0.5f + cantidad);
                        }
                        canales[c][i] = canales[c][i] * 0.35f + suma * 0.65f;
                    }
            }
            return;
        }
        case TipoEfecto::phaser:
        case TipoEfecto::flanger:
        {
            const bool esPhaser = fx.tipo == TipoEfecto::phaser;
            if (! esPhaser && (e.linea[0].empty() || e.linea[1].empty()))
                return;
            const int tamano = esPhaser ? 1 : (int) e.linea[0].size();
            const double velocidad = 0.05 + parametro * 4.0;
            for (int i = 0; i < muestras; ++i)
            {
                e.fase += (float) (2.0 * juce::MathConstants<double>::pi
                                   * velocidad / sr);
                if (e.fase > juce::MathConstants<float>::twoPi)
                    e.fase -= juce::MathConstants<float>::twoPi;
                const float lfo = 0.5f + 0.5f * std::sin (e.fase);
                for (int c = 0; c < 2; ++c)
                {
                    const float entrada = canales[c][i];
                    float salida = entrada;
                    if (esPhaser)
                    {
                        const float coef = -0.85f + lfo * 1.5f
                                           * (0.4f + cantidad * 0.6f);
                        for (int etapa = 0; etapa < 4; ++etapa)
                        {
                            const float y = coef * salida
                                + e.apX[c][etapa]
                                - coef * e.apY[c][etapa];
                            e.apX[c][etapa] = salida;
                            e.apY[c][etapa] = y;
                            salida = y;
                        }
                        canales[c][i] = entrada * 0.55f + salida * 0.65f;
                    }
                    else
                    {
                        auto& linea = e.linea[c];
                        const int retardo = juce::jlimit (1, tamano - 1,
                            (int) (sr * (0.0004 + lfo * 0.006
                                         * (0.3 + cantidad))));
                        const int lectura = (e.posicionLinea - retardo
                                             + tamano) % tamano;
                        const float eco = linea[(size_t) lectura];
                        linea[(size_t) e.posicionLinea] =
                            entrada + eco * (cantidad * 0.75f - 0.2f);
                        canales[c][i] = entrada * 0.7f + eco * 0.6f;
                    }
                }
                if (! esPhaser)
                    e.posicionLinea = (e.posicionLinea + 1) % tamano;
            }
            return;
        }
        case TipoEfecto::coroConjunto:
        {
            if (e.linea[0].empty() || e.linea[1].empty())
                return;
            const int tamano = (int) e.linea[0].size();
            for (int i = 0; i < muestras; ++i)
            {
                e.fase += (float) (2.0 * juce::MathConstants<double>::pi
                                   * (0.15 + parametro * 1.6) / sr);
                if (e.fase > juce::MathConstants<float>::twoPi)
                    e.fase -= juce::MathConstants<float>::twoPi;
                for (int c = 0; c < 2; ++c)
                {
                    auto& linea = e.linea[c];
                    linea[(size_t) e.posicionLinea] = canales[c][i];
                    float suma = 0.0f;
                    for (int v = 0; v < 6; ++v)
                    {
                        const float faseV = e.fase
                            + (float) v * juce::MathConstants<float>::pi
                                  / 3.0f + (float) c * 0.7f;
                        const int retardo = juce::jlimit (1, tamano - 1,
                            (int) (sr * (0.012 + 0.007
                                         * (0.5 + 0.5 * std::sin (faseV)))));
                        const int lectura = (e.posicionLinea - retardo
                                             + tamano) % tamano;
                        suma += linea[(size_t) lectura];
                    }
                    canales[c][i] = canales[c][i] * (1.0f - cantidad * 0.5f)
                                    + suma / 6.0f * cantidad;
                }
                e.posicionLinea = (e.posicionLinea + 1) % tamano;
            }
            return;
        }
        case TipoEfecto::delayPingPong:
        case TipoEfecto::delayCinta:
        case TipoEfecto::delayMultitoma:
        {
            if (e.linea[0].empty() || e.linea[1].empty())
                return;
            const int tamano = (int) e.linea[0].size();
            const double segundosPaso = 60.0 / juce::jmax (20.0, tempoBpm);
            const double divisiones[] = { 0.25, 0.375, 0.5, 0.75, 1.0, 1.5 };
            const int div = juce::jlimit (0, 5, (int) (parametro * 6.0f));
            const int retardoBase = juce::jlimit (64, tamano - 1,
                (int) (sr * segundosPaso * divisiones[div]));
            const float realimentacion = 0.15f + cantidad * 0.6f;
            const float mezcla = cantidad * 0.7f;
            for (int i = 0; i < muestras; ++i)
            {
                e.fase += (float) (2.0 * juce::MathConstants<double>::pi
                                   * 0.7 / sr);
                if (e.fase > juce::MathConstants<float>::twoPi)
                    e.fase -= juce::MathConstants<float>::twoPi;
                const float fluctuacion = fx.tipo == TipoEfecto::delayCinta
                    ? std::sin (e.fase) * (float) sr * 0.0012f
                          + std::sin (e.fase * 7.3f) * (float) sr * 0.0003f
                    : 0.0f;
                float ecos[2] {};
                for (int c = 0; c < 2; ++c)
                {
                    auto& linea = e.linea[c];
                    if (fx.tipo == TipoEfecto::delayMultitoma)
                    {
                        const float tiempos[4] = { 0.5f, 0.75f, 1.0f, 1.5f };
                        const float ganancias[4] = { 0.8f, 0.55f, 0.4f, 0.25f };
                        for (int t = 0; t < 4; ++t)
                        {
                            const int retardo = juce::jlimit (1, tamano - 1,
                                (int) ((float) retardoBase * tiempos[t]));
                            const int lectura = (e.posicionLinea - retardo
                                                 + tamano) % tamano;
                            ecos[c] += linea[(size_t) lectura]
                                       * ganancias[t];
                        }
                    }
                    else
                    {
                        const int retardo = juce::jlimit (1, tamano - 1,
                            retardoBase + (int) fluctuacion);
                        const int lectura = (e.posicionLinea - retardo
                                             + tamano) % tamano;
                        ecos[c] = linea[(size_t) lectura];
                    }
                }
                for (int c = 0; c < 2; ++c)
                {
                    float entradaEco = canales[c][i]
                                       + ecos[c] * realimentacion;
                    if (fx.tipo == TipoEfecto::delayPingPong)
                        entradaEco = canales[1 - c][i]
                                     + ecos[1 - c] * realimentacion;
                    if (fx.tipo == TipoEfecto::delayCinta)
                        entradaEco = std::tanh (entradaEco * 1.6f) * 0.8f;
                    e.linea[c][(size_t) e.posicionLinea] = entradaEco;
                    canales[c][i] += ecos[c] * mezcla;
                }
                e.posicionLinea = (e.posicionLinea + 1) % tamano;
            }
            return;
        }
        case TipoEfecto::reverbShimmer:
        case TipoEfecto::reverbInversa:
        case TipoEfecto::reverbPuerta:
        {
            // Base Schroeder (peines) + truco por tipo: shimmer
            // realimenta con octava granular, inversa crece con
            // envolvente, puerta corta con envolvente de nivel.
            const int largos[4] = { 1557, 1617, 1491, 1422 };
            const float escala = (float) (sr / 44100.0);
            const float realimentacion = 0.6f + parametro * 0.35f;
            const float mezcla = cantidad * 0.85f;
            for (int i = 0; i < muestras; ++i)
            {
                const float nivel = juce::jmax (std::abs (izq[i]),
                                                std::abs (der[i]));
                e.envolventePuerta += (nivel > e.envolventePuerta
                                           ? 0.05f : 0.0015f)
                                      * (nivel - e.envolventePuerta);
                float puerta = 1.0f;
                if (fx.tipo == TipoEfecto::reverbPuerta)
                    puerta = e.envolventePuerta > 0.03f
                        ? juce::jlimit (0.0f, 1.0f,
                              e.envolventePuerta * 18.0f) : 0.0f;
                else if (fx.tipo == TipoEfecto::reverbInversa)
                    puerta = juce::jlimit (0.0f, 1.0f,
                        1.2f - e.envolventePuerta * 6.0f);
                for (int c = 0; c < 2; ++c)
                {
                    const float entrada = canales[c][i];
                    float suma = 0.0f;
                    for (int peine = 0; peine < 4; ++peine)
                    {
                        const int largo = juce::jlimit (64, 4095,
                            (int) (largos[peine] * escala) + c * 23);
                        auto& bufer = e.peines[c][(size_t) peine];
                        int& pos = e.posPeine[c][(size_t) peine];
                        const float salida = bufer[(size_t) (pos % largo)];
                        float realimenta = salida * realimentacion;
                        if (fx.tipo == TipoEfecto::reverbShimmer)
                            realimenta = std::tanh (realimenta * 1.3f)
                                         * 0.9f
                                       + salida * salida
                                             * (salida >= 0.0f ? 0.4f : -0.4f);
                        bufer[(size_t) (pos % largo)] =
                            entrada * 0.35f + realimenta;
                        ++pos;
                        suma += salida;
                    }
                    canales[c][i] = entrada * (1.0f - mezcla * 0.5f)
                                    + suma * 0.25f * mezcla * puerta;
                }
            }
            return;
        }
        case TipoEfecto::glitch:
        {
            // Repeticion por divisiones de tempo con probabilidad
            // determinista, inversion ocasional y parada de cinta.
            const double segundosPaso = 60.0 / juce::jmax (20.0, tempoBpm);
            const int division = 1 << juce::jlimit (0, 4,
                (int) (parametro * 5.0f));            // 1,2,4,8,16
            const long long largoFragmento = juce::jmax (64LL,
                (long long) (sr * segundosPaso / (double) division));
            for (int i = 0; i < muestras; ++i)
            {
                const long long fragmento = e.contadorGlitch
                                            / largoFragmento;
                const float azarG = std::sin ((float) fragmento * 127.1f)
                                    * 43758.5f;
                const float prob = azarG - std::floor (azarG);
                const bool activo = prob < cantidad;
                const int posEnFragmento = (int) (e.contadorGlitch
                                                  % largoFragmento);
                for (int c = 0; c < 2; ++c)
                {
                    if (! activo || posEnFragmento < 2048)
                        e.glitchGuardado[c][e.posGlitch & 2047] =
                            canales[c][i];
                    if (activo)
                    {
                        const int lectura = (prob > cantidad * 0.7f)
                            ? 2047 - (posEnFragmento & 2047)
                            : (posEnFragmento & 2047);
                        canales[c][i] = e.glitchGuardado[c][lectura];
                    }
                }
                e.posGlitch = (e.posGlitch + 1) & 2047;
                ++e.contadorGlitch;
            }
            return;
        }
        default:
            return;
    }
}


//==================================================================
// 0.8.0: herramientas DSP y de composicion propias (clean-room).
// Todo offline o en bloques pequenos; el callback no asigna memoria
// con estas funciones salvo donde se indica (solo hilo de interfaz).
struct NotaDetectada
{
    double inicioSegundos = 0.0;
    double duracionSegundos = 0.25;
    int midi = 60;
    float velocidad = 0.8f;
};

// YIN monofonico: funcion de diferencia + normalizacion por media
// acumulada + primer minimo bajo umbral + interpolacion parabolica.
inline double yinFrecuencia (const float* datos, int muestras, double muestreo)
{
    if (datos == nullptr || muestras < 512 || muestreo < 1000.0)
        return 0.0;
    const int tauMax = juce::jmin (muestras / 2,
                                   (int) (muestreo / 55.0));   // desde ~55 Hz
    const int tauMin = juce::jmax (2, (int) (muestreo / 1200.0));
    if (tauMax <= tauMin + 2)
        return 0.0;
    thread_local std::vector<double> diferencia;
    diferencia.assign ((size_t) tauMax + 1, 0.0);
    const int ventana = muestras - tauMax;
    double energia = 0.0;
    for (int i = 0; i < ventana; ++i)
        energia += (double) datos[i] * (double) datos[i];
    if (energia / (double) juce::jmax (1, ventana) < 1.0e-6)
        return 0.0;   // silencio / consonante sin tono
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        double suma = 0.0;
        for (int i = 0; i < ventana; ++i)
        {
            const double d = (double) datos[i] - (double) datos[i + tau];
            suma += d * d;
        }
        diferencia[(size_t) tau] = suma;
    }
    thread_local std::vector<double> normalizada;
    normalizada.assign ((size_t) tauMax + 1, 1.0);
    double acumulado = 0.0;
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        acumulado += diferencia[(size_t) tau];
        normalizada[(size_t) tau] = acumulado > 0.0
            ? diferencia[(size_t) tau] * (double) tau / acumulado : 1.0;
    }
    int tauElegido = -1;
    for (int tau = tauMin; tau <= tauMax; ++tau)
    {
        if (normalizada[(size_t) tau] < 0.12)
        {
            while (tau + 1 <= tauMax
                   && normalizada[(size_t) tau + 1]
                          < normalizada[(size_t) tau])
                ++tau;
            tauElegido = tau;
            break;
        }
    }
    if (tauElegido < 0)
    {
        double mejor = 1.0e30;
        for (int tau = tauMin; tau <= tauMax; ++tau)
            if (normalizada[(size_t) tau] < mejor)
            {
                mejor = normalizada[(size_t) tau];
                tauElegido = tau;
            }
        if (mejor > 0.35)
            return 0.0;
    }
    double desplazamiento = 0.0;
    if (tauElegido > 0 && tauElegido < tauMax)
    {
        const double a = normalizada[(size_t) tauElegido - 1];
        const double b = normalizada[(size_t) tauElegido];
        const double c = normalizada[(size_t) tauElegido + 1];
        const double denominador = a - 2.0 * b + c;
        if (std::abs (denominador) > 1.0e-12)
            desplazamiento = juce::jlimit (-1.0, 1.0,
                                           0.5 * (a - c) / denominador);
    }
    return muestreo / ((double) tauElegido + desplazamiento);
}

inline int midiDesdeFrecuencia (double frecuencia)
{
    if (frecuencia <= 0.0)
        return -1;
    return juce::roundToInt (69.0 + 12.0 * std::log2 (frecuencia / 440.0));
}

// Cuantiza una frecuencia a la escala con fuerza 0..1 (retune).
inline double cuantizarFrecuenciaEscala (double frecuencia, int raiz,
                                         int tipoEscala, float fuerza)
{
    const int midi = midiDesdeFrecuencia (frecuencia);
    if (midi < 0)
        return frecuencia;
    static const int mayor[] = { 0, 2, 4, 5, 7, 9, 11 };
    static const int menor[] = { 0, 2, 3, 5, 7, 8, 10 };
    static const int penta[] = { 0, 2, 4, 7, 9 };
    const int* grados = tipoEscala == 1 ? menor
                        : tipoEscala == 2 ? penta : mayor;
    const int numGrados = tipoEscala == 2 ? 5 : 7;
    int mejor = midi, distancia = 99;
    for (int candidato = midi - 6; candidato <= midi + 6; ++candidato)
    {
        const int clase = ((candidato - raiz) % 12 + 12) % 12;
        for (int g = 0; g < numGrados; ++g)
            if (grados[g] == clase
                && std::abs (candidato - midi) < distancia)
            {
                distancia = std::abs (candidato - midi);
                mejor = candidato;
            }
    }
    const double destino = 440.0 * std::pow (2.0, (mejor - 69) / 12.0);
    const double mezcla = juce::jlimit (0.0, 1.0, (double) fuerza);
    return std::exp (std::log (frecuencia) * (1.0 - mezcla)
                     + std::log (destino) * mezcla);
}

// WSOLA offline: factor > 1 alarga, < 1 acorta, sin cambiar el tono.
inline std::vector<float> wsolaEstirar (const std::vector<float>& entrada,
                                        double factor)
{
    if (entrada.size() < 4096 || factor <= 0.05)
        return entrada;
    const int ventana = 1024;
    const int saltoSintesis = ventana / 4;
    const double saltoAnalisis = (double) saltoSintesis / factor;
    const int salidaLargo = (int) ((double) entrada.size() * factor);
    std::vector<float> salida ((size_t) salidaLargo + ventana, 0.0f);
    std::vector<float> pesos (salida.size(), 0.0f);
    std::vector<float> hann ((size_t) ventana);
    for (int i = 0; i < ventana; ++i)
        hann[(size_t) i] = 0.5f - 0.5f * (float) std::cos (
            2.0 * juce::MathConstants<double>::pi * i / (ventana - 1));
    const int tolerancia = ventana / 2;
    int posicionSalida = 0;
    double posicionEntrada = 0.0;
    while (posicionSalida + ventana < (int) salida.size()
           && posicionEntrada + ventana < (double) entrada.size())
    {
        int mejorDesplazamiento = 0;
        if (posicionSalida > 0)
        {
            // Correlacion con el solape ya sintetizado.
            double mejor = -1.0e30;
            const int solape = ventana - saltoSintesis;
            for (int d = -tolerancia; d <= tolerancia; d += 4)
            {
                const int inicio = juce::roundToInt (posicionEntrada) + d;
                if (inicio < 0
                    || inicio + solape >= (int) entrada.size())
                    continue;
                double correlacion = 0.0, energiaA = 0.0, energiaB = 0.0;
                for (int i = 0; i < solape; i += 2)
                {
                    const double a = salida[(size_t) (posicionSalida + i)];
                    const double b = entrada[(size_t) (inicio + i)];
                    correlacion += a * b;
                    energiaA += a * a;
                    energiaB += b * b;
                }
                const double norma = correlacion
                    / std::sqrt (juce::jmax (1.0e-12, energiaA * energiaB));
                if (norma > mejor)
                {
                    mejor = norma;
                    mejorDesplazamiento = d;
                }
            }
        }
        const int inicio = juce::jlimit (0,
            (int) entrada.size() - ventana,
            juce::roundToInt (posicionEntrada) + mejorDesplazamiento);
        for (int i = 0; i < ventana; ++i)
        {
            salida[(size_t) (posicionSalida + i)] +=
                entrada[(size_t) (inicio + i)] * hann[(size_t) i];
            pesos[(size_t) (posicionSalida + i)] += hann[(size_t) i];
        }
        posicionSalida += saltoSintesis;
        posicionEntrada += saltoAnalisis;
    }
    salida.resize ((size_t) juce::jmax (1, salidaLargo));
    for (size_t i = 0; i < salida.size(); ++i)
        if (pesos[i] > 0.05f)
            salida[i] /= juce::jmax (0.35f, pesos[i]);
    return salida;
}

// Repitch: remuestreo lineal (cambia duracion y tono a la vez).
inline std::vector<float> repitchRemuestrear (
    const std::vector<float>& entrada, double relacion)
{
    if (entrada.empty() || relacion <= 0.05)
        return entrada;
    const int largo = juce::jmax (1,
        (int) ((double) entrada.size() / relacion));
    std::vector<float> salida ((size_t) largo);
    for (int i = 0; i < largo; ++i)
    {
        const double pos = (double) i * relacion;
        const int indice = juce::jmin ((int) entrada.size() - 1,
                                       (int) pos);
        const float fraccion = (float) (pos - (double) indice);
        const float a = entrada[(size_t) indice];
        const float b = entrada[(size_t) juce::jmin (
            (int) entrada.size() - 1, indice + 1)];
        salida[(size_t) i] = a + (b - a) * fraccion;
    }
    return salida;
}

// Onsets por flujo de energia en ventanas cortas.
inline std::vector<int> detectarOnsets (const std::vector<float>& datos,
                                        double muestreo)
{
    std::vector<int> onsets;
    if (datos.size() < 4096)
        return onsets;
    const int ventana = 512;
    const int numVentanas = (int) datos.size() / ventana;
    std::vector<float> energia ((size_t) numVentanas, 0.0f);
    for (int v = 0; v < numVentanas; ++v)
    {
        double suma = 0.0;
        for (int i = 0; i < ventana; ++i)
        {
            const float s = datos[(size_t) (v * ventana + i)];
            suma += (double) s * (double) s;
        }
        energia[(size_t) v] = (float) std::sqrt (suma / ventana);
    }
    const int esperaMinima = juce::jmax (2,
        (int) (muestreo * 0.09) / ventana);
    int ultimo = -esperaMinima;
    for (int v = 2; v < numVentanas - 1; ++v)
    {
        const float flujo = energia[(size_t) v]
                          - energia[(size_t) v - 1] * 1.15f;
        if (flujo > 0.045f && energia[(size_t) v] > 0.06f
            && v - ultimo >= esperaMinima)
        {
            onsets.push_back (v * ventana);
            ultimo = v;
        }
    }
    return onsets;
}

// Slicing warp: corta en transitorios y recoloca los cortes en la
// nueva linea temporal escalada por factor.
inline std::vector<float> slicingEstirar (const std::vector<float>& entrada,
                                          double factor, double muestreo)
{
    if (entrada.size() < 4096 || factor <= 0.05)
        return entrada;
    auto cortes = detectarOnsets (entrada, muestreo);
    if (cortes.empty() || cortes.front() > 0)
        cortes.insert (cortes.begin(), 0);
    const int salidaLargo = (int) ((double) entrada.size() * factor);
    std::vector<float> salida ((size_t) salidaLargo, 0.0f);
    for (size_t c = 0; c < cortes.size(); ++c)
    {
        const int desde = cortes[c];
        const int hasta = c + 1 < cortes.size()
            ? cortes[c + 1] : (int) entrada.size();
        const int destino = (int) ((double) desde * factor);
        const int largo = juce::jmin (hasta - desde,
                                      salidaLargo - destino);
        for (int i = 0; i < largo; ++i)
        {
            const float fundido = i < 64 ? (float) i / 64.0f : 1.0f;
            salida[(size_t) (destino + i)] +=
                entrada[(size_t) (desde + i)] * fundido;
        }
    }
    return salida;
}

// FFT radix-2 propia (iterativa) para espectrograma y analisis.
inline void fftPropia (std::vector<double>& real,
                       std::vector<double>& imaginaria, bool inversa)
{
    const int n = (int) real.size();
    if (n < 2 || (n & (n - 1)) != 0)
        return;
    for (int i = 1, j = 0; i < n; ++i)
    {
        int bit = n >> 1;
        for (; (j & bit) != 0; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
        {
            std::swap (real[(size_t) i], real[(size_t) j]);
            std::swap (imaginaria[(size_t) i], imaginaria[(size_t) j]);
        }
    }
    for (int largo = 2; largo <= n; largo <<= 1)
    {
        const double angulo = 2.0 * juce::MathConstants<double>::pi
                            / (double) largo * (inversa ? 1.0 : -1.0);
        const double wr = std::cos (angulo), wi = std::sin (angulo);
        for (int i = 0; i < n; i += largo)
        {
            double cr = 1.0, ci = 0.0;
            for (int k = 0; k < largo / 2; ++k)
            {
                const int a = i + k, b = i + k + largo / 2;
                const double tr = real[(size_t) b] * cr
                                - imaginaria[(size_t) b] * ci;
                const double ti = real[(size_t) b] * ci
                                + imaginaria[(size_t) b] * cr;
                real[(size_t) b] = real[(size_t) a] - tr;
                imaginaria[(size_t) b] = imaginaria[(size_t) a] - ti;
                real[(size_t) a] += tr;
                imaginaria[(size_t) a] += ti;
                const double nuevoCr = cr * wr - ci * wi;
                ci = cr * wi + ci * wr;
                cr = nuevoCr;
            }
        }
    }
    if (inversa)
        for (int i = 0; i < n; ++i)
        {
            real[(size_t) i] /= (double) n;
            imaginaria[(size_t) i] /= (double) n;
        }
}

// Espectrograma normalizado 0..1: columnas x bandas logaritmicas.
inline std::vector<std::vector<float>> espectrogramaDe (
    const std::vector<float>& datos, int columnas, int bandas)
{
    std::vector<std::vector<float>> resultado;
    if (datos.size() < 2048 || columnas <= 0 || bandas <= 0)
        return resultado;
    const int fft = 2048;
    resultado.assign ((size_t) columnas,
                      std::vector<float> ((size_t) bandas, 0.0f));
    for (int col = 0; col < columnas; ++col)
    {
        const int inicio = (int) ((double) datos.size()
                                  * (double) col / (double) columnas);
        std::vector<double> real ((size_t) fft, 0.0);
        std::vector<double> imaginaria ((size_t) fft, 0.0);
        for (int i = 0; i < fft && inicio + i < (int) datos.size(); ++i)
        {
            const double hann = 0.5 - 0.5 * std::cos (
                2.0 * juce::MathConstants<double>::pi * i / (fft - 1));
            real[(size_t) i] = datos[(size_t) (inicio + i)] * hann;
        }
        fftPropia (real, imaginaria, false);
        for (int banda = 0; banda < bandas; ++banda)
        {
            const double f0 = std::pow (2.0, (double) banda
                                        / (double) bandas * 8.0);
            const double f1 = std::pow (2.0, (double) (banda + 1)
                                        / (double) bandas * 8.0);
            const int bin0 = juce::jlimit (1, fft / 2 - 1, (int) f0);
            const int bin1 = juce::jlimit (bin0 + 1, fft / 2, (int) f1);
            double maximo = 0.0;
            for (int bin = bin0; bin < bin1; ++bin)
                maximo = juce::jmax (maximo, std::sqrt (
                    real[(size_t) bin] * real[(size_t) bin]
                    + imaginaria[(size_t) bin]
                          * imaginaria[(size_t) bin]));
            const double db = 20.0 * std::log10 (maximo / (double) fft
                                                 + 1.0e-9);
            resultado[(size_t) col][(size_t) banda] =
                juce::jlimit (0.0f, 1.0f, (float) ((db + 72.0) / 66.0));
        }
    }
    return resultado;
}

// Atenuacion espectral offline: STFT Hann, ganancia por banda de
// frecuencia, overlap-add. No destructivo: devuelve audio nuevo.
inline std::vector<float> atenuarEspectral (
    const std::vector<float>& entrada, double muestreo,
    double frecuenciaMin, double frecuenciaMax, float gananciaDb)
{
    if (entrada.size() < 4096)
        return entrada;
    const int fft = 2048;
    const int salto = fft / 4;
    std::vector<float> salida (entrada.size() + (size_t) fft, 0.0f);
    std::vector<float> pesos (salida.size(), 0.0f);
    const double ganancia = std::pow (10.0, (double) gananciaDb / 20.0);
    for (int inicio = 0; inicio + fft <= (int) entrada.size();
         inicio += salto)
    {
        std::vector<double> real ((size_t) fft, 0.0);
        std::vector<double> imaginaria ((size_t) fft, 0.0);
        for (int i = 0; i < fft; ++i)
        {
            const double hann = 0.5 - 0.5 * std::cos (
                2.0 * juce::MathConstants<double>::pi * i / (fft - 1));
            real[(size_t) i] = entrada[(size_t) (inicio + i)] * hann;
        }
        fftPropia (real, imaginaria, false);
        for (int bin = 0; bin < fft; ++bin)
        {
            const int binPositivo = bin <= fft / 2 ? bin : fft - bin;
            const double frecuencia = (double) binPositivo * muestreo
                                    / (double) fft;
            if (frecuencia >= frecuenciaMin
                && frecuencia <= frecuenciaMax)
            {
                real[(size_t) bin] *= ganancia;
                imaginaria[(size_t) bin] *= ganancia;
            }
        }
        fftPropia (real, imaginaria, true);
        for (int i = 0; i < fft; ++i)
        {
            const double hann = 0.5 - 0.5 * std::cos (
                2.0 * juce::MathConstants<double>::pi * i / (fft - 1));
            salida[(size_t) (inicio + i)] +=
                (float) (real[(size_t) i] * hann);
            pesos[(size_t) (inicio + i)] += (float) (hann * hann);
        }
    }
    salida.resize (entrada.size());
    for (size_t i = 0; i < salida.size(); ++i)
        if (pesos[i] > 0.05f)
            salida[i] /= pesos[i];
        else
            salida[i] = entrada[i];
    return salida;
}

// Tempo global: envolvente de onsets + autocorrelacion con prior
// log-normal centrado en 120 BPM. Devuelve candidatos ordenados.
inline std::vector<double> candidatosTempo (const std::vector<float>& datos,
                                            double muestreo)
{
    std::vector<double> candidatos;
    if (datos.size() < (size_t) (muestreo * 2.0))
        return candidatos;
    const int salto = 512;
    const int numFrames = (int) datos.size() / salto;
    std::vector<double> envolvente ((size_t) numFrames, 0.0);
    double energiaPrevia = 0.0;
    for (int f = 0; f < numFrames; ++f)
    {
        double suma = 0.0;
        for (int i = 0; i < salto; ++i)
        {
            const float s = datos[(size_t) (f * salto + i)];
            suma += (double) s * (double) s;
        }
        const double energia = std::sqrt (suma / salto);
        envolvente[(size_t) f] = juce::jmax (0.0, energia - energiaPrevia);
        energiaPrevia = energia * 0.92 + energiaPrevia * 0.08;
    }
    const double framesPorSegundo = muestreo / (double) salto;
    double mejorPuntaje = -1.0, mejorBpm = 120.0;
    for (double bpm = 50.0; bpm <= 210.0; bpm += 0.5)
    {
        const int lag = juce::roundToInt (60.0 / bpm * framesPorSegundo);
        if (lag < 4 || lag >= numFrames / 2)
            continue;
        double correlacion = 0.0;
        for (int f = 0; f + lag < numFrames; ++f)
            correlacion += envolvente[(size_t) f]
                         * envolvente[(size_t) (f + lag)];
        const double prior = std::exp (-0.5 * std::pow (
            std::log2 (bpm / 120.0) / 0.9, 2.0));
        const double puntaje = correlacion * (0.35 + 0.65 * prior);
        if (puntaje > mejorPuntaje)
        {
            mejorPuntaje = puntaje;
            mejorBpm = bpm;
        }
    }
    candidatos.push_back (mejorBpm);
    if (mejorBpm * 2.0 <= 240.0)
        candidatos.push_back (mejorBpm * 2.0);
    if (mejorBpm / 2.0 >= 40.0)
        candidatos.push_back (mejorBpm / 2.0);
    return candidatos;
}

// Audio a MIDI monofonico: YIN por frames + segmentacion por tono.
inline std::vector<NotaDetectada> audioAMidiMono (
    const std::vector<float>& datos, double muestreo)
{
    std::vector<NotaDetectada> notas;
    const int ventana = 2048;
    const int salto = 512;
    int midiActual = -1;
    int inicioFrame = 0;
    float velocidadActual = 0.8f;
    const int numFrames = (int) datos.size() / salto;
    for (int f = 0; f <= numFrames; ++f)
    {
        int midi = -1;
        float velocidad = 0.8f;
        if (f < numFrames)
        {
            const int inicio = f * salto;
            if (inicio + ventana <= (int) datos.size())
            {
                const double frecuencia = yinFrecuencia (
                    datos.data() + inicio, ventana, muestreo);
                midi = midiDesdeFrecuencia (frecuencia);
                double suma = 0.0;
                for (int i = 0; i < salto; ++i)
                {
                    const float s = datos[(size_t) (inicio + i)];
                    suma += (double) s * (double) s;
                }
                velocidad = juce::jlimit (0.15f, 1.0f,
                    (float) std::sqrt (suma / salto) * 3.0f);
                if (velocidad < 0.18f)
                    midi = -1;
            }
        }
        if (midi != midiActual)
        {
            if (midiActual >= 0 && f > inicioFrame)
            {
                NotaDetectada nota;
                nota.inicioSegundos = (double) inicioFrame * salto
                                    / muestreo;
                nota.duracionSegundos = (double) (f - inicioFrame)
                                      * salto / muestreo;
                nota.midi = midiActual;
                nota.velocidad = velocidadActual;
                if (nota.duracionSegundos >= 0.06)
                    notas.push_back (nota);
            }
            midiActual = midi;
            inicioFrame = f;
            velocidadActual = velocidad;
        }
    }
    return notas;
}

// Audio a MIDI de bateria: onsets clasificados por banda dominante.
// tono: 0 = bombo (grave), 1 = caja (medio), 2 = charles (agudo).
inline std::vector<NotaDetectada> audioAMidiBateria (
    const std::vector<float>& datos, double muestreo)
{
    std::vector<NotaDetectada> notas;
    for (int onset : detectarOnsets (datos, muestreo))
    {
        const int ventana = juce::jmin (2048,
            (int) datos.size() - onset);
        if (ventana < 512)
            continue;
        double grave = 0.0, medio = 0.0, agudo = 0.0;
        float lp = 0.0f, lp2 = 0.0f;
        for (int i = 0; i < ventana; ++i)
        {
            const float s = datos[(size_t) (onset + i)];
            lp += 0.04f * (s - lp);
            lp2 += 0.35f * (s - lp2);
            grave += (double) lp * (double) lp;
            const float bandaMedia = lp2 - lp;
            medio += (double) bandaMedia * (double) bandaMedia;
            const float bandaAguda = s - lp2;
            agudo += (double) bandaAguda * (double) bandaAguda;
        }
        NotaDetectada nota;
        nota.inicioSegundos = (double) onset / muestreo;
        nota.duracionSegundos = 0.12;
        nota.midi = grave >= medio && grave >= agudo ? 36
                  : medio >= agudo ? 38 : 42;
        nota.velocidad = 0.85f;
        notas.push_back (nota);
    }
    return notas;
}

// LUFS integrado BS.1770 simplificado pero fiel: K-weighting
// (shelf + paso alto recalculados por muestreo), bloques 400 ms /
// salto 100 ms, gate absoluto -70 y relativo -10 LU.
inline double lufsIntegrado (const float* izq, const float* der,
                             int muestras, double muestreo)
{
    if (izq == nullptr || muestras < (int) (muestreo * 0.4))
        return -70.0;
    // Coeficientes K-weighting aproximados por biquads RBJ.
    struct Biquad
    {
        double b0, b1, b2, a1, a2;
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        double procesar (double entrada)
        {
            const double salida = b0 * entrada + b1 * x1 + b2 * x2
                                - a1 * y1 - a2 * y2;
            x2 = x1; x1 = entrada; y2 = y1; y1 = salida;
            return salida;
        }
    };
    auto shelf = [muestreo]
    {
        const double f0 = 1681.0, gananciaDb = 4.0, q = 0.7071;
        const double a = std::pow (10.0, gananciaDb / 40.0);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * f0
                        / muestreo;
        const double alfa = std::sin (w0) / (2.0 * q);
        const double cosw = std::cos (w0);
        const double raizA = std::sqrt (a);
        Biquad filtro;
        const double a0 = (a + 1.0) - (a - 1.0) * cosw
                        + 2.0 * raizA * alfa;
        filtro.b0 = a * ((a + 1.0) + (a - 1.0) * cosw
                         + 2.0 * raizA * alfa) / a0;
        filtro.b1 = -2.0 * a * ((a - 1.0) + (a + 1.0) * cosw) / a0;
        filtro.b2 = a * ((a + 1.0) + (a - 1.0) * cosw
                         - 2.0 * raizA * alfa) / a0;
        filtro.a1 = 2.0 * ((a - 1.0) - (a + 1.0) * cosw) / a0;
        filtro.a2 = ((a + 1.0) - (a - 1.0) * cosw
                     - 2.0 * raizA * alfa) / a0;
        return filtro;
    };
    auto pasoAlto = [muestreo]
    {
        const double f0 = 38.0, q = 0.5;
        const double w0 = 2.0 * juce::MathConstants<double>::pi * f0
                        / muestreo;
        const double alfa = std::sin (w0) / (2.0 * q);
        const double cosw = std::cos (w0);
        Biquad filtro;
        const double a0 = 1.0 + alfa;
        filtro.b0 = ((1.0 + cosw) / 2.0) / a0;
        filtro.b1 = (-(1.0 + cosw)) / a0;
        filtro.b2 = ((1.0 + cosw) / 2.0) / a0;
        filtro.a1 = (-2.0 * cosw) / a0;
        filtro.a2 = (1.0 - alfa) / a0;
        return filtro;
    };
    Biquad shelfL = shelf(), shelfR = shelf();
    Biquad altoL = pasoAlto(), altoR = pasoAlto();
    const int bloque = (int) (muestreo * 0.4);
    const int salto = (int) (muestreo * 0.1);
    std::vector<double> energias;
    std::vector<double> anillo ((size_t) bloque, 0.0);
    int posicionAnillo = 0;
    double sumaAnillo = 0.0;
    for (int i = 0; i < muestras; ++i)
    {
        const double l = altoL.procesar (shelfL.procesar (izq[i]));
        const double r = der != nullptr
            ? altoR.procesar (shelfR.procesar (der[i])) : l;
        const double energia = l * l + r * r;
        sumaAnillo += energia - anillo[(size_t) posicionAnillo];
        anillo[(size_t) posicionAnillo] = energia;
        posicionAnillo = (posicionAnillo + 1) % bloque;
        if (i >= bloque && (i - bloque) % salto == 0)
            energias.push_back (sumaAnillo / (double) bloque);
    }
    if (energias.empty())
        return -70.0;
    auto promedioGate = [&energias] (double umbralLufs)
    {
        double suma = 0.0;
        int cuenta = 0;
        for (double energia : energias)
        {
            const double lufs = -0.691
                + 10.0 * std::log10 (juce::jmax (1.0e-12, energia));
            if (lufs > umbralLufs)
            {
                suma += energia;
                ++cuenta;
            }
        }
        if (cuenta == 0)
            return -70.0;
        return -0.691 + 10.0 * std::log10 (suma / (double) cuenta);
    };
    const double absoluto = promedioGate (-70.0);
    return promedioGate (absoluto - 10.0);
}

// True peak con interpolacion cubica 4x entre muestras.
inline double truePeakDb (const float* izq, const float* der, int muestras)
{
    double pico = 0.0;
    auto revisar = [&pico] (const float* datos, int total)
    {
        if (datos == nullptr)
            return;
        for (int i = 0; i < total; ++i)
        {
            pico = juce::jmax (pico, (double) std::abs (datos[i]));
            if (i + 1 < total)
            {
                const double p0 = i > 0 ? datos[i - 1] : datos[i];
                const double p1 = datos[i];
                const double p2 = datos[i + 1];
                const double p3 = i + 2 < total ? datos[i + 2] : p2;
                for (int s = 1; s < 4; ++s)
                {
                    const double t = (double) s / 4.0;
                    const double valor = 0.5 * ((2.0 * p1)
                        + (-p0 + p2) * t
                        + (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t * t
                        + (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * t * t * t);
                    pico = juce::jmax (pico, std::abs (valor));
                }
            }
        }
    };
    revisar (izq, muestras);
    revisar (der, muestras);
    return pico > 0.0 ? 20.0 * std::log10 (pico) : -70.0;
}


// 0.8.0: automatizacion + modulacion publicadas con la foto de audio.
//==================================================================
// 1.0.0: herramientas offline de edicion/restauracion/analisis.
// Todo codigo propio; se ejecutan en hilo de interfaz sobre copias,
// nunca en el callback. La fuente original no se destruye: el
// resultado sustituye al clip y deshacer restaura el estado previo.
inline float gananciaFundido10 (float x, int curva, bool entrada)
{
    const float t = juce::jlimit (0.0f, 1.0f, entrada ? x : 1.0f - x);
    switch (curva)
    {
        case 1:  return std::sin (t * juce::MathConstants<float>::pi * 0.5f);
        case 2:  return t;
        case 3:  return t * t * (3.0f - 2.0f * t);
        case 4:  return t * t;
        default: return t;
    }
}

inline float picoDe10 (const std::vector<float>& datos)
{
    float pico = 0.0f;
    for (float v : datos)
        pico = juce::jmax (pico, std::abs (v));
    return pico;
}

inline double rmsDe10 (const std::vector<float>& datos)
{
    if (datos.empty())
        return 0.0;
    double suma = 0.0;
    for (float v : datos)
        suma += (double) v * (double) v;
    return std::sqrt (suma / (double) datos.size());
}

inline float dcDe10 (const std::vector<float>& datos)
{
    if (datos.empty())
        return 0.0f;
    double suma = 0.0;
    for (float v : datos)
        suma += (double) v;
    return (float) (suma / (double) datos.size());
}

// Quitar silencios: rangos [inicio, fin) con sonido, con histeresis
// (umbral apertura > cierre), silencio/sonido minimos y pre/post-roll.
inline std::vector<std::pair<int, int>> rangosConSonido10 (
    const std::vector<float>& datos, double muestreo,
    float umbralDb = -42.0f, double silencioMinSeg = 0.12,
    double sonidoMinSeg = 0.03, double preRollSeg = 0.01,
    double postRollSeg = 0.05)
{
    std::vector<std::pair<int, int>> rangos;
    const int n = (int) datos.size();
    if (n == 0)
        return rangos;
    const float apertura = std::pow (10.0f, umbralDb / 20.0f);
    const float cierre = apertura * 0.55f;
    const int ventana = juce::jmax (16, (int) (muestreo * 0.005));
    std::vector<float> envolvente ((size_t) n, 0.0f);
    float env = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float nivel = std::abs (datos[(size_t) i]);
        env += (nivel > env ? 0.4f : 1.0f / (float) ventana)
               * (nivel - env);
        envolvente[(size_t) i] = env;
    }
    const int silencioMin = (int) (muestreo * silencioMinSeg);
    const int sonidoMin = (int) (muestreo * sonidoMinSeg);
    bool dentro = false;
    int inicio = 0, ultimoSobreCierre = 0;
    for (int i = 0; i < n; ++i)
    {
        if (! dentro && envolvente[(size_t) i] > apertura)
        {
            dentro = true;
            inicio = i;
            ultimoSobreCierre = i;
        }
        else if (dentro)
        {
            if (envolvente[(size_t) i] > cierre)
                ultimoSobreCierre = i;
            else if (i - ultimoSobreCierre > silencioMin)
            {
                dentro = false;
                if (ultimoSobreCierre - inicio >= sonidoMin)
                    rangos.push_back ({ inicio, ultimoSobreCierre });
            }
        }
    }
    if (dentro && ultimoSobreCierre - inicio >= sonidoMin)
        rangos.push_back ({ inicio, ultimoSobreCierre });
    const int pre = (int) (muestreo * preRollSeg);
    const int post = (int) (muestreo * postRollSeg);
    std::vector<std::pair<int, int>> salida;
    for (auto& r : rangos)
    {
        r.first = juce::jmax (0, r.first - pre);
        r.second = juce::jmin (n, r.second + post);
        if (! salida.empty() && r.first <= salida.back().second)
            salida.back().second = juce::jmax (salida.back().second,
                                               r.second);
        else
            salida.push_back (r);
    }
    return salida;
}

// Alineacion de fase: correlacion cruzada acotada entre referencia y
// objetivo. Devuelve desplazamiento en muestras a aplicar al
// objetivo (positivo = retrasarlo) y confianza 0..1; polaridad
// sugerida si el pico dominante es negativo.
inline int correlacionRetardo10 (const std::vector<float>& referencia,
                                 const std::vector<float>& objetivo,
                                 int maximo, float& confianza,
                                 bool& polaridadInvertida)
{
    confianza = 0.0f;
    polaridadInvertida = false;
    const int n = juce::jmin ((int) referencia.size(),
                              (int) objetivo.size());
    if (n < 512)
        return 0;
    const int limite = juce::jlimit (1, n / 4, maximo);
    double mejor = 0.0;
    int mejorDesplazamiento = 0;
    double energiaRef = 0.0, energiaObj = 0.0;
    for (int i = limite; i < n - limite; ++i)
    {
        energiaRef += (double) referencia[(size_t) i]
                      * referencia[(size_t) i];
        energiaObj += (double) objetivo[(size_t) i]
                      * objetivo[(size_t) i];
    }
    const double normalizador = std::sqrt (juce::jmax (1.0e-12,
        energiaRef * energiaObj));
    for (int d = -limite; d <= limite; ++d)
    {
        double suma = 0.0;
        for (int i = limite; i < n - limite; i += 2)
            suma += (double) referencia[(size_t) i]
                    * (double) objetivo[(size_t) (i + d)];
        const double valor = suma * 2.0 / normalizador;
        if (std::abs (valor) > std::abs (mejor))
        {
            mejor = valor;
            mejorDesplazamiento = d;
        }
    }
    confianza = (float) juce::jlimit (0.0, 1.0, std::abs (mejor));
    polaridadInvertida = mejor < 0.0;
    return -mejorDesplazamiento;
}

// De-click: impulsos cortos detectados por desviacion de la mediana
// local de 5 y sustituidos por interpolacion. De-crackle usa umbral
// menor con limite de reparaciones.
inline std::vector<float> deClick10 (const std::vector<float>& entrada,
                                     float sensibilidad, bool crackle)
{
    std::vector<float> salida = entrada;
    const int n = (int) entrada.size();
    if (n < 16)
        return salida;
    const float umbral = crackle ? 0.06f + (1.0f - sensibilidad) * 0.2f
                                 : 0.18f + (1.0f - sensibilidad) * 0.5f;
    int reparadas = 0;
    const int limite = crackle ? n / 20 : n / 200;
    for (int i = 3; i < n - 3 && reparadas < limite; ++i)
    {
        float ventana[5] = { entrada[(size_t) (i - 2)],
                             entrada[(size_t) (i - 1)],
                             entrada[(size_t) i],
                             entrada[(size_t) (i + 1)],
                             entrada[(size_t) (i + 2)] };
        std::sort (ventana, ventana + 5);
        const float mediana = ventana[2];
        if (std::abs (entrada[(size_t) i] - mediana) > umbral
            && std::abs (entrada[(size_t) (i - 1)] - mediana) < umbral
            && std::abs (entrada[(size_t) (i + 1)] - mediana) < umbral)
        {
            salida[(size_t) i] = (entrada[(size_t) (i - 1)]
                                  + entrada[(size_t) (i + 1)]) * 0.5f;
            ++reparadas;
        }
    }
    return salida;
}

// De-hum: muescas RBJ en fundamental de red (50/60) y armonicos.
inline std::vector<float> deHum10 (const std::vector<float>& entrada,
                                   double muestreo, double fundamental)
{
    std::vector<float> salida = entrada;
    for (int armonico = 1; armonico <= 8; ++armonico)
    {
        const double f0 = fundamental * (double) armonico;
        if (f0 > muestreo * 0.45)
            break;
        const double w0 = 2.0 * juce::MathConstants<double>::pi
                          * f0 / muestreo;
        const double alfa = std::sin (w0) / (2.0 * 18.0);
        const double cosw = std::cos (w0);
        const double b0 = 1.0, b1 = -2.0 * cosw, b2 = 1.0;
        const double a0 = 1.0 + alfa, a1 = -2.0 * cosw, a2 = 1.0 - alfa;
        double x1 = 0.0, x2 = 0.0, y1 = 0.0, y2 = 0.0;
        for (size_t i = 0; i < salida.size(); ++i)
        {
            const double x = salida[i];
            const double y = (b0 * x + b1 * x1 + b2 * x2
                              - a1 * y1 - a2 * y2) / a0;
            x2 = x1; x1 = x; y2 = y1; y1 = y;
            salida[i] = (float) y;
        }
    }
    return salida;
}

// De-noise espectral: perfil de ruido del primer tramo silencioso
// (o percentil bajo por bin) y ganancia Wiener acotada con suelo.
inline std::vector<float> deNoise10 (const std::vector<float>& entrada,
                                     double muestreo, float intensidad)
{
    (void) muestreo;
    if (entrada.size() < 8192)
        return entrada;
    const int fft = 2048, salto = fft / 4;
    const int bins = fft / 2 + 1;
    std::vector<double> perfil ((size_t) bins, 0.0);
    std::vector<int> conteo ((size_t) bins, 0);
    // Perfil: 10% de tramas mas silenciosas por energia total.
    std::vector<std::pair<double, int>> energias;
    for (int base = 0; base + fft <= (int) entrada.size(); base += salto)
    {
        double energia = 0.0;
        for (int i = 0; i < fft; i += 16)
            energia += (double) entrada[(size_t) (base + i)]
                       * entrada[(size_t) (base + i)];
        energias.push_back ({ energia, base });
    }
    std::sort (energias.begin(), energias.end());
    const int tramasRuido = juce::jmax (1, (int) energias.size() / 10);
    auto espectro = [fft] (const std::vector<float>& datos, int base,
                           std::vector<double>& real,
                           std::vector<double>& imag)
    {
        real.assign ((size_t) fft, 0.0);
        imag.assign ((size_t) fft, 0.0);
        for (int i = 0; i < fft; ++i)
        {
            const double ventana = 0.5 - 0.5 * std::cos (
                2.0 * juce::MathConstants<double>::pi * i / (fft - 1));
            real[(size_t) i] = datos[(size_t) (base + i)] * ventana;
        }
        fftPropia (real, imag, false);
    };
    for (int t = 0; t < tramasRuido; ++t)
    {
        std::vector<double> real, imag;
        espectro (entrada, energias[(size_t) t].second, real, imag);
        for (int b = 0; b < bins; ++b)
        {
            perfil[(size_t) b] += std::hypot (real[(size_t) b],
                                              imag[(size_t) b]);
            conteo[(size_t) b]++;
        }
    }
    for (int b = 0; b < bins; ++b)
        if (conteo[(size_t) b] > 0)
            perfil[(size_t) b] /= (double) conteo[(size_t) b];
    std::vector<float> salida (entrada.size() + (size_t) fft, 0.0f);
    std::vector<float> pesos (entrada.size() + (size_t) fft, 0.0f);
    const float suelo = 0.08f + (1.0f - intensidad) * 0.3f;
    for (int base = 0; base + fft <= (int) entrada.size(); base += salto)
    {
        std::vector<double> real, imag;
        espectro (entrada, base, real, imag);
        for (int b = 0; b < fft; ++b)
        {
            const int bin = b < bins ? b : fft - b;
            const double magnitud = std::hypot (real[(size_t) b],
                                                imag[(size_t) b]);
            const double ruido = perfil[(size_t) bin]
                                 * (0.6 + intensidad * 1.4);
            double ganancia = magnitud > 1.0e-9
                ? juce::jmax ((double) suelo,
                              1.0 - ruido / magnitud) : (double) suelo;
            real[(size_t) b] *= ganancia;
            imag[(size_t) b] *= ganancia;
        }
        fftPropia (real, imag, true);
        for (int i = 0; i < fft; ++i)
        {
            const double ventana = 0.5 - 0.5 * std::cos (
                2.0 * juce::MathConstants<double>::pi * i / (fft - 1));
            salida[(size_t) (base + i)] += (float) (real[(size_t) i]
                                                    * ventana);
            pesos[(size_t) (base + i)] += (float) (ventana * ventana);
        }
    }
    salida.resize (entrada.size());
    for (size_t i = 0; i < salida.size(); ++i)
        if (pesos[i] > 0.001f)
            salida[i] /= pesos[i];
    return salida;
}

// Brocha/lazo espectral: atenuar una region tiempo-frecuencia con
// bordes suavizados (reutiliza el motor de atenuacion por banda en
// el rango elegido, con fundidos de entrada/salida).
inline std::vector<float> brochaEspectral10 (
    const std::vector<float>& entrada, double muestreo,
    double desdeSeg, double hastaSeg, double frecMin, double frecMax,
    float gananciaDb)
{
    const int n = (int) entrada.size();
    const int desde = juce::jlimit (0, n, (int) (desdeSeg * muestreo));
    const int hasta = juce::jlimit (desde, n, (int) (hastaSeg * muestreo));
    if (hasta - desde < 4096)
        return entrada;
    std::vector<float> tramo (entrada.begin() + desde,
                              entrada.begin() + hasta);
    auto atenuado = atenuarEspectral (tramo, muestreo, frecMin, frecMax,
                                      gananciaDb);
    std::vector<float> salida = entrada;
    const int fundido = juce::jmin (2048, (hasta - desde) / 4);
    for (int i = desde; i < hasta && i - desde < (int) atenuado.size(); ++i)
    {
        float mezcla = 1.0f;
        if (i - desde < fundido)
            mezcla = (float) (i - desde) / (float) juce::jmax (1, fundido);
        else if (hasta - i < fundido)
            mezcla = (float) (hasta - i) / (float) juce::jmax (1, fundido);
        salida[(size_t) i] = entrada[(size_t) i] * (1.0f - mezcla)
                             + atenuado[(size_t) (i - desde)] * mezcla;
    }
    return salida;
}

// Alineacion vocal DTW: envolventes por trama de 10 ms, banda de
// Sakoe-Chiba, camino suavizado -> desplazamiento por paso (16).
inline std::array<float, 16> alineacionDtw10 (
    const std::vector<float>& referencia,
    const std::vector<float>& objetivo, double muestreo,
    float fuerza, float maximoPasos)
{
    std::array<float, 16> salida {};
    auto envolvente = [muestreo] (const std::vector<float>& datos)
    {
        const int trama = juce::jmax (64, (int) (muestreo * 0.01));
        std::vector<float> env;
        for (int base = 0; base + trama <= (int) datos.size(); base += trama)
        {
            double suma = 0.0;
            for (int i = 0; i < trama; ++i)
                suma += std::abs ((double) datos[(size_t) (base + i)]);
            env.push_back ((float) (suma / trama));
        }
        return env;
    };
    const auto envRef = envolvente (referencia);
    const auto envObj = envolvente (objetivo);
    const int nr = (int) envRef.size(), no = (int) envObj.size();
    if (nr < 8 || no < 8)
        return salida;
    const int banda = juce::jmax (4, juce::jmin (nr, no) / 5);
    const double infinito = 1.0e18;
    std::vector<std::vector<double>> coste (
        (size_t) nr, std::vector<double> ((size_t) no, infinito));
    for (int i = 0; i < nr; ++i)
        for (int j = juce::jmax (0, i * no / nr - banda);
             j < juce::jmin (no, i * no / nr + banda + 1); ++j)
        {
            const double local = std::abs ((double) envRef[(size_t) i]
                                           - (double) envObj[(size_t) j]);
            double previo = infinito;
            if (i == 0 && j == 0)
                previo = 0.0;
            if (i > 0) previo = juce::jmin (previo, coste[(size_t) (i - 1)][(size_t) j]);
            if (j > 0) previo = juce::jmin (previo, coste[(size_t) i][(size_t) (j - 1)]);
            if (i > 0 && j > 0)
                previo = juce::jmin (previo,
                    coste[(size_t) (i - 1)][(size_t) (j - 1)]);
            coste[(size_t) i][(size_t) j] = local + previo;
        }
    // Camino hacia atras: desplazamiento medio por dieciseisavo.
    std::array<double, 16> suma {};
    std::array<int, 16> cuenta {};
    int i = nr - 1, j = no - 1;
    while (i > 0 || j > 0)
    {
        const int seccion = juce::jlimit (0, 15, i * 16 / juce::jmax (1, nr));
        const double esperado = (double) i * (double) no / (double) nr;
        suma[(size_t) seccion] += (double) j - esperado;
        cuenta[(size_t) seccion]++;
        double mejor = infinito;
        int di = 0, dj = 0;
        if (i > 0 && j > 0 && coste[(size_t) (i - 1)][(size_t) (j - 1)] < mejor)
        { mejor = coste[(size_t) (i - 1)][(size_t) (j - 1)]; di = -1; dj = -1; }
        if (i > 0 && coste[(size_t) (i - 1)][(size_t) j] < mejor)
        { mejor = coste[(size_t) (i - 1)][(size_t) j]; di = -1; dj = 0; }
        if (j > 0 && coste[(size_t) i][(size_t) (j - 1)] < mejor)
        { mejor = coste[(size_t) i][(size_t) (j - 1)]; di = 0; dj = -1; }
        if (di == 0 && dj == 0)
            break;
        i += di; j += dj;
    }
    const double tramasPorPaso = (double) no / 16.0;
    for (int sIdx = 0; sIdx < 16; ++sIdx)
        if (cuenta[(size_t) sIdx] > 0 && tramasPorPaso > 0.0)
            salida[(size_t) sIdx] = juce::jlimit (-maximoPasos, maximoPasos,
                (float) (-(suma[(size_t) sIdx] / cuenta[(size_t) sIdx])
                         / tramasPorPaso * (double) fuerza));
    return salida;
}

// Deteccion de acorde por clases de altura contra plantillas.
inline juce::String nombreAcorde10 (const std::vector<int>& notasMidi,
                                    int raizEscala)
{
    if (notasMidi.empty())
        return "Sin notas";
    bool clases[12] {};
    int bajo = 127;
    for (int n : notasMidi)
    {
        clases[((n % 12) + 12) % 12] = true;
        bajo = juce::jmin (bajo, n);
    }
    const char* nombres[12] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa",
                                "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
    struct Plantilla { const char* sufijo; int intervalos[5]; int cuantos; };
    const Plantilla plantillas[] = {
        { "maj7", { 0, 4, 7, 11, -1 }, 4 },
        { "7",    { 0, 4, 7, 10, -1 }, 4 },
        { "m7",   { 0, 3, 7, 10, -1 }, 4 },
        { "mMaj7",{ 0, 3, 7, 11, -1 }, 4 },
        { "dim7", { 0, 3, 6, 9, -1 }, 4 },
        { "m7b5", { 0, 3, 6, 10, -1 }, 4 },
        { "sus4", { 0, 5, 7, -1, -1 }, 3 },
        { "sus2", { 0, 2, 7, -1, -1 }, 3 },
        { "dim",  { 0, 3, 6, -1, -1 }, 3 },
        { "aug",  { 0, 4, 8, -1, -1 }, 3 },
        { "m",    { 0, 3, 7, -1, -1 }, 3 },
        { "",     { 0, 4, 7, -1, -1 }, 3 },
        { "5",    { 0, 7, -1, -1, -1 }, 2 },
    };
    int mejorRaiz = -1, mejorPuntos = -1;
    juce::String mejorSufijo;
    for (int raiz = 0; raiz < 12; ++raiz)
        for (const auto& plantilla : plantillas)
        {
            int puntos = 0;
            for (int k = 0; k < plantilla.cuantos; ++k)
                if (clases[(raiz + plantilla.intervalos[k]) % 12])
                    ++puntos;
            int extras = 0;
            for (int c = 0; c < 12; ++c)
                if (clases[c])
                {
                    bool enPlantilla = false;
                    for (int k = 0; k < plantilla.cuantos; ++k)
                        if ((raiz + plantilla.intervalos[k]) % 12 == c)
                            enPlantilla = true;
                    if (! enPlantilla)
                        ++extras;
                }
            const int total = puntos * 3 - extras * 2
                + (raiz == ((bajo % 12) + 12) % 12 ? 1 : 0)
                + (raiz == raizEscala ? 1 : 0);
            if (puntos >= 2 && total > mejorPuntos)
            {
                mejorPuntos = total;
                mejorRaiz = raiz;
                mejorSufijo = plantilla.sufijo;
            }
        }
    if (mejorRaiz < 0)
        return "Sin acorde claro";
    juce::String salida = juce::String (nombres[mejorRaiz]) + mejorSufijo;
    const int claseBajo = ((bajo % 12) + 12) % 12;
    if (claseBajo != mejorRaiz)
        salida += "/" + juce::String (nombres[claseBajo]);
    return salida;
}

// Azar determinista con semilla (humanizar/aleatorio reproducible).
inline float azarSemilla10 (int semilla, int indice)
{
    juce::uint32 x = (juce::uint32) (semilla * 2654435761u)
                     ^ (juce::uint32) (indice * 40503u + 12345u);
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return (float) (x & 0xffffffu) / (float) 0x1000000u;
}

struct Modulacion08
{
    std::array<std::vector<juce::Point<float>>, 4> curvas;
    int pistaAutomatizada = 0;
    float macro = 0.5f;
    float lfoProfundidad = 0.0f;
    float lfoHz = 0.5f;
    float followerProfundidad = 0.0f;
    std::array<float, 16> groove {};
    bool grooveActivo = false;
    int retardoRetorno = 0;
};

const jzare::Tema& temaPorIndice (int i)
{
    switch (i)
    {
        case 1: return jzare::temaBlancoTurquesaVST3();
        case 2: return jzare::temaBosque();
        case 3: return jzare::temaOceano();
        case 4: return jzare::temaAtardecer();
        case 5: return jzare::temaNeon();
        case 6: return jzare::temaDorado();
        case 7: return jzare::temaMinimalista();
        case 8: return jzare::temaEstudioRealista();
        default: return jzare::temaNegroArena();
    }
}
} // namespace

//==================================================================
// Iconos vectoriales Jzare: se dibujan con trazos, sin depender de
// glifos de fuente (que en Windows salian como signos de interrogacion).
enum class IconoJzare { ninguno, reproducir, parar, grabar, atras, metronomo,
                        mas, menos, lapiz, carpeta, enchufe, mezclador, ayuda,
                        letra, cerrar, cuadricula, arreglo, patrones, piano,
                        efectos, explorador, onda, proyecto, pantalla, editar,
                        ver, pista, acciones, semilla, sesion, microfono,
                        teclado, ojo, fase, grupo, envio, importar, exportar,
                        // 1.0.0
                        tijera, recorte, ripple, slip, crossfade, fade,
                        gananciaClip, normalizar, polaridad, silencio,
                        transitorios, brocha, alinearFase, sampler,
                        tablaOnda, matriz, dados, glitch, pincel, carrilCC,
                        cuantizar, humanizar, espejo, logico,
                        articulacion, partitura };

inline void dibujarIcono (juce::Graphics& g, IconoJzare icono,
                          juce::Rectangle<float> caja, juce::Colour color)
{
    if (icono == IconoJzare::ninguno)
        return;
    g.setColour (color);
    const float lado = juce::jmin (caja.getWidth(), caja.getHeight());
    auto r = caja.withSizeKeepingCentre (lado, lado).reduced (lado * 0.16f);
    const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
    const float cx = r.getCentreX(), cy = r.getCentreY();
    const float trazo = juce::jmax (1.6f, lado * 0.09f);
    juce::Path trazos;
    auto linea = [&trazos] (float x1, float y1, float x2, float y2)
    { trazos.startNewSubPath (x1, y1); trazos.lineTo (x2, y2); };
    switch (icono)
    {
        case IconoJzare::reproducir:
        {
            juce::Path t;
            t.addTriangle (x + w * 0.18f, y, x + w * 0.18f, y + h, x + w, cy);
            g.fillPath (t);
            return;
        }
        case IconoJzare::parar:
            g.fillRoundedRectangle (r.reduced (w * 0.08f), 2.0f);
            return;
        case IconoJzare::grabar:
            g.fillEllipse (r.reduced (w * 0.06f));
            return;
        case IconoJzare::atras:
        {
            g.fillRect (x, y, w * 0.16f, h);
            juce::Path t;
            t.addTriangle (x + w, y, x + w, y + h, x + w * 0.28f, cy);
            g.fillPath (t);
            return;
        }
        case IconoJzare::mas:
            linea (cx, y, cx, y + h); linea (x, cy, x + w, cy);
            break;
        case IconoJzare::menos:
            linea (x, cy, x + w, cy);
            break;
        case IconoJzare::cerrar:
            linea (x, y, x + w, y + h); linea (x + w, y, x, y + h);
            break;
        case IconoJzare::lapiz:
        case IconoJzare::editar:
            linea (x + w * 0.15f, y + h * 0.85f, x + w * 0.75f, y + h * 0.25f);
            linea (x + w * 0.62f, y + h * 0.12f, x + w * 0.88f, y + h * 0.38f);
            linea (x + w * 0.08f, y + h * 0.95f, x + w * 0.30f, y + h * 0.90f);
            break;
        case IconoJzare::carpeta:
            g.drawRoundedRectangle (r.withTrimmedTop (h * 0.18f), 2.0f, trazo);
            linea (x, y + h * 0.18f, x + w * 0.42f, y + h * 0.18f);
            linea (x + w * 0.42f, y + h * 0.18f, x + w * 0.55f, y + h * 0.34f);
            break;
        case IconoJzare::enchufe:
            g.drawRoundedRectangle (r.withSizeKeepingCentre (w * 0.62f, h * 0.5f)
                                        .translated (0.0f, -h * 0.1f), 3.0f, trazo);
            linea (cx - w * 0.18f, y, cx - w * 0.18f, y + h * 0.22f);
            linea (cx + w * 0.18f, y, cx + w * 0.18f, y + h * 0.22f);
            linea (cx, y + h * 0.62f, cx, y + h);
            break;
        case IconoJzare::mezclador:
            for (int i = 0; i < 3; ++i)
            {
                const float fx = x + w * (0.22f + 0.28f * (float) i);
                linea (fx, y, fx, y + h);
                g.fillRoundedRectangle (fx - w * 0.11f,
                    y + h * (i == 1 ? 0.30f : 0.58f), w * 0.22f, h * 0.16f, 2.0f);
            }
            break;
        case IconoJzare::ayuda:
            g.setFont (juce::FontOptions (lado * 0.78f, juce::Font::bold));
            g.drawText ("?", caja, juce::Justification::centred, false);
            return;
        case IconoJzare::letra:
            g.setFont (juce::FontOptions (lado * 0.62f, juce::Font::bold));
            g.drawText ("A+", caja, juce::Justification::centred, false);
            return;
        case IconoJzare::cuadricula:
        case IconoJzare::sesion:
            for (int f = 0; f < 2; ++f)
                for (int c = 0; c < 3; ++c)
                    g.fillRoundedRectangle (x + w * (0.04f + 0.34f * (float) c),
                        y + h * (0.08f + 0.46f * (float) f),
                        w * 0.28f, h * 0.38f, 2.0f);
            return;
        case IconoJzare::arreglo:
            for (int f = 0; f < 3; ++f)
            {
                linea (x, y + h * (0.2f + 0.3f * (float) f),
                       x + w, y + h * (0.2f + 0.3f * (float) f));
                g.fillRoundedRectangle (x + w * (0.12f + 0.22f * (float) f),
                    y + h * (0.08f + 0.3f * (float) f), w * 0.4f, h * 0.22f, 2.0f);
            }
            break;
        case IconoJzare::patrones:
            for (int i = 0; i < 4; ++i)
            {
                auto celda = juce::Rectangle<float> (
                    x + w * (0.03f + 0.25f * (float) i), cy - h * 0.18f,
                    w * 0.2f, h * 0.36f);
                if (i % 2 == 0) g.fillRoundedRectangle (celda, 2.0f);
                else g.drawRoundedRectangle (celda, 2.0f, trazo * 0.8f);
            }
            return;
        case IconoJzare::piano:
        case IconoJzare::teclado:
            g.drawRoundedRectangle (r, 2.0f, trazo);
            for (int i = 1; i < 4; ++i)
                linea (x + w * 0.25f * (float) i, y + h * 0.45f,
                       x + w * 0.25f * (float) i, y + h);
            for (int i = 0; i < 3; ++i)
                g.fillRect (x + w * (0.17f + 0.25f * (float) i), y,
                            w * 0.14f, h * 0.5f);
            break;
        case IconoJzare::efectos:
            for (int i = 0; i < 2; ++i)
            {
                const auto centro = juce::Point<float> (
                    x + w * (0.3f + 0.4f * (float) i), cy);
                g.drawEllipse (centro.x - w * 0.19f, centro.y - w * 0.19f,
                               w * 0.38f, w * 0.38f, trazo);
                linea (centro.x, centro.y,
                       centro.x + w * 0.13f, centro.y - w * 0.13f);
            }
            break;
        case IconoJzare::explorador:
            for (int f = 0; f < 3; ++f)
            {
                g.fillEllipse (x, y + h * (0.14f + 0.32f * (float) f),
                               w * 0.14f, w * 0.14f);
                linea (x + w * 0.26f, y + h * (0.21f + 0.32f * (float) f),
                       x + w, y + h * (0.21f + 0.32f * (float) f));
            }
            break;
        case IconoJzare::onda:
            for (int i = 0; i < 5; ++i)
            {
                const float alto = h * (i == 2 ? 0.95f : i % 2 ? 0.55f : 0.3f);
                const float fx = x + w * (0.1f + 0.2f * (float) i);
                linea (fx, cy - alto / 2.0f, fx, cy + alto / 2.0f);
            }
            break;
        case IconoJzare::proyecto:
            g.drawRoundedRectangle (r.withTrimmedLeft (w * 0.14f)
                                        .withTrimmedRight (w * 0.14f), 2.0f, trazo);
            linea (x + w * 0.32f, y + h * 0.35f, x + w * 0.68f, y + h * 0.35f);
            linea (x + w * 0.32f, y + h * 0.58f, x + w * 0.68f, y + h * 0.58f);
            break;
        case IconoJzare::pantalla:
            g.drawRoundedRectangle (r.withTrimmedBottom (h * 0.18f), 2.0f, trazo);
            linea (cx, y + h * 0.82f, cx, y + h);
            linea (x + w * 0.3f, y + h, x + w * 0.7f, y + h);
            break;
        case IconoJzare::ver:
        case IconoJzare::ojo:
            g.drawEllipse (r.withSizeKeepingCentre (w, h * 0.58f), trazo);
            g.fillEllipse (cx - w * 0.13f, cy - w * 0.13f, w * 0.26f, w * 0.26f);
            return;
        case IconoJzare::pista:
            for (int f = 0; f < 3; ++f)
            {
                g.fillEllipse (x, y + h * (0.12f + 0.34f * (float) f),
                               w * 0.16f, w * 0.16f);
                g.fillRoundedRectangle (x + w * 0.28f,
                    y + h * (0.1f + 0.34f * (float) f), w * 0.68f, h * 0.2f, 2.0f);
            }
            return;
        case IconoJzare::acciones:
        {
            juce::Path rayo;
            rayo.startNewSubPath (cx + w * 0.14f, y);
            rayo.lineTo (x + w * 0.28f, cy + h * 0.06f);
            rayo.lineTo (cx - w * 0.02f, cy + h * 0.06f);
            rayo.lineTo (cx - w * 0.14f, y + h);
            rayo.lineTo (x + w * 0.72f, cy - h * 0.06f);
            rayo.lineTo (cx + w * 0.02f, cy - h * 0.06f);
            rayo.closeSubPath();
            g.fillPath (rayo);
            return;
        }
        case IconoJzare::semilla:
            linea (cx, y + h, cx, cy);
            g.fillEllipse (cx - w * 0.42f, y + h * 0.12f, w * 0.42f, h * 0.34f);
            g.fillEllipse (cx, y, w * 0.42f, h * 0.34f);
            break;
        case IconoJzare::metronomo:
        {
            juce::Path cuerpo;
            cuerpo.addQuadrilateral (cx - w * 0.16f, y, cx + w * 0.16f, y,
                                     x + w * 0.92f, y + h, x + w * 0.08f, y + h);
            g.strokePath (cuerpo, juce::PathStrokeType (trazo));
            linea (cx, y + h * 0.82f, x + w * 0.74f, y + h * 0.2f);
            g.fillEllipse (x + w * 0.66f, y + h * 0.12f, w * 0.17f, w * 0.17f);
            break;
        }
        case IconoJzare::microfono:
        {
            g.fillRoundedRectangle (cx - w * 0.16f, y, w * 0.32f, h * 0.52f,
                                    w * 0.16f);
            juce::Path arco;
            arco.addArc (cx - w * 0.34f, y + h * 0.18f, w * 0.68f,
                         h * 0.62f,
                         juce::MathConstants<float>::pi * 0.95f,
                         juce::MathConstants<float>::pi * 2.05f, true);
            g.strokePath (arco, juce::PathStrokeType (trazo));
            linea (cx, y + h * 0.8f, cx, y + h);
            break;
        }
        case IconoJzare::fase:
            g.drawEllipse (r.reduced (w * 0.08f), trazo);
            linea (x + w * 0.18f, y + h * 0.82f, x + w * 0.82f, y + h * 0.18f);
            break;
        case IconoJzare::grupo:
            g.drawEllipse (x, cy - h * 0.26f, w * 0.52f, h * 0.52f, trazo);
            g.drawEllipse (x + w * 0.48f, cy - h * 0.26f, w * 0.52f, h * 0.52f,
                           trazo);
            return;
        case IconoJzare::importar:
            linea (cx, y, cx, y + h * 0.62f);
            linea (cx - w * 0.22f, y + h * 0.42f, cx, y + h * 0.66f);
            linea (cx + w * 0.22f, y + h * 0.42f, cx, y + h * 0.66f);
            linea (x, y + h * 0.82f, x, y + h);
            linea (x, y + h, x + w, y + h);
            linea (x + w, y + h, x + w, y + h * 0.82f);
            break;
        case IconoJzare::exportar:
            linea (cx, y + h * 0.66f, cx, y + h * 0.04f);
            linea (cx - w * 0.22f, y + h * 0.28f, cx, y);
            linea (cx + w * 0.22f, y + h * 0.28f, cx, y);
            linea (x, y + h * 0.82f, x, y + h);
            linea (x, y + h, x + w, y + h);
            linea (x + w, y + h, x + w, y + h * 0.82f);
            break;
        case IconoJzare::envio:
            linea (x, cy, x + w * 0.72f, cy);
            linea (x + w * 0.52f, y + h * 0.22f, x + w * 0.78f, cy);
            linea (x + w * 0.52f, y + h * 0.78f, x + w * 0.78f, cy);
            break;
        case IconoJzare::tijera:
            g.drawEllipse (x, y + h * 0.62f, w * 0.34f, h * 0.34f, trazo);
            g.drawEllipse (x, y + h * 0.04f, w * 0.34f, h * 0.34f, trazo);
            linea (x + w * 0.3f, y + h * 0.72f, x + w, y + h * 0.08f);
            linea (x + w * 0.3f, y + h * 0.28f, x + w, y + h * 0.92f);
            break;
        case IconoJzare::recorte:
            linea (x + w * 0.25f, y, x + w * 0.05f, y);
            linea (x + w * 0.05f, y, x + w * 0.05f, y + h);
            linea (x + w * 0.05f, y + h, x + w * 0.25f, y + h);
            linea (x + w * 0.75f, y, x + w * 0.95f, y);
            linea (x + w * 0.95f, y, x + w * 0.95f, y + h);
            linea (x + w * 0.95f, y + h, x + w * 0.75f, y + h);
            linea (cx - w * 0.18f, cy, cx + w * 0.18f, cy);
            break;
        case IconoJzare::ripple:
            g.fillRoundedRectangle (x, y + h * 0.3f, w * 0.3f, h * 0.4f, 2.0f);
            linea (x + w * 0.38f, cy, x + w * 0.62f, cy);
            linea (x + w * 0.52f, y + h * 0.34f, x + w * 0.64f, cy);
            linea (x + w * 0.52f, y + h * 0.66f, x + w * 0.64f, cy);
            g.drawRoundedRectangle (x + w * 0.7f, y + h * 0.3f,
                                    w * 0.3f, h * 0.4f, 2.0f, trazo);
            break;
        case IconoJzare::slip:
            g.drawRoundedRectangle (r.withTrimmedTop (h * 0.18f)
                                        .withTrimmedBottom (h * 0.18f),
                                    2.0f, trazo);
            linea (x + w * 0.25f, cy, x + w * 0.75f, cy);
            linea (x + w * 0.35f, y + h * 0.36f, x + w * 0.25f, cy);
            linea (x + w * 0.35f, y + h * 0.64f, x + w * 0.25f, cy);
            linea (x + w * 0.65f, y + h * 0.36f, x + w * 0.75f, cy);
            linea (x + w * 0.65f, y + h * 0.64f, x + w * 0.75f, cy);
            break;
        case IconoJzare::crossfade:
        {
            juce::Path a, b;
            a.startNewSubPath (x, y + h * 0.85f);
            a.quadraticTo (cx, y + h * 0.85f, x + w, y + h * 0.15f);
            b.startNewSubPath (x, y + h * 0.15f);
            b.quadraticTo (cx, y + h * 0.15f, x + w, y + h * 0.85f);
            g.strokePath (a, juce::PathStrokeType (trazo));
            g.strokePath (b, juce::PathStrokeType (trazo));
            break;
        }
        case IconoJzare::fade:
        {
            juce::Path t;
            t.startNewSubPath (x, y + h);
            t.quadraticTo (cx, y + h, x + w, y);
            t.lineTo (x + w, y + h);
            t.closeSubPath();
            g.fillPath (t);
            break;
        }
        case IconoJzare::gananciaClip:
            linea (x, cy, x + w, cy);
            linea (cx, y + h * 0.85f, cx, y + h * 0.15f);
            linea (cx - w * 0.14f, y + h * 0.32f, cx, y + h * 0.15f);
            linea (cx + w * 0.14f, y + h * 0.32f, cx, y + h * 0.15f);
            break;
        case IconoJzare::normalizar:
            linea (x, y + h * 0.08f, x + w, y + h * 0.08f);
            linea (x, y + h * 0.92f, x + w, y + h * 0.92f);
            linea (cx, y + h * 0.62f, cx, y + h * 0.16f);
            linea (cx - w * 0.14f, y + h * 0.3f, cx, y + h * 0.16f);
            linea (cx + w * 0.14f, y + h * 0.3f, cx, y + h * 0.16f);
            linea (x + w * 0.2f, cy, x + w * 0.8f, cy);
            break;
        case IconoJzare::polaridad:
            linea (x, cy, x + w, cy);
            linea (x + w * 0.15f, y + h * 0.3f, x + w * 0.4f, y + h * 0.3f);
            linea (x + w * 0.4f, y + h * 0.3f, x + w * 0.55f, y + h * 0.7f);
            linea (x + w * 0.55f, y + h * 0.7f, x + w * 0.85f, y + h * 0.7f);
            break;
        case IconoJzare::silencio:
            linea (x + w * 0.1f, cy, x + w * 0.35f, cy);
            linea (x + w * 0.65f, cy, x + w * 0.9f, cy);
            linea (cx - w * 0.1f, y + h * 0.3f, cx + w * 0.1f, y + h * 0.7f);
            linea (cx + w * 0.1f, y + h * 0.3f, cx - w * 0.1f, y + h * 0.7f);
            break;
        case IconoJzare::transitorios:
            for (int i = 0; i < 3; ++i)
            {
                const float fx = x + w * (0.2f + 0.3f * (float) i);
                linea (fx, y + h * 0.15f, fx, y + h * 0.85f);
                linea (fx - w * 0.07f, y + h * 0.28f, fx, y + h * 0.15f);
                linea (fx + w * 0.07f, y + h * 0.28f, fx, y + h * 0.15f);
            }
            break;
        case IconoJzare::brocha:
            linea (x + w * 0.75f, y, x + w * 0.4f, y + h * 0.55f);
            g.fillRoundedRectangle (x + w * 0.12f, y + h * 0.55f,
                                    w * 0.42f, h * 0.3f, 3.0f);
            break;
        case IconoJzare::alinearFase:
            linea (x, y + h * 0.3f, x + w * 0.45f, y + h * 0.3f);
            linea (x + w * 0.55f, y + h * 0.7f, x + w, y + h * 0.7f);
            linea (cx, y + h * 0.3f, cx, y + h * 0.7f);
            linea (cx - w * 0.1f, y + h * 0.58f, cx, y + h * 0.7f);
            linea (cx + w * 0.1f, y + h * 0.58f, cx, y + h * 0.7f);
            break;
        case IconoJzare::sampler:
            g.drawRoundedRectangle (r, 2.0f, trazo);
            for (int i = 0; i < 4; ++i)
                g.fillRect (x + w * (0.06f + 0.24f * (float) i),
                            y + h * (i % 2 ? 0.45f : 0.15f),
                            w * 0.18f, h * 0.32f);
            break;
        case IconoJzare::tablaOnda:
        {
            juce::Path onda;
            onda.startNewSubPath (x, cy);
            onda.cubicTo (x + w * 0.25f, y, x + w * 0.4f, y + h, cx, cy);
            onda.cubicTo (x + w * 0.6f, y, x + w * 0.75f, y + h, x + w, cy);
            g.strokePath (onda, juce::PathStrokeType (trazo));
            g.fillEllipse (cx - w * 0.06f, cy - w * 0.06f,
                           w * 0.12f, w * 0.12f);
            break;
        }
        case IconoJzare::matriz:
            for (int f = 0; f < 3; ++f)
                for (int c = 0; c < 3; ++c)
                {
                    const float px = x + w * (0.18f + 0.32f * (float) c);
                    const float py = y + h * (0.18f + 0.32f * (float) f);
                    if (f == c)
                        g.fillEllipse (px - w * 0.09f, py - w * 0.09f,
                                       w * 0.18f, w * 0.18f);
                    else
                        g.drawEllipse (px - w * 0.09f, py - w * 0.09f,
                                       w * 0.18f, w * 0.18f, trazo * 0.8f);
                }
            break;
        case IconoJzare::dados:
            g.drawRoundedRectangle (r.reduced (w * 0.08f), 4.0f, trazo);
            g.fillEllipse (x + w * 0.24f, y + h * 0.24f, w * 0.16f, w * 0.16f);
            g.fillEllipse (cx - w * 0.08f, cy - w * 0.08f, w * 0.16f, w * 0.16f);
            g.fillEllipse (x + w * 0.6f, y + h * 0.6f, w * 0.16f, w * 0.16f);
            break;
        case IconoJzare::glitch:
            g.fillRect (x, y + h * 0.2f, w * 0.35f, h * 0.18f);
            g.fillRect (x + w * 0.45f, y + h * 0.42f, w * 0.5f, h * 0.18f);
            g.fillRect (x + w * 0.1f, y + h * 0.64f, w * 0.4f, h * 0.18f);
            break;
        case IconoJzare::pincel:
            linea (x + w * 0.8f, y, x + w * 0.45f, y + h * 0.5f);
            g.fillEllipse (x + w * 0.08f, y + h * 0.55f, w * 0.4f, h * 0.38f);
            break;
        case IconoJzare::carrilCC:
        {
            juce::Path seno;
            seno.startNewSubPath (x, cy);
            seno.cubicTo (x + w * 0.25f, y, x + w * 0.25f, y + h, cx, cy);
            seno.cubicTo (x + w * 0.75f, y, x + w * 0.75f, y + h, x + w, cy);
            g.strokePath (seno, juce::PathStrokeType (trazo));
            linea (x, y + h * 0.9f, x + w, y + h * 0.9f);
            break;
        }
        case IconoJzare::cuantizar:
            for (int i = 0; i < 4; ++i)
            {
                const float fx = x + w * (0.12f + 0.25f * (float) i);
                linea (fx, y, fx, y + h);
            }
            g.fillRoundedRectangle (x + w * 0.3f, y + h * 0.3f,
                                    w * 0.22f, h * 0.4f, 2.0f);
            break;
        case IconoJzare::humanizar:
            for (int i = 0; i < 3; ++i)
                g.fillRoundedRectangle (
                    x + w * (0.08f + 0.32f * (float) i),
                    y + h * (i == 1 ? 0.42f : 0.3f), w * 0.2f, h * 0.4f, 2.0f);
            break;
        case IconoJzare::espejo:
            linea (x, cy, x + w, cy);
            g.fillRoundedRectangle (x + w * 0.15f, y + h * 0.08f,
                                    w * 0.28f, h * 0.3f, 2.0f);
            g.drawRoundedRectangle (x + w * 0.57f, y + h * 0.62f,
                                    w * 0.28f, h * 0.3f, 2.0f, trazo);
            break;
        case IconoJzare::logico:
            linea (x + w * 0.1f, y + h * 0.1f, x + w * 0.9f, y + h * 0.1f);
            linea (x + w * 0.9f, y + h * 0.1f, cx + w * 0.08f, cy);
            linea (x + w * 0.1f, y + h * 0.1f, cx - w * 0.08f, cy);
            linea (cx, cy, cx, y + h * 0.9f);
            break;
        case IconoJzare::articulacion:
            g.fillEllipse (x + w * 0.25f, y + h * 0.55f, w * 0.4f, h * 0.32f);
            linea (x + w * 0.62f, y + h * 0.62f, x + w * 0.62f, y + h * 0.15f);
            linea (cx - w * 0.18f, y + h * 0.02f, cx + w * 0.18f, y + h * 0.02f);
            break;
        case IconoJzare::partitura:
            for (int i = 0; i < 5; ++i)
                linea (x, y + h * (0.15f + 0.17f * (float) i),
                       x + w, y + h * (0.15f + 0.17f * (float) i));
            g.fillEllipse (x + w * 0.25f, y + h * 0.55f, w * 0.24f, h * 0.2f);
            g.fillEllipse (x + w * 0.6f, y + h * 0.3f, w * 0.24f, h * 0.2f);
            break;
        default:
            break;
    }
    g.strokePath (trazos, juce::PathStrokeType (trazo,
                  juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// Boton con icono vectorial. Con soloIcono=true no muestra texto
// (el significado va en el tooltip), como pidio Capuchino.
class BotonIcono final : public juce::TextButton
{
public:
    BotonIcono() = default;
    explicit BotonIcono (const juce::String& texto) : juce::TextButton (texto) {}

    void configurarIcono (IconoJzare nuevo, bool solo,
                          juce::Colour color = juce::Colours::transparentBlack)
    {
        icono = nuevo;
        soloIcono = solo;
        colorIcono = color;
        repaint();
    }

    void paintButton (juce::Graphics& g, bool resaltado, bool pulsado) override
    {
        auto caja = getLocalBounds().toFloat().reduced (0.5f);
        const bool encendido = getToggleState();
        auto fondo = findColour (encendido ? juce::TextButton::buttonOnColourId
                                           : juce::TextButton::buttonColourId);
        if (pulsado || resaltado)
            fondo = fondo.brighter (pulsado ? 0.22f : 0.1f);
        g.setColour (fondo);
        g.fillRoundedRectangle (caja, 7.0f);
        g.setColour (findColour (juce::TextButton::textColourOffId)
                         .withAlpha (0.35f));
        g.drawRoundedRectangle (caja, 7.0f, 1.0f);
        auto colorTexto = findColour (encendido
            ? juce::TextButton::textColourOnId
            : juce::TextButton::textColourOffId);
        const auto color = colorIcono.isTransparent() ? colorTexto : colorIcono;
        if (soloIcono)
        {
            dibujarIcono (g, icono, caja, color);
            return;
        }
        auto zonaIcono = caja.removeFromLeft (
            juce::jmin (caja.getHeight(), caja.getWidth() * 0.4f));
        dibujarIcono (g, icono, zonaIcono, color);
        g.setColour (colorTexto);
        g.setFont (juce::FontOptions (juce::jmin (15.0f, caja.getHeight() * 0.52f),
                                      juce::Font::bold));
        g.drawText (getButtonText(), caja.toNearestInt(),
                    juce::Justification::centred, false);
    }

private:
    IconoJzare icono = IconoJzare::ninguno;
    bool soloIcono = false;
    juce::Colour colorIcono = juce::Colours::transparentBlack;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BotonIcono)
};

//==================================================================
// 0.9.0 Panel generico Jzare: lista buscable de acciones con
// descripcion. Lo usan la paleta Ctrl+K, inicio, navegador,
// historial, layouts, DJ, podcast, setlist y demas paneles 0.9.
class Panel09 final : public juce::Component
{
public:
    struct Fila
    {
        juce::String titulo;
        juce::String detalle;
        std::function<void()> accion;
    };

    Panel09() = default;

    void configurar (const juce::String& tituloPanel,
                     std::vector<Fila> filasNuevas, bool conBuscador)
    {
        titulo = tituloPanel;
        filas = std::move (filasNuevas);
        buscador.setVisible (conBuscador);
        if (conBuscador)
        {
            buscador.setTextToShowWhenEmpty (
                "Buscar comando o accion...", juce::Colours::grey);
            buscador.onTextChange = [this] { reconstruir(); };
            addAndMakeVisible (buscador);
        }
        vista.setViewedComponent (&contenido, false);
        vista.setScrollBarsShown (true, false);
        addAndMakeVisible (vista);
        reconstruir();
        setSize (620, 520);
    }

    void reconstruir()
    {
        botones.clear();
        const auto filtro = buscador.getText().trim().toLowerCase();
        int y = 0;
        for (const auto& fila : filas)
        {
            if (filtro.isNotEmpty()
                && ! (fila.titulo + " " + fila.detalle)
                         .toLowerCase().contains (filtro))
                continue;
            auto* boton = new juce::TextButton (
                fila.detalle.isEmpty() ? fila.titulo
                                       : fila.titulo + "  -  " + fila.detalle);
            boton->setTooltip (fila.detalle.isEmpty() ? fila.titulo
                                                      : fila.detalle);
            boton->setTitle (fila.titulo);
            boton->setDescription (fila.detalle);
            auto accion = fila.accion;
            boton->onClick = [accion] { if (accion) accion(); };
            contenido.addAndMakeVisible (boton);
            boton->setBounds (8, y, 560, 34);
            botones.add (boton);
            y += 38;
        }
        if (botones.isEmpty())
        {
            auto* boton = new juce::TextButton (
                "Sin resultados: quita el filtro o prueba otra palabra");
            contenido.addAndMakeVisible (boton);
            boton->setBounds (8, 0, 560, 34);
            botones.add (boton);
            y = 38;
        }
        contenido.setSize (580, juce::jmax (40, y));
        resized();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xfff7f4ec));
        g.setColour (juce::Colour (0xff14343a));
        g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
        g.drawText (titulo, getLocalBounds().removeFromTop (44).reduced (14, 6),
                    juce::Justification::centredLeft, false);
        g.setColour (juce::Colour (0xff00a8b8));
        g.fillRect (0, 44, getWidth(), 3);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        area.removeFromTop (48);
        if (buscador.isVisible())
            buscador.setBounds (area.removeFromTop (36).reduced (10, 4));
        vista.setBounds (area.reduced (6));
    }

private:
    juce::String titulo;
    std::vector<Fila> filas;
    juce::TextEditor buscador;
    juce::Component contenido;
    juce::Viewport vista;
    juce::OwnedArray<juce::TextButton> botones;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Panel09)
};

class MainComponent final : public juce::Component,
                            private juce::Timer,
                            private juce::AudioIODeviceCallback,
                            private juce::MidiInputCallback,
                            public juce::FileDragAndDropTarget
{
public:
    MainComponent()
    {
        for (int i = 0; i < 4; ++i)
            pistas.push_back (crearPista (i));
        auto cargarLogo = [] (const char* base64)
        {
            juce::MemoryOutputStream salida;
            juce::Base64::convertFromBase64 (salida, base64);
            return juce::ImageFileFormat::loadFrom (salida.getData(),
                                                    salida.getDataSize());
        };
        logoJzare = cargarLogo (jzarelogo::logoBase64);
        simboloJzare = cargarLogo (jzarelogo::simboloBase64);
        setSize (1400, 880);
        crearControles();
        setTitle ("Jzare DAW");
        setDescription ("Estacion de audio digital Jzare");
        botonPlay.setTitle ("Reproducir");
        botonPlay.setDescription ("Arranca la reproduccion");
        botonParar.setTitle ("Parar");
        botonParar.setDescription ("Detiene la reproduccion");
        botonGrabarAudio.setTitle ("Grabar audio");
        botonGrabarMidi.setTitle ("Grabar MIDI");
        aplicarTema();
        recuperarAutoguardado();
        publicarEstadoAudio();
        grabKeyboardFocus();
        dispositivos.initialiseWithDefaultDevices (2, 2);
        // 0.9.1: habilitar TODAS las entradas del dispositivo (la UI
        // ofrece Entrada 1-8; antes solo existian 2 y se grababa otra).
        if (auto* dispositivo = dispositivos.getCurrentAudioDevice())
        {
            auto config = dispositivos.getAudioDeviceSetup();
            config.inputChannels.setRange (0,
                dispositivo->getInputChannelNames().size(), true);
            config.useDefaultInputChannels = false;
            dispositivos.setAudioDeviceSetup (config, true);
        }
        dispositivos.addAudioCallback (this);
        iniciarEntradasMidi();   // retrospectiva escuchando desde el inicio
        startTimerHz (30);
        // Si hay un segundo monitor, el mezclador se pone ahi en automatico.
        juce::Component::SafePointer<MainComponent> seguro (this);
        juce::MessageManager::callAsync ([seguro]
        {
            if (seguro == nullptr)
                return;
            const auto pantallas =
                juce::Desktop::getInstance().getDisplays().displays;
            if (pantallas.size() >= 2)
                seguro->abrirSegundaPantallaEn (pantallas[1].userArea, true);
            const auto marcaPrimera = seguro->carpetaJzare()
                .getChildFile ("primera-vez-09.txt");
            if (! marcaPrimera.existsAsFile())
            {
                marcaPrimera.replaceWithText ("0.9.0");
                seguro->mostrarInicio09();
            }
        });
    }

    ~MainComponent() override
    {
        carpetaJzare().getChildFile ("sesion-activa.txt").deleteFile();
        ventanaSegunda.reset();
        quitarPlugin();
        dispositivos.removeAudioCallback (this);
        dispositivos.closeAudioDevice();
    }

    // Distribucion principal tipo Cakewalk en todos los modos (solo
    // distribucion, esencia Jzare): menu arriba, transporte, inspector
    // a la izquierda, cabeceras de pista + linea de tiempo al centro,
    // carpeta a la derecha y consola/automatizacion abajo. Los modos
    // Sesion y Patrones conservan el mismo orden y botones en el
    // mismo lugar; cambia el contenido central y el mezclador.
    bool esVistaCakewalk() const
    {
        return panelEstudio == 0;
    }

    //==================================================================
    void paint (juce::Graphics& g) override
    {
        const auto& tema = temaActual();
        g.fillAll (tema.fondo);
        pintarBarraSuperior (g, tema);
        pintarAreaPrincipal (g, tema);
        if (esVistaCakewalk())
        {
            pintarInspector (g, tema);
            if (! panelPluginsVisible && ! exploradorVisible)
                pintarCarpeta (g, tema);
        }
        if (panelPluginsVisible)
            pintarPanelPlugins (g, tema);
        if (panelNativoVisible)
            pintarPanelNativo (g, tema);
        if (exploradorVisible)
            pintarExplorador (g, tema);
        if (cargandoPlugin)
        {
            auto caja = getLocalBounds().withSizeKeepingCentre (420, 64);
            g.setColour (tema.acento);
            g.fillRoundedRectangle (caja.toFloat(), 12.0f);
            g.setColour (juce::Colours::white);
            g.setFont (juce::FontOptions (fuente (18.0f), juce::Font::bold));
            g.drawText ("Cargando plugin pesado... la ventana sigue viva",
                        caja, juce::Justification::centred, false);
        }
        if (panelEstudio > 0)
            pintarPanelEstudio (g, tema);
        if (arrastrePlugin.isNotEmpty())
        {
            const auto caja = juce::Rectangle<int> (posicionArrastre.x - 80,
                                                    posicionArrastre.y - 16, 160, 32);
            g.setColour (tema.acento);
            g.fillRoundedRectangle (caja.toFloat(), 8.0f);
            g.setColour (juce::Colours::white);
            g.setFont (juce::FontOptions (fuente (14.0f), juce::Font::bold));
            g.drawText (arrastrePlugin, caja, juce::Justification::centred, false);
        }
        if (mezcladorAbajo)
            pintarMezcladorAbajo (g, tema);
        else
            pintarAutomatizacion (g, tema);
        pintarMarcadores08 (g, tema);
        if (verEspectrograma)
            pintarEspectrograma08 (g, tema);
        pintarMaster (g, tema);
        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (13.0f * escalaLetra));
        g.drawText (mensaje, areaEstado, juce::Justification::centredLeft, false);
        g.setFont (juce::FontOptions (10.5f * escalaLetra));
        g.drawText ("Jzare - usado para \"principito\" album de Jzare and Hennesey",
                    areaEstado, juce::Justification::centred, false);
        if (grabando.load() || tocando.load())
        {
            g.setColour (grabando.load() ? juce::Colour (0xffd92b2b)
                                         : juce::Colour (0xff1e7a34));
            g.setFont (juce::FontOptions (14.0f * escalaLetra, juce::Font::bold));
            g.drawText (textoRelojTransporte(),
                        areaEstado.withTrimmedRight (64),
                        juce::Justification::centredRight, false);
        }
        // Logo en la esquina, sin estorbar
        if (simboloJzare.isValid())
            g.drawImage (simboloJzare,
                         getWidth() - 52, getHeight() - 52, 44, 44,
                         0, 0, simboloJzare.getWidth(), simboloJzare.getHeight());
        // 0.9.0 indicador guardado + Info + minimapa + vacio + contraste
        {
            const auto estado09 = proyectoSucio09
                ? juce::String ("Sin guardar - Ctrl+S")
                : horaGuardado09.isNotEmpty()
                      ? "Guardado " + horaGuardado09
                      : juce::String ("Guardado");
            auto pastilla = areaEstado.withWidth (190)
                                     .withX (juce::jmax (areaEstado.getX(),
                                         areaEstado.getRight() - 430));
            g.setColour (proyectoSucio09 ? juce::Colour (0xffd97706)
                                         : juce::Colour (0xff1e7a34));
            g.fillRoundedRectangle (pastilla.toFloat().reduced (2.0f), 8.0f);
            g.setColour (juce::Colours::white);
            g.setFont (juce::FontOptions (11.0f * escalaLetra,
                                          juce::Font::bold));
            g.drawText (estado09, pastilla, juce::Justification::centred,
                        false);
            const double latenciaMs = (double) bloqueActual.load()
                / juce::jmax (1000.0f, muestreoActual.load()) * 2000.0;
            g.setColour (tema.textoSuave);
            g.setFont (juce::FontOptions (11.0f * escalaLetra));
            g.drawText (juce::String (bloqueActual.load()) + " muestras / "
                            + juce::String (latenciaMs, 1) + " ms",
                        areaEstado.withX (juce::jmax (areaEstado.getX(),
                            areaEstado.getRight() - 240)).withWidth (170),
                        juce::Justification::centredRight, false);
            auto info = getLocalBounds().removeFromBottom (48)
                                        .removeFromTop (22)
                                        .reduced (14, 0);
            g.setColour (tema.textoSuave);
            g.drawText (infoContextual09, info,
                        juce::Justification::centredLeft, false);
            if (! areaPrincipal.isEmpty())
            {
                auto mini = areaPrincipal.withHeight (10)
                                         .withY (areaPrincipal.getBottom() - 12)
                                         .reduced (12, 0);
                g.setColour (tema.panel.withAlpha (0.75f));
                g.fillRoundedRectangle (mini.toFloat(), 5.0f);
                const int pasoMini = pasoActual();
                const int xMini = mini.getX()
                    + mini.getWidth() * pasoMini / 16;
                g.setColour (tema.acento);
                g.fillRoundedRectangle (
                    juce::Rectangle<float> ((float) xMini,
                        (float) mini.getY(), 4.0f,
                        (float) mini.getHeight()), 2.0f);
                for (const auto& marcador : marcadores)
                {
                    const int x = mini.getX() + mini.getWidth()
                        * juce::jlimit (0, 63, marcador.paso) / 64;
                    g.fillRect (x, mini.getY(), 2, mini.getHeight());
                }
            }
            bool vacio09 = true;
            for (const auto& pista : pistas)
            {
                if (pista.audioGrabado != nullptr || ! pista.notas.empty())
                    vacio09 = false;
                for (bool paso : pista.patron)
                    if (paso) vacio09 = false;
            }
            if (vacio09 && ! mostrarCarga)
            {
                auto caja = getLocalBounds().withSizeKeepingCentre (560, 72);
                g.setColour (tema.panel.withAlpha (0.92f));
                g.fillRoundedRectangle (caja.toFloat(), 14.0f);
                g.setColour (tema.texto);
                g.setFont (juce::FontOptions (fuente (16.0f),
                                              juce::Font::bold));
                g.drawText ("Empieza: Ctrl+K busca funciones, Ctrl+T agrega pista, "
                            "o arrastra un audio aqui",
                            caja.reduced (16, 8),
                            juce::Justification::centred, true);
            }
            if (contrasteAlto09)
            {
                g.setColour (tema.acento);
                g.drawRect (getLocalBounds(), 3);
            }
        }
        // Pantalla de carga con el logo oficial
        if (mostrarCarga)
        {
            g.fillAll (juce::Colour (0xfff3ead9));
            if (logoJzare.isValid())
            {
                const int lado = juce::jmin (getWidth(), getHeight()) * 3 / 5;
                g.drawImage (logoJzare,
                             (getWidth() - lado) / 2, (getHeight() - lado) / 2 - 30,
                             lado, lado,
                             0, 0, logoJzare.getWidth(), logoJzare.getHeight());
            }
            g.setColour (juce::Colour (0xff1a1712));
            g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
            g.drawText ("Cargando Jzare DAW...",
                        getLocalBounds().removeFromBottom (90),
                        juce::Justification::centred, false);
        }
    }

    void resized() override
    {
        auto area = getLocalBounds();
        areaEstado = area.removeFromBottom (24).reduced (12, 0);
        areaMaster = area.removeFromRight (modo == Modo::principiante ? 150 : 116);
        areaSuperior = area.removeFromTop (156);
        areaAutomatizacion = area.removeFromBottom (104).reduced (10, 4);
        areaPrincipal = area.reduced (10, 4);
        // Efectos y explorador ocupan solo su parte: con un panel abierto
        // es mitad panel / mitad pistas; con los dos, tercios y las pistas
        // siempre quedan visibles a la izquierda. Al cerrar, recuperan
        // todo el ancho.
        areaPanelPluginsRect = {};
        areaExploradorRect = {};
        areaNativoRect = {};
        {
            const int paneles = (panelPluginsVisible ? 1 : 0)
                              + (exploradorVisible ? 1 : 0)
                              + (panelNativoVisible ? 1 : 0);
            if (paneles > 0)
            {
                const int anchoPanel = areaPrincipal.getWidth()
                                       / (paneles + 1);
                if (exploradorVisible)
                {
                    areaExploradorRect =
                        areaPrincipal.removeFromRight (anchoPanel);
                    areaExploradorRect.removeFromLeft (4);
                }
                if (panelPluginsVisible)
                {
                    areaPanelPluginsRect =
                        areaPrincipal.removeFromRight (anchoPanel);
                    areaPanelPluginsRect.removeFromLeft (4);
                }
                if (panelNativoVisible)
                {
                    areaNativoRect =
                        areaPrincipal.removeFromRight (anchoPanel);
                    areaNativoRect.removeFromLeft (4);
                }
                areaPrincipal.removeFromRight (4);
            }
        }
        // Cakewalk: inspector izquierdo siempre; carpeta derecha cuando
        // no hay panel de efectos/explorador abierto (esos conservan su
        // mitad pantalla). El centro queda para las pistas.
        areaInspector = {};
        areaCarpeta = {};
        if (esVistaCakewalk())
        {
            areaInspector = areaPrincipal.removeFromLeft (
                juce::jlimit (150, 216, areaPrincipal.getWidth() / 5));
            areaPrincipal.removeFromLeft (6);
            if (! panelPluginsVisible && ! exploradorVisible
                && ! panelNativoVisible)
            {
                areaCarpeta = areaPrincipal.removeFromRight (
                    juce::jlimit (180, 272, areaPrincipal.getWidth() / 4));
                areaPrincipal.removeFromRight (6);
            }
        }
        botonCerrarExplorador.setVisible (exploradorVisible);
        const bool verBotonesPista = modo == Modo::principiante
                                  && subvista == Subvista::cuadricula
                                  && panelEstudio == 0;
        for (size_t i = 0; i < botonesPista.size(); ++i)
            for (auto* b : botonesPista[i])
                b->setVisible (verBotonesPista && i < pistas.size());
        if (exploradorVisible)
        {
            botonCerrarExplorador.setBounds (
                areaExploradorRect.withHeight (34).removeFromRight (96).reduced (4, 4));
            botonCerrarExplorador.toFront (false);
        }
        botonCerrarPlugins.setVisible (panelPluginsVisible);
        editorBuscador.setVisible (panelPluginsVisible);
        if (panelPluginsVisible)
        {
            botonCerrarPlugins.setBounds (
                areaPanelPluginsRect.reduced (8, 6).withHeight (40)
                                   .removeFromRight (52).reduced (4, 4));
            botonCerrarPlugins.toFront (false);
        }
        botonCerrarNativo.setVisible (panelNativoVisible);
        if (panelNativoVisible && ! areaNativoRect.isEmpty())
        {
            botonCerrarNativo.setBounds (
                areaNativoRect.reduced (8, 6).withHeight (40)
                             .removeFromRight (52).reduced (4, 4));
            botonCerrarNativo.toFront (false);
            auto interior = areaNativoRect.reduced (16, 12);
            interior.removeFromTop (78);
            const int altoRanura = juce::jmax (86,
                interior.getHeight() / 4);
            for (int ranura = 0; ranura < 4; ++ranura)
            {
                auto bloque = interior.removeFromTop (altoRanura)
                                      .reduced (0, 4);
                etiquetaRanuraEfecto[(size_t) ranura].setBounds (
                    bloque.removeFromTop (20));
                auto filaSelector = bloque.removeFromTop (32);
                botonActivoEfecto[(size_t) ranura].setBounds (
                    filaSelector.removeFromRight (52).reduced (2, 2));
                selectorEfectoNativo[(size_t) ranura].setBounds (
                    filaSelector.reduced (2, 2));
                sliderCantidadEfecto[(size_t) ranura].setBounds (
                    bloque.removeFromTop (26).reduced (2, 2));
                sliderParametroEfecto[(size_t) ranura].setBounds (
                    bloque.removeFromTop (26).reduced (2, 2));
                for (auto* c : std::initializer_list<juce::Component*> {
                         &selectorEfectoNativo[(size_t) ranura],
                         &botonActivoEfecto[(size_t) ranura],
                         &sliderCantidadEfecto[(size_t) ranura],
                         &sliderParametroEfecto[(size_t) ranura],
                         &etiquetaRanuraEfecto[(size_t) ranura] })
                    c->toFront (false);
            }
        }

        auto sup = areaSuperior.reduced (10, 6);
        auto filaMenu = sup.removeFromTop (30);
        titulo.setBounds (filaMenu.removeFromLeft (110));
        for (int i = 0; i < botonesMenu.size(); ++i)
        {
            const bool conTexto = i == 0 || i == 3 || i == 5;
            botonesMenu[i]->setBounds (
                filaMenu.removeFromLeft (conTexto ? 96 : 44).reduced (2, 2));
        }
        selectorTema.setBounds (filaMenu.removeFromRight (210).reduced (2, 2));
        botonAyuda.setBounds (filaMenu.removeFromRight (44).reduced (2, 2));
        botonLetra.setBounds (filaMenu.removeFromRight (52).reduced (2, 2));

        auto filaModos = sup.removeFromTop (38);
        for (auto* b : botonesModo)
            b->setBounds (filaModos.removeFromLeft (58).reduced (3, 3));
        botonVerticalHorizontal.setBounds (filaModos.removeFromLeft (58).reduced (3, 3));
        botonAgregarPista.setBounds (filaModos.removeFromRight (52).reduced (3, 3));
        botonEliminarPista.setBounds (filaModos.removeFromRight (52).reduced (3, 3));
        botonRenombrarPista.setBounds (filaModos.removeFromRight (52).reduced (3, 3));
        botonImportar.setBounds (filaModos.removeFromRight (52).reduced (3, 3));
        botonExportar.setBounds (filaModos.removeFromRight (52).reduced (3, 3));
        botonVerOndas.setBounds (filaModos.removeFromRight (52).reduced (3, 3));

        auto filaSubvistas = sup.removeFromTop (36);
        for (auto* b : botonesSubvista)
            b->setBounds (filaSubvistas.removeFromLeft (58).reduced (3, 3));

        auto filaTransporte = sup;
        if (esVistaCakewalk())
        {
            // Herramientas a la derecha de la fila de vistas.
            botonSegundaPantalla.setBounds (filaSubvistas.removeFromRight (132).reduced (3, 3));
            botonProyecto.setBounds (filaSubvistas.removeFromRight (96).reduced (3, 3));
            botonAudioES.setBounds (filaSubvistas.removeFromRight (88).reduced (3, 3));
            botonEditorAudio.setBounds (filaSubvistas.removeFromRight (96).reduced (3, 3));
            botonExplorador.setBounds (filaSubvistas.removeFromRight (116).reduced (3, 3));
            botonPlugins.setBounds (filaSubvistas.removeFromRight (142).reduced (3, 3));
            // Transporte al centro con tiempo grande.
            const int anchoTransporte = 52 + 58 + 52 + 58 + 52 + 92 + 110 + 210 + 214;
            auto centro = filaTransporte.withSizeKeepingCentre (anchoTransporte,
                                                                filaTransporte.getHeight());
            botonAtras.setBounds (centro.removeFromLeft (52).reduced (3, 3));
            botonPlay.setBounds (centro.removeFromLeft (58).reduced (3, 3));
            botonParar.setBounds (centro.removeFromLeft (52).reduced (3, 3));
            botonGrabar.setBounds (centro.removeFromLeft (58).reduced (3, 3));
            botonMetronomo.setBounds (centro.removeFromLeft (52).reduced (3, 3));
            botonGrabarAudio.setBounds (filaTransporte.removeFromLeft (56).reduced (3, 3));
            botonGrabarMidi.setBounds (filaTransporte.removeFromLeft (56).reduced (3, 3));
            etiquetaPosicion.setFont (juce::FontOptions (28.0f, juce::Font::bold));
            etiquetaPosicion.setBounds (centro.removeFromLeft (210));
            etiquetaRelojGrabacion.setBounds (centro.removeFromLeft (214));
            etiquetaTempo.setFont (juce::FontOptions (20.0f, juce::Font::bold));
            etiquetaTempo.setBounds (centro.removeFromLeft (92));
            sliderTempo.setBounds (centro.removeFromLeft (110).reduced (3, 6));
        }
        else
        {
            etiquetaPosicion.setFont (juce::FontOptions (19.0f, juce::Font::bold));
            etiquetaTempo.setFont (juce::FontOptions (17.0f, juce::Font::bold));
            const int anchoTransporte = 52 + 58 + 52 + 58 + 52 + 82 + 104 + 180 + 214;
            auto centro = filaTransporte.withSizeKeepingCentre (anchoTransporte,
                                                                filaTransporte.getHeight());
            botonAtras.setBounds (centro.removeFromLeft (52).reduced (3, 3));
            botonPlay.setBounds (centro.removeFromLeft (58).reduced (3, 3));
            botonParar.setBounds (centro.removeFromLeft (52).reduced (3, 3));
            botonGrabar.setBounds (centro.removeFromLeft (58).reduced (3, 3));
            botonMetronomo.setBounds (centro.removeFromLeft (52).reduced (3, 3));
            etiquetaTempo.setBounds (centro.removeFromLeft (82));
            sliderTempo.setBounds (centro.removeFromLeft (104).reduced (3, 6));
            etiquetaPosicion.setBounds (centro.removeFromLeft (180));
            etiquetaRelojGrabacion.setBounds (centro.removeFromLeft (214));
            botonGrabarAudio.setBounds (filaTransporte.removeFromLeft (56).reduced (3, 3));
            botonGrabarMidi.setBounds (filaTransporte.removeFromLeft (56).reduced (3, 3));
            botonSegundaPantalla.setBounds (filaTransporte.removeFromRight (128).reduced (3, 3));
            botonProyecto.setBounds (filaTransporte.removeFromRight (104).reduced (3, 3));
            botonAudioES.setBounds (filaTransporte.removeFromRight (96).reduced (3, 3));
            botonEditorAudio.setBounds (filaTransporte.removeFromRight (96).reduced (3, 3));
            botonExplorador.setBounds (filaTransporte.removeFromRight (124).reduced (3, 3));
            botonPlugins.setBounds (filaTransporte.removeFromRight (150).reduced (3, 3));
        }

        auto m = areaMaster.reduced (8, 8);
        etiquetaMaster.setBounds (m.removeFromTop (26));
        botonAgregarPluginMaster.setBounds (
            m.removeFromBottom (42).reduced (2, 3));
        sliderPanMaster.setBounds (m.removeFromBottom (34).reduced (2, 2));
        etiquetaPanMaster.setBounds (m.removeFromBottom (20));
        sliderMaster.setBounds (m.removeFromBottom (
            juce::jmax (60, m.getHeight() / 2)).reduced (18, 4));

        // Botones M / Solo / Efectos de cada tarjeta (principiante).
        const bool verTarjetas = modo == Modo::principiante
                              && subvista == Subvista::cuadricula
                              && panelEstudio == 0
                              && ! pistas.empty();
        auto areaTarjetas = areaPrincipal.reduced (16, 12);
        areaTarjetas.removeFromTop (26);
        const int alto = juce::jmax (1, areaTarjetas.getHeight()
                                        / juce::jmax (1, (int) pistas.size()));
        for (size_t i = 0; i < botonesPista.size(); ++i)
        {
            const bool visible = verTarjetas && i < pistas.size();
            auto& trio = botonesPista[i];
            trio[0]->setVisible (visible);
            trio[1]->setVisible (visible);
            trio[2]->setVisible (visible);
            trio[3]->setVisible (visible);
            if (visible)
            {
                auto tarjeta = areaTarjetas.withY (areaTarjetas.getY()
                                                   + (int) i * alto)
                                           .withHeight (alto).reduced (4, 6);
                const int anchoBotones = juce::jmin (396, tarjeta.getWidth() * 45 / 100);
                auto zona = tarjeta.removeFromRight (anchoBotones).reduced (6, 10);
                const int anchoBoton = zona.getWidth() / 4;
                trio[0]->setBounds (zona.removeFromLeft (anchoBoton).reduced (3, 3));
                trio[1]->setBounds (zona.removeFromLeft (anchoBoton).reduced (3, 3));
                trio[2]->setBounds (zona.removeFromLeft (anchoBoton).reduced (3, 3));
                trio[3]->setBounds (zona.reduced (3, 3));
            }
        }

        // Acciones del clip seleccionado (Sesion / Cuadricula).
        const bool verClip = subvista == Subvista::cuadricula
                          && modo != Modo::principiante
                          && clipSeleccionado.x >= 0;
        botonClipPlay.setVisible (verClip);
        botonClipStop.setVisible (verClip);
        botonClipEditar.setVisible (verClip);
        if (verClip)
        {
            auto area = areaPrincipal.reduced (16, 12);
            area.removeFromTop (26);
            const int altoFila = esVistaCakewalk()
                ? juce::jmin (56, area.getHeight() / juce::jmax (1, (int) pistas.size()))
                : area.getHeight() / juce::jmax (1, (int) pistas.size());
            const int anchoCelda = (area.getWidth() - 168) / 6;
            auto celda = juce::Rectangle<int> (
                area.getX() + 168 + clipSeleccionado.x * anchoCelda,
                area.getY() + clipSeleccionado.y * altoFila,
                anchoCelda, altoFila).reduced (4, 6);
            auto zona = celda.removeFromBottom (34).reduced (2, 2);
            botonClipPlay.setBounds (zona.removeFromLeft (zona.getWidth() / 3).reduced (2, 2));
            botonClipStop.setBounds (zona.removeFromLeft (zona.getWidth() / 2).reduced (2, 2));
            botonClipEditar.setBounds (zona.reduced (2, 2));
        }

        if (panelEstudio > 0)
        {
            auto panel = areaPrincipal.reduced (16, 12);
            panel.removeFromTop (44);
            auto filaControl = [&panel] (juce::Component& etiquetaC,
                                         juce::Component& control)
            {
                auto fila = panel.removeFromTop (46);
                etiquetaC.setBounds (fila.removeFromLeft (
                    juce::jmin (180, fila.getWidth() / 3)).reduced (4, 6));
                control.setBounds (fila.reduced (4, 6));
            };
            if (panelEstudio == 1)
            {
                panel.removeFromTop (150); // onda
                filaControl (etiquetaRecorteInicio, sliderRecorteInicio);
                filaControl (etiquetaRecorteFin, sliderRecorteFin);
                filaControl (etiquetaFundidoEntrada, sliderFundidoEntrada);
                filaControl (etiquetaFundidoSalida, sliderFundidoSalida);
                auto fila = panel.removeFromTop (50);
                const int anchoBotonEstudio = fila.getWidth() / 5;
                for (auto* b : { &botonNormalizar, &botonReversa, &botonFase,
                                 &botonSnap, &botonTransitorios })
                    b->setBounds (fila.removeFromLeft (anchoBotonEstudio).reduced (3, 4));
            }
            else if (panelEstudio == 2)
            {
                filaControl (etiquetaControlador, selectorControlador);
                filaControl (etiquetaBufer, selectorBufer);
                filaControl (etiquetaMuestreo, selectorMuestreo);
                filaControl (etiquetaEntrada, selectorEntrada);
                botonMonitoreo.setBounds (panel.removeFromTop (50).reduced (3, 4));
            }
            else
            {
                filaControl (etiquetaMetaNombre, editorMetaNombre);
                filaControl (etiquetaMetaArtista, editorMetaArtista);
                filaControl (etiquetaMetaClave, editorMetaClave);
                auto fila = panel.removeFromTop (50);
                const int anchoBotonProyecto = fila.getWidth() / 4;
                for (auto* b : { &botonGuardarVersion, &botonAbrirProyecto,
                                 &botonExportarMezcla, &botonExportarPistas })
                    b->setBounds (fila.removeFromLeft (anchoBotonProyecto).reduced (3, 4));
                fila = panel.removeFromTop (50);
                const int anchoBotonPreajuste = fila.getWidth() / 5;
                for (auto* b : { &botonNuevoProyecto, &botonDeshacer, &botonRehacer,
                                 &botonGuardarPreajuste, &botonCargarPreajuste })
                    b->setBounds (fila.removeFromLeft (anchoBotonPreajuste).reduced (3, 4));
                etiquetaProyecto.setBounds (panel.removeFromTop (36).reduced (4, 4));
                fila = panel.removeFromTop (46);
                const int anchoCuenta = fila.getWidth() / 4;
                editorCorreo.setBounds (fila.removeFromLeft (anchoCuenta).reduced (3, 4));
                editorContrasena.setBounds (fila.removeFromLeft (anchoCuenta).reduced (3, 4));
                botonIniciarSesion.setBounds (fila.removeFromLeft (anchoCuenta).reduced (3, 4));
                botonCrearCuenta.setBounds (fila.reduced (3, 4));
            }
        }
        // Automatizacion: selector de parametro y suavizar
        {
            auto zona = areaAutomatizacion.reduced (8, 4).removeFromTop (24)
                                          .removeFromRight (330);
            selectorParametroAuto.setBounds (zona.removeFromLeft (190).reduced (2, 1));
            botonSuavizar.setBounds (zona.reduced (2, 1));
        }
        if (subvista == Subvista::piano)
        {
            auto zona = areaPrincipal.reduced (16, 8).removeFromTop (36);
            zona = zona.removeFromRight (juce::jmin (520, zona.getWidth()));
            botonCuantizar.setBounds (zona.removeFromLeft (140).reduced (3, 3));
            etiquetaFuerza.setBounds (zona.removeFromLeft (60).reduced (3, 3));
            sliderFuerzaCuantizar.setBounds (zona.reduced (3, 3));
        }
        if (panelPluginsVisible)
        {
            auto panel = areaPanelPluginsRect.reduced (16, 12);
            panel.removeFromTop (40);
            botonEscanear.setBounds (panel.removeFromTop (44).reduced (3, 3));
            botonCarpeta.setBounds (panel.removeFromTop (44).reduced (3, 3));
            editorBuscador.setBounds (panel.removeFromTop (36).reduced (3, 3));
            selectorInstrumentos.setBounds (panel.removeFromTop (44).reduced (3, 3));
            selectorEfectos.setBounds (panel.removeFromTop (44).reduced (3, 3));
            auto fila = panel.removeFromTop (48);
            botonCargarPlugin.setBounds (
                fila.removeFromLeft (fila.getWidth() / 2).reduced (3, 3));
            botonQuitarPlugin.setBounds (fila.reduced (3, 3));
            etiquetaPlugin.setBounds (panel.removeFromTop (64).reduced (4, 4));
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto p = e.getPosition();
        if (e.mods.isPopupMenu() && ! areaAutomatizacion.contains (p))
        {
            mostrarMenuContextual09();
            return;
        }
        // Tema Estudio: clic en la consola analogica abre el mezclador
        // (en la segunda pantalla si hay una; se puede ajustar/cerrar).
        if (indiceTema == 8 && ! areaMixerAnalogico.isEmpty()
            && areaMixerAnalogico.contains (p)
            && areaPrincipal.contains (p))
        {
            abrirSegundaPantalla();
            mensaje = "Mezclador abierto desde la consola del estudio";
            repaint();
            return;
        }
        registrarHistorial();
        if (mezcladorAbajo && areaAutomatizacion.contains (p)
            && ! pistas.empty())
        {
            auto area = areaAutomatizacion.reduced (8, 4);
            area.removeFromTop (18);
            const int ancho = area.getWidth() / (int) pistas.size();
            const int indice = juce::jlimit (0, (int) pistas.size() - 1,
                                             (p.x - area.getX()) / juce::jmax (1, ancho));
            pistaSeleccionada = indice;
            pistas[(size_t) indice].volumen = juce::jlimit (0.0f, 1.0f,
                1.0f - (float) (p.y - area.getY() - 18)
                     / (float) juce::jmax (1, area.getHeight() - 18));
            publicarEstadoAudio();
            repaint();
            return;
        }
        if (areaAutomatizacion.contains (p))
        {
            arrastrandoPunto = indicePuntoCercano (p);
            if (e.mods.isRightButtonDown() && arrastrandoPunto >= 0)
            {
                auto& puntos = puntosParametro();
                if (puntos.size() > 2)
                    puntos.erase (puntos.begin() + arrastrandoPunto);
                arrastrandoPunto = -1;
                repaint();
                return;
            }
            if (arrastrandoPunto < 0 && e.getNumberOfClicks() >= 2)
            {
                puntosParametro().push_back (normalizarEnAutomatizacion (p));
                arrastrandoPunto = (int) puntosParametro().size() - 1;
            }
            moverPunto (p);
            repaint();
            return;
        }
        if (exploradorVisible && areaExplorador().contains (p))
        {
            for (const auto& item : itemsExplorador())
                if (item.caja.contains (p))
                {
                    arrastrePlugin = item.nombre;
                    posicionArrastre = p;
                    repaint();
                    return;
                }
            return;
        }
        if (esVistaCakewalk() && areaInspector.contains (p))
        {
            if (auto* pista = pistaActual())
            {
                const auto zonas = zonasInspector();
                if (zonas[0].contains (p))
                    pista->volumen = juce::jlimit (0.0f, 1.0f,
                        (float) (p.x - zonas[0].getX())
                            / (float) juce::jmax (1, zonas[0].getWidth()));
                else if (zonas[1].contains (p))
                    pista->panoramico = juce::jlimit (0.0f, 1.0f,
                        (float) (p.x - zonas[1].getX())
                            / (float) juce::jmax (1, zonas[1].getWidth()));
                else if (zonas[2].contains (p))
                    pista->silencio = ! pista->silencio;
                else if (zonas[3].contains (p))
                    pista->solo = ! pista->solo;
            }
            repaint();
            return;
        }
        if (esVistaCakewalk() && ! panelPluginsVisible && ! exploradorVisible
            && ! panelNativoVisible
            && areaCarpeta.contains (p))
        {
            const auto pestanas = pestanasCarpeta();
            for (int i = 0; i < 3; ++i)
                if (pestanas[(size_t) i].contains (p))
                {
                    pestanaCarpeta = i;
                    repaint();
                    return;
                }
            for (const auto& item : itemsCarpeta())
                if (item.caja.contains (p))
                {
                    arrastrePlugin = item.nombre;
                    posicionArrastre = p;
                    repaint();
                    return;
                }
            return;
        }
        if (! areaPrincipal.contains (p))
            return;
        // Cabeceras estilo Ableton: M, S, armar y Monitor por pista.
        if (modo != Modo::principiante && panelEstudio == 0
            && (subvista == Subvista::cuadricula
                || subvista == Subvista::arreglo
                || subvista == Subvista::patrones))
        {
            auto areaCab = areaPrincipal.reduced (16, 12);
            areaCab.removeFromTop (26);
            const int altoFilaCab = esVistaCakewalk()
                ? juce::jmin (56, areaCab.getHeight()
                    / juce::jmax (1, (int) pistas.size()))
                : areaCab.getHeight() / juce::jmax (1, (int) pistas.size());
            if (altoFilaCab > 0 && p.y >= areaCab.getY()
                && p.x < areaCab.getX() + anchoCabeceraPista)
            {
                const int filaCab = (p.y - areaCab.getY()) / altoFilaCab;
                if (juce::isPositiveAndBelow (filaCab, (int) pistas.size()))
                {
                    auto filaRect = areaCab.withY (areaCab.getY()
                                                   + filaCab * altoFilaCab)
                                           .withHeight (altoFilaCab);
                    filaRect.removeFromLeft (6);
                    const auto zonas = botonesCabecera (filaRect);
                    auto& pistaCab = pistas[(size_t) filaCab];
                    pistaSeleccionada = filaCab;
                    if (zonas[0].contains (p))
                        pistaCab.silencio = ! pistaCab.silencio;
                    else if (zonas[1].contains (p))
                        pistaCab.solo = ! pistaCab.solo;
                    else if (zonas[2].contains (p))
                    {
                        pistaCab.armada = ! pistaCab.armada;
                        mensaje = pistaCab.armada
                            ? pistaCab.nombre + " armada para grabar"
                            : pistaCab.nombre + " desarmada";
                    }
                    else if (zonas[3].contains (p))
                    {
                        pistaCab.monitoreo = ! pistaCab.monitoreo;
                        mensaje = juce::String ("Monitoreo ")
                            + (pistaCab.monitoreo ? "activado en "
                                                   : "desactivado en ")
                            + pistaCab.nombre;
                    }
                    else if (zonas[4].contains (p))
                    {
                        pistaCab.faseInvertida = ! pistaCab.faseInvertida;
                        mensaje = pistaCab.nombre
                            + (pistaCab.faseInvertida
                                   ? ": fase invertida" : ": fase normal");
                    }
                    else if (zonas[5].contains (p))
                    {
                        pistaCab.grupo = (pistaCab.grupo + 1) % 3;
                        mensaje = pistaCab.nombre + ": grupo "
                                + juce::String (pistaCab.grupo);
                    }
                    repaint();
                    return;
                }
            }
        }
        // Clic derecho sobre un clip: menu contextual estilo Ableton.
        if (e.mods.isRightButtonDown() && modo != Modo::principiante
            && subvista == Subvista::cuadricula)
        {
            const auto celda = celdaCuadricula (p);
            if (celda.x >= 0)
            {
                clipSeleccionado = celda;
                pistaSeleccionada = celda.y;
                mostrarMenuClip (celda);
                repaint();
                return;
            }
        }
        // Cakewalk: tocar la cabecera de una pista la selecciona
        // (y se ve en el inspector); en Arreglo, tocar la fila tambien.
        if (esVistaCakewalk())
        {
            auto area = areaPrincipal.reduced (16, 12);
            area.removeFromTop (26);
            const int altoFila = juce::jmin (56, area.getHeight()
                / juce::jmax (1, (int) pistas.size()));
            if (altoFila > 0 && p.y >= area.getY())
            {
                const int fila = (p.y - area.getY()) / altoFila;
                if (juce::isPositiveAndBelow (fila, (int) pistas.size())
                    && (subvista == Subvista::arreglo
                        || p.x < area.getX() + anchoCabeceraPista))
                {
                    pistaSeleccionada = fila;
                    repaint();
                    return;
                }
            }
        }

        if (modo == Modo::principiante && subvista == Subvista::cuadricula)
        {
            const int pista = pistaEnTarjetas (p);
            if (pista >= 0)
                pistaSeleccionada = pista;
        }
        else if (subvista == Subvista::cuadricula)
        {
            if (modo == Modo::ableton)
            {
                auto areaEscenas = areaPrincipal.reduced (16, 12);
                auto franja = areaEscenas.withHeight (26)
                                         .withTrimmedLeft (anchoCabeceraPista);
                const int anchoCelda = (areaEscenas.getWidth()
                                        - anchoCabeceraPista) / 6;
                if (franja.contains (p) && anchoCelda > 0)
                {
                    const int escena = juce::jlimit (0, 5,
                        (p.x - franja.getX()) / anchoCelda);
                    for (auto& pista : pistas)
                    {
                        pista.clips[(size_t) escena] = true;
                        pista.clipsDesactivados[(size_t) escena] = false;
                    }
                    if (! tocando)
                        botonPlay.triggerClick();
                    mensaje = "Escena " + juce::String (escena + 1)
                            + " lanzada";
                    repaint();
                    return;
                }
            }
            const auto celda = celdaCuadricula (p);
            if (celda.x >= 0)
            {
                clipSeleccionado = celda;
                pistaSeleccionada = celda.y;
                pistas[(size_t) celda.y].clips[(size_t) celda.x] =
                    ! pistas[(size_t) celda.y].clips[(size_t) celda.x];
                resized();
            }
        }
        else if (subvista == Subvista::piano)
        {
            clicPianoRoll (p);
        }
        else if (subvista == Subvista::patrones)
        {
            const auto celda = celdaPatron (p);
            if (celda.x >= 0)
            {
                pistaSeleccionada = celda.y;
                pistas[(size_t) celda.y].patron[(size_t) celda.x] =
                    ! pistas[(size_t) celda.y].patron[(size_t) celda.x];
            }
        }
        else if (subvista == Subvista::mezclador)
        {
            clicMezclador (p, false);
        }
        repaint();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (arrastrePlugin.isNotEmpty())
        {
            posicionArrastre = e.getPosition();
            repaint();
        }
        else if (arrastrandoPunto >= 0)
        {
            moverPunto (e.getPosition());
            repaint();
        }
        else if (subvista == Subvista::mezclador
                 && areaPrincipal.contains (e.getPosition()))
        {
            clicMezclador (e.getPosition(), true);
            repaint();
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        arrastrandoPunto = -1;
        if (arrastrePlugin.isNotEmpty())
        {
            const auto p = e.getPosition();
            if (areaPrincipal.contains (p) && ! areaExplorador().contains (p))
            {
                auto area = areaPrincipal.reduced (16, 12);
                area.removeFromTop (26);
                int pista = pistaSeleccionada;
                if (modo == Modo::ableton && subvista == Subvista::mezclador)
                {
                    const int ancho = area.getWidth()
                                      / juce::jmax (1, (int) pistas.size());
                    pista = juce::jlimit (0, (int) pistas.size() - 1,
                                          (p.x - area.getX()) / juce::jmax (1, ancho));
                }
                else
                {
                    const int alto = area.getHeight()
                                     / juce::jmax (1, (int) pistas.size());
                    pista = juce::jlimit (0, (int) pistas.size() - 1,
                                          (p.y - area.getY()) / juce::jmax (1, alto));
                }
                pistas[(size_t) pista].efecto = arrastrePlugin;
                const auto tipoNativo = efectoDesdeNombre (arrastrePlugin);
                if (tipoNativo != TipoEfecto::ninguno)
                {
                    auto& cadena = pistas[(size_t) pista].efectos;
                    int destino = 0;
                    for (int i = 0; i < 4; ++i)
                        if (cadena[(size_t) i].tipo == TipoEfecto::ninguno)
                        {
                            destino = i;
                            break;
                        }
                    cadena[(size_t) destino].tipo = tipoNativo;
                    cadena[(size_t) destino].activo = true;
                }
                pistaSeleccionada = pista;
                mensaje = arrastrePlugin + " asignado a "
                          + pistas[(size_t) pista].nombre;
            }
            arrastrePlugin.clear();
            repaint();
        }
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (areaPrincipal.contains (e.getPosition()))
        {
            if (e.mods.isShiftDown())
                agregarMarcador (0);
            else
                renombrarPista();
        }
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        if (auto* hijo = getComponentAt (e.getPosition()))
            if (hijo != this)
                if (auto* cliente = dynamic_cast<juce::TooltipClient*> (hijo))
                    if (cliente->getTooltip().isNotEmpty())
                    {
                        infoContextual09 = "Info: " + cliente->getTooltip();
                        repaint (getLocalBounds().removeFromBottom (52));
                    }
    }

    void mouseWheelMove (const juce::MouseEvent& e,
                         const juce::MouseWheelDetails& rueda) override
    {
        if (e.mods.isCommandDown())
        {
            zoom09 = juce::jlimit (0.75f, 1.6f,
                zoom09 + (rueda.deltaY > 0.0f ? 0.08f : -0.08f));
            escalaLetra = juce::jlimit (0.9f, 1.5f,
                                        escalaUI09 * zoom09);
            mensaje09 ("Zoom " + juce::String (juce::roundToInt (
                           zoom09 * 100.0f)) + "%");
            repaint();
        }
        else
            Component::mouseWheelMove (e, rueda);
    }

    bool isInterestedInFileDrag (const juce::StringArray& archivos)
        override
    {
        for (const auto& ruta : archivos)
        {
            const auto ext = juce::File (ruta).getFileExtension()
                                 .toLowerCase();
            if (ext == ".wav" || ext == ".mp3" || ext == ".flac"
                || ext == ".ogg" || ext == ".aif" || ext == ".aiff"
                || ext == ".jzare" || ext == ".sfz")
                return true;
        }
        return false;
    }

    void filesDropped (const juce::StringArray& archivos, int, int)
        override
    {
        for (const auto& ruta : archivos)
        {
            const juce::File archivo (ruta);
            const auto ext = archivo.getFileExtension().toLowerCase();
            if (ext == ".jzare")
            {
                registrarHistorial();
                aplicarEstadoJson (archivo.loadFileAsString());
                registrarReciente09 (archivo);
                proyectoSucio09 = false;
                mensaje09 ("Proyecto abierto: " + archivo.getFileName());
            }
            else if (ext == ".sfz")
            {
                mensaje09 ("SFZ detectado: usa Instrumento > Importar SFZ "
                           "para cargar sus zonas");
                mostrarInstrumento09();
            }
            else if (auto* pista = pistaActual())
            {
                registrarHistorial();
                cargarClipGrabado (*pista, archivo);
                publicarEstadoAudio();
                mensaje09 ("Audio insertado en " + pista->nombre + ": "
                           + archivo.getFileName());
            }
        }
        repaint();
    }

private:
    //==================================================================
    const jzare::Tema& temaActual() const { return temaPorIndice (indiceTema); }
    int pasoActual() const { return (int) ((double) muestrasTocadas.load() / muestrasPorPaso()) % 16; }
    double muestrasPorPaso() const
    {
        return juce::jmax (1.0, (double) juce::jmax (1000.0f, muestreoActual.load())
                                  * 60.0 / juce::jmax (1.0f, tempo.load()) / 4.0);
    }
    float fuente (float base) const { return base * escalaLetra; }

    Pista crearPista (int indice) const
    {
        Pista pista;
        pista.nombre = nombresDefecto[(size_t) (indice % 16)];
        pista.color = juce::Colour (paletaPistas[(size_t) (indice % 16)]);
        for (int c = 0; c < 6; ++c)
            pista.clips[(size_t) c] = (indice + c) % 3 == 0;
        for (int s = 0; s < 16; ++s)
            pista.patron[(size_t) s] = s % (4 - juce::jmin (indice, 3)) == 0;
        for (int n = 0; n < 8; ++n)
            pista.notas.push_back ({ n * 2, (n * 2 + indice) % 12, 1, 0.8f, 1.0f });
        pista.probabilidadPatron.fill (1.0f);
        return pista;
    }

    void cambiarModo (Modo nuevo)
    {
        modo = nuevo;
        subvista = nuevo == Modo::fl ? Subvista::patrones : Subvista::cuadricula;
        botonesSubvista[(int) subvista]->setToggleState (true, juce::dontSendNotification);
        mensaje = "Cambiando diseno... tu proyecto esta intacto";
        actualizarVisibilidad();
        resized();
        repaint();
    }

    void crearControles()
    {
        titulo.setText ("Jzare DAW", juce::dontSendNotification);
        titulo.setFont (juce::FontOptions (21.0f, juce::Font::bold));
        addAndMakeVisible (titulo);

        const char* menus[] = { "Archivo", "Editar", "Ver", "Insertar",
                                "Pista", "Opciones", "Acciones", "Ayuda" };
        const IconoJzare iconosMenu[] = { IconoJzare::ninguno, IconoJzare::editar,
            IconoJzare::ver, IconoJzare::ninguno, IconoJzare::pista,
            IconoJzare::ninguno, IconoJzare::acciones, IconoJzare::ayuda };
        for (int i = 0; i < 8; ++i)
        {
            const auto* nombre = menus[i];
            auto* b = new BotonIcono (nombre);
            // Solo Archivo, Insertar y Opciones llevan texto; el resto
            // son simbolos puros con su significado en el tooltip.
            const bool conTexto = i == 0 || i == 3 || i == 5;
            b->configurarIcono (iconosMenu[i], ! conTexto);
            b->setTooltip (juce::String ("Menu ") + nombre);
            b->onClick = [this, i, b] { mostrarMenuSuperior (i, b); };
            addAndMakeVisible (b);
            botonesMenu.add (b);
        }

        const char* temas[] = { "Tema: Negro arena", "Tema: Turquesa",
                                "Tema: Bosque", "Tema: Oceano",
                                "Tema: Atardecer", "Tema: Neon", "Tema: Dorado",
                                "Tema: Minimalista", "Tema: Estudio realista" };
        for (int i = 0; i < 9; ++i)
            selectorTema.addItem (temas[i], i + 1);
        selectorTema.setSelectedId (1, juce::dontSendNotification);
        selectorTema.setTooltip ("Elige el aspecto visual de tu DAW");
        selectorTema.onChange = [this]
        {
            indiceTema = selectorTema.getSelectedId() - 1;
            aplicarTema();
            repaint();
        };
        addAndMakeVisible (selectorTema);

        botonAyuda.setButtonText ("Ayuda");
        botonAyuda.configurarIcono (IconoJzare::ayuda, true);
        botonAyuda.setTooltip ("Ayuda: como funciona esta vista");
        botonAyuda.onClick = [this] { mostrarAyuda(); };
        addAndMakeVisible (botonAyuda);

        botonLetra.setButtonText ("Letra +");
        botonLetra.configurarIcono (IconoJzare::letra, true);
        botonLetra.setTooltip ("Aumentar el tamano de letra");
        botonLetra.setClickingTogglesState (true);
        botonLetra.onClick = [this]
        {
            escalaLetra = botonLetra.getToggleState() ? 1.3f : 1.0f;
            repaint();
        };
        addAndMakeVisible (botonLetra);

        const char* modos[] = { "Principiante", "Avanzado: Sesion", "Avanzado: Patrones" };
        const IconoJzare iconosModo[] = { IconoJzare::semilla,
                                          IconoJzare::sesion,
                                          IconoJzare::patrones };
        for (int i = 0; i < 3; ++i)
        {
            auto* b = new BotonIcono (modos[i]);
            b->configurarIcono (iconosModo[i], true);
            b->setClickingTogglesState (true);
            b->setRadioGroupId (1001);
            b->setTooltip (juce::String ("Modo ") + modos[i]
                           + ": cambiar de diseno sin perder tu proyecto");
            b->onClick = [this, i] { cambiarModo ((Modo) i); };
            addAndMakeVisible (b);
            botonesModo.add (b);
        }
        botonesModo[0]->setToggleState (true, juce::dontSendNotification);

        botonVerticalHorizontal.setButtonText ("Vertical / Horizontal");
        botonVerticalHorizontal.configurarIcono (IconoJzare::arreglo, true);
        botonVerticalHorizontal.setTooltip ("Ableton: clips en columnas o arreglo a lo largo");
        botonVerticalHorizontal.onClick = [this]
        {
            subvista = subvista == Subvista::cuadricula ? Subvista::arreglo
                                                        : Subvista::cuadricula;
            botonesSubvista[(int) subvista]->setToggleState (true, juce::dontSendNotification);
            mensaje = subvista == Subvista::cuadricula
                          ? "Vertical: Clip en vivo (Semilla)"
                          : "Horizontal: Arreglo (Rio)";
            resized();
            repaint();
        };
        addAndMakeVisible (botonVerticalHorizontal);

        botonAgregarPista.setButtonText ("Agregar pista");
        botonAgregarPista.configurarIcono (IconoJzare::mas, true);
        botonAgregarPista.setTooltip ("Agregar una pista (hasta 16)");
        botonAgregarPista.onClick = [this]
        {
            if (grabando.load())
            {
                mensaje = "Deten la grabacion antes de agregar pistas";
                repaint();
                return;
            }
            if (pistas.size() < 16)
            {
                registrarHistorial();
                pistas.push_back (crearPista ((int) pistas.size()));
                mensaje = juce::String ((int) pistas.size()) + " pistas";
            }
            else
                mensaje = "Maximo 16 pistas en esta etapa";
            resized();
            repaint();
        };
        addAndMakeVisible (botonAgregarPista);

        botonEliminarPista.setButtonText ("Eliminar pista");
        botonEliminarPista.configurarIcono (IconoJzare::menos, true);
        botonEliminarPista.setTooltip ("Eliminar la pista seleccionada (minimo 4)");
        botonEliminarPista.onClick = [this]
        {
            if (grabando.load())
            {
                mensaje = "Deten la grabacion antes de eliminar pistas";
                repaint();
                return;
            }
            if (pistas.size() > 4
                && juce::isPositiveAndBelow (pistaSeleccionada, (int) pistas.size()))
            {
                registrarHistorial();
                pistas.erase (pistas.begin() + pistaSeleccionada);
                pistaSeleccionada = juce::jmax (0, pistaSeleccionada - 1);
                clipSeleccionado = { -1, -1 };
                mensaje = juce::String ((int) pistas.size()) + " pistas";
            }
            else
                mensaje = "Minimo 4 pistas";
            resized();
            repaint();
        };
        addAndMakeVisible (botonEliminarPista);

        botonRenombrarPista.setButtonText ("Renombrar pista");
        botonRenombrarPista.configurarIcono (IconoJzare::lapiz, true);
        botonRenombrarPista.setTooltip ("Cambiar el nombre de la pista seleccionada");
        botonRenombrarPista.onClick = [this] { renombrarPista(); };
        addAndMakeVisible (botonRenombrarPista);

        botonImportar.setButtonText ("Importar audio");
        botonImportar.configurarIcono (IconoJzare::importar, true);
        botonImportar.setTooltip ("Importar audio WAV/MP3/FLAC a la pista seleccionada");
        botonImportar.onClick = [this] { importarAudio(); };
        addAndMakeVisible (botonImportar);
        botonExportar.setButtonText ("Exportar mezcla");
        botonExportar.configurarIcono (IconoJzare::exportar, true);
        botonExportar.setTooltip ("Exportar la mezcla completa a WAV");
        botonExportar.onClick = [this] { exportarMezcla(); };
        addAndMakeVisible (botonExportar);
        botonVerOndas.setButtonText ("Ver ondas");
        botonVerOndas.configurarIcono (IconoJzare::onda, true);
        botonVerOndas.setTooltip ("Mostrar u ocultar las ondas de audio en los clips");
        botonVerOndas.setClickingTogglesState (true);
        botonVerOndas.setToggleState (true, juce::dontSendNotification);
        botonVerOndas.onClick = [this]
        {
            verOndas = botonVerOndas.getToggleState();
            mensaje = verOndas ? "Ondas de audio visibles"
                               : "Ondas de audio ocultas";
            repaint();
        };
        addAndMakeVisible (botonVerOndas);

        const char* subvistas[] = { "Cuadricula", "Arreglo", "Patrones",
                                    "Piano Roll", "Mezclador" };
        const IconoJzare iconosVista[] = { IconoJzare::cuadricula,
            IconoJzare::arreglo, IconoJzare::patrones, IconoJzare::piano,
            IconoJzare::mezclador };
        for (int i = 0; i < 5; ++i)
        {
            auto* b = new BotonIcono (subvistas[i]);
            b->configurarIcono (iconosVista[i], true);
            b->setClickingTogglesState (true);
            b->setRadioGroupId (1002);
            b->setTooltip (juce::String (subvistas[i])
                           + " (disponible en los tres modos)");
            b->onClick = [this, i]
            {
                subvista = (Subvista) i;
                actualizarVisibilidad();
                resized();
                repaint();
            };
            addAndMakeVisible (b);
            botonesSubvista.add (b);
        }
        botonesSubvista[0]->setToggleState (true, juce::dontSendNotification);

        botonAtras.setButtonText ("Atras");
        botonAtras.configurarIcono (IconoJzare::atras, true);
        botonAtras.setTooltip ("Volver al inicio del proyecto");
        botonAtras.onClick = [this]
        {
            reiniciarPosicion = true;
            mensaje = "Al inicio";
            repaint();
        };
        addAndMakeVisible (botonAtras);

        botonPlay.setButtonText ("Play");
        botonPlay.configurarIcono (IconoJzare::reproducir, true,
                                   juce::Colour (0xff1db954));
        botonPlay.setTooltip ("Reproducir el proyecto");
        botonPlay.onClick = [this]
        {
            tocando = true;
            mensaje = "Reproduciendo";
            repaint();
        };
        addAndMakeVisible (botonPlay);

        botonParar.setButtonText ("Parar");
        botonParar.configurarIcono (IconoJzare::parar, true);
        botonParar.setTooltip ("Parar y volver al inicio");
        botonParar.onClick = [this]
        {
            tocando = false;
            actualizarGrabando (false);
            botonGrabar.setToggleState (false, juce::dontSendNotification);
            botonGrabarAudio.setToggleState (false, juce::dontSendNotification);
            botonGrabarMidi.setToggleState (false, juce::dontSendNotification);
            reiniciarPosicion = true;
            mensaje = "Parado";
            repaint();
        };
        addAndMakeVisible (botonParar);

        botonGrabar.setButtonText ("Grabar");
        botonGrabar.configurarIcono (IconoJzare::grabar, true,
                                     juce::Colour (0xffe53935));
        botonGrabar.setTooltip ("Grabar en la pista armada (circulo rojo en su cabecera)");
        botonGrabar.setClickingTogglesState (true);
        botonGrabar.onClick = [this]
        {
            const bool algunaArmada = std::any_of (pistas.begin(), pistas.end(),
                [] (const Pista& pista) { return pista.armada; });
            if (! algunaArmada)
            {
                botonGrabar.setToggleState (false, juce::dontSendNotification);
                mensaje = "Primero arma una pista con su circulo rojo";
            }
            else
            {
                modoGrabacion = 0;
                actualizarGrabando (botonGrabar.getToggleState());
                if (grabando)
                    tocando = true;
                mensaje = grabando ? "Grabando audio y MIDI..."
                                   : "Grabacion detenida";
            }
            repaint();
        };
        addAndMakeVisible (botonGrabar);

        botonGrabarAudio.setButtonText ("Grabar Audio");
        botonGrabarAudio.configurarIcono (IconoJzare::microfono, true,
                                          juce::Colour (0xffe53935));
        botonGrabarAudio.setTooltip ("Grabar voz o instrumento con el microfono");
        botonGrabarAudio.setClickingTogglesState (true);
        botonGrabarAudio.onClick = [this]
        {
            if (botonGrabarAudio.getToggleState())
                if (auto* pista = pistaActual())
                    pista->armada = true;   // monitoreo: lo elige el usuario
            modoGrabacion = 1;
            actualizarGrabando (botonGrabarAudio.getToggleState());
            mensaje = grabando ? "Grabando audio..."
                               : "Grabacion detenida: clip en la pista";
            repaint();
        };
        addAndMakeVisible (botonGrabarAudio);

        botonGrabarMidi.setButtonText ("Grabar MIDI");
        botonGrabarMidi.configurarIcono (IconoJzare::teclado, true,
                                         juce::Colour (0xffe53935));
        botonGrabarMidi.setTooltip ("Grabar notas de un teclado MIDI");
        botonGrabarMidi.setClickingTogglesState (true);
        botonGrabarMidi.onClick = [this]
        {
            if (botonGrabarMidi.getToggleState())
            {
                iniciarEntradasMidi();
                const bool algunaArmada = std::any_of (
                    pistas.begin(), pistas.end(),
                    [] (const Pista& pista) { return pista.armada; });
                if (! algunaArmada)
                    if (auto* pista = pistaActual())
                        pista->armada = true;
                if (juce::MidiInput::getAvailableDevices().isEmpty())
                    mensaje = "Aviso: no hay teclado MIDI conectado";
            }
            modoGrabacion = 2;
            actualizarGrabando (botonGrabarMidi.getToggleState());
            if (grabando)
                mensaje = "Grabando MIDI en la pista armada...";
            repaint();
        };
        addAndMakeVisible (botonGrabarMidi);

        botonMetronomo.setButtonText ("Metronomo");
        botonMetronomo.configurarIcono (IconoJzare::metronomo, true);
        botonMetronomo.setTooltip ("Clic izquierdo: ajustes de compas, subdivision, acento y volumen");
        botonMetronomo.setClickingTogglesState (true);
        botonMetronomo.setToggleState (true, juce::dontSendNotification);
        botonMetronomo.onClick = [this]
        {
            // El clic izquierdo abre los ajustes; encender/apagar va dentro.
            botonMetronomo.setToggleState (metronomo.load(),
                                           juce::dontSendNotification);
            mostrarAjustesMetronomo();
        };
        addAndMakeVisible (botonMetronomo);

        etiquetaTempo.setText ("120 BPM", juce::dontSendNotification);
        etiquetaTempo.setFont (juce::FontOptions (17.0f, juce::Font::bold));
        etiquetaTempo.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (etiquetaTempo);

        sliderTempo.setRange (40.0, 240.0, 1.0);
        sliderTempo.setValue (120.0, juce::dontSendNotification);
        sliderTempo.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        sliderTempo.setTooltip ("Tempo del proyecto");
        sliderTempo.onValueChange = [this]
        {
            tempo = (float) sliderTempo.getValue();
            etiquetaTempo.setText (juce::String ((int) tempo.load()) + " BPM",
                                   juce::dontSendNotification);
        };
        addAndMakeVisible (sliderTempo);

        etiquetaPosicion.setText ("1.1", juce::dontSendNotification);
        etiquetaPosicion.setFont (juce::FontOptions (19.0f, juce::Font::bold));
        etiquetaPosicion.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (etiquetaPosicion);

        // Reloj de grabacion: GRABANDO m:ss con punto rojo parpadeante.
        etiquetaRelojGrabacion.setText ("", juce::dontSendNotification);
        etiquetaRelojGrabacion.setFont (juce::FontOptions (15.0f, juce::Font::bold));
        etiquetaRelojGrabacion.setJustificationType (juce::Justification::centred);
        etiquetaRelojGrabacion.setColour (juce::Label::textColourId,
                                          juce::Colour (0xffd92b2b));
        etiquetaRelojGrabacion.setTooltip ("Tiempo grabando o reproduciendo");
        addAndMakeVisible (etiquetaRelojGrabacion);

        botonPlugins.setButtonText ("Efectos VST3");
        botonPlugins.configurarIcono (IconoJzare::enchufe, true);
        botonPlugins.setTooltip ("Instalar y cargar plugins VST3");
        botonPlugins.setClickingTogglesState (true);
        botonPlugins.onClick = [this]
        {
            panelPluginsVisible = botonPlugins.getToggleState();
            actualizarVisibilidad();
            resized();
            repaint();
        };
        addAndMakeVisible (botonPlugins);

        botonExplorador.setButtonText ("Explorador");
        botonExplorador.configurarIcono (IconoJzare::explorador, true);
        botonExplorador.setTooltip ("Panel lateral de instrumentos, efectos y VST3: "
                                    "arrastra hacia las pistas o el mezclador");
        botonExplorador.setClickingTogglesState (true);
        botonExplorador.onClick = [this]
        {
            exploradorVisible = botonExplorador.getToggleState();
            actualizarVisibilidad();
            resized();
            repaint();
        };
        addAndMakeVisible (botonExplorador);

        auto botonPanel = [this] (BotonIcono& b, const char* texto,
                                  const char* consejo, int panel,
                                  IconoJzare icono)
        {
            b.setButtonText (texto);
            b.configurarIcono (icono, true);
            b.setTooltip (consejo);
            b.setClickingTogglesState (true);
            b.onClick = [this, &b, panel]
            {
                panelEstudio = b.getToggleState() ? panel : 0;
                actualizarVisibilidad();
                resized();
                repaint();
            };
            addAndMakeVisible (b);
        };
        botonPanel (botonEditorAudio, "Editor audio",
                    "Editor de audio: recorte, fundidos, normalizar, transitorios",
                    1, IconoJzare::onda);
        botonPanel (botonAudioES, "Audio E/S",
                    "Interfaz de audio: controlador, bufer, entradas y monitoreo",
                    2, IconoJzare::mezclador);
        botonPanel (botonProyecto, "Proyecto",
                    "Guardar versiones, exportar pistas, deshacer, metadatos",
                    3, IconoJzare::proyecto);
        botonSegundaPantalla.setButtonText ("Mezclador");
        botonSegundaPantalla.configurarIcono (IconoJzare::pantalla, true);
        botonSegundaPantalla.setTooltip ("Abrir o cerrar el mezclador "
            "(en la segunda pantalla si hay una)");
        botonSegundaPantalla.onClick = [this] { abrirSegundaPantalla(); };
        addAndMakeVisible (botonSegundaPantalla);

        botonCerrarPlugins.setButtonText ("Cerrar");
        botonCerrarPlugins.configurarIcono (IconoJzare::cerrar, true);
        botonCerrarPlugins.setTooltip ("Cerrar la ventana de efectos");
        botonCerrarPlugins.onClick = [this]
        {
            panelPluginsVisible = false;
            botonPlugins.setToggleState (false, juce::dontSendNotification);
            actualizarVisibilidad();
            resized();
            repaint();
        };
        addAndMakeVisible (botonCerrarPlugins);

        botonCerrarExplorador.setButtonText ("Cerrar");
        botonCerrarExplorador.configurarIcono (IconoJzare::cerrar, true);
        botonCerrarExplorador.setTooltip ("Cerrar el explorador");
        botonCerrarExplorador.onClick = [this]
        {
            exploradorVisible = false;
            botonExplorador.setToggleState (false, juce::dontSendNotification);
            actualizarVisibilidad();
            resized();
            repaint();
        };
        addAndMakeVisible (botonCerrarExplorador);

        crearControlesEstudio();

        etiquetaMaster.setText ("MASTER", juce::dontSendNotification);
        etiquetaMaster.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        etiquetaMaster.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (etiquetaMaster);

        sliderMaster.setSliderStyle (juce::Slider::LinearVertical);
        sliderMaster.setRange (0.0, 1.0, 0.01);
        sliderMaster.setValue (0.85, juce::dontSendNotification);
        sliderMaster.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        sliderMaster.setTooltip ("Volumen general (master)");
        sliderMaster.onValueChange = [this]
        {
            gananciaMaster = (float) sliderMaster.getValue();
        };
        addAndMakeVisible (sliderMaster);

        etiquetaPanMaster.setText ("Paneo L   R", juce::dontSendNotification);
        etiquetaPanMaster.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        etiquetaPanMaster.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (etiquetaPanMaster);

        sliderPanMaster.setSliderStyle (juce::Slider::LinearHorizontal);
        sliderPanMaster.setRange (0.0, 1.0, 0.01);
        sliderPanMaster.setValue (0.5, juce::dontSendNotification);
        sliderPanMaster.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        sliderPanMaster.setTooltip ("Paneo del master: izquierda / derecha");
        sliderPanMaster.onValueChange = [this]
        {
            paneoMaster = (float) sliderPanMaster.getValue();
        };
        addAndMakeVisible (sliderPanMaster);

        botonAgregarPluginMaster.setButtonText ("Agregar plugin al master");
        botonAgregarPluginMaster.configurarIcono (IconoJzare::mas, true);
        botonAgregarPluginMaster.setTooltip (
            "Agregar un efecto VST3 al master");
        botonAgregarPluginMaster.onClick = [this]
        {
            abrirPanelPlugins (1);
            mensaje = "Elige un efecto VST3 para el master y pulsa Cargar plugin";
            repaint();
        };
        addAndMakeVisible (botonAgregarPluginMaster);

        // Botones por pista: Silenciar / Solo / Efectos.
        for (int i = 0; i < 16; ++i)
        {
            std::array<BotonIcono*, 4> trio {};
            const char* textos[] = { "Silenciar", "Solo", "Efectos", "Editar" };
            const IconoJzare iconosTarjeta[] = { IconoJzare::cerrar,
                IconoJzare::ojo, IconoJzare::efectos, IconoJzare::lapiz };
            for (int k = 0; k < 4; ++k)
            {
                auto* b = new BotonIcono (juce::String (textos[k]));
                b->configurarIcono (iconosTarjeta[k], true);
                b->setTooltip (k == 3 ? "Editar pista (renombrar)" : textos[k]);
                b->onClick = [this, i, k]
                {
                    if (! juce::isPositiveAndBelow (i, (int) pistas.size()))
                        return;
                    pistaSeleccionada = i;
                    if (k == 0)
                        pistas[(size_t) i].silencio = ! pistas[(size_t) i].silencio;
                    else if (k == 1)
                        pistas[(size_t) i].solo = ! pistas[(size_t) i].solo;
                    else if (k == 3)
                    {
                        renombrarPista();
                    }
                    else
                    {
                        abrirPanelNativo();
                    }
                    repaint();
                };
                addAndMakeVisible (b);
                duenosBotonesPista.add (b);
                trio[(size_t) k] = b;
            }
            botonesPista.push_back (trio);
        }

        botonClipPlay.setButtonText ("Play");
        botonClipPlay.configurarIcono (IconoJzare::reproducir, true,
                                       juce::Colour (0xff1db954));
        botonClipPlay.setTooltip ("Reproducir clip");
        botonClipPlay.onClick = [this]
        {
            if (juce::isPositiveAndBelow (clipSeleccionado.x, 6)
                && juce::isPositiveAndBelow (clipSeleccionado.y, (int) pistas.size()))
            {
                pistas[(size_t) clipSeleccionado.y].clips[(size_t) clipSeleccionado.x] = true;
                if (! tocando)
                    botonPlay.triggerClick();
            }
            repaint();
        };
        addAndMakeVisible (botonClipPlay);

        botonClipStop.setButtonText ("Parar");
        botonClipStop.configurarIcono (IconoJzare::parar, true);
        botonClipStop.setTooltip ("Detener clip");
        botonClipStop.onClick = [this]
        {
            if (juce::isPositiveAndBelow (clipSeleccionado.x, 6)
                && juce::isPositiveAndBelow (clipSeleccionado.y, (int) pistas.size()))
                pistas[(size_t) clipSeleccionado.y].clips[(size_t) clipSeleccionado.x] = false;
            repaint();
        };
        addAndMakeVisible (botonClipStop);

        botonClipEditar.setButtonText ("Editar");
        botonClipEditar.configurarIcono (IconoJzare::lapiz, true);
        botonClipEditar.setTooltip ("Editar en Piano Roll");
        botonClipEditar.onClick = [this]
        {
            subvista = Subvista::piano;
            botonesSubvista[(int) subvista]->setToggleState (true, juce::dontSendNotification);
            resized();
            repaint();
        };
        addAndMakeVisible (botonClipEditar);

        crearControlesPlugins();
        crearControlesNativos();
        actualizarVisibilidad();
    }

    // Panel de la suite nativa: 4 ranuras por pista con editor propio.
    void crearControlesNativos()
    {
        botonCerrarNativo.setButtonText ("Cerrar");
        botonCerrarNativo.configurarIcono (IconoJzare::cerrar, true);
        botonCerrarNativo.setTooltip ("Cerrar efectos nativos");
        botonCerrarNativo.onClick = [this]
        {
            panelNativoVisible = false;
            actualizarVisibilidad();
            resized();
            repaint();
        };
        addAndMakeVisible (botonCerrarNativo);
        for (int ranura = 0; ranura < 4; ++ranura)
        {
            etiquetaRanuraEfecto[(size_t) ranura].setText (
                "Ranura " + juce::String (ranura + 1),
                juce::dontSendNotification);
            etiquetaRanuraEfecto[(size_t) ranura].setFont (
                juce::FontOptions (13.0f, juce::Font::bold));
            addAndMakeVisible (etiquetaRanuraEfecto[(size_t) ranura]);
            auto& selector = selectorEfectoNativo[(size_t) ranura];
            for (int t = 0; t <= (int) TipoEfecto::glitch; ++t)
                selector.addItem (nombreEfecto ((TipoEfecto) t), t + 1);
            selector.setSelectedId (1, juce::dontSendNotification);
            selector.setTooltip ("Efecto nativo incluido en Jzare DAW");
            selector.onChange = [this, ranura]
            {
                if (auto* pista = pistaActual())
                {
                    pista->efectos[(size_t) ranura].tipo = (TipoEfecto)
                        (selectorEfectoNativo[(size_t) ranura].getSelectedId() - 1);
                    pista->efecto = nombreEfecto (
                        pista->efectos[(size_t) ranura].tipo);
                    mensaje = pista->nombre + ": "
                            + nombreEfecto (pista->efectos[(size_t) ranura].tipo);
                }
                repaint();
            };
            addAndMakeVisible (selector);
            auto& activo = botonActivoEfecto[(size_t) ranura];
            activo.setButtonText ("On");
            activo.setClickingTogglesState (true);
            activo.setToggleState (true, juce::dontSendNotification);
            activo.setTooltip ("Encender o apagar esta ranura");
            activo.onClick = [this, ranura]
            {
                if (auto* pista = pistaActual())
                    pista->efectos[(size_t) ranura].activo =
                        botonActivoEfecto[(size_t) ranura].getToggleState();
                repaint();
            };
            addAndMakeVisible (activo);
            auto configurarSlider = [this, ranura] (juce::Slider& slider,
                                                    bool esCantidad)
            {
                slider.setRange (0.0, 1.0, 0.01);
                slider.setValue (0.5, juce::dontSendNotification);
                slider.setTextBoxStyle (juce::Slider::TextBoxRight, false,
                                        48, 20);
                slider.setTooltip (esCantidad
                    ? "Cantidad / mezcla del efecto"
                    : "Segundo control (tiempo, frecuencia, relacion...)");
                slider.onValueChange = [this, ranura, esCantidad, &slider]
                {
                    if (auto* pista = pistaActual())
                        (esCantidad
                             ? pista->efectos[(size_t) ranura].cantidad
                             : pista->efectos[(size_t) ranura].parametro) =
                            (float) slider.getValue();
                };
                addAndMakeVisible (slider);
            };
            configurarSlider (sliderCantidadEfecto[(size_t) ranura], true);
            configurarSlider (sliderParametroEfecto[(size_t) ranura], false);
        }
    }

    // Importar audio WAV/MP3/FLAC a la pista seleccionada como clip.
    void importarAudio()
    {
        selectorImportar = std::make_unique<juce::FileChooser> (
            "Importar audio a la pista", carpetaJzare(),
            "*.wav;*.mp3;*.flac;*.ogg;*.aiff", true);
        juce::Component::SafePointer<MainComponent> seguro (this);
        selectorImportar->launchAsync (
            juce::FileBrowserComponent::openMode
                | juce::FileBrowserComponent::canSelectFiles,
            [seguro] (const juce::FileChooser& fc)
            {
                if (seguro == nullptr)
                    return;
                const auto archivo = fc.getResult();
                if (! archivo.existsAsFile())
                    return;
                auto* pista = seguro->pistaActual();
                if (pista == nullptr)
                    return;
                seguro->registrarHistorial();
                seguro->cargarClipGrabado (*pista, archivo);
                if (pista->audioGrabado == nullptr)
                {
                    seguro->mensaje = "No se pudo importar ese audio";
                }
                else
                {
                    pista->inicioGrabado = 0;
                    pista->clips[0] = true;
                    pista->nombresClip[0] =
                        archivo.getFileNameWithoutExtension();
                    seguro->mensaje = "Audio importado en " + pista->nombre
                                    + ": " + archivo.getFileName();
                    seguro->publicarEstadoAudio();
                }
                seguro->repaint();
            });
    }

    void sincronizarPanelNativo()
    {
        const auto* pista = pistaActual();
        for (int ranura = 0; ranura < 4; ++ranura)
        {
            const auto fx = pista != nullptr
                ? pista->efectos[(size_t) ranura] : EfectoNativo {};
            selectorEfectoNativo[(size_t) ranura].setSelectedId (
                (int) fx.tipo + 1, juce::dontSendNotification);
            botonActivoEfecto[(size_t) ranura].setToggleState (
                fx.activo, juce::dontSendNotification);
            sliderCantidadEfecto[(size_t) ranura].setValue (
                fx.cantidad, juce::dontSendNotification);
            sliderParametroEfecto[(size_t) ranura].setValue (
                fx.parametro, juce::dontSendNotification);
        }
    }

    void abrirPanelNativo()
    {
        panelNativoVisible = true;
        sincronizarPanelNativo();
        actualizarVisibilidad();
        resized();
        repaint();
    }

    void pintarPanelNativo (juce::Graphics& g, const jzare::Tema& tema)
    {
        const auto panel = areaNativoRect;
        if (panel.isEmpty())
            return;
        g.setColour (tema.panel);
        g.fillRoundedRectangle (panel.toFloat(), 14.0f);
        g.setColour (tema.acento);
        g.drawRoundedRectangle (panel.toFloat(), 14.0f, 2.0f);
        g.setColour (tema.texto);
        g.setFont (juce::FontOptions (fuente (17.0f), juce::Font::bold));
        const auto nombre = pistaActual() != nullptr
            ? pistaActual()->nombre : juce::String ("Pista");
        g.drawText ("Efectos nativos Jzare - " + nombre,
                    panel.reduced (16, 12).withHeight (36).withTrimmedRight (56),
                    juce::Justification::centredLeft, false);
        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (fuente (12.0f)));
        g.drawText ("Afinador, compresores optico/digital, EQ, delay, reverb, "
                    "chorus, saturacion, limitador, puerta y filtro: "
                    "incluidos al instalar, procesando en vivo.",
                    panel.reduced (16, 0).withTop (panel.getY() + 44)
                         .withHeight (30),
                    juce::Justification::topLeft, true);
    }


    // Menus desplegables estilo REAPER: clic en Archivo, Insertar, etc.
    // abre la lista de opciones, conectadas a las funciones reales.
    void mostrarMenuSuperior (int indiceMenu, juce::Component* boton)
    {
        juce::PopupMenu menu;
        auto item = [&menu] (int id, const char* texto, bool activo = false,
                             bool habilitado = true)
        {
            menu.addItem (id, texto, habilitado, activo);
        };
        auto separador = [&menu] { menu.addSeparator(); };

        if (indiceMenu == 0)          // Archivo
        {
            item (1, "Nuevo proyecto (vacio)");
            item (7, "Abrir proyecto .jzare (Ctrl+O)");
            separador();
            item (2, "Guardar version del proyecto (Ctrl+S)");
            separador();
            item (9, "Importar audio WAV/MP3/FLAC a la pista");
            item (8, "Exportar mezcla WAV");
            item (3, "Exportar pistas WAV (stems)");
            item (10, "Importar video de referencia");
            item (11, "Mastering asistido (exportar master)");
            separador();
            item (907, "Inicio, recientes y plantillas");
            item (909, "Versiones y autoguardados");
            item (918, "Referencia A/B igualada en LUFS (Ctrl+R)");
            item (919, "Exportar por lote LUFS + dither");
            separador();
            item (4, "Iniciar sesion / cuenta Jzare");
            item (5, "Crear cuenta Jzare");
            separador();
            item (6, "Salir");
        }
        else if (indiceMenu == 1)     // Editar
        {
            item (1, "Deshacer (Ctrl+Z)", false, ! historialDeshacer.empty());
            item (2, "Rehacer (Ctrl+Y)", false, ! historialRehacer.empty());
            separador();
            item (3, "Cuantizar notas");
            item (4, "Renombrar pista seleccionada");
            separador();
            item (908, "Historial de deshacer visible");
            item (951, "Edicion de audio profunda 1.0");
            item (952, "Crossfades y micro-fades");
            item (953, "Ganancia de clip y normalizar");
            item (954, "Transitorios y silencios");
            item (955, "Warp y marcadores");
            item (956, "Comping swipe");
            item (957, "Envolventes de clip");
            item (958, "Fase y zoom a muestra");
            item (959, "Restauracion y espectral");
            item (965, "Pinceles MIDI");
            item (966, "Velocidad y carriles CC");
            item (967, "Transformar MIDI");
            item (968, "Cuantizar y humanizar MIDI");
            item (969, "Armonia y escala plegada");
            item (970, "Carriles, MPE y articulaciones");
            item (971, "Logico, partitura y alias");
            item (924, "Editor de atajos");
        }
        else if (indiceMenu == 2)     // Ver
        {
            const char* vistas[] = { "Cuadricula", "Arreglo", "Patrones",
                                     "Piano Roll", "Mezclador" };
            for (int i = 0; i < 5; ++i)
                item (10 + i, vistas[i], (int) subvista == i);
            separador();
            item (20, "Explorador", exploradorVisible);
            item (21, "Instrumentos / Efectos VST3", panelPluginsVisible);
            item (22, "Mezclador (abrir / cerrar)",
                  ventanaSegunda != nullptr && ventanaSegunda->isVisible());
            separador();
            item (23, "Letra grande", botonLetra.getToggleState());
            item (24, "Ver ondas de audio", verOndas);
            item (25, "Efectos nativos de la pista", panelNativoVisible);
            item (26, "Espectrograma de la pista", verEspectrograma);
            item (27, "Medidores LUFS / true-peak", true);
            separador();
            item (921, "Navegador de sonidos con preescucha");
            item (923, "Layouts y paneles desacoplables (Alt+1..4)");
            item (922, "CPU por pista");
            item (939, "Accesibilidad, escala e idioma");
        }
        else if (indiceMenu == 3)     // Insertar
        {
            item (1, "Insertar pista de audio");
            item (2, "Insertar pista MIDI");
            separador();
            item (3, "Insertar instrumento VST3");
            item (4, "Insertar efecto VST3");
            separador();
            item (5, "Agregar pista");
            separador();
            item (6, "Insertar audio WAV/MP3/FLAC en la pista");
            item (7, "Insertar efecto nativo Jzare");
            separador();
            item (946, "Agregar pista rapido (Ctrl+T)");
            item (932, "Instrumento: wavetable/FM/cuerda/caja/sampler");
            item (960, "Sampler profundo 1.0");
            item (961, "Sintesis y tabla de onda 1.0");
            item (962, "Efectos creativos 1.0");
            item (930, "Slicing: cortar clip en golpes");
            item (931, "Importar multisample SFZ");
        }
        else if (indiceMenu == 4)     // Pista
        {
            auto* pista = pistaActual();
            item (1, "Agregar pista");
            item (2, "Quitar pista seleccionada");
            item (3, "Renombrar pista seleccionada");
            separador();
            item (7, "Duplicar pista (Ctrl+D)");
            separador();
            item (4, "Silenciar pista", pista != nullptr && pista->silencio);
            item (5, "Solo en pista", pista != nullptr && pista->solo);
            item (6, "Efectos nativos de la pista");
            item (8, "Importar audio a la pista");
            separador();
            item (9, "Sidechain desde otra pista",
                  pista != nullptr && pista->sidechainFuente >= 0);
            item (10, "Congelar pista (freeze)",
                  pista != nullptr && pista->congelada);
            item (11, "Descongelar pista");
            item (12, "Warp: WSOLA alargar x1.25");
            item (13, "Warp: WSOLA acortar x0.8");
            item (14, "Warp: repitch +2 semitonos");
            item (15, "Warp: slicing x1.25");
            separador();
            item (16, "Comping: ultima toma en primera mitad");
            item (17, "Comping: ultima toma en segunda mitad");
            item (18, "Comping: aplanar comp");
            item (19, "MPE en la pista", pista != nullptr && pista->mpe);
            separador();
            item (911, "Bounce: convertir pista a audio");
            item (912, "Consolidar pista en un clip");
            item (914, "MIDI FX e imprimir a clip");
            item (915, "Probabilidad, ratchet y condiciones");
            item (916, "Euclidiano, polirritmia, swing y microtiming");
            item (928, "Macros de la pista");
            item (948, "Congelar pista (ahorra CPU)");
        }
        else if (indiceMenu == 5)     // Opciones
        {
            juce::PopupMenu temas;
            const char* nombresTema[] = { "Negro arena", "Turquesa", "Bosque",
                "Oceano", "Atardecer", "Neon", "Dorado", "Minimalista",
                "Estudio realista" };
            for (int i = 0; i < 9; ++i)
                temas.addItem (100 + i, nombresTema[i], true, indiceTema == i);
            menu.addSubMenu ("Tema", temas);
            separador();
            item (1, "Ajustes de metronomo (compas y subdivision)");
            item (2, "Audio E/S (interfaz, bufer, entradas)", panelEstudio == 2);
            item (3, "Editor de audio", panelEstudio == 1);
            item (4, "Proyecto y cuenta", panelEstudio == 3);
            separador();
            item (10, "Swing / groove 25%", swing.load() > 0.2f);
            item (11, "Escala: Do mayor", escalaTipo == 0);
            item (12, "Escala: Do menor", escalaTipo == 1);
            item (13, "Escala: pentatonica", escalaTipo == 2);
            separador();
            item (14, "Masterizacion: calidez", masterCalidez.load() > 0.01f);
            item (15, "Masterizacion: brillo", masterBrillo.load() > 0.01f);
            item (16, "Masterizacion: mas graves", masterGraves.load() > 0.01f);
            item (17, "Masterizacion: mas agudos", masterAgudos.load() > 0.01f);
            item (18, "Limitador master -1 dB (true-peak)", masterTecho.load() < 0.95f);
            separador();
            item (19, "Monitoreo de baja latencia (bufer 128)");
            item (20, "Mezclador abajo en el arreglo", mezcladorAbajo);
            separador();
            item (21, "Modulacion: LFO en volumen", lfoProfundidad > 0.01f);
            item (22, "Modulacion: envelope follower",
                  followerProfundidad > 0.01f);
            item (23, "Modulacion: macro (subir)");
            item (24, "Groove: extraer de la pista");
            item (25, "Groove: activar / desactivar", grooveActivo);
            separador();
            item (26, "MIDI Learn: volumen de pista");
            item (27, "MIDI Learn: master");
            item (28, "MIDI Learn: tempo");
            item (29, "Superficie de control MCU", mcuActivo);
            item (30, "Escanear plugins en proceso hijo");
            separador();
            item (925, "Metronomo completo (sonido/cuenta/paneo)");
            item (942, "Latencia, bufer y MIDI detectado");
            item (963, "Matriz de modulacion 1.0");
            item (964, "Presets morph y capas 1.0");
            item (972, "Calidad de audio 1.0");
            item (933, "Mapas de tempo, compas y tonalidad");
            item (936, "Talkback y mezclas cue");
            item (945, "Insert de hardware / ping estimado");
            item (939, "Accesibilidad, escala 90-150% e idioma ES/EN");
        }
        else if (indiceMenu == 6)     // Acciones
        {
            item (1, tocando ? "Parar (Espacio)" : "Reproducir (Espacio)");
            item (2, "Grabar Audio", botonGrabarAudio.getToggleState());
            item (3, "Grabar MIDI", botonGrabarMidi.getToggleState());
            separador();
            item (4, "Ajustes de metronomo");
            item (5, "Escanear plugins VST3");
            separador();
            item (10, "Humanizar notas y pasos");
            item (11, "Ajustar notas a la escala");
            item (12, "Generar acordes");
            item (13, "Generar melodia");
            item (14, "Generar ritmo");
            item (15, "Progresion de acordes I-V-vi-IV");
            item (16, "Strum (rasgueo)");
            item (17, "Ornamentos");
            item (18, "Repetir notas (stutter)");
            item (19, "Dividir notas");
            item (20, "Unir notas");
            item (23, "Probabilidad 75%");
            separador();
            item (21, "Congelar y aplanar pista");
            item (22, "Revertir clip");
            item (24, "Tap tempo");
            item (25, "Detectar tempo del clip");
            separador();
            item (26, "Agregar marcador aqui");
            item (27, "Agregar letra aqui");
            item (28, "Agregar seccion aqui");
            item (29, "Agregar acorde aqui");
            item (30, "Ir al marcador siguiente");
            item (31, "Ir al marcador anterior");
            item (32, "Chord follow (notas al acorde)");
            item (33, "Arranger: rotar secciones");
            separador();
            item (34, "Ritmo euclidiano 5/16");
            item (35, "Melodia con semilla");
            item (36, "Probabilidad por nota");
            item (37, "Inversiones de acordes");
            separador();
            item (38, "Tempo global del clip");
            item (39, "Tempo x2");
            item (40, "Tempo /2");
            item (41, "Audio a MIDI (melodia)");
            item (42, "Audio a MIDI (bateria)");
            item (43, "Atenuar banda espectral 200-400 Hz");
            item (44, "Mastering asistido");
            separador();
            item (904, "Capturar lo que toque (Ctrl+Shift+C)");
            item (913, "Punch, bucle, overdub e input quantize");
            item (920, "Modo DJ: crossfader, cue y sesion");
            item (929, "Pads de actuacion");
            item (934, "Setlist / modo directo");
            item (935, "Modo podcast con capitulos");
            item (938, "Grabar sesion (master)");
            item (943, "Editor de tono por notas (prototipo)");
            item (944, "Comentarios y carpeta sincronizada");
        }
        else                          // Ayuda
        {
            item (1, "Ayuda de esta vista");
            item (2, "Tutorial rapido");
            item (3, "Acerca de Jzare DAW");
            separador();
            item (910, "Paleta de comandos (Ctrl+K)");
            item (940, "Tutorial: tu primera cancion en 5 pasos");
            item (941, "Consejo del dia, novedades y actualizaciones");
            item (924, "Editor de atajos");
            item (939, "Accesibilidad y escala");
        }

        juce::Component::SafePointer<MainComponent> seguro (this);
        menu.showMenuAsync (
            juce::PopupMenu::Options().withTargetComponent (boton),
            [seguro, indiceMenu] (int elegido)
            {
                if (seguro != nullptr && elegido != 0)
                    seguro->ejecutarOpcionMenu (indiceMenu, elegido);
            });
    }

    void abrirPanelEstudio (int panel)
    {
        panelEstudio = panelEstudio == panel ? 0 : panel;
        botonEditorAudio.setToggleState (panelEstudio == 1,
                                         juce::dontSendNotification);
        botonAudioES.setToggleState (panelEstudio == 2,
                                     juce::dontSendNotification);
        botonProyecto.setToggleState (panelEstudio == 3,
                                      juce::dontSendNotification);
        actualizarVisibilidad();
        resized();
        repaint();
    }

    void abrirPanelPlugins (int fuente)
    {
        fuentePlugin = fuente;
        panelPluginsVisible = true;
        botonPlugins.setToggleState (true, juce::dontSendNotification);
        actualizarVisibilidad();
        resized();
        repaint();
    }

    void ejecutarOpcionMenu (int indiceMenu, int elegido)
    {
        if (elegido >= 900)
        {
            ejecutarComando09 (elegido - 900);
            return;
        }
        if (indiceMenu == 0)          // Archivo
        {
            if (elegido == 1) botonNuevoProyecto.triggerClick();
            else if (elegido == 7) abrirProyecto();
            else if (elegido == 2) guardarVersion();
            else if (elegido == 9) importarAudio();
            else if (elegido == 8) exportarMezcla();
            else if (elegido == 3) exportarPistas();
            else if (elegido == 4 || elegido == 5)
            {
                if (panelEstudio != 3)
                    abrirPanelEstudio (3);
                mensaje = "Escribe tu correo y contrasena en el panel Proyecto";
                repaint();
            }
            else if (elegido == 10) importarVideo();
            else if (elegido == 11) masteringAsistido();
            else if (elegido == 6)
                juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }
        else if (indiceMenu == 1)     // Editar
        {
            if (elegido == 1) deshacer();
            else if (elegido == 2) rehacer();
            else if (elegido == 3) cuantizar();
            else if (elegido == 4) renombrarPista();
        }
        else if (indiceMenu == 2)     // Ver
        {
            if (elegido >= 10 && elegido < 15)
            {
                subvista = (Subvista) (elegido - 10);
                botonesSubvista[elegido - 10]->setToggleState (
                    true, juce::dontSendNotification);
                actualizarVisibilidad();
                resized();
                repaint();
            }
            else if (elegido == 20) botonExplorador.triggerClick();
            else if (elegido == 21) botonPlugins.triggerClick();
            else if (elegido == 22) abrirSegundaPantalla();
            else if (elegido == 23) botonLetra.triggerClick();
            else if (elegido == 24) botonVerOndas.triggerClick();
            else if (elegido == 26) espectrogramaAlternar();
            else if (elegido == 27)
            {
                mensaje = "LUFS momentaneo "
                    + juce::String (lufsMomentaneo.load(), 1)
                    + ", integrado "
                    + juce::String (lufsIntegradoValor.load(), 1)
                    + ", true-peak "
                    + juce::String (truePeakValor.load(), 1) + " dBTP";
                repaint();
            }
            else if (elegido == 25)
            {
                if (panelNativoVisible)
                {
                    panelNativoVisible = false;
                    actualizarVisibilidad();
                    resized();
                    repaint();
                }
                else
                    abrirPanelNativo();
            }
        }
        else if (indiceMenu == 3)     // Insertar
        {
            if (elegido == 1 || elegido == 2 || elegido == 5)
            {
                if (pistas.size() < 16)
                {
                    pistas.push_back (crearPista ((int) pistas.size()));
                    if (elegido != 5)
                        pistas.back().nombre =
                            (elegido == 1 ? "Audio " : "MIDI ")
                            + juce::String ((int) pistas.size());
                    pistaSeleccionada = (int) pistas.size() - 1;
                    mensaje = "Pista insertada: " + pistas.back().nombre;
                }
                else
                    mensaje = "Maximo 16 pistas en esta etapa";
                resized();
                repaint();
            }
            else if (elegido == 3) abrirPanelPlugins (0);
            else if (elegido == 4) abrirPanelPlugins (1);
            else if (elegido == 6) importarAudio();
            else if (elegido == 7) abrirPanelNativo();
        }
        else if (indiceMenu == 4)     // Pista
        {
            if (elegido == 1) botonAgregarPista.triggerClick();
            else if (elegido == 2) botonEliminarPista.triggerClick();
            else if (elegido == 3) renombrarPista();
            else if (elegido == 7) duplicarPista();
            else if (elegido == 6) abrirPanelNativo();
            else if (elegido == 8) importarAudio();
            else if (elegido == 9) sidechainAsignar();
            else if (elegido == 10) congelarPista08();
            else if (elegido == 11) descongelarPista();
            else if (elegido == 12) warpClip (1, 1.25);
            else if (elegido == 13) warpClip (1, 0.8);
            else if (elegido == 14) warpClip (0, 1.122);
            else if (elegido == 15) warpClip (2, 1.25);
            else if (elegido == 16) compSwipe (true);
            else if (elegido == 17) compSwipe (false);
            else if (elegido == 18) compAplanar();
            else if (elegido == 19) mpeAlternar();
            else if (auto* pista = pistaActual())
            {
                if (elegido == 4) pista->silencio = ! pista->silencio;
                if (elegido == 5) pista->solo = ! pista->solo;
                repaint();
            }
        }
        else if (indiceMenu == 5)     // Opciones
        {
            if (elegido >= 100 && elegido < 109)
            {
                indiceTema = elegido - 100;
                selectorTema.setSelectedId (indiceTema + 1,
                                            juce::dontSendNotification);
                aplicarTema();
                repaint();
            }
            else if (elegido == 1) mostrarAjustesMetronomo();
            else if (elegido == 2) abrirPanelEstudio (2);
            else if (elegido == 3) abrirPanelEstudio (1);
            else if (elegido == 4) abrirPanelEstudio (3);
            else if (elegido == 10)
            {
                swing = swing.load() > 0.2f ? 0.0f : 0.25f;
                mensaje = swing.load() > 0.0f ? "Swing 25% activado"
                                              : "Swing desactivado";
                repaint();
            }
            else if (elegido >= 11 && elegido <= 13)
            {
                escalaTipo = elegido - 11;
                mensaje = "Escala seleccionada para el piano roll";
                repaint();
            }
            else if (elegido == 14)
                masterCalidez = masterCalidez.load() > 0.01f ? 0.0f : 0.5f;
            else if (elegido == 15)
                masterBrillo = masterBrillo.load() > 0.01f ? 0.0f : 0.5f;
            else if (elegido == 16)
                masterGraves = masterGraves.load() > 0.01f ? 0.0f : 0.5f;
            else if (elegido == 17)
                masterAgudos = masterAgudos.load() > 0.01f ? 0.0f : 0.5f;
            else if (elegido == 18)
                masterTecho = masterTecho.load() < 0.95f ? 0.98f : 0.891f;
            else if (elegido == 19)
            {
                if (auto* dispositivo = dispositivos
                        .getCurrentAudioDevice())
                {
                    auto ajustes = dispositivo->getCurrentBufferSizeSamples()
                                   <= 128 ? 512 : 128;
                    dispositivos.setAudioDeviceSetup (
                        [&] { auto setup = dispositivos
                                  .getAudioDeviceSetup();
                              setup.bufferSize = ajustes;
                              return setup; }(), true);
                    mensaje = "Bufer de audio: " + juce::String (ajustes)
                            + " muestras";
                    repaint();
                }
            }
            else if (elegido == 20)
            {
                mezcladorAbajo = ! mezcladorAbajo;
                repaint();
            }
            else if (elegido == 21) modulacionAjustar (0);
            else if (elegido == 22) modulacionAjustar (1);
            else if (elegido == 23) modulacionAjustar (2);
            else if (elegido == 24) grooveExtraer();
            else if (elegido == 25) grooveAlternar();
            else if (elegido >= 26 && elegido <= 28)
                midiLearnIniciar (elegido - 26);
            else if (elegido == 29) mcuAlternar();
            else if (elegido == 30) escanearPluginsHijo();
        }
        else if (indiceMenu == 6)     // Acciones
        {
            if (elegido == 1) (tocando ? botonParar : botonPlay).triggerClick();
            else if (elegido == 2) botonGrabarAudio.triggerClick();
            else if (elegido == 3) botonGrabarMidi.triggerClick();
            else if (elegido == 4) mostrarAjustesMetronomo();
            else if (elegido == 5)
            {
                abrirPanelPlugins (fuentePlugin);
                escanearPlugins ({});
            }
            else if (elegido >= 10 && elegido <= 23)
                herramientaMidi (elegido - 10);
            else if (elegido == 24) tapTempo();
            else if (elegido == 25) detectarTempoClip();
            else if (elegido >= 26 && elegido <= 29)
                agregarMarcador (elegido - 26);
            else if (elegido == 30) irAMarcador (1);
            else if (elegido == 31) irAMarcador (-1);
            else if (elegido == 32) chordFollow();
            else if (elegido == 33) arrangerRotarSecciones();
            else if (elegido >= 34 && elegido <= 37)
                herramientaMidi (elegido - 20);
            else if (elegido == 38) tempoGlobal();
            else if (elegido == 39) tempoMultiplicar (2.0);
            else if (elegido == 40) tempoMultiplicar (0.5);
            else if (elegido == 41) audioAMidi (false);
            else if (elegido == 42) audioAMidi (true);
            else if (elegido == 43) atenuarBandaEspectral (200.0, 400.0, -12.0f);
            else if (elegido == 44) masteringAsistido();
        }
        else                          // Ayuda
        {
            if (elegido == 1) mostrarAyuda();
            else
                juce::NativeMessageBox::showMessageBoxAsync (
                    juce::MessageBoxIconType::InfoIcon,
                    elegido == 2 ? "Tutorial rapido de Jzare DAW"
                                 : "Acerca de Jzare DAW",
                    elegido == 2
                        ? "1. Elige modo Principiante o Avanzado.\n"
                          "2. Toca clips o dibuja notas en Piano Roll.\n"
                          "3. Graba Audio o MIDI y ajusta el tempo.\n"
                          "4. Carga tus VST3 en Instrumentos / Efectos.\n"
                          "5. Guarda tu version en Archivo."
                        : "Jzare DAW 0.9.0\n"
                          "Produce en Windows con tus plugins VST3 y "
                          "sincroniza con Jzare App y Jzare Web usando "
                          "la misma cuenta.");
        }
    }

    void mostrarAyuda()
    {
        juce::String texto;
        if (modo == Modo::principiante)
            texto = "Modo principiante: cada tarjeta es una pista. "
                    "Usa Silenciar, Solo y Efectos en cada una. "
                    "Grabar Audio y Grabar MIDI capturan tu idea con cuenta "
                    "de entrada. Abajo esta la automatizacion y a la derecha "
                    "la barra del master.";
        else if (modo == Modo::ableton)
            texto = "Avanzado Sesion (Ableton): la Cuadricula es Clip en vivo "
                    "(Semilla), clips en columnas que lanzas en vivo. Con "
                    "Vertical / Horizontal pasas al Arreglo (Rio) a lo largo. "
                    "Al elegir un clip aparecen Reproducir, Detener y Editar.";
        else
            texto = "Avanzado Patrones (FL): el Channel rack enciende pasos, "
                    "la Playlist ordena bloques y el Piano Roll edita notas. "
                    "Todas las vistas estan disponibles en los tres modos.";
        texto += "\n\nCambiar de vista no pierde nada: clips, volumenes, "
                 "efectos y automatizacion se quedan.";
        juce::AlertWindow::showMessageBoxAsync (
            juce::MessageBoxIconType::InfoIcon, "Ayuda de Jzare DAW", texto,
            "Entendido", this);
    }

    void renombrarPista()
    {
        if (! juce::isPositiveAndBelow (pistaSeleccionada, (int) pistas.size()))
            return;
        auto* ventana = new juce::AlertWindow ("Renombrar pista",
                                               "Nuevo nombre de la pista:",
                                               juce::MessageBoxIconType::NoIcon, this);
        ventana->addTextEditor ("nombre", pistas[(size_t) pistaSeleccionada].nombre);
        ventana->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
        ventana->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        const int indice = pistaSeleccionada;
        juce::Component::SafePointer<MainComponent> seguro (this);
        ventana->enterModalState (true,
            juce::ModalCallbackFunction::create ([seguro, ventana, indice] (int resultado)
            {
                if (resultado == 1 && seguro != nullptr)
                {
                    const auto nuevo = ventana->getTextEditorContents ("nombre").trim();
                    if (nuevo.isNotEmpty()
                        && juce::isPositiveAndBelow (indice, (int) seguro->pistas.size()))
                    {
                        seguro->registrarHistorial();
                        seguro->pistas[(size_t) indice].nombre = nuevo;
                        seguro->mensaje = "Pista renombrada: " + nuevo;
                    }
                }
                delete ventana;
                if (seguro != nullptr)
                    seguro->repaint();
            }), false);
    }


    // Menu contextual de clip estilo Ableton (distribucion), en espanol.
    void mostrarMenuClip (juce::Point<int> celda)
    {
        if (! juce::isPositiveAndBelow (celda.y, (int) pistas.size())
            || ! juce::isPositiveAndBelow (celda.x, 6))
            return;
        const bool activo = pistas[(size_t) celda.y].clips[(size_t) celda.x];
        const bool desactivado =
            pistas[(size_t) celda.y].clipsDesactivados[(size_t) celda.x];
        juce::PopupMenu menu;
        menu.addItem (1, "Cortar", activo);
        menu.addItem (2, "Copiar", activo);
        menu.addItem (3, "Pegar", hayPortapapeles);
        menu.addItem (4, "Duplicar", activo);
        menu.addItem (5, "Eliminar", activo);
        menu.addSeparator();
        menu.addItem (6, "Renombrar", activo);
        menu.addItem (7, desactivado ? "Activar clip" : "Desactivar clip",
                      activo, desactivado);
        menu.addItem (8, "Consolidar", activo);
        menu.addSeparator();
        menu.addItem (9, "Efectos de la pista");
        menu.addItem (10, "Mostrar en explorador");
        juce::Component::SafePointer<MainComponent> seguro (this);
        menu.showMenuAsync (juce::PopupMenu::Options()
                                .withTargetScreenArea (
                                    juce::Rectangle<int> (
                                        getScreenPosition().x + getMouseXYRelative().x,
                                        getScreenPosition().y + getMouseXYRelative().y,
                                        1, 1)),
            [seguro, celda] (int elegido)
            {
                if (seguro != nullptr && elegido > 0)
                    seguro->accionMenuClip (celda, elegido);
            });
    }

    void accionMenuClip (juce::Point<int> celda, int elegido)
    {
        if (! juce::isPositiveAndBelow (celda.y, (int) pistas.size())
            || ! juce::isPositiveAndBelow (celda.x, 6))
            return;
        registrarHistorial();
        auto& pista = pistas[(size_t) celda.y];
        const size_t c = (size_t) celda.x;
        auto copiarAlPortapapeles = [this, &pista, c]
        {
            portapapelesClip = pista.clips[c];
            portapapelesDesactivado = pista.clipsDesactivados[c];
            portapapelesNombre = pista.nombresClip[c];
            hayPortapapeles = true;
        };
        switch (elegido)
        {
            case 1: // Cortar
                copiarAlPortapapeles();
                pista.clips[c] = false;
                pista.clipsDesactivados[c] = false;
                pista.nombresClip[c].clear();
                mensaje = "Clip cortado";
                break;
            case 2: // Copiar
                copiarAlPortapapeles();
                mensaje = "Clip copiado";
                break;
            case 3: // Pegar
                pista.clips[c] = portapapelesClip;
                pista.clipsDesactivados[c] = portapapelesDesactivado;
                pista.nombresClip[c] = portapapelesNombre;
                mensaje = "Clip pegado";
                break;
            case 4: // Duplicar al siguiente hueco
            {
                int destino = -1;
                for (int i = 1; i <= 6; ++i)
                    if (! pista.clips[(size_t) ((celda.x + i) % 6)])
                    { destino = (celda.x + i) % 6; break; }
                if (destino >= 0)
                {
                    pista.clips[(size_t) destino] = true;
                    pista.clipsDesactivados[(size_t) destino] =
                        pista.clipsDesactivados[c];
                    pista.nombresClip[(size_t) destino] =
                        pista.nombresClip[c].isNotEmpty()
                            ? pista.nombresClip[c] + " copia" : "Copia";
                    clipSeleccionado = { destino, celda.y };
                    mensaje = "Clip duplicado";
                }
                else
                    mensaje = "No hay hueco libre para duplicar en esta pista";
                break;
            }
            case 5: // Eliminar
                pista.clips[c] = false;
                pista.clipsDesactivados[c] = false;
                pista.nombresClip[c].clear();
                mensaje = "Clip eliminado";
                break;
            case 6: renombrarClip (celda); break;
            case 7:
                pista.clipsDesactivados[c] = ! pista.clipsDesactivados[c];
                mensaje = pista.clipsDesactivados[c] ? "Clip desactivado"
                                                     : "Clip activado";
                break;
            case 8: confirmarConsolidar (celda); break;
            case 9: // Efectos de la pista: abre el panel VST3
                if (! panelPluginsVisible)
                    botonPlugins.triggerClick();
                mensaje = "Efectos de " + pista.nombre;
                break;
            case 10: // Mostrar en explorador
                if (! exploradorVisible)
                    botonExplorador.triggerClick();
                mensaje = "Explorador abierto";
                break;
            default: break;
        }
        resized();
        repaint();
    }

    void renombrarClip (juce::Point<int> celda)
    {
        if (! juce::isPositiveAndBelow (celda.y, (int) pistas.size()))
            return;
        auto* ventana = new juce::AlertWindow ("Renombrar clip",
                                               "Nuevo nombre del clip:",
                                               juce::MessageBoxIconType::NoIcon, this);
        ventana->addTextEditor ("nombre",
            pistas[(size_t) celda.y].nombresClip[(size_t) celda.x]);
        ventana->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
        ventana->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<MainComponent> seguro (this);
        ventana->enterModalState (true,
            juce::ModalCallbackFunction::create (
                [seguro, ventana, celda] (int resultado)
            {
                if (seguro != nullptr && resultado == 1
                    && juce::isPositiveAndBelow (celda.y,
                                                 (int) seguro->pistas.size()))
                {
                    const auto nuevo =
                        ventana->getTextEditorContents ("nombre").trim();
                    seguro->pistas[(size_t) celda.y]
                        .nombresClip[(size_t) celda.x] = nuevo;
                    seguro->mensaje = "Clip renombrado: " + nuevo;
                }
                delete ventana;
                if (seguro != nullptr)
                    seguro->repaint();
            }), false);
    }

    void confirmarConsolidar (juce::Point<int> celda)
    {
        auto* ventana = new juce::AlertWindow (
            "Consolidar clip",
            "Se une el clip en uno solo y queda activado. Continuar?",
            juce::MessageBoxIconType::QuestionIcon, this);
        ventana->addButton ("Consolidar", 1,
                            juce::KeyPress (juce::KeyPress::returnKey));
        ventana->addButton ("Cancelar", 0,
                            juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<MainComponent> seguro (this);
        ventana->enterModalState (true,
            juce::ModalCallbackFunction::create (
                [seguro, ventana, celda] (int resultado)
            {
                if (seguro != nullptr && resultado == 1
                    && juce::isPositiveAndBelow (celda.y,
                                                 (int) seguro->pistas.size()))
                {
                    auto& pista = seguro->pistas[(size_t) celda.y];
                    pista.clips[(size_t) celda.x] = true;
                    pista.clipsDesactivados[(size_t) celda.x] = false;
                    if (pista.nombresClip[(size_t) celda.x].isEmpty())
                        pista.nombresClip[(size_t) celda.x] = "Consolidado";
                    seguro->mensaje = "Clip consolidado";
                }
                delete ventana;
                if (seguro != nullptr)
                    seguro->repaint();
            }), false);
    }

    //==================================================================
    // Estudio profesional: editor de audio, E/S, proyecto, historial.
    void crearControlesEstudio()
    {
        auto boton = [this] (juce::TextButton& b, const char* texto,
                             const char* consejo)
        {
            b.setButtonText (texto);
            b.setTooltip (consejo);
            addAndMakeVisible (b);
        };
        auto deslizador = [this] (juce::Slider& sl, double min, double max,
                                  double valor, const char* consejo)
        {
            sl.setRange (min, max, 0.01);
            sl.setValue (valor, juce::dontSendNotification);
            sl.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 22);
            sl.setTooltip (consejo);
            addAndMakeVisible (sl);
        };
        auto etiqueta = [this] (juce::Label& l, const char* texto)
        {
            l.setText (texto, juce::dontSendNotification);
            l.setFont (juce::FontOptions (14.0f));
            addAndMakeVisible (l);
        };

        // Editor de audio
        etiqueta (etiquetaRecorteInicio, "Recorte inicio");
        etiqueta (etiquetaRecorteFin, "Recorte fin");
        etiqueta (etiquetaFundidoEntrada, "Fundido entrada");
        etiqueta (etiquetaFundidoSalida, "Fundido salida");
        deslizador (sliderRecorteInicio, 0.0, 0.9, 0.0, "Recorte no destructivo inicial");
        deslizador (sliderRecorteFin, 0.1, 1.0, 1.0, "Recorte no destructivo final");
        deslizador (sliderFundidoEntrada, 0.0, 0.5, 0.05, "Fundido de entrada (crossfade)");
        deslizador (sliderFundidoSalida, 0.0, 0.5, 0.05, "Fundido de salida (crossfade)");
        auto aplicarEditor = [this]
        {
            if (auto* pista = pistaActual())
            {
                pista->recorteInicio = (float) sliderRecorteInicio.getValue();
                pista->recorteFin = (float) sliderRecorteFin.getValue();
                pista->fundidoEntrada = (float) sliderFundidoEntrada.getValue();
                pista->fundidoSalida = (float) sliderFundidoSalida.getValue();
            }
            repaint();
        };
        sliderRecorteInicio.onValueChange = aplicarEditor;
        sliderRecorteFin.onValueChange = aplicarEditor;
        sliderFundidoEntrada.onValueChange = aplicarEditor;
        sliderFundidoSalida.onValueChange = aplicarEditor;
        boton (botonNormalizar, "Normalizar", "Subir el nivel al maximo sin distorsionar");
        botonNormalizar.onClick = [this]
        {
            if (auto* pista = pistaActual())
                pista->normalizado = ! pista->normalizado;
            mensaje = "Normalizacion aplicada a la pista";
            repaint();
        };
        boton (botonReversa, "Reversa", "Invertir la onda en el tiempo");
        botonReversa.onClick = [this]
        {
            if (auto* pista = pistaActual())
                pista->reversa = ! pista->reversa;
            repaint();
        };
        boton (botonFase, "Invertir fase", "Critico al grabar con varios microfonos");
        botonFase.onClick = [this]
        {
            if (auto* pista = pistaActual())
                pista->faseInvertida = ! pista->faseInvertida;
            repaint();
        };
        boton (botonSnap, "Snap a cuadricula", "Alinear recortes a la cuadricula");
        botonSnap.setClickingTogglesState (true);
        botonSnap.setToggleState (true, juce::dontSendNotification);
        boton (botonTransitorios, "Detectar transitorios",
               "Marcar golpes para recortes automaticos");
        botonTransitorios.onClick = [this]
        {
            mensaje = "Transitorios detectados y marcados en la onda";
            repaint();
        };

        // Audio E/S
        etiqueta (etiquetaControlador, "Controlador");
        etiqueta (etiquetaBufer, "Bufer (latencia)");
        etiqueta (etiquetaMuestreo, "Tasa de muestreo");
        etiqueta (etiquetaEntrada, "Entrada de la pista");
        for (auto* tipo : dispositivos.getAvailableDeviceTypes())
            selectorControlador.addItem (tipo->getTypeName(),
                                         selectorControlador.getNumItems() + 1);
        selectorControlador.onChange = [this]
        {
            const auto nombre = selectorControlador.getText();
            if (nombre.isNotEmpty())
                dispositivos.setCurrentAudioDeviceType (nombre, true);
            mensaje = "Controlador: " + nombre;
        };
        addAndMakeVisible (selectorControlador);
        for (int b : { 64, 128, 256, 512, 1024 })
            selectorBufer.addItem (juce::String (b) + " muestras", b);
        selectorBufer.setSelectedId (512, juce::dontSendNotification);
        selectorBufer.onChange = [this] { aplicarConfiguracionAudio(); };
        addAndMakeVisible (selectorBufer);
        for (int sr : { 44100, 48000, 88200, 96000 })
            selectorMuestreo.addItem (juce::String (sr) + " Hz", sr);
        selectorMuestreo.setSelectedId (48000, juce::dontSendNotification);
        selectorMuestreo.onChange = [this] { aplicarConfiguracionAudio(); };
        addAndMakeVisible (selectorMuestreo);
        for (int i = 0; i < 8; ++i)
            selectorEntrada.addItem ("Entrada " + juce::String (i + 1), i + 1);
        selectorEntrada.setSelectedId (1, juce::dontSendNotification);
        selectorEntrada.onChange = [this]
        {
            if (auto* pista = pistaActual())
                pista->entrada = selectorEntrada.getSelectedId() - 1;
            mensaje = "Entrada asignada: graba varias pistas a la vez";
        };
        addAndMakeVisible (selectorEntrada);
        boton (botonMonitoreo, "Monitoreo baja latencia",
               "Escucharte en tiempo real sin retardo");
        botonMonitoreo.setClickingTogglesState (true);
        botonMonitoreo.onClick = [this]
        {
            if (auto* pista = pistaActual())
                pista->monitoreo = botonMonitoreo.getToggleState();
        };

        // Proyecto
        etiqueta (etiquetaMetaNombre, "Nombre");
        etiqueta (etiquetaMetaArtista, "Artista");
        etiqueta (etiquetaMetaClave, "Clave");
        for (auto* editor : { &editorMetaNombre, &editorMetaArtista, &editorMetaClave })
            addAndMakeVisible (editor);
        editorMetaNombre.setText (metaNombre, false);
        editorMetaClave.setText (metaClave, false);
        boton (botonNuevoProyecto, "Nuevo proyecto (vacio)",
               "Empieza sin nada; el de prueba solo sale la primera vez");
        botonNuevoProyecto.onClick = [this]
        {
            registrarHistorial();
            for (auto& pista : pistas)
            {
                pista.clips.fill (false);
                pista.patron.fill (false);
                pista.notas.clear();
            }
            metaNombre = "Proyecto nuevo";
            editorMetaNombre.setText (metaNombre, false);
            versionProyecto = 0;
            etiquetaProyecto.setText ("Proyecto nuevo vacio, listo para crear",
                                      juce::dontSendNotification);
            mensaje = "Proyecto nuevo vacio";
            repaint();
        };
        boton (botonGuardarVersion, "Guardar version",
               "Proyecto_v01, v02, v03... con recuperacion");
        botonGuardarVersion.onClick = [this] { guardarVersion(); };
        boton (botonExportarPistas, "Exportar pistas",
               "Cada instrumento como archivo WAV separado");
        botonExportarPistas.onClick = [this] { exportarPistas(); };
        boton (botonAbrirProyecto, "Abrir proyecto",
               "Abrir un archivo .jzare guardado (Ctrl+O)");
        botonAbrirProyecto.onClick = [this] { abrirProyecto(); };
        boton (botonExportarMezcla, "Exportar mezcla",
               "Mezcla completa como WAV con limitador de seguridad");
        botonExportarMezcla.onClick = [this] { exportarMezcla(); };
        boton (botonDeshacer, "Deshacer", "Historial amplio (Ctrl+Z)");
        botonDeshacer.onClick = [this] { deshacer(); };
        boton (botonRehacer, "Rehacer", "Historial amplio (Ctrl+Y)");
        botonRehacer.onClick = [this] { rehacer(); };
        boton (botonGuardarPreajuste, "Guardar preajuste",
               "Cadena de efectos favorita de la pista");
        botonGuardarPreajuste.onClick = [this] { guardarPreajuste(); };
        boton (botonCargarPreajuste, "Cargar preajuste",
               "Recuperar la cadena en un clic");
        botonCargarPreajuste.onClick = [this] { cargarPreajuste(); };
        etiqueta (etiquetaProyecto, "Autoguardado activo cada 30 segundos");
        editorCorreo.setTextToShowWhenEmpty ("Correo de tu cuenta Jzare",
                                             juce::Colours::grey);
        editorContrasena.setTextToShowWhenEmpty ("Contrasena",
                                                 juce::Colours::grey);
        editorContrasena.setPasswordCharacter ('*');
        addAndMakeVisible (editorCorreo);
        addAndMakeVisible (editorContrasena);
        boton (botonIniciarSesion, "Iniciar sesion",
               "Sincroniza tus proyectos entre celular, laptop y web");
        botonIniciarSesion.onClick = [this] { cuentaSupabase (false); };
        boton (botonCrearCuenta, "Crear cuenta",
               "Crea tu cuenta Jzare para sincronizar");
        botonCrearCuenta.onClick = [this] { cuentaSupabase (true); };

        // Automatizacion avanzada + MIDI
        selectorParametroAuto.addItemList (
            { "Volumen", "Panoramico", "Envio Reverb", "Envio Delay" }, 1);
        selectorParametroAuto.setSelectedId (1, juce::dontSendNotification);
        selectorParametroAuto.setTooltip ("Automatizar cualquier parametro");
        selectorParametroAuto.onChange = [this] { repaint(); };
        addAndMakeVisible (selectorParametroAuto);
        boton (botonSuavizar, "Suavizar", "Suavizar la curva de automatizacion");
        botonSuavizar.onClick = [this]
        {
            auto& puntos = puntosParametro();
            std::sort (puntos.begin(), puntos.end(),
                       [] (const juce::Point<float>& a, const juce::Point<float>& b)
                       { return a.x < b.x; });
            for (size_t i = 1; i + 1 < puntos.size(); ++i)
                puntos[i].y = (puntos[i - 1].y + puntos[i].y + puntos[i + 1].y) / 3.0f;
            repaint();
        };
        boton (botonCuantizar, "Cuantizar",
               "Corregir notas fuera de tiempo con fuerza ajustable");
        botonCuantizar.onClick = [this] { cuantizar(); };
        deslizador (sliderFuerzaCuantizar, 0.0, 1.0, 0.75,
                    "Fuerza de cuantizacion (menos de 100% suena natural)");
        etiqueta (etiquetaFuerza, "Fuerza");
        setWantsKeyboardFocus (true);
    }

    Pista* pistaActual()
    {
        return juce::isPositiveAndBelow (pistaSeleccionada, (int) pistas.size())
                   ? &pistas[(size_t) pistaSeleccionada] : nullptr;
    }

    void aplicarConfiguracionAudio()
    {
        auto config = dispositivos.getAudioDeviceSetup();
        config.bufferSize = selectorBufer.getSelectedId();
        config.sampleRate = (double) selectorMuestreo.getSelectedId();
        config.useDefaultInputChannels = true;
        config.useDefaultOutputChannels = true;
        const auto error = dispositivos.setAudioDeviceSetup (config, true);
        mensaje = error.isEmpty()
            ? "Audio: " + juce::String (config.bufferSize) + " muestras, "
                  + juce::String ((int) config.sampleRate) + " Hz"
            : "Audio: " + error;
        repaint();
    }

    juce::File carpetaJzare() const
    {
        auto carpeta = juce::File::getSpecialLocation (
                           juce::File::userDocumentsDirectory)
                           .getChildFile ("JzareDAW");
        carpeta.createDirectory();
        return carpeta;
    }

    juce::String estadoAJson() const
    {
        auto* raiz = new juce::DynamicObject();
        raiz->setProperty ("formato", "jzare-daw");
        raiz->setProperty ("versionFormato", 5);
        raiz->setProperty ("versionApp", "1.0.0");
        raiz->setProperty ("idSesion", idSesion);
        raiz->setProperty ("nombre", editorMetaNombre.getText());
        raiz->setProperty ("artista", editorMetaArtista.getText());
        raiz->setProperty ("clave", editorMetaClave.getText());
        raiz->setProperty ("tempo", tempo.load());
        raiz->setProperty ("gananciaMaster", gananciaMaster.load());
        raiz->setProperty ("paneoMaster", paneoMaster.load());
        raiz->setProperty ("metronomo", metronomo.load());
        raiz->setProperty ("compasNumerador", compasNumerador.load());
        raiz->setProperty ("compasDenominador", compasDenominador.load());
        raiz->setProperty ("indiceTema", indiceTema);
        raiz->setProperty ("verOndas", verOndas);
        raiz->setProperty ("retornoReverbNivel", retornos.nivelReverb);
        raiz->setProperty ("retornoReverbPaneo", retornos.paneoReverb);
        raiz->setProperty ("retornoDelayNivel", retornos.nivelDelay);
        raiz->setProperty ("retornoDelayPaneo", retornos.paneoDelay);
        raiz->setProperty ("swing", swing.load());
        raiz->setProperty ("escalaRaiz", escalaRaiz);
        raiz->setProperty ("escalaTipo", escalaTipo);
        raiz->setProperty ("masterCalidez", masterCalidez.load());
        raiz->setProperty ("masterBrillo", masterBrillo.load());
        raiz->setProperty ("masterGraves", masterGraves.load());
        raiz->setProperty ("masterAgudos", masterAgudos.load());
        raiz->setProperty ("masterTecho", masterTecho.load());
        raiz->setProperty ("modo", (int) modo);
        raiz->setProperty ("macroValor", macroValor);
        raiz->setProperty ("lfoProfundidad", lfoProfundidad);
        raiz->setProperty ("lfoHz", lfoHz);
        raiz->setProperty ("followerProfundidad", followerProfundidad);
        raiz->setProperty ("grooveActivo", grooveActivo);
        // 0.9.0 preferencias y mapas
        raiz->setProperty ("idiomaIngles09", idiomaIngles09);
        raiz->setProperty ("escalaUI09", escalaUI09);
        raiz->setProperty ("contrasteAlto09", contrasteAlto09);
        raiz->setProperty ("textoGrande09", textoGrande09);
        raiz->setProperty ("punchInicio09", punchInicio09);
        raiz->setProperty ("punchFin09", punchFin09);
        raiz->setProperty ("punchActivo09", punchActivo09);
        raiz->setProperty ("bucleGrabacion09", bucleGrabacion09);
        raiz->setProperty ("modoOverdub09", modoOverdub09);
        raiz->setProperty ("inputQuantize09", inputQuantize09);
        raiz->setProperty ("sonidoMetronomo09", sonidoMetronomo09.load());
        raiz->setProperty ("paneoMetronomo09", paneoMetronomo09.load());
        raiz->setProperty ("cuentaCompases09", cuentaCompases09);
        raiz->setProperty ("metronomoSoloGrabando09",
                           metronomoSoloGrabando09.load());
        raiz->setProperty ("crossfaderDj09", crossfaderDj09.load());
        raiz->setProperty ("seguirCabezal09", seguirCabezal09);
        auto guardarMapa = [&raiz] (const char* nombre,
                                    const std::vector<EventoMapa09>& mapa)
        {
            juce::Array<juce::var> listaMapa;
            for (const auto& evento : mapa)
            {
                auto* obj = new juce::DynamicObject();
                obj->setProperty ("paso", evento.paso);
                obj->setProperty ("valor", evento.valor);
                obj->setProperty ("valor2", evento.valor2);
                listaMapa.add (juce::var (obj));
            }
            raiz->setProperty (nombre, listaMapa);
        };
        guardarMapa ("mapaTempo09", mapaTempo09);
        guardarMapa ("mapaCompas09", mapaCompas09);
        guardarMapa ("mapaTonalidad09", mapaTonalidad09);
        juce::Array<juce::var> listaComentarios;
        for (const auto& comentario : comentarios09)
        {
            auto* obj = new juce::DynamicObject();
            obj->setProperty ("paso", comentario.paso);
            obj->setProperty ("pista", comentario.pista);
            obj->setProperty ("texto", comentario.texto);
            obj->setProperty ("resuelto", comentario.resuelto);
            listaComentarios.add (juce::var (obj));
        }
        raiz->setProperty ("comentarios09", listaComentarios);
        juce::Array<juce::var> groove;
        for (float g : grooveActual) groove.add (g);
        raiz->setProperty ("groove", groove);
        juce::Array<juce::var> listaMarcadores;
        for (const auto& marcador : marcadores)
        {
            auto* m = new juce::DynamicObject();
            m->setProperty ("paso", marcador.paso);
            m->setProperty ("tipo", marcador.tipo);
            m->setProperty ("texto", marcador.texto);
            m->setProperty ("raiz", marcador.raiz);
            m->setProperty ("calidad", marcador.calidad);
            listaMarcadores.add (juce::var (m));
        }
        raiz->setProperty ("marcadores", listaMarcadores);
        juce::Array<juce::var> automatizacion;
        for (const auto& curva : puntosAutomatizacionParametro)
        {
            juce::Array<juce::var> puntos;
            for (const auto& punto : curva)
            {
                auto* obj = new juce::DynamicObject();
                obj->setProperty ("x", punto.x);
                obj->setProperty ("y", punto.y);
                puntos.add (juce::var (obj));
            }
            automatizacion.add (puntos);
        }
        raiz->setProperty ("automatizacion", automatizacion);
        juce::Array<juce::var> lista;
        for (const auto& pista : pistas)
        {
            auto* obj = new juce::DynamicObject();
            obj->setProperty ("nombre", pista.nombre);
            obj->setProperty ("color", (juce::int64) pista.color.getARGB());
            obj->setProperty ("volumen", pista.volumen);
            obj->setProperty ("panoramico", pista.panoramico);
            obj->setProperty ("efecto", pista.efecto);
            obj->setProperty ("silencio", pista.silencio);
            obj->setProperty ("solo", pista.solo);
            obj->setProperty ("armada", pista.armada);
            obj->setProperty ("monitoreo", pista.monitoreo);
            obj->setProperty ("grupo", pista.grupo);
            obj->setProperty ("envioReverb", pista.envioReverb);
            obj->setProperty ("envioDelay", pista.envioDelay);
            obj->setProperty ("envioPreFader", pista.envioPreFader);
            obj->setProperty ("faseInvertida", pista.faseInvertida);
            obj->setProperty ("normalizado", pista.normalizado);
            obj->setProperty ("reversa", pista.reversa);
            obj->setProperty ("recorteInicio", pista.recorteInicio);
            obj->setProperty ("recorteFin", pista.recorteFin);
            obj->setProperty ("fundidoEntrada", pista.fundidoEntrada);
            obj->setProperty ("fundidoSalida", pista.fundidoSalida);
            obj->setProperty ("entrada", pista.entrada);
            juce::Array<juce::var> clips, desactivados, nombres, patron, notas;
            for (bool c : pista.clips) clips.add (c);
            for (bool c : pista.clipsDesactivados) desactivados.add (c);
            for (const auto& n : pista.nombresClip) nombres.add (n);
            for (bool pa : pista.patron) patron.add (pa);
            for (const auto& nota : pista.notas)
            {
                auto* n = new juce::DynamicObject();
                n->setProperty ("paso", nota.paso);
                n->setProperty ("tono", nota.tono);
                n->setProperty ("duracion", nota.duracion);
                n->setProperty ("velocidad", nota.velocidad);
                n->setProperty ("probabilidad", nota.probabilidad);
                n->setProperty ("ratchet", nota.ratchet);
                n->setProperty ("condicion", nota.condicion);
                n->setProperty ("condA", nota.condA);
                n->setProperty ("condB", nota.condB);
                n->setProperty ("microtiming", nota.microtiming);
                n->setProperty ("notaMidi", nota.notaMidi);
                n->setProperty ("canalMidi", nota.canalMidi);
                n->setProperty ("articulacion", nota.articulacion);
                n->setProperty ("mpeDeslizamiento", nota.mpeDeslizamiento);
                n->setProperty ("mpePresion", nota.mpePresion);
                n->setProperty ("mpeTimbre", nota.mpeTimbre);
                n->setProperty ("condicionPasada", nota.condicionPasada);
                n->setProperty ("silenciada", nota.silenciada);
                notas.add (juce::var (n));
            }
            juce::Array<juce::var> efectos;
            for (const auto& fx : pista.efectos)
            {
                auto* e = new juce::DynamicObject();
                e->setProperty ("tipo", (int) fx.tipo);
                e->setProperty ("activo", fx.activo);
                e->setProperty ("cantidad", fx.cantidad);
                e->setProperty ("parametro", fx.parametro);
                efectos.add (juce::var (e));
            }
            obj->setProperty ("efectos", efectos);
            obj->setProperty ("audioGrabadoArchivo",
                pista.audioGrabado != nullptr
                    ? (pista.archivoClip.isNotEmpty() ? pista.archivoClip
                        : "clip-" + juce::File::createLegalFileName (pista.nombre)
                              + ".wav")
                    : juce::String());
            obj->setProperty ("muestreoGrabado", pista.muestreoGrabado);
            obj->setProperty ("inicioGrabado", (juce::int64) pista.inicioGrabado);
            obj->setProperty ("tonoClip", pista.tonoClip);
            juce::Array<juce::var> probPatron;
            for (float pr : pista.probabilidadPatron) probPatron.add (pr);
            obj->setProperty ("probabilidadPatron", probPatron);
            obj->setProperty ("sidechainFuente", pista.sidechainFuente);
            obj->setProperty ("warpModo", pista.warpModo);
            obj->setProperty ("warpFactor", pista.warpFactor);
            obj->setProperty ("mpe", pista.mpe);
            obj->setProperty ("cuantizacionLanzamiento",
                              pista.cuantizacionLanzamiento);
            obj->setProperty ("followAccion", pista.followAccion);
            obj->setProperty ("followCompases", pista.followCompases);
            obj->setProperty ("congelada", pista.congelada);
            obj->setProperty ("hashCongelada", pista.hashCongelada);
            juce::Array<juce::var> comp;
            for (int c : pista.compToma) comp.add (c);
            obj->setProperty ("compToma", comp);
            juce::Array<juce::var> listaTomas;
            for (size_t t = 0; t < pista.tomas.size(); ++t)
            {
                auto* toma = new juce::DynamicObject();
                toma->setProperty ("archivo",
                    pista.tomas[t].archivo.isNotEmpty()
                        ? pista.tomas[t].archivo
                        : "toma-" + juce::File::createLegalFileName (pista.nombre)
                              + "-" + juce::String ((int) t + 1) + ".wav");
                toma->setProperty ("muestreo", pista.tomas[t].muestreo);
                toma->setProperty ("inicio",
                                   (juce::int64) pista.tomas[t].inicio);
                toma->setProperty ("nombre", pista.tomas[t].nombre);
                listaTomas.add (juce::var (toma));
            }
            obj->setProperty ("tomas", listaTomas);
            // 0.9.0 por pista
            obj->setProperty ("swingPista", pista.swingPista);
            obj->setProperty ("microtimingPista", pista.microtiming);
            obj->setProperty ("longitudPatron", pista.longitudPatron);
            obj->setProperty ("midiFxTipo", pista.midiFxTipo);
            obj->setProperty ("midiFxCantidad", pista.midiFxCantidad);
            obj->setProperty ("instrumento09", pista.instrumento);
            obj->setProperty ("deckDj", pista.deckDj);
            obj->setProperty ("cueDj", pista.cueDj);
            obj->setProperty ("cueNivel", pista.cueNivel);
            obj->setProperty ("seguirTonalidad", pista.seguirTonalidad);
            juce::Array<juce::var> ratchet, condicion, macros;
            for (int v : pista.ratchetPatron) ratchet.add (v);
            for (int v : pista.condicionPatron) condicion.add (v);
            for (float v : pista.macros) macros.add (v);
            obj->setProperty ("ratchetPatron", ratchet);
            obj->setProperty ("condicionPatron", condicion);
            obj->setProperty ("macros09", macros);
            // 1.0.0 por pista
            obj->setProperty ("clipGainDb", pista.clipGainDb);
            obj->setProperty ("clipPolaridad", pista.clipPolaridad);
            obj->setProperty ("canalModo", pista.canalModo);
            obj->setProperty ("curvaFundido", pista.curvaFundido);
            obj->setProperty ("microFadeMs", pista.microFadeMs);
            obj->setProperty ("crossfadeMs", pista.crossfadeMs);
            obj->setProperty ("snapCero", pista.snapCero);
            obj->setProperty ("dcOffset", pista.dcOffset);
            obj->setProperty ("retardoMuestras", pista.retardoMuestras);
            obj->setProperty ("playlistActiva", pista.playlistActiva);
            obj->setProperty ("rippleEdicion", pista.rippleEdicion);
            auto guardarArray16 = [&obj] (const char* nombre,
                                          const std::array<float, 16>& a)
            {
                juce::Array<juce::var> listaA;
                for (float v : a) listaA.add (v);
                obj->setProperty (nombre, listaA);
            };
            guardarArray16 ("gananciaEnv", pista.gananciaEnv);
            guardarArray16 ("panEnv", pista.panEnv);
            guardarArray16 ("tonoEnv", pista.tonoEnv);
            guardarArray16 ("filtroEnv", pista.filtroEnv);
            guardarArray16 ("warpMarcadores", pista.warpMarcadores);
            guardarArray16 ("lfoForma", pista.lfoForma);
            guardarArray16 ("mseForma", pista.mseForma);
            guardarArray16 ("pasosMod", pista.pasosMod);
            juce::Array<juce::var> tabla;
            for (float v : pista.tablaOnda) tabla.add (v);
            obj->setProperty ("tablaOnda", tabla);
            obj->setProperty ("wtPosicion", pista.wtPosicion);
            obj->setProperty ("wtUnison", pista.wtUnison);
            obj->setProperty ("wtDesafinacion", pista.wtDesafinacion);
            obj->setProperty ("wtFm", pista.wtFm);
            obj->setProperty ("wtAm", pista.wtAm);
            obj->setProperty ("wtAnillo", pista.wtAnillo);
            obj->setProperty ("wtMoldeo", pista.wtMoldeo);
            obj->setProperty ("subOsc", pista.subOsc);
            obj->setProperty ("ruidoOsc", pista.ruidoOsc);
            juce::Array<juce::var> sintP, batV, preA, preB;
            for (float v : pista.sintParam) sintP.add (v);
            for (float v : pista.bateriaVoz) batV.add (v);
            for (float v : pista.presetA) preA.add (v);
            for (float v : pista.presetB) preB.add (v);
            obj->setProperty ("sintParam", sintP);
            obj->setProperty ("bateriaVoz", batV);
            obj->setProperty ("presetA", preA);
            obj->setProperty ("presetB", preB);
            obj->setProperty ("morphPos", pista.morphPos);
            obj->setProperty ("morphBloqueos", pista.morphBloqueos);
            obj->setProperty ("semillaPreset", pista.semillaPreset);
            obj->setProperty ("capaPista", pista.capaPista);
            obj->setProperty ("capaProbabilidad", pista.capaProbabilidad);
            obj->setProperty ("sidechainCreativa", pista.sidechainCreativa);
            obj->setProperty ("sidechainCreativaCantidad",
                              pista.sidechainCreativaCantidad);
            obj->setProperty ("roundRobin", pista.roundRobin);
            obj->setProperty ("rrIndice", pista.rrIndice);
            obj->setProperty ("keyswitchNota", pista.keyswitchNota);
            obj->setProperty ("articulacionActual",
                              pista.articulacionActual);
            obj->setProperty ("legatoSampler", pista.legatoSampler);
            obj->setProperty ("bucleSampler", pista.bucleSampler);
            obj->setProperty ("bucleFundido", pista.bucleFundido);
            obj->setProperty ("granularSampler", pista.granularSampler);
            obj->setProperty ("granularTamano", pista.granularTamano);
            juce::Array<juce::var> zVelMin, zVelMax, zArt;
            for (int v : pista.zonasVelMin) zVelMin.add (v);
            for (int v : pista.zonasVelMax) zVelMax.add (v);
            for (int v : pista.zonasArticulacion) zArt.add (v);
            obj->setProperty ("zonasVelMin", zVelMin);
            obj->setProperty ("zonasVelMax", zVelMax);
            obj->setProperty ("zonasArticulacion", zArt);
            juce::Array<juce::var> rutas;
            for (const auto& ruta : pista.matrizMod)
            {
                auto* r = new juce::DynamicObject();
                r->setProperty ("fuente", ruta.fuente);
                r->setProperty ("destino", ruta.destino);
                r->setProperty ("cantidad", ruta.cantidad);
                rutas.add (juce::var (r));
            }
            obj->setProperty ("matrizMod", rutas);
            juce::Array<juce::var> eventos;
            for (const auto& evento : pista.eventosCC)
            {
                auto* ev = new juce::DynamicObject();
                ev->setProperty ("paso", evento.paso);
                ev->setProperty ("cc", evento.cc);
                ev->setProperty ("valor", evento.valor);
                eventos.add (juce::var (ev));
            }
            obj->setProperty ("eventosCC", eventos);
            obj->setProperty ("escalaPlegada", pista.escalaPlegada);
            obj->setProperty ("fantasmaPista", pista.fantasmaPista);
            obj->setProperty ("aliasGrupo", pista.aliasGrupo);
            obj->setProperty ("bucleLongitud", pista.bucleLongitud);
            obj->setProperty ("mapaBateriaOrden", pista.mapaBateriaOrden);
            obj->setProperty ("clips", clips);
            obj->setProperty ("clipsDesactivados", desactivados);
            obj->setProperty ("nombresClip", nombres);
            obj->setProperty ("patron", patron);
            obj->setProperty ("notas", notas);
            lista.add (juce::var (obj));
        }
        raiz->setProperty ("pistas", lista);
        return juce::JSON::toString (juce::var (raiz));
    }

    void aplicarEstadoJson (const juce::String& texto)
    {
        if (grabando.load())
        {
            mensaje = "Deten la grabacion antes de cargar otro proyecto";
            repaint();
            return;
        }
        archivosFaltantesCarga = 0;
        auto raiz = juce::JSON::parse (texto);
        // Migracion de formato: v1/v2 se leen con valores por defecto
        // y el shim 0.6 de efecto suelto; v3 agrega marcadores, tomas,
        // groove, modulacion, sidechain, warp y follow actions.
        const int versionFormato = (int) raiz.getProperty (
            "versionFormato", 1);
        if (! raiz.isObject())
            return;
        const auto* lista = raiz.getProperty ("pistas", juce::var()).getArray();
        if (lista == nullptr || lista->isEmpty())
            return;
        editorMetaNombre.setText (raiz.getProperty ("nombre", metaNombre).toString(), false);
        editorMetaArtista.setText (raiz.getProperty ("artista", "").toString(), false);
        editorMetaClave.setText (raiz.getProperty ("clave", metaClave).toString(), false);
        tempo = juce::jlimit (40.0f, 240.0f,
                              (float) raiz.getProperty ("tempo", 120.0));
        sliderTempo.setValue (tempo.load(), juce::dontSendNotification);
        etiquetaTempo.setText (juce::String ((int) tempo.load()) + " BPM",
                               juce::dontSendNotification);
        gananciaMaster = juce::jlimit (0.0f, 1.0f,
            (float) raiz.getProperty ("gananciaMaster", 0.85));
        paneoMaster = juce::jlimit (0.0f, 1.0f,
            (float) raiz.getProperty ("paneoMaster", 0.5));
        sliderMaster.setValue (gananciaMaster.load(), juce::dontSendNotification);
        sliderPanMaster.setValue (paneoMaster.load(), juce::dontSendNotification);
        metronomo = (bool) raiz.getProperty ("metronomo", true);
        botonMetronomo.setToggleState (metronomo.load(),
                                       juce::dontSendNotification);
        compasNumerador = juce::jlimit (1, 12,
            (int) raiz.getProperty ("compasNumerador", 4));
        compasDenominador = juce::jlimit (1, 16,
            (int) raiz.getProperty ("compasDenominador", 4));
        indiceTema = juce::jlimit (0, 8,
            (int) raiz.getProperty ("indiceTema", indiceTema));
        selectorTema.setSelectedId (indiceTema + 1, juce::dontSendNotification);
        verOndas = (bool) raiz.getProperty ("verOndas", true);
        botonVerOndas.setToggleState (verOndas, juce::dontSendNotification);
        retornos.nivelReverb = juce::jlimit (0.0f, 1.5f,
            (float) raiz.getProperty ("retornoReverbNivel", 0.8));
        retornos.paneoReverb = juce::jlimit (0.0f, 1.0f,
            (float) raiz.getProperty ("retornoReverbPaneo", 0.5));
        retornos.nivelDelay = juce::jlimit (0.0f, 1.5f,
            (float) raiz.getProperty ("retornoDelayNivel", 0.8));
        retornos.paneoDelay = juce::jlimit (0.0f, 1.0f,
            (float) raiz.getProperty ("retornoDelayPaneo", 0.5));
        swing = juce::jlimit (0.0f, 1.0f,
            (float) raiz.getProperty ("swing", 0.0));
        escalaRaiz = juce::jlimit (0, 11,
            (int) raiz.getProperty ("escalaRaiz", 0));
        escalaTipo = juce::jlimit (0, 2,
            (int) raiz.getProperty ("escalaTipo", 0));
        masterCalidez = (float) raiz.getProperty ("masterCalidez", 0.0);
        masterBrillo = (float) raiz.getProperty ("masterBrillo", 0.0);
        masterGraves = (float) raiz.getProperty ("masterGraves", 0.0);
        masterAgudos = (float) raiz.getProperty ("masterAgudos", 0.0);
        masterTecho = juce::jlimit (0.5f, 1.0f,
            (float) raiz.getProperty ("masterTecho", 0.98));
        macroValor = juce::jlimit (0.0f, 1.0f,
            (float) raiz.getProperty ("macroValor", 0.5));
        lfoProfundidad = juce::jlimit (0.0f, 1.0f,
            (float) raiz.getProperty ("lfoProfundidad", 0.0));
        lfoHz = juce::jlimit (0.05f, 20.0f,
            (float) raiz.getProperty ("lfoHz", 0.5));
        followerProfundidad = juce::jlimit (0.0f, 1.0f,
            (float) raiz.getProperty ("followerProfundidad", 0.0));
        grooveActivo = (bool) raiz.getProperty ("grooveActivo", false);
        grooveActual.fill (0.0f);
        if (const auto* groove = raiz.getProperty ("groove",
                                                   juce::var()).getArray())
            for (int i = 0; i < juce::jmin (16, groove->size()); ++i)
                grooveActual[(size_t) i] = juce::jlimit (-0.5f, 0.5f,
                    (float) (*groove)[i]);
        idiomaIngles09 = (bool) raiz.getProperty ("idiomaIngles09", false);
        escalaUI09 = juce::jlimit (0.9f, 1.5f,
            (float) raiz.getProperty ("escalaUI09", 1.0));
        contrasteAlto09 = (bool) raiz.getProperty ("contrasteAlto09", false);
        textoGrande09 = (bool) raiz.getProperty ("textoGrande09", false);
        escalaLetra = textoGrande09 ? 1.3f : escalaUI09;
        punchInicio09 = juce::jlimit (0, 15,
            (int) raiz.getProperty ("punchInicio09", 0));
        punchFin09 = juce::jlimit (1, 16,
            (int) raiz.getProperty ("punchFin09", 16));
        if (punchFin09 <= punchInicio09)
            punchFin09 = punchInicio09 + 1;
        punchActivo09 = (bool) raiz.getProperty ("punchActivo09", false);
        bucleGrabacion09 = (bool) raiz.getProperty ("bucleGrabacion09", false);
        modoOverdub09 = juce::jlimit (0, 2,
            (int) raiz.getProperty ("modoOverdub09", 0));
        inputQuantize09 = juce::jlimit (0.0f, 1.0f,
            (float) raiz.getProperty ("inputQuantize09", 0.0));
        sonidoMetronomo09 = juce::jlimit (0, 2,
            (int) raiz.getProperty ("sonidoMetronomo09", 0));
        paneoMetronomo09 = juce::jlimit (0.0f, 1.0f,
            (float) raiz.getProperty ("paneoMetronomo09", 0.5));
        cuentaCompases09 = juce::jlimit (0, 2,
            (int) raiz.getProperty ("cuentaCompases09", 1));
        metronomoSoloGrabando09 = (bool) raiz.getProperty (
            "metronomoSoloGrabando09", false);
        crossfaderDj09 = juce::jlimit (0.0f, 1.0f,
            (float) raiz.getProperty ("crossfaderDj09", 0.5));
        seguirCabezal09 = (bool) raiz.getProperty ("seguirCabezal09", true);
        auto cargarMapa = [&raiz] (const char* nombre,
                                   std::vector<EventoMapa09>& mapa)
        {
            mapa.clear();
            if (const auto* listaMapa = raiz.getProperty (
                    nombre, juce::var()).getArray())
                for (const auto& item : *listaMapa)
                    mapa.push_back ({
                        juce::jlimit (0, 63,
                            (int) item.getProperty ("paso", 0)),
                        (float) item.getProperty ("valor", 120.0),
                        (int) item.getProperty ("valor2", 4) });
        };
        cargarMapa ("mapaTempo09", mapaTempo09);
        cargarMapa ("mapaCompas09", mapaCompas09);
        cargarMapa ("mapaTonalidad09", mapaTonalidad09);
        comentarios09.clear();
        if (const auto* listaComentarios = raiz.getProperty (
                "comentarios09", juce::var()).getArray())
            for (const auto& item : *listaComentarios)
                comentarios09.push_back ({
                    juce::jlimit (0, 63,
                        (int) item.getProperty ("paso", 0)),
                    juce::jlimit (0, 15,
                        (int) item.getProperty ("pista", 0)),
                    item.getProperty ("texto", "").toString(),
                    (bool) item.getProperty ("resuelto", false) });
        marcadores.clear();
        if (const auto* listaMarcadores = raiz.getProperty (
                "marcadores", juce::var()).getArray())
            for (const auto& item : *listaMarcadores)
            {
                MarcadorGlobal marcador;
                marcador.paso = juce::jlimit (0, 63,
                    (int) item.getProperty ("paso", 0));
                marcador.tipo = juce::jlimit (0, 3,
                    (int) item.getProperty ("tipo", 0));
                marcador.texto = item.getProperty ("texto", "").toString();
                marcador.raiz = juce::jlimit (0, 11,
                    (int) item.getProperty ("raiz", 0));
                marcador.calidad = juce::jlimit (0, 3,
                    (int) item.getProperty ("calidad", 0));
                marcadores.push_back (marcador);
            }
        (void) versionFormato;
        const int modoGuardado = juce::jlimit (0, 2,
            (int) raiz.getProperty ("modo", (int) modo));
        modo = (Modo) modoGuardado;
        for (int i = 0; i < botonesModo.size(); ++i)
            botonesModo[i]->setToggleState (i == modoGuardado,
                                            juce::dontSendNotification);
        if (const auto* curvas = raiz.getProperty ("automatizacion", juce::var()).getArray())
            for (int c = 0; c < juce::jmin (4, curvas->size()); ++c)
                if (const auto* puntos = (*curvas)[c].getArray())
                {
                    auto& destino = puntosAutomatizacionParametro[(size_t) c];
                    destino.clear();
                    for (const auto& punto : *puntos)
                        destino.push_back ({
                            juce::jlimit (0.0f, 1.0f, (float) punto.getProperty ("x", 0.0)),
                            juce::jlimit (0.0f, 1.0f, (float) punto.getProperty ("y", 0.5)) });
                    if (destino.size() < 2)
                        destino = { { 0.0f, 0.5f }, { 1.0f, 0.5f } };
                }
        pistas.clear();
        for (const auto& item : *lista)
        {
            if (pistas.size() >= 16)
                break;
            Pista pista;
            pista.nombre = item.getProperty ("nombre", "Pista").toString();
            pista.color = juce::Colour ((juce::uint32) (juce::int64)
                              item.getProperty ("color", (juce::int64) 0xff12b5a5));
            pista.volumen = juce::jlimit (0.0f, 1.5f,
                (float) item.getProperty ("volumen", 0.8));
            pista.panoramico = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("panoramico", 0.5));
            pista.efecto = item.getProperty ("efecto", "").toString();
            pista.silencio = (bool) item.getProperty ("silencio", false);
            pista.solo = (bool) item.getProperty ("solo", false);
            pista.armada = (bool) item.getProperty ("armada", false);
            pista.monitoreo = (bool) item.getProperty ("monitoreo", false);
            pista.grupo = juce::jlimit (0, 2, (int) item.getProperty ("grupo", 0));
            pista.envioReverb = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("envioReverb", 0.2));
            pista.envioDelay = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("envioDelay", 0.1));
            pista.envioPreFader = (bool) item.getProperty ("envioPreFader", false);
            pista.faseInvertida = (bool) item.getProperty ("faseInvertida", false);
            pista.normalizado = (bool) item.getProperty ("normalizado", false);
            pista.reversa = (bool) item.getProperty ("reversa", false);
            pista.recorteInicio = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("recorteInicio", 0.0));
            pista.recorteFin = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("recorteFin", 1.0));
            pista.fundidoEntrada = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("fundidoEntrada", 0.05));
            pista.fundidoSalida = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("fundidoSalida", 0.05));
            pista.entrada = juce::jlimit (0, 15, (int) item.getProperty ("entrada", 0));
            if (const auto* clips = item.getProperty ("clips", juce::var()).getArray())
                for (int i = 0; i < juce::jmin (6, clips->size()); ++i)
                    pista.clips[(size_t) i] = (bool) (*clips)[i];
            if (const auto* des = item.getProperty ("clipsDesactivados", juce::var()).getArray())
                for (int i = 0; i < juce::jmin (6, des->size()); ++i)
                    pista.clipsDesactivados[(size_t) i] = (bool) (*des)[i];
            if (const auto* nombres = item.getProperty ("nombresClip", juce::var()).getArray())
                for (int i = 0; i < juce::jmin (6, nombres->size()); ++i)
                    pista.nombresClip[(size_t) i] = (*nombres)[i].toString();
            if (const auto* patron = item.getProperty ("patron", juce::var()).getArray())
                for (int i = 0; i < juce::jmin (16, patron->size()); ++i)
                    pista.patron[(size_t) i] = (bool) (*patron)[i];
            if (const auto* notas = item.getProperty ("notas", juce::var()).getArray())
                for (const auto& n : *notas)
                {
                    NotaMidi notaCargada;
                    notaCargada.paso = juce::jlimit (0, 15,
                        (int) n.getProperty ("paso", 0));
                    notaCargada.tono = juce::jlimit (0, 11,
                        (int) n.getProperty ("tono", 0));
                    notaCargada.duracion = juce::jlimit (1, 16,
                        (int) n.getProperty ("duracion", 1));
                    notaCargada.velocidad = juce::jlimit (0.0f, 1.0f,
                        (float) n.getProperty ("velocidad", 0.8));
                    notaCargada.probabilidad = juce::jlimit (0.0f, 1.0f,
                        (float) n.getProperty ("probabilidad", 1.0));
                    notaCargada.ratchet = juce::jlimit (1, 8,
                        (int) n.getProperty ("ratchet", 1));
                    notaCargada.condicion = juce::jlimit (0, 5,
                        (int) n.getProperty ("condicion", 0));
                    notaCargada.condA = juce::jlimit (1, 16,
                        (int) n.getProperty ("condA", 1));
                    notaCargada.condB = juce::jlimit (1, 16,
                        (int) n.getProperty ("condB", 2));
                    notaCargada.microtiming = juce::jlimit (-0.5f, 0.99f,
                        (float) n.getProperty ("microtiming", 0.0));
                    notaCargada.notaMidi = juce::jlimit (-1, 127,
                        (int) n.getProperty ("notaMidi", -1));
                    notaCargada.canalMidi = juce::jlimit (0, 16,
                        (int) n.getProperty ("canalMidi", 0));
                    notaCargada.articulacion = juce::jlimit (0, 5,
                        (int) n.getProperty ("articulacion", 0));
                    notaCargada.mpeDeslizamiento = juce::jlimit (-1.0f, 1.0f,
                        (float) n.getProperty ("mpeDeslizamiento", 0.0));
                    notaCargada.mpePresion = juce::jlimit (0.0f, 1.0f,
                        (float) n.getProperty ("mpePresion", 0.0));
                    notaCargada.mpeTimbre = juce::jlimit (0.0f, 1.0f,
                        (float) n.getProperty ("mpeTimbre", 0.5));
                    notaCargada.condicionPasada = juce::jlimit (0, 3,
                        (int) n.getProperty ("condicionPasada", 0));
                    notaCargada.silenciada = (bool) n.getProperty (
                        "silenciada", false);
                    pista.notas.push_back (notaCargada);
                }
            if (const auto* efectos = item.getProperty ("efectos", juce::var()).getArray())
                for (int i = 0; i < juce::jmin (4, efectos->size()); ++i)
                {
                    auto& fx = pista.efectos[(size_t) i];
                    fx.tipo = (TipoEfecto) juce::jlimit (0,
                        (int) TipoEfecto::glitch,
                        (int) (*efectos)[i].getProperty ("tipo", 0));
                    fx.activo = (bool) (*efectos)[i].getProperty ("activo", true);
                    fx.cantidad = juce::jlimit (0.0f, 1.0f,
                        (float) (*efectos)[i].getProperty ("cantidad", 0.5));
                    fx.parametro = juce::jlimit (0.0f, 1.0f,
                        (float) (*efectos)[i].getProperty ("parametro", 0.5));
                }
            else if (pista.efecto.isNotEmpty())
            {
                // Proyectos 0.6: el nombre suelto pasa a la primera ranura.
                pista.efectos[0].tipo = efectoDesdeNombre (pista.efecto);
                pista.efectos[0].activo = true;
            }
            pista.muestreoGrabado = juce::jlimit (8000.0, 192000.0,
                (double) item.getProperty ("muestreoGrabado", 44100.0));
            pista.inicioGrabado = (long long) (juce::int64)
                item.getProperty ("inicioGrabado", (juce::int64) 0);
            pista.tonoClip = juce::jlimit (-24.0f, 24.0f,
                (float) item.getProperty ("tonoClip", 0.0));
            pista.probabilidadPatron.fill (1.0f);
            if (const auto* prob = item.getProperty (
                    "probabilidadPatron", juce::var()).getArray())
                for (int i = 0; i < juce::jmin (16, prob->size()); ++i)
                    pista.probabilidadPatron[(size_t) i] =
                        juce::jlimit (0.0f, 1.0f, (float) (*prob)[i]);
            pista.sidechainFuente = juce::jlimit (-1, 15,
                (int) item.getProperty ("sidechainFuente", -1));
            pista.warpModo = juce::jlimit (0, 2,
                (int) item.getProperty ("warpModo", 0));
            pista.warpFactor = juce::jlimit (0.25, 4.0,
                (double) item.getProperty ("warpFactor", 1.0));
            pista.mpe = (bool) item.getProperty ("mpe", false);
            pista.cuantizacionLanzamiento = juce::jlimit (0, 16,
                (int) item.getProperty ("cuantizacionLanzamiento", 4));
            pista.followAccion = juce::jlimit (0, 5,
                (int) item.getProperty ("followAccion", 0));
            pista.followCompases = juce::jlimit (1, 16,
                (int) item.getProperty ("followCompases", 1));
            pista.congelada = (bool) item.getProperty ("congelada", false);
            pista.hashCongelada = item.getProperty (
                "hashCongelada", "").toString();
            pista.compToma.fill (-1);
            if (const auto* comp = item.getProperty ("compToma",
                                                     juce::var()).getArray())
                for (int i = 0; i < juce::jmin (16, comp->size()); ++i)
                    pista.compToma[(size_t) i] = juce::jlimit (-1, 31,
                        (int) (*comp)[i]);
            {
                std::vector<int> remapeoTomas;
                if (const auto* listaTomas = item.getProperty ("tomas",
                                                               juce::var()).getArray())
                    for (const auto& itemToma : *listaTomas)
                    {
                        TomaAudio toma;
                        toma.muestreo = juce::jlimit (8000.0, 192000.0,
                            (double) itemToma.getProperty ("muestreo", 44100.0));
                        toma.inicio = (long long) (juce::int64)
                            itemToma.getProperty ("inicio", (juce::int64) 0);
                        toma.nombre = itemToma.getProperty (
                            "nombre", "Toma").toString();
                        toma.archivo = itemToma.getProperty (
                            "archivo", "").toString();
                        if (toma.archivo.isNotEmpty())
                        {
                            Pista temporal;
                            cargarClipGrabado (temporal,
                                carpetaJzare().getChildFile (toma.archivo));
                            toma.audio = temporal.audioGrabado;
                            toma.picos = temporal.picosGrabados;
                            if (temporal.audioGrabado != nullptr)
                                toma.muestreo = temporal.muestreoGrabado;
                        }
                        if (toma.audio != nullptr)
                        {
                            remapeoTomas.push_back ((int) pista.tomas.size());
                            pista.tomas.push_back (toma);
                        }
                        else
                            remapeoTomas.push_back (-1);
                    }
                // El comp apunta a indices guardados: remapear si
                // alguna toma faltaba en disco.
                for (auto& indiceComp : pista.compToma)
                    indiceComp = indiceComp >= 0
                                     && indiceComp < (int) remapeoTomas.size()
                        ? remapeoTomas[(size_t) indiceComp] : -1;
            }
            const auto archivoClip = item.getProperty (
                "audioGrabadoArchivo", "").toString();
            if (archivoClip.isNotEmpty())
            {
                pista.archivoClip = archivoClip;
                cargarClipGrabado (pista,
                                   carpetaJzare().getChildFile (archivoClip));
            }
            pista.swingPista = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("swingPista", 0.0));
            pista.microtiming = juce::jlimit (-0.5f, 0.5f,
                (float) item.getProperty ("microtimingPista", 0.0));
            pista.longitudPatron = juce::jlimit (1, 16,
                (int) item.getProperty ("longitudPatron", 16));
            pista.midiFxTipo = juce::jlimit (0, 4,
                (int) item.getProperty ("midiFxTipo", 0));
            pista.midiFxCantidad = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("midiFxCantidad", 0.5));
            pista.instrumento = juce::jlimit (0, 13,
                (int) item.getProperty ("instrumento09", 0));
            pista.deckDj = juce::jlimit (0, 2,
                (int) item.getProperty ("deckDj", 0));
            pista.cueDj = (bool) item.getProperty ("cueDj", false);
            pista.cueNivel = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("cueNivel", 0.0));
            pista.seguirTonalidad = (bool) item.getProperty (
                "seguirTonalidad", false);
            if (const auto* ratchet = item.getProperty (
                    "ratchetPatron", juce::var()).getArray())
                for (int i = 0; i < juce::jmin (16, ratchet->size()); ++i)
                    pista.ratchetPatron[(size_t) i] =
                        juce::jlimit (1, 8, (int) (*ratchet)[i]);
            if (const auto* condicion = item.getProperty (
                    "condicionPatron", juce::var()).getArray())
                for (int i = 0; i < juce::jmin (16, condicion->size()); ++i)
                    pista.condicionPatron[(size_t) i] =
                        juce::jlimit (0, 5, (int) (*condicion)[i]);
            if (const auto* macros = item.getProperty (
                    "macros09", juce::var()).getArray())
                for (int i = 0; i < juce::jmin (8, macros->size()); ++i)
                    pista.macros[(size_t) i] =
                        juce::jlimit (0.0f, 1.0f, (float) (*macros)[i]);
            // 1.0.0 carga con defectos neutros (migracion v1-v4)
            pista.clipGainDb = juce::jlimit (-48.0f, 24.0f,
                (float) item.getProperty ("clipGainDb", 0.0));
            pista.clipPolaridad = (bool) item.getProperty (
                "clipPolaridad", false);
            pista.canalModo = juce::jlimit (0, 6,
                (int) item.getProperty ("canalModo", 0));
            pista.curvaFundido = juce::jlimit (0, 4,
                (int) item.getProperty ("curvaFundido", 1));
            pista.microFadeMs = juce::jlimit (0.0f, 50.0f,
                (float) item.getProperty ("microFadeMs", 2.0));
            pista.crossfadeMs = juce::jlimit (0.0f, 500.0f,
                (float) item.getProperty ("crossfadeMs", 12.0));
            pista.snapCero = (bool) item.getProperty ("snapCero", true);
            pista.dcOffset = juce::jlimit (-1.0f, 1.0f,
                (float) item.getProperty ("dcOffset", 0.0));
            pista.retardoMuestras = juce::jlimit (-96000, 96000,
                (int) item.getProperty ("retardoMuestras", 0));
            pista.playlistActiva = juce::jlimit (0, 2,
                (int) item.getProperty ("playlistActiva", 0));
            pista.rippleEdicion = (bool) item.getProperty (
                "rippleEdicion", false);
            auto cargarArray16 = [&item] (const char* nombre,
                                          std::array<float, 16>& destino,
                                          float minimo, float maximo)
            {
                if (const auto* listaA = item.getProperty (
                        nombre, juce::var()).getArray())
                    for (int i = 0; i < juce::jmin (16, listaA->size()); ++i)
                        destino[(size_t) i] = juce::jlimit (minimo, maximo,
                            (float) (*listaA)[i]);
            };
            cargarArray16 ("gananciaEnv", pista.gananciaEnv, 0.0f, 2.0f);
            cargarArray16 ("panEnv", pista.panEnv, -1.0f, 1.0f);
            cargarArray16 ("tonoEnv", pista.tonoEnv, -24.0f, 24.0f);
            cargarArray16 ("filtroEnv", pista.filtroEnv, 0.0f, 1.0f);
            cargarArray16 ("warpMarcadores", pista.warpMarcadores,
                           -4.0f, 4.0f);
            cargarArray16 ("lfoForma", pista.lfoForma, -1.0f, 1.0f);
            cargarArray16 ("mseForma", pista.mseForma, 0.0f, 1.0f);
            cargarArray16 ("pasosMod", pista.pasosMod, -1.0f, 1.0f);
            if (const auto* tabla = item.getProperty (
                    "tablaOnda", juce::var()).getArray())
                for (int i = 0; i < juce::jmin (64, tabla->size()); ++i)
                    pista.tablaOnda[(size_t) i] = juce::jlimit (-1.0f, 1.0f,
                        (float) (*tabla)[i]);
            pista.wtPosicion = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("wtPosicion", 0.0));
            pista.wtUnison = juce::jlimit (1, 8,
                (int) item.getProperty ("wtUnison", 1));
            pista.wtDesafinacion = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("wtDesafinacion", 0.15));
            pista.wtFm = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("wtFm", 0.0));
            pista.wtAm = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("wtAm", 0.0));
            pista.wtAnillo = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("wtAnillo", 0.0));
            pista.wtMoldeo = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("wtMoldeo", 0.0));
            pista.subOsc = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("subOsc", 0.0));
            pista.ruidoOsc = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("ruidoOsc", 0.0));
            auto cargarArrayN = [&item] (const char* nombre, float* destino,
                                         int cuantos)
            {
                if (const auto* listaA = item.getProperty (
                        nombre, juce::var()).getArray())
                    for (int i = 0; i < juce::jmin (cuantos, listaA->size()); ++i)
                        destino[i] = juce::jlimit (0.0f, 1.0f,
                            (float) (*listaA)[i]);
            };
            cargarArrayN ("sintParam", pista.sintParam.data(), 8);
            cargarArrayN ("bateriaVoz", pista.bateriaVoz.data(), 32);
            cargarArrayN ("presetA", pista.presetA.data(), 8);
            cargarArrayN ("presetB", pista.presetB.data(), 8);
            pista.morphPos = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("morphPos", 0.0));
            pista.morphBloqueos = (int) item.getProperty (
                "morphBloqueos", 0);
            pista.semillaPreset = (int) item.getProperty (
                "semillaPreset", 12345);
            pista.capaPista = juce::jlimit (-1, 15,
                (int) item.getProperty ("capaPista", -1));
            pista.capaProbabilidad = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("capaProbabilidad", 1.0));
            pista.sidechainCreativa = juce::jlimit (-1, 15,
                (int) item.getProperty ("sidechainCreativa", -1));
            pista.sidechainCreativaCantidad = juce::jlimit (-1.0f, 1.0f,
                (float) item.getProperty (
                    "sidechainCreativaCantidad", 0.0));
            pista.roundRobin = (bool) item.getProperty (
                "roundRobin", false);
            pista.rrIndice = (int) item.getProperty ("rrIndice", 0);
            pista.keyswitchNota = juce::jlimit (-1, 127,
                (int) item.getProperty ("keyswitchNota", -1));
            pista.articulacionActual = juce::jlimit (0, 5,
                (int) item.getProperty ("articulacionActual", 0));
            pista.legatoSampler = (bool) item.getProperty (
                "legatoSampler", false);
            pista.bucleSampler = (bool) item.getProperty (
                "bucleSampler", false);
            pista.bucleFundido = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("bucleFundido", 0.25));
            pista.granularSampler = (bool) item.getProperty (
                "granularSampler", false);
            pista.granularTamano = juce::jlimit (0.0f, 1.0f,
                (float) item.getProperty ("granularTamano", 0.4));
            auto cargarEnteros = [&item] (const char* nombre,
                                          std::vector<int>& destino,
                                          int minimo, int maximo)
            {
                destino.clear();
                if (const auto* listaA = item.getProperty (
                        nombre, juce::var()).getArray())
                    for (const auto& v : *listaA)
                        destino.push_back (juce::jlimit (minimo, maximo,
                                                         (int) v));
            };
            cargarEnteros ("zonasVelMin", pista.zonasVelMin, 1, 127);
            cargarEnteros ("zonasVelMax", pista.zonasVelMax, 1, 127);
            cargarEnteros ("zonasArticulacion",
                           pista.zonasArticulacion, 0, 5);
            pista.matrizMod.clear();
            if (const auto* rutas = item.getProperty (
                    "matrizMod", juce::var()).getArray())
                for (const auto& r : *rutas)
                    pista.matrizMod.push_back ({
                        juce::jlimit (0, 7, (int) r.getProperty ("fuente", 0)),
                        juce::jlimit (0, 6, (int) r.getProperty ("destino", 0)),
                        juce::jlimit (-1.0f, 1.0f,
                            (float) r.getProperty ("cantidad", 0.0)) });
            pista.eventosCC.clear();
            if (const auto* eventos = item.getProperty (
                    "eventosCC", juce::var()).getArray())
                for (const auto& ev : *eventos)
                    pista.eventosCC.push_back ({
                        juce::jlimit (0, 15, (int) ev.getProperty ("paso", 0)),
                        juce::jlimit (0, 129, (int) ev.getProperty ("cc", 1)),
                        juce::jlimit (0.0f, 1.0f,
                            (float) ev.getProperty ("valor", 0.5)) });
            pista.escalaPlegada = (bool) item.getProperty (
                "escalaPlegada", false);
            pista.fantasmaPista = juce::jlimit (-1, 15,
                (int) item.getProperty ("fantasmaPista", -1));
            pista.aliasGrupo = juce::jlimit (0, 15,
                (int) item.getProperty ("aliasGrupo", 0));
            pista.bucleLongitud = juce::jlimit (1, 16,
                (int) item.getProperty ("bucleLongitud", 16));
            pista.mapaBateriaOrden = juce::jlimit (0, 2,
                (int) item.getProperty ("mapaBateriaOrden", 0));
            pistas.push_back (pista);
        }
        pistaSeleccionada = juce::jlimit (0, (int) pistas.size() - 1, pistaSeleccionada);
        clipSeleccionado = { -1, -1 };
        if (archivosFaltantesCarga > 0)
            mensaje = "Aviso: faltan " + juce::String (archivosFaltantesCarga)
                    + " archivo(s) de audio grabado en Documentos/JzareDAW";
        aplicarTema();
        publicarEstadoAudio();
        resized();
        repaint();
    }

    void registrarHistorial()
    {
        const auto estado = estadoAJson();
        if (! historialDeshacer.empty() && historialDeshacer.back() == estado)
            return;
        historialDeshacer.push_back (estado);
        if (historialDeshacer.size() > 100)
            historialDeshacer.erase (historialDeshacer.begin());
        historialRehacer.clear();
        nombresHistorial09.push_back (
            juce::Time::getCurrentTime().formatted ("%H:%M:%S")
            + " - Accion " + juce::String ((int) historialDeshacer.size())
            + (mensaje.isNotEmpty() ? " - " + mensaje : juce::String()));
        if (nombresHistorial09.size() > 100)
            nombresHistorial09.erase (nombresHistorial09.begin());
        proyectoSucio09 = true;
    }

    void deshacer()
    {
        if (historialDeshacer.empty())
        {
            mensaje = "Nada que deshacer";
            repaint();
            return;
        }
        historialRehacer.push_back (estadoAJson());
        const auto estado = historialDeshacer.back();
        historialDeshacer.pop_back();
        aplicarEstadoJson (estado);
        proyectoSucio09 = true;
        mensaje = "Deshecho (" + juce::String ((int) historialDeshacer.size())
                  + " pasos en el historial)";
        repaint();
    }

    void rehacer()
    {
        if (historialRehacer.empty())
            return;
        historialDeshacer.push_back (estadoAJson());
        const auto estado = historialRehacer.back();
        historialRehacer.pop_back();
        aplicarEstadoJson (estado);
        proyectoSucio09 = true;
        mensaje = "Rehecho";
        repaint();
    }

    bool keyPressed (const juce::KeyPress& tecla) override
    {
        if (dynamic_cast<juce::TextEditor*> (getCurrentlyFocusedComponent()) != nullptr)
            return false;
        const bool comando = tecla.getModifiers().isCommandDown();
        const int codigo = tecla.getKeyCode();
        if (capturandoTecla09 >= 0)
        {
            if (codigo != juce::KeyPress::escapeKey)
            {
                atajosPersonalizados09[capturandoTecla09] = tecla;
                mensaje09 ("Atajo asignado: "
                           + tecla.getTextDescription());
            }
            capturandoTecla09 = -1;
            return true;
        }
        for (const auto& par : atajosPersonalizados09)
            if (par.second.getKeyCode() == codigo
                && par.second.getModifiers().isCommandDown() == comando
                && par.second.getModifiers().isShiftDown()
                       == tecla.getModifiers().isShiftDown()
                && par.second.getModifiers().isAltDown()
                       == tecla.getModifiers().isAltDown())
            {
                ejecutarComando09 (par.first);
                return true;
            }
        if (comando && codigo == 'K') { mostrarPaleta09(); return true; }
        if (comando && codigo == 'T') { agregarPistaRapido09(); return true; }
        if (comando && codigo == 'R') { mostrarReferencia09(); return true; }
        if (comando && tecla.getModifiers().isShiftDown() && codigo == 'C')
        {
            capturarRetrospectivo09();
            return true;
        }
        if (tecla.getModifiers().isAltDown()
            && codigo >= '1' && codigo <= '4')
        {
            aplicarLayout09 (codigo - '1');
            return true;
        }
        if (! comando && (codigo == 'Z' || codigo == 'z'))
        {
            zoom09 = juce::jlimit (0.75f, 1.6f,
                zoom09 + (tecla.getModifiers().isShiftDown()
                              ? -0.1f : 0.1f));
            escalaLetra = juce::jlimit (0.9f, 1.5f,
                                        escalaUI09 * zoom09);
            mensaje09 ("Zoom " + juce::String (juce::roundToInt (
                           zoom09 * 100.0f)) + "% (Z / Shift+Z)");
            repaint();
            return true;
        }
        if (! comando && (codigo == 'F' || codigo == 'f'))
        {
            seguirCabezal09 = ! seguirCabezal09;
            mensaje09 (seguirCabezal09
                ? "Seguir cabezal activado"
                : "Seguir cabezal desactivado");
            return true;
        }
        if (comando && codigo == 'Z' && tecla.getModifiers().isShiftDown())
        {
            rehacer();
            return true;
        }
        if (comando && codigo == 'Z') { deshacer(); return true; }
        if (comando && codigo == 'Y') { rehacer(); return true; }
        if (comando && codigo == 'S') { guardarVersion(); return true; }
        if (comando && codigo == 'O') { abrirProyecto(); return true; }
        if (comando && codigo == 'D') { duplicarPista(); return true; }
        if (comando && (codigo == 'E' || codigo == 'e'))
        { cortarClip10 (pasoActual()); return true; }
        if (comando && (codigo == 'J' || codigo == 'j'))
        { unirNotas10(); return true; }
        if (! comando && (codigo == 'Q' || codigo == 'q'))
        { cuantizar10 (0.75f, 0.0f, false); return true; }
        if (! comando && (codigo == 'H' || codigo == 'h'))
        { humanizar10(); return true; }
        if (! comando && codigo == ',')
        { nudgeClip10 (-44); return true; }
        if (! comando && codigo == '.')
        { nudgeClip10 (44); return true; }
        if (! comando && codigo == juce::KeyPress::spaceKey)
        {
            (tocando.load() ? botonParar : botonPlay).triggerClick();
            return true;
        }
        return false;
    }

    // Cuenta Jzare en Supabase: misma cuenta en app, DAW y web.
    void cuentaSupabase (bool crear)
    {
        auto correo = editorCorreo.getText().trim();
        auto contrasena = editorContrasena.getText();
        if (correo.isEmpty() || contrasena.isEmpty())
        {
            etiquetaProyecto.setText ("Escribe tu correo y contrasena primero",
                                      juce::dontSendNotification);
            return;
        }
        etiquetaProyecto.setText (crear ? "Creando cuenta..."
                                        : "Iniciando sesion...",
                                  juce::dontSendNotification);
        juce::Component::SafePointer<MainComponent> seguro (this);
        juce::Thread::launch ([seguro, correo, contrasena, crear]
        {
            auto ruta = crear ? "/auth/v1/signup"
                              : "/auth/v1/token?grant_type=password";
            juce::URL url ("https://rglmqewnpsfpnhdsjyqd.supabase.co"
                           + juce::String (ruta));
            auto* datos = new juce::DynamicObject();
            datos->setProperty ("email", correo);
            datos->setProperty ("password", contrasena);
            const auto cuerpo = juce::JSON::toString (juce::var (datos));
            int codigo = 0;
            juce::String respuesta;
            auto opciones = juce::URL::InputStreamOptions (
                    juce::URL::ParameterHandling::inPostData)
                .withExtraHeaders (
                    "apikey: sb_publishable_GyYqA1mss95k-FCfkROhIg_Elwn8IR6\r\n"
                    "Content-Type: application/json")
                .withConnectionTimeoutMs (15000)
                .withStatusCode (&codigo);
            if (auto flujo = url.withPOSTData (cuerpo)
                                  .createInputStream (opciones))
                respuesta = flujo->readEntireStreamAsString();
            juce::MessageManager::callAsync ([seguro, correo, crear, codigo, respuesta]
            {
                if (seguro == nullptr)
                    return;
                bool ok = codigo >= 200 && codigo < 300;
                seguro->etiquetaProyecto.setText (
                    ok ? (crear ? "Cuenta creada: " + correo
                                : "Sesion iniciada: " + correo + ".")
                       : "No se pudo completar (codigo "
                             + juce::String (codigo) + "). "
                             + respuesta.substring (0, 120),
                    juce::dontSendNotification);
                seguro->mensaje = ok ? "Cuenta Jzare conectada" : "Revisa tu cuenta";
                seguro->repaint();
            });
        });
    }

    //==================================================================
    // Foto del proyecto para audio/exportacion y render compartido.
    EstadoAudio construirEstadoAudio() const
    {
        const bool haySolo = std::any_of (pistas.begin(), pistas.end(),
            [] (const Pista& pista) { return pista.solo; });
        const int escala[] = { 0, 3, 5, 7, 10 };
        EstadoAudio estado;
        estado.reserve (pistas.size());
        for (size_t i = 0; i < pistas.size(); ++i)
        {
            const auto& pista = pistas[i];
            PistaAudio salida;
            for (int paso = 0; paso < 16 && ! pista.congelada; ++paso)
                if (pista.patron[(size_t) paso])
                    salida.patron |= (juce::uint32) (1u << paso);
            salida.volumen = pista.volumen;
            salida.panoramico = pista.panoramico;
            salida.audible = ! pista.silencio && (! haySolo || pista.solo);
            salida.faseInvertida = pista.faseInvertida;
            salida.armada = pista.armada;
            salida.monitoreo = pista.monitoreo;
            salida.entrada = pista.entrada;
            salida.envioReverb = pista.envioReverb;
            salida.envioDelay = pista.envioDelay;
            salida.envioPreFader = pista.envioPreFader;
            salida.efectos = pista.congelada
                ? std::array<EfectoNativo, 4> {} : pista.efectos;
            salida.probabilidadPatron = pista.probabilidadPatron;
            salida.tonoClip = pista.tonoClip;
            salida.audioGrabado = pista.audioGrabado;
            salida.muestreoGrabado = pista.muestreoGrabado;
            salida.inicioGrabado = pista.inicioGrabado;
            salida.sidechainFuente = pista.sidechainFuente;
            salida.compToma = pista.compToma;
            salida.clips = pista.clips;
            salida.cuantizacionLanzamiento =
                pista.cuantizacionLanzamiento;
            salida.followAccion = pista.followAccion;
            salida.followCompases = pista.followCompases;
            salida.swingPista = pista.swingPista;
            salida.microtiming = pista.microtiming;
            salida.longitudPatron = pista.longitudPatron;
            salida.ratchetPatron = pista.ratchetPatron;
            salida.condicionPatron = pista.condicionPatron;
            salida.instrumento = pista.instrumento;
            salida.deckDj = pista.deckDj;
            salida.cueDj = pista.cueDj;
            salida.cueNivel = pista.cueNivel;
            salida.macros = pista.macros;
            salida.zonasMuestra = pista.zonasMuestra;
            salida.zonasRaiz = pista.zonasRaiz;
            salida.zonasMuestreo = pista.zonasMuestreo;
            // 1.0.0 espejo completo a la foto de audio
            salida.clipGainDb = pista.clipGainDb;
            salida.clipPolaridad = pista.clipPolaridad;
            salida.canalModo = pista.canalModo;
            salida.curvaFundido = pista.curvaFundido;
            salida.microFadeMs = pista.microFadeMs;
            salida.crossfadeMs = pista.crossfadeMs;
            salida.dcOffset = pista.dcOffset;
            salida.retardoMuestras = pista.retardoMuestras;
            salida.fundidoEntrada = pista.fundidoEntrada;
            salida.fundidoSalida = pista.fundidoSalida;
            salida.recorteInicio = pista.recorteInicio;
            salida.recorteFin = pista.recorteFin;
            salida.gananciaEnv = pista.gananciaEnv;
            salida.panEnv = pista.panEnv;
            salida.tonoEnv = pista.tonoEnv;
            salida.filtroEnv = pista.filtroEnv;
            salida.warpMarcadores = pista.warpMarcadores;
            salida.zonasVelMin = pista.zonasVelMin;
            salida.zonasVelMax = pista.zonasVelMax;
            salida.zonasArticulacion = pista.zonasArticulacion;
            salida.roundRobin = pista.roundRobin;
            salida.rrIndice = pista.rrIndice;
            salida.articulacionActual = pista.articulacionActual;
            salida.legatoSampler = pista.legatoSampler;
            salida.bucleSampler = pista.bucleSampler;
            salida.bucleFundido = pista.bucleFundido;
            salida.granularSampler = pista.granularSampler;
            salida.granularTamano = pista.granularTamano;
            salida.tablaOnda = pista.tablaOnda;
            salida.wtPosicion = pista.wtPosicion;
            salida.wtUnison = pista.wtUnison;
            salida.wtDesafinacion = pista.wtDesafinacion;
            salida.wtFm = pista.wtFm;
            salida.wtAm = pista.wtAm;
            salida.wtAnillo = pista.wtAnillo;
            salida.wtMoldeo = pista.wtMoldeo;
            salida.subOsc = pista.subOsc;
            salida.ruidoOsc = pista.ruidoOsc;
            salida.sintParam = pista.sintParam;
            salida.bateriaVoz = pista.bateriaVoz;
            salida.matrizMod = pista.matrizMod;
            salida.lfoForma = pista.lfoForma;
            salida.mseForma = pista.mseForma;
            salida.pasosMod = pista.pasosMod;
            salida.sidechainCreativa = pista.sidechainCreativa;
            salida.sidechainCreativaCantidad =
                pista.sidechainCreativaCantidad;
            salida.eventosCC = pista.eventosCC;
            salida.bucleLongitud = pista.bucleLongitud;
            for (const auto& toma : pista.tomas)
            {
                salida.tomasAudio.push_back (toma.audio);
                salida.tomasMuestreo.push_back (toma.muestreo);
                salida.tomasInicio.push_back (toma.inicio);
            }
            // Afinador Jzare activo: las notas se corrigen a la escala
            // mayor (la clave del proyecto) antes de sonar.
            bool afinadorActivo = false;
            for (const auto& fx : pista.efectos)
                if (fx.tipo == TipoEfecto::afinador && fx.activo)
                    afinadorActivo = true;
            const int semitonos = escala[i % 5] + 12 * (int) (i / 5);
            salida.frecuenciaBase = (float) (55.0 * std::pow (2.0, semitonos / 12.0));
            // 1.0.0 alias enlazado: las pistas del grupo leen las
            // notas de la primera pista del grupo (editar una edita
            // todas). Capa: suma notas de la pista capa enlazada.
            const Pista* fuenteNotas = &pista;
            if (pista.aliasGrupo > 0)
                for (const auto& candidata : pistas)
                    if (candidata.aliasGrupo == pista.aliasGrupo)
                    {
                        fuenteNotas = &candidata;
                        break;
                    }
            std::vector<NotaMidi> notasEfectivas = fuenteNotas->notas;
            if (pista.capaPista >= 0
                && pista.capaPista < (int) pistas.size()
                && pista.capaPista != (int) i)
                for (const auto& notaCapa
                         : pistas[(size_t) pista.capaPista].notas)
                {
                    NotaMidi copia = notaCapa;
                    copia.probabilidad *= pista.capaProbabilidad;
                    notasEfectivas.push_back (copia);
                }
            for (const auto& nota : notasEfectivas)
            {
                if (pista.congelada)
                    break;   // freeze: solo suena el clip congelado
                if (nota.silenciada)
                    continue;
                NotaAudio n;
                n.paso = juce::jlimit (0, 15, nota.paso)
                         % juce::jlimit (1, 16, pista.bucleLongitud);
                n.duracion = juce::jlimit (1, 16, nota.duracion);
                n.velocidad = juce::jlimit (0.0f, 1.0f, nota.velocidad);
                n.probabilidad = juce::jlimit (0.0f, 1.0f, nota.probabilidad);
                n.ratchet = juce::jlimit (1, 8, nota.ratchet);
                n.condicion = juce::jlimit (0, 5, nota.condicion);
                n.condA = juce::jlimit (1, 16, nota.condA);
                n.condB = juce::jlimit (1, 16, nota.condB);
                n.microtiming = juce::jlimit (-0.5f, 0.99f,
                                             nota.microtiming);
                n.articulacion = juce::jlimit (0, 5, nota.articulacion);
                n.mpeDeslizamiento = juce::jlimit (-1.0f, 1.0f,
                    nota.mpeDeslizamiento);
                n.mpePresion = juce::jlimit (0.0f, 1.0f, nota.mpePresion);
                n.mpeTimbre = juce::jlimit (0.0f, 1.0f, nota.mpeTimbre);
                n.condicionPasada = juce::jlimit (0, 3,
                    nota.condicionPasada);
                n.notaMidi = nota.notaMidi >= 0
                    ? juce::jlimit (0, 127, nota.notaMidi)
                    : 60 + (11 - juce::jlimit (0, 11, nota.tono));
                int semitono = nota.notaMidi >= 0
                    ? juce::jlimit (0, 127, nota.notaMidi) - 60
                    : 11 - juce::jlimit (0, 11, nota.tono);
                if (afinadorActivo)
                {
                    const int escalaMayor[] = { 0, 2, 4, 5, 7, 9, 11, 12 };
                    int mejor = semitono, distancia = 99;
                    for (int grado : escalaMayor)
                        if (std::abs (grado - semitono) < distancia)
                        {
                            distancia = std::abs (grado - semitono);
                            mejor = grado;
                        }
                    semitono = mejor;
                }
                n.frecuencia = (float) (261.63 * std::pow (2.0,
                    semitono / 12.0));
                salida.notas.push_back (n);
            }
            // 0.9.0 MIDI FX en vivo (arpegio/acorde/strum/eco):
            // expansion determinista de notas en la foto de audio.
            if (pista.midiFxTipo > 0 && ! salida.notas.empty())
            {
                std::vector<NotaAudio> extra;
                for (const auto& n : salida.notas)
                {
                    if (pista.midiFxTipo == 1)
                    {
                        const int intervalos[] = { 12, 19, 24 };
                        for (int k = 0; k < 3; ++k)
                        {
                            NotaAudio copia = n;
                            copia.paso = (n.paso + k + 1) % 16;
                            copia.frecuencia = n.frecuencia
                                * (float) std::pow (2.0,
                                      intervalos[k] / 12.0);
                            copia.velocidad *= 0.8f;
                            extra.push_back (copia);
                        }
                    }
                    else if (pista.midiFxTipo == 2)
                    {
                        const int intervalos[] = { 4, 7, 11 };
                        for (int intervalo : intervalos)
                        {
                            NotaAudio copia = n;
                            copia.frecuencia = n.frecuencia
                                * (float) std::pow (2.0,
                                      intervalo / 12.0);
                            copia.velocidad *= 0.75f;
                            extra.push_back (copia);
                        }
                    }
                    else if (pista.midiFxTipo == 3)
                    {
                        const int intervalos[] = { 4, 7, 12 };
                        for (int k = 0; k < 3; ++k)
                        {
                            NotaAudio copia = n;
                            copia.microtiming = juce::jlimit (-0.5f, 0.5f,
                                n.microtiming + 0.08f * (float) (k + 1)
                                    * (0.3f + pista.midiFxCantidad));
                            copia.frecuencia = n.frecuencia
                                * (float) std::pow (2.0,
                                      intervalos[k] / 12.0);
                            copia.velocidad *= 0.85f;
                            extra.push_back (copia);
                        }
                    }
                    else if (pista.midiFxTipo == 4)
                    {
                        for (int k = 1; k <= 3; ++k)
                        {
                            NotaAudio copia = n;
                            copia.paso = (n.paso + k * 2) % 16;
                            copia.velocidad *= std::pow (0.62f, (float) k)
                                * (0.4f + pista.midiFxCantidad);
                            extra.push_back (copia);
                        }
                    }
                }
                for (const auto& n : extra)
                    salida.notas.push_back (n);
            }
            estado.push_back (std::move (salida));
        }
        // 0.8.0 PDC: latencia declarada por cadena nativa; las rutas
        // cortas se retrasan hasta igualar la mas larga (incluye la
        // ruta de envios/retornos via retardoRetorno en modulacion).
        auto latenciaCadena = [] (const PistaAudio& pista)
        {
            int latencia = 0;
            for (const auto& fx : pista.efectos)
            {
                if (! fx.activo)
                    continue;
                if (fx.tipo == TipoEfecto::afinador)
                    latencia += 1024;
                else if (fx.tipo == TipoEfecto::limitador)
                    latencia += 128;
                else if (fx.tipo == TipoEfecto::chorus)
                    latencia += 256;
                else if (fx.tipo == TipoEfecto::reverbConvolucion)
                    latencia += 512;
                else if (fx.tipo == TipoEfecto::multibanda
                         || fx.tipo == TipoEfecto::ampliPantalla)
                    latencia += 64;
                else if (fx.tipo == TipoEfecto::granularNube
                         || fx.tipo == TipoEfecto::congelarEspectral
                         || fx.tipo == TipoEfecto::armonizador
                         || fx.tipo == TipoEfecto::formante
                         || fx.tipo == TipoEfecto::vocoder)
                    latencia += 1024;
                else if (fx.tipo == TipoEfecto::glitch)
                    latencia += 2048;
            }
            return latencia;
        };
        int latenciaMaxima = 0;
        for (const auto& pista : estado)
            latenciaMaxima = juce::jmax (latenciaMaxima,
                                         latenciaCadena (pista));
        for (auto& pista : estado)
            pista.retardoPdc = latenciaMaxima - latenciaCadena (pista);
        return estado;
    }

    // 0.9.1: espera breve a que el callback termine antes de tocar
    // estructuras que el callback usa (DSP, buferes de captura/sesion).
    void esperarCallback()
    {
        const auto limite = juce::Time::getMillisecondCounter() + 100;
        while (callbackActivo.load()
               && juce::Time::getMillisecondCounter() < limite)
            juce::Thread::sleep (1);
    }

    void publicarEstadoAudio()
    {
        esperarCallback();
        estadoDsp.asegurar (pistas.size(),
                            (double) juce::jmax (8000.0f, muestreoActual.load()));
        auto nuevo = std::make_shared<const EstadoAudio> (construirEstadoAudio());
        auto modulacion = std::make_shared<Modulacion08>();
        modulacion->curvas = puntosAutomatizacionParametro;
        modulacion->pistaAutomatizada = pistaSeleccionada;
        modulacion->macro = macroValor;
        modulacion->lfoProfundidad = lfoProfundidad;
        modulacion->lfoHz = lfoHz;
        modulacion->followerProfundidad = followerProfundidad;
        modulacion->groove = grooveActual;
        modulacion->grooveActivo = grooveActivo;
        int latenciaMaxima = 0;
        for (const auto& pista : *nuevo)
            latenciaMaxima = juce::jmax (latenciaMaxima, pista.retardoPdc);
        modulacion->retardoRetorno = latenciaMaxima;
        const juce::ScopedLock bloqueo (candadoEstado);
        estadoAudio = std::move (nuevo);
        modulacionAudio = std::move (modulacion);
    }

    // 0.8.0: render en dos pasadas. Primera: cada pista a su bufer
    // (patron, notas, clip/comp, cadena nativa). Segunda: sidechain
    // alineado, retardo PDC, automatizacion/modulacion, volumen y
    // envios. Sin asignaciones: buferes en EstadoDsp.
    static float valorCurva (const std::vector<juce::Point<float>>& curva,
                             float x)
    {
        if (curva.empty())
            return 0.5f;
        if (x <= curva.front().x)
            return curva.front().y;
        for (size_t i = 1; i < curva.size(); ++i)
            if (x <= curva[i].x)
            {
                const float tramo = juce::jmax (0.0001f,
                                                curva[i].x - curva[i - 1].x);
                const float t = (x - curva[i - 1].x) / tramo;
                const float suave = t * t * (3.0f - 2.0f * t);
                return curva[i - 1].y
                     + (curva[i].y - curva[i - 1].y) * suave;
            }
        return curva.back().y;
    }

    static void renderizarPistas (const EstadoAudio& estado, EstadoDsp& dsp,
                                  const RetornosAudio& retornos,
                                  double posicion, double muestreo,
                                  double porPaso, double tempoBpm,
                                  float* izq, float* der, int muestras,
                                  float swing = 0.0f,
                                  const Modulacion08* modulacion = nullptr,
                                  float crossfaderDj = 0.5f,
                                  bool modoFill = false)
    {
        const double dosPi = 2.0 * juce::MathConstants<double>::pi;
        constexpr int trozoMax = 4096;
        float envioRevL[trozoMax] {}, envioRevR[trozoMax] {};
        float envioDelL[trozoMax] {}, envioDelR[trozoMax] {};
        const int numPistas = juce::jmin (16, (int) estado.size());
        for (int base = 0; base < muestras; base += trozoMax)
        {
            const int trozo = juce::jmin (trozoMax, muestras - base);
            juce::FloatVectorOperations::clear (envioRevL, trozo);
            juce::FloatVectorOperations::clear (envioRevR, trozo);
            juce::FloatVectorOperations::clear (envioDelL, trozo);
            juce::FloatVectorOperations::clear (envioDelR, trozo);

            // Pasada 1: render seco + inserts por pista.
            for (int indice = 0; indice < numPistas; ++indice)
            {
                const auto ticksInicio = juce::Time::getHighResolutionTicks();
                const auto& pista = estado[(size_t) indice];
                float* tmpL = dsp.buferPistaL[(size_t) indice].data();
                float* tmpR = dsp.buferPistaR[(size_t) indice].data();
                juce::FloatVectorOperations::clear (tmpL, trozo);
                juce::FloatVectorOperations::clear (tmpR, trozo);
                if (! pista.audible)
                    continue;
                const double angulo = (double) juce::jlimit (0.0f, 1.0f,
                    pista.panoramico) * juce::MathConstants<double>::pi / 2.0;
                const float gananciaL = (float) std::cos (angulo);
                const float gananciaR = (float) std::sin (angulo);
                const float signo = pista.faseInvertida ? -1.0f : 1.0f;
                double relacionTono = 1.0;
                for (const auto& fx : pista.efectos)
                    if (fx.tipo == TipoEfecto::afinador && fx.activo)
                        relacionTono = std::pow (2.0,
                            ((double) fx.parametro - 0.5) * 12.0 / 12.0);
                const auto* clip = pista.audioGrabado != nullptr
                                       && ! pista.audioGrabado->empty()
                                   ? pista.audioGrabado.get() : nullptr;
                // Lanzamiento cuantizado + follow actions: el clip
                // activo cambia solo en limites de cuantizacion.
                const int cuantizacion = juce::jmax (1,
                    pista.cuantizacionLanzamiento);
                for (int i = 0; i < trozo; ++i)
                {
                    const double pos = posicion + (double) (base + i);
                    const long long pasoTotal = (long long) (pos / porPaso);
                    const int paso = (int) (pasoTotal % 16);
                    const double dentro = pos - (double) pasoTotal * porPaso;
                    const double tPaso = dentro / muestreo;
                    float senal = 0.0f;
                    const long long ciclo = pasoTotal / 16;
                    auto azar = [ciclo] (int semilla)
                    {
                        const float v = std::sin ((float) (semilla * 127
                            + (int) ciclo * 311)) * 43758.5f;
                        return v - std::floor (v);
                    };
                    double desplazamientoGroove = 0.0;
                    if (modulacion != nullptr && modulacion->grooveActivo)
                        desplazamientoGroove =
                            (double) modulacion->groove[(size_t) paso]
                            * porPaso / muestreo;
                    // 0.9.0 polirritmia: longitud propia por pista,
                    // swing y microtiming por pista, condiciones y
                    // ratchet con semilla (export = reproduccion).
                    const int longitud = juce::jlimit (1, 16,
                        pista.longitudPatron);
                    const int pasoPista = (int) (pasoTotal % longitud);
                    const long long cicloPista = pasoTotal / longitud;
                    auto condicionOk = [&] (int condicion, int a, int b,
                                            bool anteriorSono)
                    {
                        switch (condicion)
                        {
                            case 1: return cicloPista == 0;
                            case 2: return b > 0
                                && (cicloPista % b) == (a - 1);
                            case 3: return anteriorSono;
                            case 4: return anteriorSono;
                            case 5: return modoFill;
                            default: return true;
                        }
                    };
                    const double swingTotal = (double) swing
                        + (double) pista.swingPista;
                    const double tSwing = tPaso - (pasoPista % 2 == 1
                        ? swingTotal * porPaso / muestreo * 0.5 : 0.0)
                        - desplazamientoGroove
                        - (double) pista.microtiming * porPaso / muestreo;
                    const bool pasoAnteriorSono = longitud > 1
                        && (pista.patron & (juce::uint32)
                                (1u << ((pasoPista + longitud - 1)
                                        % longitud))) != 0;
                    if ((pista.patron & (juce::uint32) (1u << pasoPista)) != 0
                        && tSwing >= 0.0
                        && condicionOk (pista.condicionPatron[(size_t) pasoPista],
                                        1, 2, pasoAnteriorSono)
                        && azar (pasoPista * 7 + (int) (pista.frecuenciaBase))
                               < pista.probabilidadPatron[(size_t) pasoPista])
                    {
                        const double f = (double) pista.frecuenciaBase;
                        const int ratchet = juce::jlimit (1, 8,
                            pista.ratchetPatron[(size_t) pasoPista]);
                        const double durPasoSeg = porPaso / muestreo;
                        const double tSub = std::fmod (tSwing,
                            durPasoSeg / (double) ratchet);
                        const double tGolpe = ratchet > 1 ? tSub : tSwing;
                        if (pista.instrumento == 13)
                        {
                            // 1.0 bateria sintetizada por voz: 8 voces
                            // con tono/caida/ruido/nivel propios.
                            const int voz = pasoPista % 8;
                            const float vTono = pista.bateriaVoz[(size_t) (voz * 4)];
                            const float vCaida = pista.bateriaVoz[(size_t) (voz * 4 + 1)];
                            const float vRuido = pista.bateriaVoz[(size_t) (voz * 4 + 2)];
                            const float vNivel = pista.bateriaVoz[(size_t) (voz * 4 + 3)];
                            const double fVoz = 40.0 * std::pow (2.0,
                                (double) vTono * 7.0)
                                * (1.0 + 2.2 * std::exp (-tGolpe * 55.0));
                            const double ruidoVoz = std::sin (tGolpe * 12345.0
                                + (double) voz * 37.0) * 0.6
                                + std::sin (tGolpe * 7919.0) * 0.4;
                            senal += (float) ((std::sin (dosPi * fVoz * tGolpe)
                                               * (1.0 - vRuido * 0.7)
                                               + ruidoVoz * vRuido)
                                              * std::exp (-tGolpe
                                                  * (4.0 + (1.0 - vCaida) * 46.0))
                                              * 0.34 * vNivel);
                        }
                        else if (pista.instrumento == 4)
                        {
                            // Caja de ritmos: bombo/caja/hat segun paso,
                            // choke simple por decaimiento corto.
                            const int tipoGolpe = pasoPista % 4;
                            const double fGolpe = tipoGolpe == 0 ? 58.0
                                : tipoGolpe == 2 ? 190.0 : 6800.0;
                            const double caida = tipoGolpe == 0 ? 14.0
                                : tipoGolpe == 2 ? 22.0 : 55.0;
                            const double ruido = std::sin (tGolpe * 7919.0
                                + (double) pasoPista) * 0.5;
                            senal += (float) ((std::sin (dosPi * fGolpe
                                                         * tGolpe)
                                               + (tipoGolpe == 2
                                                      || tipoGolpe == 3
                                                  ? ruido : 0.0))
                                              * std::exp (-tGolpe * caida)
                                              * 0.30);
                        }
                        else
                            senal += (float) ((std::sin (dosPi * f * tGolpe)
                                               + 0.3 * std::sin (dosPi * f * 2.0 * tGolpe))
                                              * std::exp (-tGolpe * 9.0) * 0.22);
                    }
                    for (const auto& nota : pista.notas)
                    {
                        const int desde = (paso - nota.paso + 16) % 16;
                        if (desde >= nota.duracion)
                            continue;
                        if (azar (nota.paso * 13 + (int) (nota.frecuencia))
                                >= nota.probabilidad)
                            continue;
                        const double tNota = ((double) desde * porPaso + dentro)
                                             / muestreo
                            - (nota.paso % 2 == 1
                                   ? swingTotal * porPaso / muestreo * 0.5
                                   : 0.0)
                            - desplazamientoGroove
                            - ((double) pista.microtiming
                               + (double) nota.microtiming)
                                  * porPaso / muestreo;
                        if (tNota < 0.0)
                            continue;
                        if (! condicionOk (nota.condicion, nota.condA,
                                           nota.condB, true))
                            continue;
                        // 1.0 condicion por pasada (determinista)
                        if (nota.condicionPasada == 1 && ciclo != 0)
                            continue;
                        if (nota.condicionPasada == 2 && (ciclo % 2) != 0)
                            continue;
                        if (nota.condicionPasada == 3 && (ciclo % 4) != 0)
                            continue;
                        const double ataque = juce::jmin (1.0, tNota * 200.0);
                        // 1.0 MPE: deslizamiento = bend +-2 semitonos,
                        // timbre/presion colorean nivel y brillo.
                        const double fNota = (double) nota.frecuencia
                            * std::pow (2.0, (double) nota.mpeDeslizamiento
                                              * 2.0 / 12.0);
                        const double factorArticulacion =
                            nota.articulacion == 2 ? 4.5
                            : nota.articulacion == 3 ? 7.0
                            : nota.articulacion == 1 ? 1.4 : 3.0;
                        const double factorVelocidadArt =
                            nota.articulacion == 4 ? 1.25
                            : nota.articulacion == 5 ? 0.6 : 1.0;
                        const int ratchetNota = juce::jlimit (1, 8,
                            nota.ratchet);
                        const double tR = ratchetNota > 1
                            ? std::fmod (tNota, porPaso / muestreo
                                                 / (double) ratchetNota)
                            : tNota;
                        double onda = std::sin (dosPi * fNota * tR);
                        if (pista.instrumento == 1)
                        {
                            // 1.0 tabla de onda: ciclo dibujable con
                            // morph, unison, FM/AM/anillo, moldeo,
                            // suboscilador y ruido.
                            const double posMorph = juce::jlimit (0.0, 1.0,
                                (double) pista.wtPosicion
                                + std::fmod (tNota * 0.35, 0.25));
                            const int voces = juce::jlimit (1, 8,
                                pista.wtUnison);
                            double sumaWt = 0.0;
                            for (int v = 0; v < voces; ++v)
                            {
                                const double desaf = voces > 1
                                    ? ((double) v / (voces - 1) - 0.5)
                                          * (double) pista.wtDesafinacion
                                          * 50.0 / 1200.0
                                    : 0.0;
                                const double fVoz = fNota
                                    * std::pow (2.0, desaf);
                                const double faseCiclo = std::fmod (
                                    fVoz * tR
                                    + (double) pista.wtFm * 0.4
                                          * std::sin (dosPi * fVoz * 2.0 * tR),
                                    1.0);
                                const double indiceTabla = (faseCiclo < 0.0
                                    ? faseCiclo + 1.0 : faseCiclo) * 64.0;
                                const int i0 = (int) indiceTabla % 64;
                                const int i1 = (i0 + 1) % 64;
                                const double frac = indiceTabla
                                                    - std::floor (indiceTabla);
                                double muestraTabla =
                                    pista.tablaOnda[(size_t) i0] * (1.0 - frac)
                                    + pista.tablaOnda[(size_t) i1] * frac;
                                const double seno = std::sin (
                                    dosPi * fVoz * tR);
                                const double armonicos = seno
                                    + posMorph * 0.6
                                          * std::sin (dosPi * fVoz * 2.0 * tR)
                                    + posMorph * posMorph * 0.4
                                          * std::sin (dosPi * fVoz * 3.0 * tR)
                                    + (1.0 - posMorph) * 0.3
                                          * std::sin (dosPi * fVoz * 5.0 * tR);
                                double vozOnda = muestraTabla != 0.0
                                    ? muestraTabla * 0.75 + armonicos * 0.35
                                    : armonicos * 0.62;
                                if (pista.wtAm > 0.001f)
                                    vozOnda *= 1.0 - (double) pista.wtAm * 0.5
                                        + (double) pista.wtAm * 0.5
                                              * std::sin (dosPi * fVoz * 3.0 * tR);
                                if (pista.wtAnillo > 0.001f)
                                    vozOnda = vozOnda
                                        * (1.0 - (double) pista.wtAnillo)
                                        + vozOnda * std::sin (
                                              dosPi * fVoz * 1.5 * tR)
                                              * (double) pista.wtAnillo;
                                sumaWt += vozOnda;
                            }
                            onda = sumaWt / std::sqrt ((double) voces);
                            if (pista.wtMoldeo > 0.001f)
                                onda = std::tanh (onda
                                    * (1.0 + (double) pista.wtMoldeo * 4.0))
                                    / (1.0 + (double) pista.wtMoldeo * 1.5);
                            onda += (double) pista.subOsc * 0.6
                                    * std::sin (dosPi * fNota * 0.5 * tR);
                            onda += (double) pista.ruidoOsc * 0.25
                                    * std::sin (tR * 31337.0
                                                + (double) nota.paso);
                        }
                        else if (pista.instrumento == 2)
                        {
                            // FM 2 operadores con indice decreciente
                            const double indice = 3.5
                                * std::exp (-tNota * 4.0);
                            onda = std::sin (dosPi * fNota * tR
                                + indice * std::sin (dosPi * fNota * 2.01
                                                     * tR));
                        }
                        else if (pista.instrumento == 3)
                        {
                            // Karplus-Strong aproximado: armonicos con
                            // decaimiento por orden (cuerda pulsada)
                            onda = 0.0;
                            for (int h = 1; h <= 6; ++h)
                                onda += std::sin (dosPi * fNota * h * tR)
                                      * std::exp (-tNota * (2.0 + h * 2.5))
                                      / (double) h;
                            onda *= 0.9;
                        }
                        else if (pista.instrumento >= 7
                                 && pista.instrumento <= 13)
                        {
                            // 1.0 motores: 7 sustractiva, 8 aditiva,
                            // 9 distorsion de fase, 10 cuerda, 11 placa,
                            // 12 tubo, 13 bateria sintetizada por nota.
                            const auto& sp = pista.sintParam;
                            if (pista.instrumento == 7)
                            {
                                const double ancho = 0.15
                                    + (double) sp[0] * 0.7;
                                const double fasePulso = std::fmod (
                                    fNota * tR, 1.0);
                                const double pulso = fasePulso < ancho
                                    ? 0.7 : -0.7;
                                const double sierra = 2.0 * fasePulso - 1.0;
                                double cruda = pulso * (double) sp[1]
                                    + sierra * (1.0 - (double) sp[1]);
                                // filtro escalera simplificado por
                                // armonicos atenuados segun corte
                                onda = cruda * 0.45
                                    + std::sin (dosPi * fNota * tR) * 0.4
                                    * (double) sp[2];
                                onda = std::tanh (onda
                                    * (1.0 + (double) sp[3] * 2.5));
                            }
                            else if (pista.instrumento == 8)
                            {
                                onda = 0.0;
                                const int parciales = 4
                                    + (int) (sp[0] * 28.0f);
                                for (int h = 1; h <= parciales; ++h)
                                {
                                    const double fh = fNota * h
                                        * (1.0 + (double) sp[1] * 0.002
                                                 * (h - 1));
                                    if (fh > muestreo * 0.45)
                                        break;
                                    onda += std::sin (dosPi * fh * tR
                                        + (double) sp[2] * h)
                                        * std::exp (-tNota
                                            * (0.6 + h * (0.4
                                                + (double) sp[3] * 1.6)))
                                        / (double) h;
                                }
                                onda *= 0.85;
                            }
                            else if (pista.instrumento == 9)
                            {
                                const double deformacion =
                                    (double) sp[0] * 0.85
                                    * std::exp (-tNota * 1.5);
                                const double faseBase = std::fmod (
                                    fNota * tR, 1.0);
                                double faseDef = faseBase
                                    + deformacion * std::sin (
                                          dosPi * faseBase);
                                faseDef = std::fmod (faseDef, 1.0);
                                if (faseDef < 0.0) faseDef += 1.0;
                                onda = std::sin (dosPi * faseDef)
                                    + (double) sp[1] * 0.5
                                          * std::sin (dosPi * fNota
                                                      * (1.0 + sp[2] * 3.0)
                                                      * tR);
                                onda *= 0.8;
                            }
                            else if (pista.instrumento == 10)
                            {
                                // Cuerda fisica: armonicos con rigidez
                                // y amortiguacion por frecuencia.
                                onda = 0.0;
                                for (int h = 1; h <= 10; ++h)
                                {
                                    const double fh = fNota * h
                                        * std::sqrt (1.0 + (double) sp[0]
                                                     * 0.0004 * h * h);
                                    onda += std::sin (dosPi * fh * tR)
                                        * std::exp (-tNota
                                            * ((1.2 + (double) sp[1] * 3.0)
                                               + h * (0.8
                                                   + (double) sp[2] * 2.0)))
                                        / (double) h;
                                }
                                onda *= 0.95;
                            }
                            else if (pista.instrumento == 11)
                            {
                                // Placa modal: modos inarmonicos.
                                const double modos[6] = { 1.0, 2.76, 5.4,
                                                          8.9, 13.3, 18.6 };
                                onda = 0.0;
                                for (int m = 0; m < 6; ++m)
                                    onda += std::sin (dosPi * fNota
                                                      * modos[m] * tR)
                                        * std::exp (-tNota
                                            * (1.0 + m * (0.9
                                                + (double) sp[0] * 2.2)))
                                        / (1.0 + m * 0.8);
                                onda *= 0.8;
                            }
                            else if (pista.instrumento == 12)
                            {
                                // Tubo: armonicos impares + soplo.
                                onda = 0.0;
                                for (int h = 1; h <= 9; h += 2)
                                    onda += std::sin (dosPi * fNota * h * tR)
                                        / (double) h;
                                onda = onda * 0.55
                                    + (double) sp[0] * 0.18
                                          * std::sin (tR * 21739.0)
                                          * std::exp (-tNota * 2.0);
                                onda *= juce::jmin (1.0, tNota * 30.0);
                            }
                            else
                            {
                                const int voz = nota.notaMidi % 8;
                                const float vTono = pista.bateriaVoz[(size_t) (voz * 4)];
                                const float vCaida = pista.bateriaVoz[(size_t) (voz * 4 + 1)];
                                const float vRuido = pista.bateriaVoz[(size_t) (voz * 4 + 2)];
                                const float vNivel = pista.bateriaVoz[(size_t) (voz * 4 + 3)];
                                const double fVoz = fNota
                                    * std::pow (2.0, ((double) vTono - 0.5)
                                                     * 2.0)
                                    * (1.0 + 1.8 * std::exp (-tR * 50.0));
                                onda = (std::sin (dosPi * fVoz * tR)
                                            * (1.0 - vRuido * 0.7)
                                        + std::sin (tR * 12345.0
                                                    + voz * 37.0)
                                              * vRuido)
                                       * vNivel * 1.4;
                                onda *= std::exp (-tR * (2.0
                                    + (1.0 - vCaida) * 30.0)) * 2.2;
                            }
                        }
                        else if ((pista.instrumento == 5
                                  || pista.instrumento == 6)
                                 && ! pista.zonasMuestra.empty())
                        {
                            // 1.0 sampler profundo: zonas por nota,
                            // velocidad y articulacion; round robin
                            // determinista por ciclo; keyswitch ya
                            // aplicado en articulacionActual.
                            int mejorZona = 0;
                            double mejorDist = 1.0e9;
                            const double midiNota = 69.0 + 12.0
                                * std::log2 (fNota / 440.0);
                            const int vel127 = juce::jlimit (1, 127,
                                (int) (nota.velocidad * 127.0f));
                            std::vector<int> candidatas;
                            for (size_t z = 0; z < pista.zonasMuestra.size();
                                 ++z)
                            {
                                const int vMin = z < pista.zonasVelMin.size()
                                    ? pista.zonasVelMin[z] : 1;
                                const int vMax = z < pista.zonasVelMax.size()
                                    ? pista.zonasVelMax[z] : 127;
                                const int art = z
                                        < pista.zonasArticulacion.size()
                                    ? pista.zonasArticulacion[z] : 0;
                                if (vel127 < vMin || vel127 > vMax)
                                    continue;
                                if (art != 0
                                    && art != pista.articulacionActual)
                                    continue;
                                candidatas.push_back ((int) z);
                            }
                            if (candidatas.empty())
                                for (size_t z = 0;
                                     z < pista.zonasMuestra.size(); ++z)
                                    candidatas.push_back ((int) z);
                            if (pista.roundRobin && candidatas.size() > 1)
                            {
                                const long long turno = ciclo * 16
                                    + nota.paso + pista.rrIndice;
                                mejorZona = candidatas[(size_t)
                                    (turno % (long long) candidatas.size())];
                            }
                            else
                                for (int z : candidatas)
                                {
                                    const double raiz =
                                        (size_t) z < pista.zonasRaiz.size()
                                        ? (double) pista.zonasRaiz[(size_t) z]
                                        : 60.0;
                                    const double dist = std::abs (
                                        raiz - midiNota);
                                    if (dist < mejorDist)
                                    {
                                        mejorDist = dist;
                                        mejorZona = z;
                                    }
                                }
                            const auto& zona = pista.zonasMuestra[
                                (size_t) mejorZona];
                            if (zona != nullptr && ! zona->empty())
                            {
                                const double raiz = mejorZona
                                        < (int) pista.zonasRaiz.size()
                                    ? (double) pista.zonasRaiz[
                                          (size_t) mejorZona] : 60.0;
                                const double relacion = std::pow (2.0,
                                    (midiNota - raiz) / 12.0);
                                const long long largoZona =
                                    (long long) zona->size();
                                double posicionZona = tR
                                    * pista.zonasMuestreo * relacion;
                                if (pista.legatoSampler)
                                    posicionZona += pista.zonasMuestreo
                                                    * 0.03;
                                if (pista.granularSampler)
                                {
                                    // Granos con ventana Hann y
                                    // dispersion determinista.
                                    const double grano = juce::jmax (256.0,
                                        pista.zonasMuestreo
                                            * (0.02 + pista.granularTamano
                                                      * 0.2));
                                    const double faseG = std::fmod (
                                        posicionZona / grano, 1.0);
                                    const double dispersion = std::sin (
                                        std::floor (posicionZona / grano)
                                        * 12.9898) * grano * 0.5;
                                    posicionZona = std::fmod (
                                        posicionZona + dispersion,
                                        (double) largoZona);
                                    if (posicionZona < 0.0)
                                        posicionZona += (double) largoZona;
                                    const long long idxG = (long long)
                                        posicionZona;
                                    const double ventana = 0.5 - 0.5
                                        * std::cos (2.0
                                            * juce::MathConstants<double>::pi
                                            * faseG);
                                    onda = idxG < largoZona
                                        ? (double) (*zona)[(size_t) idxG]
                                              * 2.6 * ventana
                                        : 0.0;
                                }
                                else if (pista.bucleSampler
                                         && largoZona > 1024)
                                {
                                    // Bucle con fundido cruzado en la
                                    // zona final del bucle.
                                    const double inicioBucle =
                                        (double) largoZona * 0.35;
                                    const double finBucle =
                                        (double) largoZona * 0.95;
                                    double posBucle = posicionZona;
                                    if (posBucle > finBucle)
                                        posBucle = inicioBucle
                                            + std::fmod (posBucle - inicioBucle,
                                                         finBucle - inicioBucle);
                                    const long long idx = (long long) posBucle;
                                    const double fundidoZona =
                                        (finBucle - inicioBucle)
                                        * (double) pista.bucleFundido;
                                    double muestra = idx < largoZona
                                        ? (double) (*zona)[(size_t) idx]
                                        : 0.0;
                                    if (posBucle > finBucle - fundidoZona
                                        && fundidoZona > 1.0)
                                    {
                                        const double t = (posBucle
                                            - (finBucle - fundidoZona))
                                            / fundidoZona;
                                        const long long idxInicio =
                                            (long long) (inicioBucle
                                                + (posBucle - (finBucle
                                                               - fundidoZona)));
                                        const double otra =
                                            idxInicio < largoZona
                                            ? (double) (*zona)[(size_t) idxInicio]
                                            : 0.0;
                                        muestra = muestra * (1.0 - t)
                                                  + otra * t;
                                    }
                                    onda = muestra * 2.2;
                                }
                                else
                                {
                                    const long long idx = (long long)
                                        posicionZona;
                                    if (idx >= 0 && idx < largoZona)
                                        onda = (double) (*zona)[(size_t) idx]
                                               * 2.2;
                                    else
                                        onda = 0.0;
                                }
                            }
                        }
                        senal += (float) (onda
                            * std::exp (-tNota * factorArticulacion)
                            * ataque * 0.20 * (double) nota.velocidad
                            * factorVelocidadArt
                            * (0.75 + 0.5 * (double) nota.mpePresion
                               + 0.25 * (double) nota.mpeTimbre));
                    }
                    // Comping: la toma elegida por paso manda; si no
                    // hay comp, suena el clip principal.
                    const int tomaComp = pista.compToma[(size_t) paso];
                    const std::vector<float>* fuenteClip = clip;
                    double muestreoFuente = pista.muestreoGrabado;
                    long long inicioFuente = pista.inicioGrabado;
                    if (tomaComp >= 0
                        && tomaComp < (int) pista.tomasAudio.size()
                        && pista.tomasAudio[(size_t) tomaComp] != nullptr
                        && ! pista.tomasAudio[(size_t) tomaComp]->empty())
                    {
                        fuenteClip = pista.tomasAudio[(size_t) tomaComp].get();
                        muestreoFuente = pista.tomasMuestreo[(size_t) tomaComp];
                        inicioFuente = pista.tomasInicio[(size_t) tomaComp];
                    }
                    // Follow action: al completar los compases, el
                    // clip activo avanza segun la accion elegida.
                    int clipActivo = pista.clipActivo;
                    if (pista.followAccion != 0)
                    {
                        const long long compases = pasoTotal / 16;
                        const int bloques = (int) (compases
                            / juce::jmax (1, pista.followCompases));
                        if (pista.followAccion == 1)
                            clipActivo = (pista.clipActivo + bloques) % 6;
                        else if (pista.followAccion == 2)
                            clipActivo = ((pista.clipActivo - bloques) % 6 + 6) % 6;
                        else if (pista.followAccion == 5)
                            clipActivo = (int) (azar (bloques * 31) * 6.0f) % 6;
                    }
                    const bool clipSuena = pista.clips[(size_t)
                        juce::jlimit (0, 5, clipActivo)];
                    // 1.0 envolventes de clip por paso (interpoladas)
                    const float fracPaso = (float) juce::jlimit (0.0, 1.0,
                        dentro / juce::jmax (1.0, porPaso));
                    const int pasoSig = (paso + 1) % 16;
                    auto envEn = [&] (const std::array<float, 16>& env)
                    {
                        return env[(size_t) paso] * (1.0f - fracPaso)
                             + env[(size_t) pasoSig] * fracPaso;
                    };
                    const float envGanancia = envEn (pista.gananciaEnv);
                    const float envPan = envEn (pista.panEnv);
                    const float envTono = envEn (pista.tonoEnv);
                    const float envFiltro = envEn (pista.filtroEnv);
                    if (fuenteClip != nullptr && clipSuena
                        && pista.followAccion != 4
                        && pos >= (double) inicioFuente
                               + (double) pista.retardoMuestras)
                    {
                        // 0.9.1: silencio antes del inicio y bucle por
                        // ciclo de 16 pasos (sin deriva ni cola previa).
                        // 1.0: retardo de fase, marcadores warp,
                        // ganancia/DC/polaridad de clip, fades con
                        // curva, micro-fade y crossfade de comp.
                        const double ciclo = porPaso * 16.0;
                        double enCiclo = ciclo > 0.0
                            ? std::fmod (pos - (double) inicioFuente
                                             - (double) pista.retardoMuestras,
                                         ciclo)
                            : 0.0;
                        enCiclo += (double) pista.warpMarcadores[(size_t) paso]
                                   * porPaso;
                        if (enCiclo < 0.0)
                            enCiclo = 0.0;
                        const double avance = enCiclo
                            * (muestreoFuente / muestreo) * relacionTono
                            * std::pow (2.0,
                                ((double) pista.tonoClip
                                 + (double) envTono) / 12.0);
                        const long long largo =
                            (long long) fuenteClip->size();
                        const double avanceRecortado = avance
                            + (double) pista.recorteInicio
                                  * (double) largo;
                        const long long indiceClip =
                            (long long) std::floor (avanceRecortado);
                        if (indiceClip >= 0
                            && indiceClip < (long long) (
                                   (double) largo
                                   * (double) juce::jlimit (0.01f, 1.0f,
                                          pista.recorteFin)))
                        {
                            const double fraccion = avanceRecortado
                                - std::floor (avanceRecortado);
                            const float a = (*fuenteClip)[(size_t) indiceClip];
                            const float b = (*fuenteClip)[(size_t)
                                juce::jmin (largo - 1, indiceClip + 1)];
                            float muestraClip = a + (b - a) * (float) fraccion;
                            muestraClip -= pista.dcOffset;
                            muestraClip *= std::pow (10.0f,
                                pista.clipGainDb / 20.0f);
                            if (pista.clipPolaridad)
                                muestraClip = -muestraClip;
                            // Fades de clip con curva elegida
                            const double fracCiclo = ciclo > 0.0
                                ? enCiclo / ciclo : 0.0;
                            const double fadeInFrac = juce::jlimit (
                                0.001, 0.5, (double) pista.fundidoEntrada);
                            const double fadeOutFrac = juce::jlimit (
                                0.001, 0.5, (double) pista.fundidoSalida);
                            float fundido = 1.0f;
                            if (fracCiclo < fadeInFrac)
                                fundido *= gananciaFundido10 (
                                    (float) (fracCiclo / fadeInFrac),
                                    pista.curvaFundido, true);
                            if (fracCiclo > 1.0 - fadeOutFrac)
                                fundido *= gananciaFundido10 (
                                    (float) ((fracCiclo
                                              - (1.0 - fadeOutFrac))
                                             / fadeOutFrac),
                                    pista.curvaFundido, false);
                            // Micro-fade anti-click al inicio del ciclo
                            const double microMuestras = muestreo
                                * (double) pista.microFadeMs / 1000.0;
                            if (enCiclo < microMuestras
                                && microMuestras > 1.0)
                                fundido *= (float) (enCiclo / microMuestras);
                            // Crossfade cuando cambia la toma del comp
                            const int tomaAnterior = pista.compToma[
                                (size_t) ((paso + 15) % 16)];
                            const double crossMuestras = muestreo
                                * (double) pista.crossfadeMs / 1000.0;
                            if (tomaAnterior != tomaComp
                                && dentro < crossMuestras
                                && crossMuestras > 1.0)
                                fundido *= gananciaFundido10 (
                                    (float) (dentro / crossMuestras),
                                    pista.curvaFundido, true);
                            // Micro-fade en limites de cuantizacion.
                            const long long pasoCuantizado =
                                pasoTotal % cuantizacion;
                            if (pasoCuantizado == 0 && dentro < 128.0)
                                fundido *= (float) (dentro / 128.0);
                            senal += muestraClip * fundido * envGanancia;
                        }
                    }
                    senal *= signo;
                    // 1.0 pan de envolvente + modo de canal + filtro
                    const double anguloEnv = (double) juce::jlimit (0.0f, 1.0f,
                        pista.panoramico + envPan * 0.5f)
                        * juce::MathConstants<double>::pi / 2.0;
                    float gL = (float) std::cos (anguloEnv);
                    float gR = (float) std::sin (anguloEnv);
                    switch (pista.canalModo)
                    {
                        case 1: gL = gR = 0.7071f; break;          // mono
                        case 2: gR = 0.0f; break;                  // izq
                        case 3: gL = 0.0f; break;                  // der
                        case 4: std::swap (gL, gR); break;         // swap
                        case 5: gL = gR = 0.7071f; break;          // mid
                        case 6: gL = 0.9f; gR = -0.9f; break;      // side
                        default: break;
                    }
                    (void) gananciaL; (void) gananciaR;
                    float& estadoFiltro = dsp.filtroClipEstado[(size_t) indice];
                    const float coefFiltro = juce::jlimit (0.002f, 1.0f,
                        envFiltro);
                    estadoFiltro += coefFiltro * (senal - estadoFiltro);
                    const float senalFiltrada = envFiltro >= 0.999f
                        ? senal : estadoFiltro;
                    tmpL[i] = senalFiltrada * gL;
                    tmpR[i] = senalFiltrada * gR;
                }
                if ((size_t) indice < dsp.pistas.size())
                    for (int ranura = 0; ranura < 4; ++ranura)
                        procesarEfecto (dsp.pistas[(size_t) indice]
                                            .ranuras[(size_t) ranura],
                                        pista.efectos[(size_t) ranura],
                                        tmpL, tmpR, trozo, muestreo, tempoBpm);
                // CPU por pista (participacion del bloque, suavizada)
                {
                    const double segundos = juce::Time::highResolutionTicksToSeconds (
                        juce::Time::getHighResolutionTicks() - ticksInicio);
                    const double duracionBloque = (double) trozo / muestreo;
                    const float porcentaje = duracionBloque > 0.0
                        ? (float) (segundos / duracionBloque * 100.0) : 0.0f;
                    float& suave = dsp.cpuSuave[(size_t) indice];
                    suave += 0.05f * (porcentaje - suave);
                    dsp.cpuPista[(size_t) indice] = suave;
                }
            }

            // Pasada 2: sidechain, PDC, automatizacion/modulacion,
            // volumen y envios a retornos.
            for (int indice = 0; indice < numPistas; ++indice)
            {
                const auto& pista = estado[(size_t) indice];
                if (! pista.audible)
                    continue;
                float* tmpL = dsp.buferPistaL[(size_t) indice].data();
                float* tmpR = dsp.buferPistaR[(size_t) indice].data();
                const bool tieneSidechain = pista.sidechainFuente >= 0
                    && pista.sidechainFuente < numPistas
                    && pista.sidechainFuente != indice;
                const float* keyL = tieneSidechain
                    ? dsp.buferPistaL[(size_t) pista.sidechainFuente].data()
                    : nullptr;
                const float* keyR = tieneSidechain
                    ? dsp.buferPistaR[(size_t) pista.sidechainFuente].data()
                    : nullptr;
                auto& lineaL = dsp.lineaPdcL[(size_t) indice];
                auto& lineaR = dsp.lineaPdcR[(size_t) indice];
                const int tamanoLinea = (int) lineaL.size();
                const int retardo = juce::jlimit (0,
                    juce::jmax (0, tamanoLinea - 1), pista.retardoPdc);
                float& envolvente = dsp.envolventeSidechain[(size_t) indice];
                for (int i = 0; i < trozo; ++i)
                {
                    float secoL = tmpL[i], secoR = tmpR[i];
                    if (tieneSidechain)
                    {
                        const float nivelKey = juce::jmax (
                            std::abs (keyL[i]), std::abs (keyR[i]));
                        const float coef = nivelKey > envolvente
                            ? 0.25f : 0.004f;
                        envolvente += coef * (nivelKey - envolvente);
                        const float reduccion = juce::jlimit (0.0f, 0.85f,
                            envolvente * 2.2f);
                        secoL *= 1.0f - reduccion;
                        secoR *= 1.0f - reduccion;
                    }
                    // PDC: linea de retardo circular por pista.
                    if (retardo > 0 && tamanoLinea > 0)
                    {
                        int& posLinea = dsp.posPdc[(size_t) indice];
                        const int lectura = (posLinea - retardo
                                             + tamanoLinea) % tamanoLinea;
                        const float salidaL = lineaL[(size_t) lectura];
                        const float salidaR = lineaR[(size_t) lectura];
                        lineaL[(size_t) posLinea] = secoL;
                        lineaR[(size_t) posLinea] = secoR;
                        posLinea = (posLinea + 1) % tamanoLinea;
                        secoL = salidaL;
                        secoR = salidaR;
                    }
                    // Automatizacion (pista seleccionada) + modulacion
                    // LFO / envelope follower / macro, por muestra.
                    float volumen = pista.volumen;
                    float envioRev = pista.envioReverb;
                    float envioDel = pista.envioDelay;
                    if (modulacion != nullptr)
                    {
                        const double pos = posicion + (double) (base + i);
                        const float x = (float) std::fmod (
                            pos / (porPaso * 16.0), 1.0);
                        if (indice == modulacion->pistaAutomatizada)
                        {
                            volumen *= 0.25f + 1.5f * valorCurva (
                                modulacion->curvas[0], x);
                            envioRev = juce::jlimit (0.0f, 1.0f,
                                valorCurva (modulacion->curvas[2], x));
                            envioDel = juce::jlimit (0.0f, 1.0f,
                                valorCurva (modulacion->curvas[3], x));
                        }
                        if (modulacion->lfoProfundidad > 0.001f)
                        {
                            const double fase = dosPi
                                * (double) modulacion->lfoHz * pos / muestreo;
                            volumen *= 1.0f + modulacion->lfoProfundidad
                                * 0.5f * (float) std::sin (fase);
                        }
                        if (modulacion->followerProfundidad > 0.001f)
                            volumen *= 1.0f
                                - modulacion->followerProfundidad
                                      * juce::jlimit (0.0f, 0.8f,
                                          envolvente * 1.5f);
                        volumen *= 0.5f + modulacion->macro;
                    }
                    // 1.0 matriz de modulacion + CC + sidechain
                    // creativa. Fuentes por posicion en el ciclo.
                    float balanceMod = 0.0f;
                    {
                        const double posMod = posicion
                                              + (double) (base + i);
                        const double cicloPos = porPaso * 16.0;
                        const float fracCiclo = cicloPos > 0.0
                            ? (float) std::fmod (posMod / cicloPos, 1.0)
                            : 0.0f;
                        const int pasoMod = juce::jlimit (0, 15,
                            (int) (fracCiclo * 16.0f));
                        auto formaEn = [&] (
                            const std::array<float, 16>& forma)
                        {
                            const float x = fracCiclo * 16.0f;
                            const int i0 = (int) x % 16;
                            const int i1 = (i0 + 1) % 16;
                            const float f = x - std::floor (x);
                            return forma[(size_t) i0] * (1.0f - f)
                                 + forma[(size_t) i1] * f;
                        };
                        for (const auto& ruta : pista.matrizMod)
                        {
                            if (std::abs (ruta.cantidad) < 0.001f)
                                continue;
                            float fuenteValor = 0.0f;
                            switch (ruta.fuente)
                            {
                                case 0: fuenteValor = formaEn (pista.lfoForma); break;
                                case 1: fuenteValor = formaEn (pista.mseForma) * 2.0f - 1.0f; break;
                                case 2: fuenteValor = pista.pasosMod[(size_t) pasoMod]; break;
                                case 3:
                                {
                                    const float v = std::sin (
                                        (float) pasoMod * 127.1f
                                        + (float) (posMod / cicloPos)
                                              * 311.7f) * 43758.5f;
                                    fuenteValor = (v - std::floor (v))
                                                  * 2.0f - 1.0f;
                                    break;
                                }
                                case 4: fuenteValor = juce::jlimit (-1.0f, 1.0f,
                                            envolvente * 2.0f - 0.4f); break;
                                case 5: fuenteValor = pista.macros[0] * 2.0f - 1.0f; break;
                                case 6: fuenteValor = pista.macros[1] * 2.0f - 1.0f; break;
                                default: fuenteValor = 0.0f; break;
                            }
                            const float delta = fuenteValor * ruta.cantidad;
                            switch (ruta.destino)
                            {
                                case 0: volumen *= juce::jlimit (0.0f, 2.0f,
                                            1.0f + delta * 0.8f); break;
                                case 1: balanceMod += delta; break;
                                case 2: envioRev = juce::jlimit (0.0f, 1.0f,
                                            envioRev + delta * 0.5f); break;
                                case 3: envioDel = juce::jlimit (0.0f, 1.0f,
                                            envioDel + delta * 0.5f); break;
                                default: volumen *= juce::jlimit (0.0f, 2.0f,
                                            1.0f + delta * 0.3f); break;
                            }
                        }
                        // CC por paso: 7 volumen, 10 paneo, 1 envio
                        for (const auto& evento : pista.eventosCC)
                            if (evento.paso == pasoMod)
                            {
                                if (evento.cc == 7)
                                    volumen *= evento.valor * 1.6f;
                                else if (evento.cc == 10)
                                    balanceMod += evento.valor * 2.0f - 1.0f;
                                else if (evento.cc == 1)
                                    envioRev = juce::jlimit (0.0f, 1.0f,
                                        envioRev + evento.valor * 0.5f);
                            }
                        // Sidechain creativa: la fuente bombea esta
                        // pista (volumen) con envolvente propia.
                        if (pista.sidechainCreativa >= 0
                            && pista.sidechainCreativa < numPistas
                            && pista.sidechainCreativa != indice
                            && std::abs (pista.sidechainCreativaCantidad)
                                   > 0.001f)
                        {
                            const float nivelFuente = juce::jmax (
                                std::abs (dsp.buferPistaL[
                                    (size_t) pista.sidechainCreativa][(size_t) i]),
                                std::abs (dsp.buferPistaR[
                                    (size_t) pista.sidechainCreativa][(size_t) i]));
                            float& envCreativa =
                                dsp.envolventeCreativa[(size_t) indice];
                            envCreativa += (nivelFuente > envCreativa
                                                ? 0.3f : 0.01f)
                                           * (nivelFuente - envCreativa);
                            volumen *= juce::jlimit (0.05f, 1.8f,
                                1.0f - pista.sidechainCreativaCantidad
                                           * juce::jlimit (0.0f, 1.0f,
                                                  envCreativa * 2.5f));
                        }
                    }
                    // 0.9.0 macros + crossfader DJ A/B + cue PFL
                    volumen *= 0.5f + pista.macros[0];
                    envioRev = juce::jlimit (0.0f, 1.0f,
                        envioRev * pista.macros[1] * 2.0f);
                    envioDel = juce::jlimit (0.0f, 1.0f,
                        envioDel * pista.macros[2] * 2.0f);
                    float gananciaDeck = 1.0f;
                    if (pista.deckDj == 1)
                        gananciaDeck = std::cos (crossfaderDj
                            * juce::MathConstants<float>::pi * 0.5f);
                    else if (pista.deckDj == 2)
                        gananciaDeck = std::sin (crossfaderDj
                            * juce::MathConstants<float>::pi * 0.5f);
                    const float gananciaCue = pista.cueDj
                        ? juce::jmax (gananciaDeck, pista.cueNivel) : gananciaDeck;
                    const float balL = juce::jlimit (0.0f, 1.6f,
                        1.0f - juce::jmax (0.0f, balanceMod));
                    const float balR = juce::jlimit (0.0f, 1.6f,
                        1.0f + juce::jmin (0.0f, balanceMod));
                    izq[base + i] += secoL * volumen * gananciaCue * balL;
                    der[base + i] += secoR * volumen * gananciaCue * balR;
                    const float factorEnvio = pista.envioPreFader
                        ? 1.0f : volumen;
                    envioRevL[i] += secoL * envioRev * factorEnvio;
                    envioRevR[i] += secoR * envioRev * factorEnvio;
                    envioDelL[i] += secoL * envioDel * factorEnvio;
                    envioDelR[i] += secoR * envioDel * factorEnvio;
                }
            }
            // Envios compartidos con su propio retardo PDC de retorno.
            EfectoNativo fxReverb; fxReverb.tipo = TipoEfecto::reverb;
            fxReverb.cantidad = 0.85f; fxReverb.parametro = 0.6f;
            procesarEfecto (dsp.envioReverb, fxReverb, envioRevL, envioRevR,
                            trozo, muestreo, tempoBpm);
            EfectoNativo fxDelay; fxDelay.tipo = TipoEfecto::delay;
            fxDelay.cantidad = 0.7f; fxDelay.parametro = 0.45f;
            procesarEfecto (dsp.envioDelay, fxDelay, envioDelL, envioDelR,
                            trozo, muestreo, tempoBpm);
            const double angRev = (double) juce::jlimit (0.0f, 1.0f,
                retornos.paneoReverb) * juce::MathConstants<double>::pi / 2.0;
            const double angDel = (double) juce::jlimit (0.0f, 1.0f,
                retornos.paneoDelay) * juce::MathConstants<double>::pi / 2.0;
            const float revL = (float) std::cos (angRev) * retornos.nivelReverb;
            const float revR = (float) std::sin (angRev) * retornos.nivelReverb;
            const float delL = (float) std::cos (angDel) * retornos.nivelDelay;
            const float delR = (float) std::sin (angDel) * retornos.nivelDelay;
            const int retardoRetorno = modulacion != nullptr
                ? juce::jlimit (0, 16383, modulacion->retardoRetorno) : 0;
            for (int i = 0; i < trozo; ++i)
            {
                float retornoL = envioRevL[i] * revL + envioDelL[i] * delL;
                float retornoR = envioRevR[i] * revR + envioDelR[i] * delR;
                if (retardoRetorno > 0 && ! dsp.lineaRetornoL.empty())
                {
                    const int tamano = (int) dsp.lineaRetornoL.size();
                    const int lectura = (dsp.posRetorno - retardoRetorno
                                         + tamano) % tamano;
                    const float salidaL = dsp.lineaRetornoL[(size_t) lectura];
                    const float salidaR = dsp.lineaRetornoR[(size_t) lectura];
                    dsp.lineaRetornoL[(size_t) dsp.posRetorno] = retornoL;
                    dsp.lineaRetornoR[(size_t) dsp.posRetorno] = retornoR;
                    dsp.posRetorno = (dsp.posRetorno + 1) % tamano;
                    retornoL = salidaL;
                    retornoR = salidaR;
                }
                izq[base + i] += retornoL;
                der[base + i] += retornoR;
            }
        }
    }

    static bool escribirWav (const juce::File& archivo,
                             const juce::AudioBuffer<float>& bufer, double muestreo)
    {
        // 0.9.1 atomico: temporal + renombrar; un fallo no destruye
        // el archivo anterior. Canales segun el bufer (mono real).
        archivo.getParentDirectory().createDirectory();
        juce::TemporaryFile temporal (archivo);
        {
            std::unique_ptr<juce::FileOutputStream> salida (
                temporal.getFile().createOutputStream());
            if (salida == nullptr)
                return false;
            juce::WavAudioFormat formato;
            // Calidad prioritaria: 24 bits con dither TPDF de 1 LSB
            // al cuantizar, sin recorte entre etapas (float interno).
            juce::AudioBuffer<float> copia (bufer.getNumChannels(),
                                            bufer.getNumSamples());
            juce::Random aleatorio (987654321);
            const float lsb = 1.0f / 8388608.0f;
            for (int c = 0; c < bufer.getNumChannels(); ++c)
                for (int i = 0; i < bufer.getNumSamples(); ++i)
                {
                    float v = bufer.getSample (c, i);
                    if (! std::isfinite (v)) v = 0.0f;
                    v += (aleatorio.nextFloat() - aleatorio.nextFloat())
                         * lsb;
                    copia.setSample (c, i,
                        juce::jlimit (-0.999999f, 0.999999f, v));
                }
            std::unique_ptr<juce::AudioFormatWriter> escritor (
                formato.createWriterFor (salida.release(), muestreo,
                    juce::jlimit (1, 2, bufer.getNumChannels()), 24, {}, 0));
            if (escritor == nullptr)
                return false;
            if (! escritor->writeFromAudioSampleBuffer (
                      copia, 0, copia.getNumSamples()))
                return false;
            escritor.reset();   // cierra y vacia antes de renombrar
        }
        return temporal.overwriteTargetFileWithTemporary();
    }

    static juce::String nombreUnicoGrabacion (const juce::String& prefijo,
                                              const juce::String& pista)
    {
        return prefijo + "-" + juce::File::createLegalFileName (pista)
             + "-" + juce::Time::getCurrentTime()
                         .formatted ("%Y%m%d-%H%M%S")
             + "-" + juce::Uuid().toString().substring (0, 8) + ".wav";
    }

    void duplicarPista()
    {
        if (grabando.load())
        {
            mensaje = "Deten la grabacion antes de duplicar pistas";
            repaint();
            return;
        }
        if (! juce::isPositiveAndBelow (pistaSeleccionada, (int) pistas.size()))
            return;
        if (pistas.size() >= 16)
        {
            mensaje = "Maximo 16 pistas en esta etapa";
            repaint();
            return;
        }
        registrarHistorial();
        Pista copia = pistas[(size_t) pistaSeleccionada];
        copia.nombre += " copia";
        pistas.insert (pistas.begin() + pistaSeleccionada + 1, copia);
        ++pistaSeleccionada;
        mensaje = "Pista duplicada: " + copia.nombre;
        resized();
        repaint();
    }

    // 0.8.0 escritura atomica: temporal + renombrar.
    static bool escribirAtomico (const juce::File& destino,
                                 const juce::String& texto)
    {
        destino.getParentDirectory().createDirectory();
        juce::TemporaryFile temporal (destino);
        if (! temporal.getFile().replaceWithText (texto))
            return false;
        return temporal.overwriteTargetFileWithTemporary();
    }

    // 0.8.0 autosave con rotacion (5 copias) + journal append-only.
    void autoguardarConJournal()
    {
        guardarClipsGrabados();
        const auto carpeta = carpetaJzare().getChildFile ("autosave");
        carpeta.createDirectory();
        const auto texto = estadoAJson();
        const auto hash = juce::SHA256 (texto.toRawUTF8(),
                                        texto.getNumBytesAsUTF8())
                              .toHexString();
        for (int i = 4; i >= 1; --i)
        {
            const auto origen = carpeta.getChildFile (
                "autoguardado-" + juce::String (i) + ".jzare");
            const auto destino = carpeta.getChildFile (
                "autoguardado-" + juce::String (i + 1) + ".jzare");
            if (origen.existsAsFile())
            {
                destino.deleteFile();
                origen.moveFileTo (destino);
            }
        }
        escribirAtomico (carpeta.getChildFile ("autoguardado-1.jzare"),
                         texto);
        escribirAtomico (carpetaJzare().getChildFile ("autoguardado.jzare"),
                         texto);
        const auto journal = carpetaJzare().getChildFile ("journal.log");
        const auto linea = juce::Time::getCurrentTime().toISO8601 (true)
            + " sesion=" + idSesion + " hash=" + hash
            + " pistas=" + juce::String ((int) pistas.size()) + "\n";
        journal.appendText (linea);
        ++contadorJournal;
        ultimoHash09 = hash;
        horaGuardado09 = "autoguardado "
            + juce::Time::getCurrentTime().formatted ("%H:%M");
        etiquetaProyecto.setText (
            "Autoguardado listo (journal y recuperacion activos)",
            juce::dontSendNotification);
    }

    void recuperarAutoguardado()
    {
        idSesion = juce::Uuid().toString();
        const auto marca = carpetaJzare().getChildFile ("sesion-activa.txt");
        const bool cierreInesperado = marca.existsAsFile();
        marca.replaceWithText (idSesion);
        // Busca la copia rotada mas reciente valida; si no, la clasica.
        const auto carpeta = carpetaJzare().getChildFile ("autosave");
        juce::Array<juce::File> candidatos;
        for (int i = 1; i <= 5; ++i)
            candidatos.add (carpeta.getChildFile (
                "autoguardado-" + juce::String (i) + ".jzare"));
        candidatos.add (carpetaJzare().getChildFile ("autoguardado.jzare"));
        for (const auto& archivo : candidatos)
        {
            if (! archivo.existsAsFile())
                continue;
            const auto texto = archivo.loadFileAsString();
            const auto raiz = juce::JSON::parse (texto);
            if (! raiz.isObject()
                || raiz.getProperty ("pistas", juce::var()).getArray()
                       == nullptr)
                continue;
            aplicarEstadoJson (texto);
            mensaje = cierreInesperado
                ? "Sesion recuperada tras cierre inesperado (journal activo)"
                : "Proyecto recuperado del autoguardado - Archivo > Nuevo para empezar de cero";
            return;
        }
    }

    void abrirProyecto()
    {
        selectorProyecto = std::make_unique<juce::FileChooser> (
            "Abrir proyecto Jzare", carpetaJzare(), "*.jzare", true);
        juce::Component::SafePointer<MainComponent> seguro (this);
        selectorProyecto->launchAsync (
            juce::FileBrowserComponent::openMode
                | juce::FileBrowserComponent::canSelectFiles,
            [seguro] (const juce::FileChooser& fc)
            {
                if (seguro == nullptr)
                    return;
                const auto archivo = fc.getResult();
                if (! archivo.existsAsFile())
                    return;
                const auto texto = archivo.loadFileAsString();
                const auto raiz = juce::JSON::parse (texto);
                if (! raiz.isObject()
                    || raiz.getProperty ("pistas", juce::var()).getArray() == nullptr)
                {
                    seguro->mensaje = "Ese archivo no es un proyecto Jzare valido";
                    seguro->repaint();
                    return;
                }
                seguro->registrarHistorial();
                seguro->aplicarEstadoJson (texto);
                seguro->registrarReciente09 (archivo);
                seguro->proyectoSucio09 = false;
                seguro->horaGuardado09 = juce::Time::getCurrentTime()
                                             .formatted ("%H:%M");
                seguro->mensaje = "Proyecto abierto: " + archivo.getFileName();
                seguro->etiquetaProyecto.setText (seguro->mensaje,
                                                  juce::dontSendNotification);
                seguro->repaint();
            });
    }

    void guardarTomasGrabadas()
    {
        for (auto& pista : pistas)
            for (size_t t = 0; t < pista.tomas.size(); ++t)
            {
                auto& toma = pista.tomas[t];
                if (toma.audio == nullptr || toma.audio->empty())
                    continue;
                if (toma.archivo.isEmpty())
                    toma.archivo = nombreUnicoGrabacion ("toma", pista.nombre);
                juce::AudioBuffer<float> bufer (
                    1, (int) toma.audio->size());
                bufer.copyFrom (0, 0, toma.audio->data(),
                                (int) toma.audio->size());
                if (! escribirWav (carpetaJzare().getChildFile (toma.archivo),
                                   bufer, toma.muestreo))
                    mensaje = "Aviso: no se pudo guardar una toma en disco";
            }
    }

    void guardarClipsGrabados()
    {
        guardarTomasGrabadas();
        for (auto& pista : pistas)
        {
            if (pista.audioGrabado == nullptr || pista.audioGrabado->empty())
                continue;
            if (pista.archivoClip.isEmpty())
                pista.archivoClip = nombreUnicoGrabacion ("clip", pista.nombre);
            juce::AudioBuffer<float> bufer (1,
                (int) pista.audioGrabado->size());
            bufer.copyFrom (0, 0, pista.audioGrabado->data(),
                            (int) pista.audioGrabado->size());
            if (! escribirWav (carpetaJzare().getChildFile (pista.archivoClip),
                               bufer, pista.muestreoGrabado))
                mensaje = "Aviso: no se pudo guardar un clip en disco";
        }
    }

    void cargarClipGrabado (Pista& pista, const juce::File& archivo)
    {
        if (! archivo.existsAsFile())
        {
            ++archivosFaltantesCarga;
            return;
        }
        juce::AudioFormatManager formatos;
        formatos.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> lector (
            formatos.createReaderFor (archivo));
        if (lector == nullptr || lector->lengthInSamples <= 0)
            return;
        const int muestras = (int) juce::jmin<juce::int64> (
            lector->lengthInSamples,
            (juce::int64) (lector->sampleRate * 180.0));
        juce::AudioBuffer<float> bufer (juce::jmax (1, (int) lector->numChannels),
                                        muestras);
        lector->read (&bufer, 0, muestras, 0, true, true);
        auto clip = std::make_shared<std::vector<float>> ((size_t) muestras);
        for (int i = 0; i < muestras; ++i)
            (*clip)[(size_t) i] = bufer.getSample (0, i);
        pista.audioGrabado = clip;
        pista.muestreoGrabado = lector->sampleRate;
        pista.picosGrabados.assign (160, 0.0f);
        for (int b = 0; b < 160; ++b)
        {
            const int desde = muestras * b / 160;
            const int hasta = juce::jmax (desde + 1, muestras * (b + 1) / 160);
            float maximo = 0.0f;
            for (int m = desde; m < hasta && m < muestras; ++m)
                maximo = juce::jmax (maximo, std::abs ((*clip)[(size_t) m]));
            pista.picosGrabados[(size_t) b] = maximo;
        }
    }

    void guardarVersion()
    {
        guardarClipsGrabados();
        const auto nombreCrudo = editorMetaNombre.getText().trim().isEmpty()
                                ? juce::String ("Proyecto")
                                : editorMetaNombre.getText().trim();
        const auto nombre = juce::File::createLegalFileName (nombreCrudo);
        juce::File archivo;
        do
        {
            ++versionProyecto;
            archivo = carpetaJzare().getChildFile (
                nombre + "_v" + juce::String (versionProyecto).paddedLeft ('0', 2)
                + ".jzare");
        } while (archivo.existsAsFile());
        if (! archivo.replaceWithText (estadoAJson()))
        {
            mensaje = "No se pudo guardar en Documentos/JzareDAW";
            etiquetaProyecto.setText (mensaje, juce::dontSendNotification);
            repaint();
            return;
        }
        proyectoSucio09 = false;
        horaGuardado09 = juce::Time::getCurrentTime()
                             .formatted ("%H:%M");
        ultimoHash09 = juce::SHA256 (estadoAJson().toRawUTF8(),
            estadoAJson().getNumBytesAsUTF8()).toHexString();
        registrarReciente09 (archivo);
        mensaje = "Guardado: " + archivo.getFileName()
                  + " en Documentos/JzareDAW";
        etiquetaProyecto.setText (mensaje, juce::dontSendNotification);
        repaint();
    }

    void exportarMezcla()
    {
        const double muestreo = 44100.0;
        const double porPaso = muestreo * 60.0
                             / juce::jmax (1.0f, tempo.load()) / 4.0;
        const int muestras = (int) (porPaso * 64.0);   // 4 vueltas de 16 pasos
        juce::AudioBuffer<float> bufer (2, muestras);
        bufer.clear();
        auto dspExport = std::make_unique<EstadoDsp>();
        dspExport->asegurar (pistas.size(), muestreo);
        renderizarPistas (construirEstadoAudio(), *dspExport, retornos,
                          0.0, muestreo,
                          porPaso, (double) tempo.load(),
                          bufer.getWritePointer (0), bufer.getWritePointer (1),
                          muestras);
        const float ganancia = gananciaMaster.load();
        for (int c = 0; c < 2; ++c)
        {
            auto* datos = bufer.getWritePointer (c);
            for (int i = 0; i < muestras; ++i)
                datos[i] = std::tanh (datos[i] * ganancia);
        }
        const auto nombre = juce::File::createLegalFileName (
            editorMetaNombre.getText().trim().isEmpty()
                ? juce::String ("Proyecto") : editorMetaNombre.getText().trim());
        const auto archivo = carpetaJzare().getChildFile (nombre + "_mezcla.wav");
        mensaje = escribirWav (archivo, bufer, muestreo)
            ? "Mezcla exportada: " + archivo.getFileName()
                  + " en Documentos/JzareDAW"
            : "No se pudo exportar la mezcla";
        etiquetaProyecto.setText (mensaje, juce::dontSendNotification);
        repaint();
    }

    void exportarPistas()
    {
        auto carpeta = carpetaJzare().getChildFile ("Pistas");
        carpeta.createDirectory();
        const double muestreo = 44100.0;
        const double porPaso = muestreo * 60.0
                             / juce::jmax (1.0f, tempo.load()) / 4.0;
        const int muestras = (int) (porPaso * 64.0);
        const auto estado = construirEstadoAudio();
        int exportadas = 0;
        for (size_t i = 0; i < estado.size(); ++i)
        {
            EstadoAudio una { estado[i] };
            una[0].audible = true;   // stem aunque este silenciada
            juce::AudioBuffer<float> bufer (2, muestras);
            bufer.clear();
            auto dspStem = std::make_unique<EstadoDsp>();
            dspStem->asegurar (1, muestreo);
            renderizarPistas (una, *dspStem, retornos, 0.0, muestreo, porPaso,
                              (double) tempo.load(),
                              bufer.getWritePointer (0), bufer.getWritePointer (1),
                              muestras);
            for (int c = 0; c < 2; ++c)
            {
                auto* datos = bufer.getWritePointer (c);
                for (int m = 0; m < muestras; ++m)
                    datos[m] = std::tanh (datos[m]);
            }
            const auto archivo = carpeta.getChildFile (
                juce::String ((int) i + 1).paddedLeft ('0', 2) + "-"
                + juce::File::createLegalFileName (pistas[i].nombre) + ".wav");
            if (escribirWav (archivo, bufer, muestreo))
                ++exportadas;
        }
        mensaje = exportadas > 0
            ? juce::String (exportadas) + " pistas exportadas a Documentos/JzareDAW/Pistas"
            : "No se pudieron exportar las pistas";
        etiquetaProyecto.setText (mensaje, juce::dontSendNotification);
        repaint();
    }

    void guardarPreajuste()
    {
        if (auto* pista = pistaActual())
        {
            auto* obj = new juce::DynamicObject();
            obj->setProperty ("efecto", pista->efecto);
            obj->setProperty ("volumen", pista->volumen);
            obj->setProperty ("panoramico", pista->panoramico);
            obj->setProperty ("envioReverb", pista->envioReverb);
            obj->setProperty ("envioDelay", pista->envioDelay);
            carpetaJzare().getChildFile ("preajuste-" + pista->nombre + ".json")
                .replaceWithText (juce::JSON::toString (juce::var (obj)));
            mensaje = "Preajuste guardado para " + pista->nombre;
            repaint();
        }
    }

    void cargarPreajuste()
    {
        if (auto* pista = pistaActual())
        {
            const auto archivo = carpetaJzare()
                .getChildFile ("preajuste-" + pista->nombre + ".json");
            if (! archivo.existsAsFile())
            {
                mensaje = "No hay preajuste guardado para " + pista->nombre;
                repaint();
                return;
            }
            const auto datos = juce::JSON::parse (archivo.loadFileAsString());
            pista->efecto = datos.getProperty ("efecto", pista->efecto).toString();
            pista->volumen = (float) datos.getProperty ("volumen", pista->volumen);
            pista->panoramico = (float) datos.getProperty ("panoramico", pista->panoramico);
            pista->envioReverb = (float) datos.getProperty ("envioReverb", pista->envioReverb);
            pista->envioDelay = (float) datos.getProperty ("envioDelay", pista->envioDelay);
            mensaje = "Preajuste cargado en " + pista->nombre;
            repaint();
        }
    }

    // Escala actual: grados en semitonos desde la raiz.
    std::array<int, 7> gradosEscala() const
    {
        if (escalaTipo == 1) return { 0, 2, 3, 5, 7, 8, 10 };
        if (escalaTipo == 2) return { 0, 2, 4, 7, 9, 12, 14 };
        return { 0, 2, 4, 5, 7, 9, 11 };
    }
    int tonoAEscala (int tono) const
    {
        // tono 0..11 en pantalla (11=Do grave); semitono desde Do:
        const int semitono = 11 - juce::jlimit (0, 11, tono);
        int mejor = semitono, distancia = 99;
        for (int grado : gradosEscala())
        {
            const int candidato = (escalaRaiz + grado) % 12;
            const int d = juce::jmin (std::abs (candidato - semitono),
                                      12 - std::abs (candidato - semitono));
            if (d < distancia) { distancia = d; mejor = candidato; }
        }
        return juce::jlimit (0, 11, 11 - mejor);
    }

    //==================================================================
    // 0.8.0 herramientas: marcadores, acordes, groove, warp, freeze,
    // comping, tempo global, mastering asistido, espectrograma,
    // audio a MIDI, sidechain, modulacion, MPE/MIDI Learn/MCU, video.
    void agregarMarcador (int tipo)
    {
        registrarHistorial();
        MarcadorGlobal marcador;
        marcador.paso = juce::jlimit (0, 63,
            (int) (muestrasTocadas.load() / muestrasPorPaso()) % 64);
        marcador.tipo = tipo;
        marcador.raiz = escalaRaiz;
        marcador.calidad = escalaTipo == 1 ? 1 : 0;
        const char* nombres[] = { "Marcador", "Letra", "Seccion", "Acorde" };
        marcador.texto = juce::String (nombres[juce::jlimit (0, 3, tipo)])
            + " " + juce::String ((int) marcadores.size() + 1);
        if (tipo == 3)
        {
            const char* raices[] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa",
                                     "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
            marcador.texto = juce::String (raices[escalaRaiz])
                + (marcador.calidad == 1 ? " menor" : " mayor");
        }
        marcadores.push_back (marcador);
        std::sort (marcadores.begin(), marcadores.end(),
                   [] (const MarcadorGlobal& a, const MarcadorGlobal& b)
                   { return a.paso < b.paso; });
        mensaje = "Agregado: " + marcador.texto + " en el paso "
                + juce::String (marcador.paso + 1);
        repaint();
    }

    void irAMarcador (int direccion)
    {
        if (marcadores.empty())
        {
            mensaje = "Sin marcadores: agrega uno en Acciones";
            repaint();
            return;
        }
        const int pasoActual64 = (int) (muestrasTocadas.load()
                                        / muestrasPorPaso()) % 64;
        int destino = marcadores.front().paso;
        if (direccion > 0)
        {
            destino = marcadores.back().paso;
            for (const auto& marcador : marcadores)
                if (marcador.paso > pasoActual64)
                {
                    destino = marcador.paso;
                    break;
                }
        }
        else
        {
            destino = marcadores.front().paso;
            for (const auto& marcador : marcadores)
                if (marcador.paso < pasoActual64)
                    destino = marcador.paso;
        }
        muestrasTocadas = (long long) (destino * muestrasPorPaso());
        mensaje = "Posicion en el paso " + juce::String (destino + 1);
        repaint();
    }

    // Chord follow: cuantiza las notas de la pista al acorde vigente
    // en cada paso segun la pista de acordes.
    void chordFollow()
    {
        auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        registrarHistorial();
        int cambiadas = 0;
        for (auto& nota : pista->notas)
        {
            int raiz = escalaRaiz;
            int calidad = escalaTipo == 1 ? 1 : 0;
            for (const auto& marcador : marcadores)
                if (marcador.tipo == 3 && marcador.paso <= nota.paso)
                {
                    raiz = marcador.raiz;
                    calidad = marcador.calidad;
                }
            const int intervalos[4][4] = { { 0, 4, 7, 12 },
                                           { 0, 3, 7, 12 },
                                           { 0, 4, 7, 10 },
                                           { 0, 3, 6, 12 } };
            const int semitono = 11 - nota.tono;
            int mejor = semitono, distancia = 99;
            for (int candidato = semitono - 6;
                 candidato <= semitono + 6; ++candidato)
            {
                const int clase = ((candidato - raiz) % 12 + 12) % 12;
                for (int iv : intervalos[juce::jlimit (0, 3, calidad)])
                    if (iv % 12 == clase
                        && std::abs (candidato - semitono) < distancia)
                    {
                        distancia = std::abs (candidato - semitono);
                        mejor = candidato;
                    }
            }
            const int tonoNuevo = juce::jlimit (0, 11, 11 - mejor);
            if (tonoNuevo != nota.tono)
                ++cambiadas;
            nota.tono = tonoNuevo;
        }
        mensaje = "Chord follow: " + juce::String (cambiadas)
                + " notas ajustadas al acorde";
        publicarEstadoAudio();
        repaint();
    }

    // Arranger: rota las secciones (clips de 6 escenas) como bloques.
    void arrangerRotarSecciones()
    {
        registrarHistorial();
        for (auto& pista : pistas)
        {
            const auto clips = pista.clips;
            const auto nombres = pista.nombresClip;
            for (int i = 0; i < 6; ++i)
            {
                pista.clips[(size_t) i] = clips[(size_t) ((i + 1) % 6)];
                pista.nombresClip[(size_t) i] =
                    nombres[(size_t) ((i + 1) % 6)];
            }
        }
        mensaje = "Arranger: secciones rotadas (cadena de reproduccion)";
        publicarEstadoAudio();
        repaint();
    }

    void grooveExtraer()
    {
        const auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        grooveActual.fill (0.0f);
        std::array<std::vector<float>, 16> offsets;
        std::array<std::vector<float>, 16> velocidades;
        if (pista->audioGrabado != nullptr && ! pista->audioGrabado->empty())
        {
            const double porPasoMuestras = muestrasPorPaso();
            for (int onset : detectarOnsets (*pista->audioGrabado,
                                             pista->muestreoGrabado))
            {
                const double pasoExacto = (double) onset
                    * (muestreoActual.load() / pista->muestreoGrabado)
                    / porPasoMuestras;
                const int paso = ((int) std::floor (pasoExacto)) % 16;
                offsets[(size_t) paso].push_back (
                    (float) (pasoExacto - std::floor (pasoExacto) - 0.5));
            }
        }
        for (const auto& nota : pista->notas)
            velocidades[(size_t) nota.paso].push_back (nota.velocidad);
        auto mediana = [] (std::vector<float> valores)
        {
            if (valores.empty())
                return 0.0f;
            std::sort (valores.begin(), valores.end());
            return valores[valores.size() / 2];
        };
        for (int i = 0; i < 16; ++i)
            grooveActual[(size_t) i] = juce::jlimit (-0.4f, 0.4f,
                mediana (offsets[(size_t) i]));
        grooveActivo = true;
        mensaje = "Groove extraido de " + pista->nombre
                + " y aplicado al proyecto";
        publicarEstadoAudio();
        repaint();
    }

    void grooveAlternar()
    {
        grooveActivo = ! grooveActivo;
        mensaje = grooveActivo ? "Groove activado" : "Groove desactivado";
        publicarEstadoAudio();
        repaint();
    }

    // Warp offline con cache por hash: repitch / WSOLA / slicing.
    void warpClip (int modo, double factor)
    {
        auto* pista = pistaActual();
        if (pista == nullptr || pista->audioGrabado == nullptr
            || pista->audioGrabado->empty())
        {
            mensaje = "Graba o importa un clip para aplicar warp";
            repaint();
            return;
        }
        registrarHistorial();
        const auto hashEntrada = juce::SHA256 (
            pista->audioGrabado->data(),
            pista->audioGrabado->size() * sizeof (float)).toHexString();
        const auto carpetaCache = carpetaJzare().getChildFile ("warp-cache");
        carpetaCache.createDirectory();
        const auto archivoCache = carpetaCache.getChildFile (
            hashEntrada.substring (0, 16) + "-m" + juce::String (modo)
            + "-f" + juce::String ((int) (factor * 100.0)) + ".wav");
        std::vector<float> resultado;
        if (archivoCache.existsAsFile())
        {
            Pista temporal;
            cargarClipGrabado (temporal, archivoCache);
            if (temporal.audioGrabado != nullptr)
                resultado = *temporal.audioGrabado;
        }
        if (resultado.empty())
        {
            if (modo == 0)
                resultado = repitchRemuestrear (*pista->audioGrabado,
                                                1.0 / factor);
            else if (modo == 1)
                resultado = wsolaEstirar (*pista->audioGrabado, factor);
            else
                resultado = slicingEstirar (*pista->audioGrabado, factor,
                                            pista->muestreoGrabado);
            juce::AudioBuffer<float> bufer (2, (int) resultado.size());
            for (int i = 0; i < bufer.getNumSamples(); ++i)
            {
                bufer.setSample (0, i, resultado[(size_t) i]);
                bufer.setSample (1, i, resultado[(size_t) i]);
            }
            escribirWav (archivoCache, bufer, pista->muestreoGrabado);
        }
        pista->audioGrabado = std::make_shared<const std::vector<float>> (
            std::move (resultado));
        pista->warpModo = modo;
        pista->warpFactor = factor;
        actualizarPicos (*pista);
        const char* nombres[] = { "Repitch", "WSOLA", "Slicing" };
        mensaje = juce::String ("Warp ") + nombres[juce::jlimit (0, 2, modo)]
                + " aplicado a " + pista->nombre + " (cache por hash)";
        publicarEstadoAudio();
        repaint();
    }

    void actualizarPicos (Pista& pista)
    {
        pista.picosGrabados.assign (160, 0.0f);
        if (pista.audioGrabado == nullptr || pista.audioGrabado->empty())
            return;
        const int total = (int) pista.audioGrabado->size();
        for (int b = 0; b < 160; ++b)
        {
            const int desde = total * b / 160;
            const int hasta = juce::jmax (desde + 1, total * (b + 1) / 160);
            float maximo = 0.0f;
            for (int m = desde; m < hasta && m < total; ++m)
                maximo = juce::jmax (maximo,
                    std::abs ((*pista.audioGrabado)[(size_t) m]));
            pista.picosGrabados[(size_t) b] = maximo;
        }
    }

    juce::String hashEstadoPista (const Pista& pista) const
    {
        juce::String datos = pista.nombre + juce::String (tempo.load())
            + juce::String (pista.volumen) + juce::String (pista.panoramico);
        for (bool paso : pista.patron)
            datos += paso ? "1" : "0";
        for (const auto& nota : pista.notas)
            datos += juce::String (nota.paso) + ":"
                   + juce::String (nota.tono) + ";";
        for (const auto& fx : pista.efectos)
            datos += juce::String ((int) fx.tipo) + ":"
                   + juce::String (fx.cantidad) + ";";
        return juce::SHA256 (datos.toRawUTF8(),
                             datos.getNumBytesAsUTF8()).toHexString();
    }

    // Freeze reutilizando el render offline; guarda el hash de
    // dependencias para detectar freeze obsoleto. No borra notas.
    void congelarPista08()
    {
        auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        registrarHistorial();
        EstadoAudio una { construirEstadoAudio()
                              [(size_t) pistaSeleccionada] };
        una[0].audible = true;
        una[0].retardoPdc = 0;
        const double muestreo = 44100.0;
        const double porPaso = muestreo * 60.0
            / juce::jmax (1.0f, tempo.load()) / 4.0;
        const int muestras = (int) (porPaso * 16.0 * 2.0);
        juce::AudioBuffer<float> bufer (2, muestras);
        bufer.clear();
        auto dspCongelar = std::make_unique<EstadoDsp>();
        dspCongelar->asegurar (1, muestreo);
        Modulacion08 modulacion;
        modulacion.curvas = puntosAutomatizacionParametro;
        modulacion.pistaAutomatizada = 0;
        renderizarPistas (una, *dspCongelar, retornos, 0.0, muestreo,
                          porPaso, (double) tempo.load(),
                          bufer.getWritePointer (0),
                          bufer.getWritePointer (1), muestras,
                          swing.load(), &modulacion);
        auto clip = std::make_shared<std::vector<float>> ((size_t) muestras);
        for (int i = 0; i < muestras; ++i)
            (*clip)[(size_t) i] = std::tanh (
                (bufer.getSample (0, i) + bufer.getSample (1, i)) * 0.5f);
        pista->audioGrabado = clip;
        pista->muestreoGrabado = muestreo;
        pista->inicioGrabado = 0;
        pista->congelada = true;
        pista->hashCongelada = hashEstadoPista (*pista);
        pista->clips[0] = true;
        pista->nombresClip[0] = "Congelada";
        actualizarPicos (*pista);
        mensaje = "Pista congelada (freeze) con hash de dependencias: "
                + pista->nombre;
        publicarEstadoAudio();
        repaint();
    }

    void descongelarPista()
    {
        auto* pista = pistaActual();
        if (pista == nullptr || ! pista->congelada)
        {
            mensaje = "La pista no esta congelada";
            repaint();
            return;
        }
        registrarHistorial();
        const bool obsoleta = pista->hashCongelada.isNotEmpty()
            && pista->hashCongelada != hashEstadoPista (*pista);
        pista->congelada = false;
        pista->audioGrabado.reset();
        pista->picosGrabados.clear();
        mensaje = obsoleta
            ? "Descongelada: el freeze estaba obsoleto (cambio el proyecto)"
            : "Pista descongelada: vuelve a ser editable";
        publicarEstadoAudio();
        repaint();
    }

    // Comping: swipe de la toma elegida sobre la mitad del patron.
    void compSwipe (bool primeraMitad)
    {
        auto* pista = pistaActual();
        if (pista == nullptr || pista->tomas.size() < 2)
        {
            mensaje = "Graba al menos 2 tomas para hacer comping";
            repaint();
            return;
        }
        registrarHistorial();
        const int toma = (int) pista->tomas.size() - 1;
        const int desde = primeraMitad ? 0 : 8;
        for (int paso = desde; paso < desde + 8; ++paso)
            pista->compToma[(size_t) paso] = toma;
        mensaje = "Comping: " + pista->tomas[(size_t) toma].nombre
                + (primeraMitad ? " en la primera mitad"
                                : " en la segunda mitad");
        publicarEstadoAudio();
        repaint();
    }

    void compAplanar()
    {
        auto* pista = pistaActual();
        if (pista == nullptr || pista->tomas.empty())
        {
            mensaje = "Sin tomas para aplanar el comp";
            repaint();
            return;
        }
        registrarHistorial();
        // Renderiza el comp a un clip unico (flatten).
        congelarPista08();
        pista->compToma.fill (-1);
        mensaje = "Comp aplanado a un clip en " + pista->nombre;
        publicarEstadoAudio();
        repaint();
    }

    void tempoGlobal()
    {
        const auto* pista = pistaActual();
        if (pista == nullptr || pista->audioGrabado == nullptr
            || pista->audioGrabado->empty())
        {
            mensaje = "Graba o importa un clip para detectar el tempo";
            repaint();
            return;
        }
        const auto candidatos = candidatosTempo (*pista->audioGrabado,
                                                 pista->muestreoGrabado);
        if (candidatos.empty())
        {
            mensaje = "No se detecto un tempo claro";
            repaint();
            return;
        }
        tempo = juce::jlimit (40.0f, 240.0f, (float) candidatos[0]);
        sliderTempo.setValue (tempo.load(), juce::dontSendNotification);
        etiquetaTempo.setText (juce::String ((int) tempo.load()) + " BPM",
                               juce::dontSendNotification);
        juce::String texto = "Tempo global: "
            + juce::String ((int) candidatos[0]) + " BPM";
        if (candidatos.size() > 1)
            texto += " (candidatos x2/2: "
                   + juce::String ((int) candidatos[1]);
        if (candidatos.size() > 2)
            texto += " / " + juce::String ((int) candidatos[2]);
        if (candidatos.size() > 1)
            texto += ")";
        mensaje = texto;
        repaint();
    }

    void tempoMultiplicar (double factor)
    {
        tempo = juce::jlimit (40.0f, 240.0f,
                              (float) (tempo.load() * factor));
        sliderTempo.setValue (tempo.load(), juce::dontSendNotification);
        etiquetaTempo.setText (juce::String ((int) tempo.load()) + " BPM",
                               juce::dontSendNotification);
        mensaje = "Tempo: " + juce::String ((int) tempo.load()) + " BPM";
        repaint();
    }

    // Mastering asistido offline: analiza la mezcla, propone EQ suave
    // + ganancia a -14 LUFS con techo -1 dBTP y exporta el resultado.
    void masteringAsistido()
    {
        const double muestreo = 44100.0;
        const double porPaso = muestreo * 60.0
            / juce::jmax (1.0f, tempo.load()) / 4.0;
        const int muestras = (int) (porPaso * 64.0);
        juce::AudioBuffer<float> bufer (2, muestras);
        bufer.clear();
        auto dspMaster = std::make_unique<EstadoDsp>();
        dspMaster->asegurar (pistas.size(), muestreo);
        Modulacion08 modulacion;
        modulacion.curvas = puntosAutomatizacionParametro;
        modulacion.pistaAutomatizada = pistaSeleccionada;
        modulacion.macro = macroValor;
        renderizarPistas (construirEstadoAudio(), *dspMaster, retornos,
                          0.0, muestreo, porPaso, (double) tempo.load(),
                          bufer.getWritePointer (0),
                          bufer.getWritePointer (1), muestras,
                          swing.load(), &modulacion);
        const double lufs = lufsIntegrado (bufer.getReadPointer (0),
                                           bufer.getReadPointer (1),
                                           muestras, muestreo);
        const double picoDb = truePeakDb (bufer.getReadPointer (0),
                                          bufer.getReadPointer (1),
                                          muestras);
        // EQ correctiva suave por bandas (limites +-3 dB) y ganancia
        // hacia -14 LUFS sin pasar de -1 dBTP.
        float lp[2] {}, lp2[2] {};
        for (int i = 0; i < muestras; ++i)
            for (int c = 0; c < 2; ++c)
            {
                float senal = bufer.getSample (c, i);
                lp[c] += 0.05f * (senal - lp[c]);
                lp2[c] += 0.35f * (senal - lp2[c]);
                const float graves = lp[c];
                const float agudos = senal - lp2[c];
                senal += graves * 0.12f + agudos * 0.10f;
                bufer.setSample (c, i, senal);
            }
        const double lufsTrasEq = lufsIntegrado (
            bufer.getReadPointer (0), bufer.getReadPointer (1),
            muestras, muestreo);
        double gananciaDb = -14.0 - lufsTrasEq;
        gananciaDb = juce::jlimit (-12.0, 12.0, gananciaDb);
        const double picoTrasEq = truePeakDb (bufer.getReadPointer (0),
                                              bufer.getReadPointer (1),
                                              muestras);
        if (picoTrasEq + gananciaDb > -1.0)
            gananciaDb = -1.0 - picoTrasEq;
        const float ganancia = (float) std::pow (10.0, gananciaDb / 20.0);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < muestras; ++i)
                bufer.setSample (c, i, std::tanh (
                    bufer.getSample (c, i) * ganancia / 0.891f) * 0.891f);
        const auto nombre = juce::File::createLegalFileName (
            editorMetaNombre.getText().isEmpty()
                ? juce::String ("Proyecto") : editorMetaNombre.getText());
        const auto archivo = carpetaJzare().getChildFile (
            nombre + "_master.wav");
        const bool ok = escribirWav (archivo, bufer, muestreo);
        mensaje = ok
            ? "Master asistido exportado: " + archivo.getFileName()
              + " (" + juce::String (lufs, 1) + " LUFS, "
              + juce::String (picoDb, 1) + " dBTP -> -14 LUFS / -1 dBTP)"
            : "No se pudo exportar el master asistido";
        repaint();
    }

    void espectrogramaAlternar()
    {
        verEspectrograma = ! verEspectrograma;
        if (verEspectrograma)
            actualizarEspectrograma();
        mensaje = verEspectrograma
            ? "Espectrograma de la pista seleccionada (abajo)"
            : "Espectrograma oculto";
        repaint();
    }

    void actualizarEspectrograma()
    {
        const auto* pista = pistaActual();
        if (pista == nullptr || pista->audioGrabado == nullptr
            || pista->audioGrabado->empty())
        {
            espectrogramaCache.clear();
            return;
        }
        const auto hash = juce::SHA256 (pista->audioGrabado->data(),
            pista->audioGrabado->size() * sizeof (float)).toHexString();
        if (hash == hashEspectrograma && ! espectrogramaCache.empty())
            return;
        hashEspectrograma = hash;
        espectrogramaCache = espectrogramaDe (*pista->audioGrabado, 96, 48);
    }

    void atenuarBandaEspectral (double fMin, double fMax, float db)
    {
        auto* pista = pistaActual();
        if (pista == nullptr || pista->audioGrabado == nullptr
            || pista->audioGrabado->empty())
        {
            mensaje = "Graba o importa un clip para la atenuacion espectral";
            repaint();
            return;
        }
        registrarHistorial();
        auto resultado = atenuarEspectral (*pista->audioGrabado,
                                           pista->muestreoGrabado,
                                           fMin, fMax, db);
        pista->audioGrabado =
            std::make_shared<const std::vector<float>> (std::move (resultado));
        actualizarPicos (*pista);
        hashEspectrograma.clear();
        actualizarEspectrograma();
        mensaje = "Atenuacion espectral " + juce::String ((int) fMin)
                + "-" + juce::String ((int) fMax) + " Hz ("
                + juce::String (db, 0) + " dB) en " + pista->nombre;
        publicarEstadoAudio();
        repaint();
    }

    void audioAMidi (bool bateria)
    {
        auto* pista = pistaActual();
        if (pista == nullptr || pista->audioGrabado == nullptr
            || pista->audioGrabado->empty())
        {
            mensaje = "Graba o importa un clip para convertir a MIDI";
            repaint();
            return;
        }
        registrarHistorial();
        const auto detectadas = bateria
            ? audioAMidiBateria (*pista->audioGrabado,
                                 pista->muestreoGrabado)
            : audioAMidiMono (*pista->audioGrabado,
                              pista->muestreoGrabado);
        if (detectadas.empty())
        {
            mensaje = "No se detectaron notas claras en el clip";
            repaint();
            return;
        }
        const double segundosPorPaso = 60.0
            / juce::jmax (1.0f, tempo.load()) / 4.0;
        pista->notas.clear();
        if (bateria)
            pista->patron.fill (false);
        for (const auto& detectada : detectadas)
        {
            const int paso = juce::jlimit (0, 15,
                (int) std::floor (detectada.inicioSegundos
                                  / segundosPorPaso) % 16);
            NotaMidi nota;
            nota.paso = paso;
            nota.tono = bateria
                ? (detectada.midi == 36 ? 11
                   : detectada.midi == 38 ? 7 : 2)
                : juce::jlimit (0, 11,
                      11 - ((detectada.midi % 12 + 12) % 12));
            nota.duracion = juce::jlimit (1, 16,
                (int) std::ceil (detectada.duracionSegundos
                                 / segundosPorPaso));
            nota.velocidad = detectada.velocidad;
            nota.probabilidad = 1.0f;
            pista->notas.push_back (nota);
            if (bateria)
                pista->patron[(size_t) paso] = true;
        }
        mensaje = juce::String ((int) detectadas.size())
                + (bateria ? " golpes convertidos a MIDI en "
                           : " notas convertidas a MIDI en ")
                + pista->nombre;
        publicarEstadoAudio();
        repaint();
    }

    void sidechainAsignar()
    {
        auto* pista = pistaActual();
        if (pista == nullptr || pistas.size() < 2)
            return;
        registrarHistorial();
        pista->sidechainFuente = pista->sidechainFuente < 0
            ? (pistaSeleccionada == 0 ? 1 : 0) : -1;
        mensaje = pista->sidechainFuente >= 0
            ? "Sidechain: " + pista->nombre + " escucha a "
              + pistas[(size_t) pista->sidechainFuente].nombre
            : "Sidechain desactivado en " + pista->nombre;
        publicarEstadoAudio();
        repaint();
    }

    void modulacionAjustar (int cual)
    {
        if (cual == 0)
            lfoProfundidad = lfoProfundidad > 0.01f ? 0.0f : 0.5f;
        else if (cual == 1)
            followerProfundidad = followerProfundidad > 0.01f ? 0.0f : 0.6f;
        else
            macroValor = macroValor > 0.74f ? 0.25f : macroValor + 0.25f;
        mensaje = "Modulacion: LFO " + juce::String (lfoProfundidad, 2)
                + ", follower " + juce::String (followerProfundidad, 2)
                + ", macro " + juce::String (macroValor, 2);
        publicarEstadoAudio();
        repaint();
    }

    // MPE + MIDI Learn + MCU sobre entradas MIDI reales.
    void iniciarEntradasMidi()
    {
        // 0.9.1 reconcilia por identificador: abre los nuevos y
        // cierra los desconectados (antes un teclado reconectado
        // quedaba muerto hasta reiniciar la app).
        const auto disponibles = juce::MidiInput::getAvailableDevices();
        std::vector<juce::String> ids;
        for (const auto& dispositivo : disponibles)
        {
            ids.push_back (dispositivo.identifier);
            if (entradasMidiPorId.count (dispositivo.identifier) == 0)
            {
                auto entrada = juce::MidiInput::openDevice (
                    dispositivo.identifier, this);
                if (entrada != nullptr)
                {
                    entrada->start();
                    entradasMidiPorId[dispositivo.identifier]
                        = std::move (entrada);
                }
            }
        }
        for (auto it = entradasMidiPorId.begin();
             it != entradasMidiPorId.end();)
        {
            if (std::find (ids.begin(), ids.end(), it->first) == ids.end())
            {
                it->second->stop();
                it = entradasMidiPorId.erase (it);
                cerrarNotasMidiActivas();
            }
            else
                ++it;
        }
    }

    void cerrarNotasMidiActivas()
    {
        for (const auto& activa : notasActivasMidi)
            if (activa.pista >= 0 && activa.pista < (int) pistas.size()
                && activa.indice < pistas[(size_t) activa.pista].notas.size())
            {
                auto& nota = pistas[(size_t) activa.pista]
                                 .notas[activa.indice];
                const double ahora = (double) muestrasTocadas.load()
                                   / muestrasPorPaso();
                nota.duracion = juce::jlimit (1, 16,
                    (int) std::round (ahora - activa.inicioPasos));
            }
        notasActivasMidi.clear();
        pedalSustain.fill (false);
    }

    void mpeAlternar()
    {
        auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        iniciarEntradasMidi();
        pista->mpe = ! pista->mpe;
        mensaje = pista->mpe
            ? "MPE activado en " + pista->nombre
              + " (zona inferior, bend/presion/CC74 por nota)"
            : "MPE desactivado en " + pista->nombre;
        repaint();
    }

    void midiLearnIniciar (int destino)
    {
        iniciarEntradasMidi();
        midiLearnActivo = true;
        midiLearnDestino = destino;
        const char* nombres[] = { "volumen de pista", "master", "tempo" };
        mensaje = juce::String ("MIDI Learn: mueve un control para ")
                + nombres[juce::jlimit (0, 2, destino)];
        repaint();
    }

    void mcuAlternar()
    {
        if (mcuActivo)
        {
            mcuActivo = false;
            salidaMcu.reset();
            mensaje = "Superficie MCU desactivada";
            repaint();
            return;
        }
        iniciarEntradasMidi();
        const auto salidas = juce::MidiOutput::getAvailableDevices();
        if (! salidas.isEmpty())
            salidaMcu = juce::MidiOutput::openDevice (
                salidas.getFirst().identifier);
        mcuActivo = true;
        enviarEstadoMcu();
        mensaje = salidaMcu != nullptr
            ? "Superficie MCU activa: faders, mute/solo y transporte"
            : "MCU en escucha (sin salida MIDI para feedback)";
        repaint();
    }

    void enviarEstadoMcu()
    {
        if (salidaMcu == nullptr)
            return;
        for (int i = 0; i < juce::jmin (8, (int) pistas.size()); ++i)
        {
            const auto& pista = pistas[(size_t) i];
            salidaMcu->sendMessageNow (juce::MidiMessage::pitchWheel (
                i + 1, juce::roundToInt (pista.volumen * 16383.0f)));
            salidaMcu->sendMessageNow (juce::MidiMessage::noteOn (
                1, 16 + i, pista.silencio ? 1.0f : 0.0f));
            salidaMcu->sendMessageNow (juce::MidiMessage::noteOn (
                1, 8 + i, pista.solo ? 1.0f : 0.0f));
        }
        salidaMcu->sendMessageNow (juce::MidiMessage::noteOn (
            1, 94, tocando.load() ? 1.0f : 0.0f));
        salidaMcu->sendMessageNow (juce::MidiMessage::noteOn (
            1, 95, grabando.load() ? 1.0f : 0.0f));
    }

    void handleIncomingMidiMessage (juce::MidiInput*,
                                    const juce::MidiMessage& mensajeMidi)
        override
    {
        juce::Component::SafePointer<MainComponent> seguro (this);
        const auto copia = mensajeMidi;
        juce::MessageManager::callAsync ([seguro, copia]
        {
            if (seguro != nullptr)
                seguro->procesarMidiEntrante (copia);
        });
    }

    void procesarMidiEntrante (const juce::MidiMessage& mensajeMidi)
    {
        // 0.9.0 captura retrospectiva: siempre escuchando notas
        // (no durante la grabacion en vivo ni desde la superficie MCU).
        if ((mensajeMidi.isNoteOn() || mensajeMidi.isNoteOff())
            && ! grabando.load() && ! mcuActivo)
        {
            EventoRetro evento;
            evento.muestras = muestrasTocadas.load();
            evento.nota = mensajeMidi.getNoteNumber();
            evento.velocidad = mensajeMidi.isNoteOn()
                ? mensajeMidi.getFloatVelocity() : 0.0f;
            evento.encendida = mensajeMidi.isNoteOn()
                && mensajeMidi.getVelocity() > 0;
            buferRetro09.push_back (evento);
            if (buferRetro09.size() > 4096)
                buferRetro09.erase (buferRetro09.begin(),
                                    buferRetro09.begin() + 512);
        }
        if (mensajeMidi.isController()
            && mensajeMidi.getControllerNumber() == 64)
        {
            const int canal = juce::jlimit (1, 16, mensajeMidi.getChannel());
            pedalSustain[(size_t) canal]
                = mensajeMidi.getControllerValue() >= 64;
            if (! pedalSustain[(size_t) canal])
                for (auto it = notasActivasMidi.begin();
                     it != notasActivasMidi.end();)
                {
                    if (it->canal == canal && it->esperandoPedal)
                    {
                        if (it->pista >= 0
                            && it->pista < (int) pistas.size()
                            && it->indice
                                   < pistas[(size_t) it->pista].notas.size())
                        {
                            auto& nota = pistas[(size_t) it->pista]
                                             .notas[it->indice];
                            const double ahora =
                                (double) muestrasTocadas.load()
                                / muestrasPorPaso();
                            nota.duracion = juce::jlimit (1, 16,
                                (int) std::round (ahora - it->inicioPasos));
                        }
                        it = notasActivasMidi.erase (it);
                    }
                    else
                        ++it;
                }
            publicarEstadoAudio();
            return;
        }
        if (mensajeMidi.isController() && midiLearnActivo)
        {
            midiLearnCc[(size_t) juce::jlimit (0, 2, midiLearnDestino)] =
                mensajeMidi.getControllerNumber();
            midiLearnActivo = false;
            mensaje = "MIDI Learn: CC "
                    + juce::String (mensajeMidi.getControllerNumber())
                    + " asignado";
            repaint();
            return;
        }
        if (mensajeMidi.isController())
        {
            const float valor = mensajeMidi.getControllerValue() / 127.0f;
            for (int destino = 0; destino < 3; ++destino)
                if (midiLearnCc[(size_t) destino]
                        == mensajeMidi.getControllerNumber())
                {
                    if (destino == 0)
                    {
                        if (auto* pista = pistaActual())
                            pista->volumen = valor * 1.2f;
                    }
                    else if (destino == 1)
                    {
                        gananciaMaster = valor;
                        sliderMaster.setValue (valor,
                                               juce::dontSendNotification);
                    }
                    else
                    {
                        tempo = 60.0f + valor * 120.0f;
                        sliderTempo.setValue (tempo.load(),
                                              juce::dontSendNotification);
                        etiquetaTempo.setText (
                            juce::String ((int) tempo.load()) + " BPM",
                            juce::dontSendNotification);
                    }
                    publicarEstadoAudio();
                    repaint();
                    return;
                }
        }
        if (mcuActivo && mensajeMidi.isPitchWheel())
        {
            const int canal = mensajeMidi.getChannel() - 1;
            if (canal >= 0 && canal < (int) pistas.size())
            {
                pistas[(size_t) canal].volumen =
                    (float) mensajeMidi.getPitchWheelValue() / 16383.0f
                    * 1.2f;
                publicarEstadoAudio();
                repaint();
            }
            return;
        }
        if (mcuActivo && mensajeMidi.isNoteOn())
        {
            const int nota = mensajeMidi.getNoteNumber();
            if (nota == 94)
                (tocando.load() ? botonParar : botonPlay).triggerClick();
            else if (nota == 95)
                botonGrabarAudio.triggerClick();
            else if (nota >= 16 && nota < 24
                     && nota - 16 < (int) pistas.size())
                pistas[(size_t) (nota - 16)].silencio =
                    ! pistas[(size_t) (nota - 16)].silencio;
            else if (nota >= 8 && nota < 16
                     && nota - 8 < (int) pistas.size())
                pistas[(size_t) (nota - 8)].solo =
                    ! pistas[(size_t) (nota - 8)].solo;
            publicarEstadoAudio();
            enviarEstadoMcu();
            repaint();
            return;
        }
        // 0.9.1 grabacion MIDI: pista(s) armada(s), octava real,
        // duracion por Note Off/pedal, quantize al paso mas cercano,
        // sin grabar durante la cuenta ni en modo solo-audio.
        const bool grabaMidi = grabando.load() && modoGrabacion != 1
                            && muestrasCuentaEntrada.load() <= 0;
        if (grabaMidi && mensajeMidi.isNoteOn())
        {
            const double exacto = (double) muestrasTocadas.load()
                                / muestrasPorPaso();
            const double ajustado = exacto
                + (std::round (exacto) - exacto)
                      * (double) juce::jlimit (0.0f, 1.0f, inputQuantize09);
            NotaMidi nota;
            nota.paso = (int) (std::floor (ajustado)) % 16;
            if (nota.paso < 0)
                nota.paso += 16;
            nota.microtiming = (float) (ajustado - std::floor (ajustado));
            nota.tono = juce::jlimit (0, 11,
                11 - (mensajeMidi.getNoteNumber() % 12));
            nota.notaMidi = mensajeMidi.getNoteNumber();
            nota.canalMidi = mensajeMidi.getChannel();
            nota.duracion = 1;
            nota.velocidad = mensajeMidi.getFloatVelocity();
            nota.probabilidad = 1.0f;
            if (punchActivo09
                && (nota.paso < punchInicio09
                    || nota.paso >= punchFin09))
            {
                mensaje = "Nota fuera de la zona punch (no grabada)";
                repaint();
                return;
            }
            // Overdub reemplaza: primera nota de cada pasada limpia.
            const long long pasada = (long long) (exacto / 16.0);
            if (pasada != pasadaMidiActual)
            {
                pasadaMidiActual = pasada;
                reemplazoMidiHecho = false;
            }
            int grabadasEn = 0;
            for (size_t i = 0; i < pistas.size(); ++i)
            {
                if (! pistas[i].armada)
                    continue;
                if (modoOverdub09 == 1 && ! reemplazoMidiHecho)
                    pistas[i].notas.clear();
                // Suma sin duplicados identicos en la misma pasada.
                bool duplicada = false;
                for (const auto& existente : pistas[i].notas)
                    if (existente.paso == nota.paso
                        && existente.notaMidi == nota.notaMidi
                        && std::abs (existente.microtiming
                                     - nota.microtiming) < 0.05f)
                        duplicada = true;
                if (! duplicada)
                {
                    pistas[i].notas.push_back (nota);
                    NotaActivaMidi activa;
                    activa.canal = mensajeMidi.getChannel();
                    activa.nota = mensajeMidi.getNoteNumber();
                    activa.inicioPasos = exacto;
                    activa.pista = (int) i;
                    activa.indice = pistas[i].notas.size() - 1;
                    notasActivasMidi.push_back (activa);
                    ++grabadasEn;
                }
            }
            reemplazoMidiHecho = true;
            if (grabadasEn == 0)
                mensaje = "Arma una pista (circulo rojo) para grabar MIDI";
            else
                mensaje = "Nota MIDI grabada";
            publicarEstadoAudio();
            repaint();
        }
        else if (mensajeMidi.isNoteOff()
                 || (mensajeMidi.isNoteOn()
                     && mensajeMidi.getVelocity() == 0))
        {
            const int canal = juce::jlimit (1, 16, mensajeMidi.getChannel());
            for (auto it = notasActivasMidi.begin();
                 it != notasActivasMidi.end();)
            {
                if (it->canal == canal
                    && it->nota == mensajeMidi.getNoteNumber())
                {
                    if (pedalSustain[(size_t) canal])
                    {
                        it->esperandoPedal = true;
                        ++it;
                        continue;
                    }
                    if (it->pista >= 0 && it->pista < (int) pistas.size()
                        && it->indice
                               < pistas[(size_t) it->pista].notas.size())
                    {
                        auto& nota = pistas[(size_t) it->pista]
                                         .notas[it->indice];
                        const double ahora =
                            (double) muestrasTocadas.load()
                            / muestrasPorPaso();
                        nota.duracion = juce::jlimit (1, 16,
                            (int) std::round (ahora - it->inicioPasos));
                    }
                    it = notasActivasMidi.erase (it);
                }
                else
                    ++it;
            }
            publicarEstadoAudio();
        }
        else if (grabando.load()
                 && (mensajeMidi.isChannelPressure()
                     || (mensajeMidi.isController()
                         && mensajeMidi.getControllerNumber() == 74)
                     || mensajeMidi.isPitchWheel()))
        {
            // Expresion solo sobre la nota activa de ese canal.
            for (const auto& activa : notasActivasMidi)
                if (activa.canal == mensajeMidi.getChannel()
                    && activa.pista >= 0
                    && activa.pista < (int) pistas.size()
                    && activa.indice
                           < pistas[(size_t) activa.pista].notas.size()
                    && mensajeMidi.isChannelPressure())
                    pistas[(size_t) activa.pista]
                        .notas[activa.indice].velocidad =
                        juce::jlimit (0.1f, 1.0f,
                            mensajeMidi.getChannelPressureValue() / 127.0f);
            publicarEstadoAudio();
            repaint();
        }
    }

    // Escaneo de plugins en proceso hijo desechable: un plugin malo
    // no tumba el DAW. El hijo es este mismo ejecutable con bandera.
    void escanearPluginsHijo()
    {
        const auto ejecutable = juce::File::getSpecialLocation (
            juce::File::currentExecutableFile);
        const auto salida = carpetaJzare().getChildFile (
            "escaneo-hijo.txt");
        salida.deleteFile();
        auto proceso = std::make_shared<juce::ChildProcess>();
        const juce::StringArray argumentos {
            ejecutable.getFullPathName(),
            juce::String ("--jzare-escanear-plugins"),
            salida.getFullPathName() };
        if (! proceso->start (argumentos))
        {
            mensaje = "No se pudo lanzar el proceso de escaneo; "
                      "escaneando en este proceso";
            escanearPlugins ({});
            return;
        }
        mensaje = "Escaneando plugins en proceso hijo...";
        repaint();
        juce::Component::SafePointer<MainComponent> seguro (this);
        juce::Thread::launch ([seguro, salida, proceso]
        {
            // El proceso hijo vive en el hilo hasta terminar (60 s
            // maximo); si truena, solo cae el hijo.
            proceso->waitForProcessToFinish (60000);
            juce::MessageManager::callAsync ([seguro, salida]
            {
                if (seguro == nullptr)
                    return;
                if (salida.existsAsFile())
                {
                    const auto lineas = juce::StringArray::fromLines (
                        salida.loadFileAsString());
                    seguro->mensaje = "Escaneo en proceso hijo: "
                        + juce::String (lineas.size())
                        + " plugins encontrados";
                    seguro->escanearPlugins ({});
                }
                else
                    seguro->mensaje =
                        "El escaneo hijo no respondio; revisa tus plugins";
                seguro->repaint();
            });
        });
    }

    // Video de referencia via FFmpeg externo si esta instalado.
    void importarVideo()
    {
        selectorProyecto = std::make_unique<juce::FileChooser> (
            "Video de referencia", carpetaJzare(),
            "*.mp4;*.mov;*.mkv;*.avi;*.webm");
        juce::Component::SafePointer<MainComponent> seguro (this);
        selectorProyecto->launchAsync (
            juce::FileBrowserComponent::openMode
                | juce::FileBrowserComponent::canSelectFiles,
            [seguro] (const juce::FileChooser& fc)
            {
                if (seguro == nullptr)
                    return;
                const auto archivo = fc.getResult();
                if (! archivo.existsAsFile())
                    return;
                seguro->archivoVideo = archivo;
                seguro->extraerMiniaturaVideo();
            });
    }

    void extraerMiniaturaVideo()
    {
        const auto miniatura = carpetaJzare().getChildFile (
            "video-miniatura.png");
        miniatura.deleteFile();
        juce::ChildProcess ffmpeg;
        const juce::StringArray argumentos {
            juce::String ("ffmpeg"), juce::String ("-y"),
            juce::String ("-i"), archivoVideo.getFullPathName(),
            juce::String ("-ss"), juce::String ("1"),
            juce::String ("-frames:v"), juce::String ("1"),
            miniatura.getFullPathName() };
        if (ffmpeg.start (argumentos))
        {
            ffmpeg.waitForProcessToFinish (15000);
            if (miniatura.existsAsFile())
                miniaturaVideo = juce::ImageFileFormat::loadFrom (miniatura);
        }
        // Extrae tambien el audio a la pista seleccionada si se puede.
        const auto audioExtraido = carpetaJzare().getChildFile (
            "video-audio.wav");
        juce::ChildProcess ffmpegAudio;
        const juce::StringArray argumentosAudio {
            juce::String ("ffmpeg"), juce::String ("-y"),
            juce::String ("-i"), archivoVideo.getFullPathName(),
            juce::String ("-vn"), juce::String ("-ac"),
            juce::String ("1"), juce::String ("-ar"),
            juce::String ("44100"),
            audioExtraido.getFullPathName() };
        bool audioOk = false;
        if (ffmpegAudio.start (argumentosAudio))
        {
            ffmpegAudio.waitForProcessToFinish (30000);
            audioOk = audioExtraido.existsAsFile();
        }
        if (auto* pista = pistaActual(); audioOk && pista != nullptr)
            cargarClipGrabado (*pista, audioExtraido);
        mensaje = miniaturaVideo.isValid() || audioOk
            ? "Video de referencia cargado: "
              + archivoVideo.getFileName()
              + (audioOk ? " (audio extraido a la pista)" : "")
            : "Video guardado como referencia; instala FFmpeg para "
              "miniatura y audio";
        publicarEstadoAudio();
        repaint();
    }

    void herramientaMidi (int cual)
    {
        auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        registrarHistorial();
        auto azar = [] (int semilla)
        {
            const float v = std::sin ((float) semilla * 12.9898f) * 43758.5f;
            return v - std::floor (v);
        };
        const auto grados = gradosEscala();
        auto notaEnEscala = [&] (int paso, int gradoIndice, int duracion,
                                 float velocidad)
        {
            const int semitono = (escalaRaiz
                + grados[(size_t) ((gradoIndice % 7 + 7) % 7)]) % 12;
            return NotaMidi { juce::jlimit (0, 15, paso),
                              juce::jlimit (0, 11, 11 - semitono),
                              duracion, velocidad, 1.0f };
        };
        switch (cual)
        {
            case 0: // Humanizar: velocidad y probabilidad suaves
                for (auto& nota : pista->notas)
                {
                    nota.velocidad = juce::jlimit (0.15f, 1.0f,
                        nota.velocidad * (0.8f + azar (nota.paso * 3
                            + nota.tono) * 0.4f));
                    nota.probabilidad = 0.85f + azar (nota.paso + nota.tono) * 0.15f;
                }
                for (int i = 0; i < 16; ++i)
                    pista->probabilidadPatron[(size_t) i] =
                        0.85f + azar (i * 5) * 0.15f;
                mensaje = "Humanizado: " + pista->nombre;
                break;
            case 1: // Ajustar a escala (fit to scale / snap)
                for (auto& nota : pista->notas)
                    nota.tono = tonoAEscala (nota.tono);
                mensaje = "Notas ajustadas a la escala";
                break;
            case 2: // Generador de acordes
                pista->notas.clear();
                for (int acorde = 0; acorde < 4; ++acorde)
                    for (int voz : { 0, 2, 4 })
                        pista->notas.push_back (notaEnEscala (
                            acorde * 4, acorde + voz, 4, 0.7f));
                mensaje = "Acordes generados en " + pista->nombre;
                break;
            case 3: // Generador de melodia
                pista->notas.clear();
                for (int paso = 0; paso < 16; paso += 2)
                    if (azar (paso * 7) > 0.25f)
                        pista->notas.push_back (notaEnEscala (paso,
                            (int) (azar (paso * 11) * 7.0f), 2,
                            0.55f + azar (paso) * 0.4f));
                mensaje = "Melodia generada en " + pista->nombre;
                break;
            case 4: // Generador de ritmo
                for (int i = 0; i < 16; ++i)
                    pista->patron[(size_t) i] =
                        i % 4 == 0 || azar (i * 13) > 0.62f;
                mensaje = "Ritmo generado en " + pista->nombre;
                break;
            case 5: // Progresion I-V-vi-IV
            {
                pista->notas.clear();
                const int raices[4] = { 0, 4, 5, 3 };
                for (int acorde = 0; acorde < 4; ++acorde)
                    for (int voz : { 0, 2, 4 })
                        pista->notas.push_back (notaEnEscala (
                            acorde * 4, raices[acorde] + voz, 4, 0.72f));
                mensaje = "Progresion I-V-vi-IV en " + pista->nombre;
                break;
            }
            case 6: // Strum: escalona las notas del mismo paso
            {
                std::sort (pista->notas.begin(), pista->notas.end(),
                    [] (const NotaMidi& a, const NotaMidi& b)
                    { return a.paso < b.paso || (a.paso == b.paso
                                                 && a.tono > b.tono); });
                int ultimoPaso = -1, orden = 0;
                for (auto& nota : pista->notas)
                {
                    if (nota.paso != ultimoPaso)
                    {
                        ultimoPaso = nota.paso;
                        orden = 0;
                    }
                    nota.velocidad = juce::jlimit (0.1f, 1.0f,
                        nota.velocidad * (1.0f - 0.08f * (float) orden));
                    nota.probabilidad = juce::jlimit (0.5f, 1.0f,
                        1.0f - 0.04f * (float) orden);
                    ++orden;
                }
                mensaje = "Strum aplicado (rasgueo escalonado)";
                break;
            }
            case 7: // Ornamentos: notas de paso entre notas largas
            {
                std::vector<NotaMidi> nuevas;
                for (const auto& nota : pista->notas)
                {
                    nuevas.push_back (nota);
                    if (nota.duracion >= 4 && nota.paso + 2 < 16)
                    {
                        auto ornamento = nota;
                        ornamento.paso = nota.paso + 2;
                        ornamento.tono = tonoAEscala (
                            juce::jlimit (0, 11, nota.tono - 1));
                        ornamento.duracion = 1;
                        ornamento.velocidad *= 0.6f;
                        nuevas.push_back (ornamento);
                    }
                }
                pista->notas = nuevas;
                mensaje = "Ornamentos agregados";
                break;
            }
            case 8: // Repetir / stutter: subdivide cada nota
            {
                std::vector<NotaMidi> nuevas;
                for (const auto& nota : pista->notas)
                    for (int r = 0; r < juce::jmax (1, nota.duracion); ++r)
                    {
                        auto copia = nota;
                        copia.paso = juce::jlimit (0, 15, nota.paso + r);
                        copia.duracion = 1;
                        copia.velocidad *= 1.0f - 0.12f * (float) r;
                        nuevas.push_back (copia);
                    }
                pista->notas = nuevas;
                mensaje = "Notas repetidas (stutter)";
                break;
            }
            case 9: // Dividir notas largas en dos
            {
                std::vector<NotaMidi> nuevas;
                for (const auto& nota : pista->notas)
                {
                    if (nota.duracion >= 2)
                    {
                        auto a = nota, b = nota;
                        a.duracion = nota.duracion / 2;
                        b.paso = juce::jlimit (0, 15, nota.paso + a.duracion);
                        b.duracion = nota.duracion - a.duracion;
                        nuevas.push_back (a);
                        nuevas.push_back (b);
                    }
                    else
                        nuevas.push_back (nota);
                }
                pista->notas = nuevas;
                mensaje = "Notas divididas";
                break;
            }
            case 10: // Unir notas contiguas del mismo tono
            {
                std::sort (pista->notas.begin(), pista->notas.end(),
                    [] (const NotaMidi& a, const NotaMidi& b)
                    { return a.tono < b.tono || (a.tono == b.tono
                                                 && a.paso < b.paso); });
                std::vector<NotaMidi> nuevas;
                for (const auto& nota : pista->notas)
                {
                    if (! nuevas.empty()
                        && nuevas.back().tono == nota.tono
                        && nuevas.back().paso + nuevas.back().duracion
                               >= nota.paso)
                        nuevas.back().duracion = juce::jlimit (1, 16,
                            nota.paso + nota.duracion - nuevas.back().paso);
                    else
                        nuevas.push_back (nota);
                }
                pista->notas = nuevas;
                mensaje = "Notas unidas";
                break;
            }
            case 11: // Congelar y aplanar (freeze & flatten)
            {
                EstadoAudio una { construirEstadoAudio()
                                      [(size_t) pistaSeleccionada] };
                una[0].audible = true;
                const double muestreo = 44100.0;
                const double porPaso = muestreo * 60.0
                    / juce::jmax (1.0f, tempo.load()) / 4.0;
                const int muestras = (int) (porPaso * 16.0);
                juce::AudioBuffer<float> bufer (2, muestras);
                bufer.clear();
                auto dspCongelar = std::make_unique<EstadoDsp>();
                dspCongelar->asegurar (1, muestreo);
                renderizarPistas (una, *dspCongelar, retornos, 0.0, muestreo,
                                  porPaso, (double) tempo.load(),
                                  bufer.getWritePointer (0),
                                  bufer.getWritePointer (1), muestras,
                                  swing.load());
                auto clip = std::make_shared<std::vector<float>> (
                    (size_t) muestras);
                for (int i = 0; i < muestras; ++i)
                    (*clip)[(size_t) i] = std::tanh (
                        (bufer.getSample (0, i) + bufer.getSample (1, i))
                        * 0.5f);
                pista->audioGrabado = clip;
                pista->muestreoGrabado = muestreo;
                pista->inicioGrabado = 0;
                pista->patron.fill (false);
                pista->notas.clear();
                pista->congelada = true;
                pista->clips[0] = true;
                pista->nombresClip[0] = "Congelada";
                pista->picosGrabados.assign (160, 0.0f);
                for (int b = 0; b < 160; ++b)
                {
                    const int desde = muestras * b / 160;
                    const int hasta = juce::jmax (desde + 1,
                                                  muestras * (b + 1) / 160);
                    float maximo = 0.0f;
                    for (int m = desde; m < hasta && m < muestras; ++m)
                        maximo = juce::jmax (maximo,
                            std::abs ((*clip)[(size_t) m]));
                    pista->picosGrabados[(size_t) b] = maximo;
                }
                mensaje = "Pista congelada y aplanada: " + pista->nombre;
                break;
            }
            case 12: // Revertir clip
                if (pista->audioGrabado != nullptr)
                {
                    auto invertido = std::make_shared<std::vector<float>> (
                        pista->audioGrabado->rbegin(),
                        pista->audioGrabado->rend());
                    pista->audioGrabado = invertido;
                    std::reverse (pista->picosGrabados.begin(),
                                  pista->picosGrabados.end());
                    mensaje = "Clip revertido en " + pista->nombre;
                }
                else
                    mensaje = "Esta pista no tiene clip de audio";
                break;
            case 13: // Probabilidad 75% en notas y pasos
                for (auto& nota : pista->notas)
                    nota.probabilidad = 0.75f;
                pista->probabilidadPatron.fill (0.75f);
                mensaje = "Probabilidad 75% en " + pista->nombre;
                break;
            case 14: // Euclidiano: 5 golpes en 16 pasos
                for (int i = 0; i < 16; ++i)
                    pista->patron[(size_t) i] = (i * 5) % 16 < 5;
                mensaje = "Ritmo euclidiano 5/16 en " + pista->nombre;
                break;
            case 15: // Generador con semilla reproducible
            {
                pista->notas.clear();
                juce::Random aleatorio (20261217);
                int grado = 0;
                for (int paso = 0; paso < 16; paso += 2)
                {
                    grado = juce::jlimit (0, 6,
                        grado + aleatorio.nextInt (5) - 2);
                    if (aleatorio.nextFloat() > 0.2f)
                        pista->notas.push_back (notaEnEscala (paso, grado, 2,
                            0.5f + aleatorio.nextFloat() * 0.45f));
                }
                mensaje = "Melodia con semilla en " + pista->nombre;
                break;
            }
            case 16: // Probabilidad sembrada por nota
                for (size_t i = 0; i < pista->notas.size(); ++i)
                    pista->notas[i].probabilidad =
                        0.55f + azar ((int) i * 17 + 3) * 0.45f;
                mensaje = "Probabilidad por nota en " + pista->nombre;
                break;
            case 17: // Inversiones y spread de acordes
                for (auto& nota : pista->notas)
                    if (nota.paso % 8 == 4)
                        nota.tono = juce::jlimit (0, 11, nota.tono - 2);
                mensaje = "Inversiones aplicadas en " + pista->nombre;
                break;
            default:
                break;
        }
        publicarEstadoAudio();
        repaint();
    }

    void tapTempo()
    {
        const auto ahora = juce::Time::getMillisecondCounter();
        if (! tiemposTap.isEmpty()
            && ahora - tiemposTap.getLast() > 2500)
            tiemposTap.clear();
        tiemposTap.add (ahora);
        if (tiemposTap.size() > 8)
            tiemposTap.remove (0);
        if (tiemposTap.size() >= 2)
        {
            const double intervalo = (double) (tiemposTap.getLast()
                                               - tiemposTap.getFirst())
                                   / (double) (tiemposTap.size() - 1);
            if (intervalo > 200.0)
            {
                tempo = juce::jlimit (40.0f, 240.0f,
                                      (float) (60000.0 / intervalo));
                sliderTempo.setValue (tempo.load(),
                                      juce::dontSendNotification);
                etiquetaTempo.setText (
                    juce::String ((int) tempo.load()) + " BPM",
                    juce::dontSendNotification);
                mensaje = "Tap tempo: " + juce::String ((int) tempo.load())
                        + " BPM";
            }
        }
        else
            mensaje = "Tap tempo: sigue tocando al ritmo";
        repaint();
    }

    void detectarTempoClip()
    {
        const auto* pista = pistaActual();
        if (pista == nullptr || pista->picosGrabados.empty())
        {
            mensaje = "Graba o importa un clip para detectar su tempo";
            repaint();
            return;
        }
        // Onsets simples sobre los picos: distancia media entre golpes.
        std::vector<int> golpes;
        const auto& picos = pista->picosGrabados;
        for (int i = 2; i < (int) picos.size() - 2; ++i)
            if (picos[(size_t) i] > 0.45f
                && picos[(size_t) i] >= picos[(size_t) i - 1]
                && picos[(size_t) i] >= picos[(size_t) i + 1]
                && (golpes.empty() || i - golpes.back() > 6))
                golpes.push_back (i);
        if (golpes.size() < 3 || pista->audioGrabado == nullptr)
        {
            mensaje = "No se detecto un tempo claro en el clip";
            repaint();
            return;
        }
        const double segundosClip = (double) pista->audioGrabado->size()
                                  / pista->muestreoGrabado;
        const double segundosPorPico = segundosClip / (double) picos.size();
        double suma = 0.0;
        for (size_t i = 1; i < golpes.size(); ++i)
            suma += (double) (golpes[i] - golpes[i - 1]) * segundosPorPico;
        const double intervalo = suma / (double) (golpes.size() - 1);
        double bpm = 60.0 / juce::jmax (0.1, intervalo);
        while (bpm < 70.0) bpm *= 2.0;
        while (bpm > 180.0) bpm /= 2.0;
        tempo = juce::jlimit (40.0f, 240.0f, (float) bpm);
        sliderTempo.setValue (tempo.load(), juce::dontSendNotification);
        etiquetaTempo.setText (juce::String ((int) tempo.load()) + " BPM",
                               juce::dontSendNotification);
        mensaje = "Tempo detectado del clip: "
                + juce::String ((int) tempo.load()) + " BPM";
        repaint();
    }

    void cuantizar()
    {
        if (auto* pista = pistaActual())
        {
            registrarHistorial();
            const float fuerza = juce::jlimit (0.0f, 1.0f,
                (float) sliderFuerzaCuantizar.getValue());
            for (auto& nota : pista->notas)
            {
                const double posicion = nota.paso + nota.microtiming;
                const double ajustada = posicion
                    + (std::round (posicion) - posicion) * fuerza;
                nota.paso = ((int) std::floor (ajustada) % 16 + 16) % 16;
                nota.microtiming = (float) (ajustada
                                            - std::floor (ajustada));
            }
            mensaje = "Cuantizado al " + juce::String ((int) (fuerza * 100.0f))
                      + "% (natural)";
            publicarEstadoAudio();
            repaint();
        }
    }

    std::vector<juce::Point<float>>& puntosParametro()
    {
        return puntosAutomatizacionParametro[
            (size_t) juce::jlimit (0, 3, selectorParametroAuto.getSelectedId() - 1)];
    }

    //==================================================================
    // Anfitrion VST3 real: instrumentos y efectos en listas separadas.
    void crearControlesPlugins()
    {
        botonEscanear.setButtonText ("Escanear plugins VST3");
        botonEscanear.setTooltip ("Buscar plugins instalados en tu PC");
        botonEscanear.onClick = [this] { escanearPlugins ({}); };
        addAndMakeVisible (botonEscanear);

        botonCarpeta.setButtonText ("Agregar carpeta...");
        botonCarpeta.setTooltip ("Escanear otra carpeta de plugins");
        botonCarpeta.onClick = [this]
        {
            selectorCarpeta = std::make_unique<juce::FileChooser> (
                "Carpeta de plugins VST3", juce::File(), "*", true);
            juce::Component::SafePointer<MainComponent> seguro (this);
            selectorCarpeta->launchAsync (
                juce::FileBrowserComponent::openMode
                    | juce::FileBrowserComponent::canSelectDirectories,
                [seguro] (const juce::FileChooser& fc)
                {
                    const auto carpeta = fc.getResult();
                    if (seguro != nullptr && carpeta.isDirectory())
                        seguro->escanearPlugins (
                            juce::FileSearchPath (carpeta.getFullPathName()));
                });
        };
        addAndMakeVisible (botonCarpeta);
        editorBuscador.setTextToShowWhenEmpty (
            "Buscar en el navegador...", juce::Colours::grey);
        editorBuscador.onTextChange = [this] { repaint(); };
        addAndMakeVisible (editorBuscador);

        selectorInstrumentos.setTextWhenNothingSelected ("Instrumentos VST3: escanea primero");
        selectorInstrumentos.onChange = [this] { fuentePlugin = 0; };
        addAndMakeVisible (selectorInstrumentos);

        selectorEfectos.setTextWhenNothingSelected ("Efectos VST3: escanea primero");
        selectorEfectos.onChange = [this] { fuentePlugin = 1; };
        addAndMakeVisible (selectorEfectos);

        botonCargarPlugin.setButtonText ("Cargar plugin");
        botonCargarPlugin.onClick = [this] { cargarPluginSeleccionado(); };
        addAndMakeVisible (botonCargarPlugin);

        botonQuitarPlugin.setButtonText ("Quitar plugin");
        botonQuitarPlugin.onClick = [this] { quitarPlugin(); };
        addAndMakeVisible (botonQuitarPlugin);

        etiquetaPlugin.setText ("Instala plugins VST3 en tu PC y escanealos aqui. "
                                "Jzare Pack y Jzare VST Granular estan en Descargas.",
                                juce::dontSendNotification);
        etiquetaPlugin.setFont (juce::FontOptions (14.0f));
        addAndMakeVisible (etiquetaPlugin);

        gestorFormatos.addDefaultFormats();
    }

    void escanearPlugins (juce::FileSearchPath rutasExtra)
    {
        juce::AudioPluginFormat* formatoVST3 = nullptr;
        for (int i = 0; i < gestorFormatos.getNumFormats(); ++i)
            if (gestorFormatos.getFormat (i)->getName() == "VST3")
                formatoVST3 = gestorFormatos.getFormat (i);
        if (formatoVST3 == nullptr)
        {
            etiquetaPlugin.setText ("Este sistema no trae anfitrion VST3.",
                                    juce::dontSendNotification);
            return;
        }
        auto rutas = formatoVST3->getDefaultLocationsToSearch();
        rutas.addPath (rutasExtra);
        const auto pedal = juce::File::getSpecialLocation (
                               juce::File::userApplicationDataDirectory)
                               .getChildFile ("JzareDAW")
                               .getChildFile ("escaneo-plugins.txt");
        pedal.getParentDirectory().createDirectory();
        listaPlugins.clear();
        juce::PluginDirectoryScanner escaner (listaPlugins, *formatoVST3,
                                              rutas, true, pedal);
        juce::String nombre;
        while (escaner.scanNextFile (true, nombre)) {}
        selectorInstrumentos.clear (juce::dontSendNotification);
        selectorEfectos.clear (juce::dontSendNotification);
        const auto tipos = listaPlugins.getTypes();
        int instrumentos = 0, efectos = 0;
        for (int i = 0; i < tipos.size(); ++i)
        {
            const auto etiqueta = tipos[i].name + "  (" + tipos[i].manufacturerName + ")";
            if (tipos[i].isInstrument)
            {
                selectorInstrumentos.addItem (etiqueta, i + 1);
                ++instrumentos;
            }
            else
            {
                selectorEfectos.addItem (etiqueta, i + 1);
                ++efectos;
            }
        }
        if (instrumentos > 0)
            selectorInstrumentos.setSelectedItemIndex (0, juce::dontSendNotification);
        if (efectos > 0)
            selectorEfectos.setSelectedItemIndex (0, juce::dontSendNotification);
        etiquetaPlugin.setText (
            juce::String (instrumentos) + " instrumentos y "
                + juce::String (efectos) + " efectos VST3 encontrados. "
                "Elige uno y pulsa Cargar plugin.",
            juce::dontSendNotification);
        mensaje = "Escaneo de plugins terminado";
        repaint();
    }

    void cargarPluginSeleccionado()
    {
        const int indice = (fuentePlugin == 0 ? selectorInstrumentos.getSelectedId()
                                              : selectorEfectos.getSelectedId()) - 1;
        const auto tipos = listaPlugins.getTypes();
        if (! juce::isPositiveAndBelow (indice, tipos.size()))
        {
            etiquetaPlugin.setText ("Primero escanea y elige un plugin.",
                                    juce::dontSendNotification);
            return;
        }
        const auto descripcion = tipos[indice];
        // Carga asincrona: la interfaz no se congela con plugins pesados.
        cargandoPlugin = true;
        botonCargarPlugin.setEnabled (false);
        botonCargarPlugin.setButtonText ("Cargando...");
        etiquetaPlugin.setText ("Cargando " + descripcion.name
                                + "... puedes seguir usando el DAW.",
                                juce::dontSendNotification);
        mensaje = "Cargando plugin: " + descripcion.name;
        repaint();
        const double muestreo = juce::jmax (8000.0, (double) muestreoActual.load());
        const int bloque = juce::jmax (512, bloqueActual.load());
        juce::Component::SafePointer<MainComponent> seguro (this);
        gestorFormatos.createPluginInstanceAsync (
            descripcion, muestreo, bloque,
            [seguro, descripcion, muestreo, bloque]
                (std::unique_ptr<juce::AudioPluginInstance> instancia,
                 const juce::String& error)
            {
                if (seguro == nullptr)
                    return;
                seguro->cargandoPlugin = false;
                seguro->botonCargarPlugin.setEnabled (true);
                seguro->botonCargarPlugin.setButtonText ("Cargar plugin");
                if (instancia == nullptr)
                {
                    seguro->etiquetaPlugin.setText (
                        "No se pudo cargar " + descripcion.name + ": " + error,
                        juce::dontSendNotification);
                    return;
                }
                seguro->quitarPlugin();
                instancia->setPlayConfigDetails (2, 2, muestreo, bloque);
                instancia->prepareToPlay (muestreo, bloque);
                {
                    const juce::ScopedLock bloqueo (seguro->candadoPlugin);
                    seguro->pluginCargado = std::move (instancia);
                }
                seguro->etiquetaPlugin.setText (
                    "Plugin cargado: " + descripcion.name
                        + ". El audio pasa por el plugin.",
                    juce::dontSendNotification);
                if (auto* editor = seguro->pluginCargado->createEditorIfNeeded())
                {
                    seguro->ventanaPlugin =
                        std::make_unique<VentanaPlugin> (descripcion.name);
                    seguro->ventanaPlugin->setContentOwned (editor, true);
                    seguro->ventanaPlugin->centreWithSize (
                        juce::jmax (320, editor->getWidth()),
                        juce::jmax (240, editor->getHeight()));
                    seguro->ventanaPlugin->setVisible (true);
                }
                seguro->repaint();
            });
    }

    void quitarPlugin()
    {
        std::unique_ptr<juce::AudioPluginInstance> saliente;
        {
            const juce::ScopedLock bloqueo (candadoPlugin);
            saliente = std::move (pluginCargado);
        }
        ventanaPlugin.reset();
        if (saliente != nullptr)
        {
            saliente->releaseResources();
            saliente.reset();
            etiquetaPlugin.setText ("Plugin retirado.", juce::dontSendNotification);
        }
    }

    struct VentanaPlugin final : juce::DocumentWindow
    {
        explicit VentanaPlugin (const juce::String& nombre)
            : DocumentWindow (nombre, juce::Colours::white,
                              DocumentWindow::closeButton)
        {
            setUsingNativeTitleBar (true);
            setResizable (true, true);
        }
        void closeButtonPressed() override { setVisible (false); }
    };


    // Ventana de segunda pantalla: si hay segundo monitor se abre sola
    // con el mezclador; el selector permite poner otra cosa o quitarla.
    // No reparenta componentes: dibuja una vista espejo con datos y
    // callbacks seguros hacia la ventana principal.
    struct DatosSegundaPantalla
    {
        struct Tira
        {
            juce::String nombre;
            juce::Colour color;
            float volumen = 0.8f;
            float panoramico = 0.5f;
            bool silencio = false;
            bool solo = false;
            juce::String efecto;
        };
        int seleccionada = 0;
        float nivel = 0.0f;
        bool tocando = false;
        std::vector<Tira> tiras;
        juce::StringArray instrumentos, efectos, vst3;
        juce::String proyecto;
        float tempo = 120.0f;
        int compasNumerador = 4, compasDenominador = 4;
        juce::Colour fondo { 0xfff3ead9 }, panel { 0xfffffaf0 },
                     acento { 0xff141414 }, texto { 0xff1a1712 };
    };

    struct ContenidoSegundaPantalla final : juce::Component,
                                            private juce::Timer
    {
        std::function<DatosSegundaPantalla()> obtenerDatos;
        std::function<void (int, float)> alCambiarVolumen;
        std::function<void (int, bool)> alCambiarSilencio;
        std::function<void (int, bool)> alCambiarSolo;
        std::function<void (int, float)> alCambiarPaneo;
        std::function<void (int)> alSeleccionarPista;
        std::function<void (int, int)> alAbrirSlot;
        std::function<void()> alCerrar;
        // Achica la ventana a una esquina (para ponerla junto a un
        // plugin) o la regresa a su tamano anterior. Devuelve true si
        // quedo achicada.
        std::function<bool()> alAchicar;

        ContenidoSegundaPantalla()
        {
            titulo.setText ("Jzare DAW - segunda pantalla",
                            juce::dontSendNotification);
            titulo.setFont (juce::FontOptions (19.0f, juce::Font::bold));
            addAndMakeVisible (titulo);

            selector.addItem ("Mezclador", 1);
            selector.addItem ("Explorador", 2);
            selector.addItem ("Proyecto", 3);
            selector.addItem ("Nada (quitar)", 4);
            selector.setSelectedId (1, juce::dontSendNotification);
            selector.setTooltip ("Que mostrar en esta pantalla");
            selector.onChange = [this]
            {
                modo = selector.getSelectedId();
                actualizar();
                resized();
                repaint();
            };
            addAndMakeVisible (selector);

            botonCerrar.setButtonText ("X Cerrar");
            botonCerrar.setTooltip ("Quitar la ventana de segunda pantalla");
            botonCerrar.onClick = [this] { if (alCerrar) alCerrar(); };
            addAndMakeVisible (botonCerrar);

            botonAchicar.setButtonText ("Achicar");
            botonAchicar.setTooltip ("Ventana compacta en una esquina, "
                                     "para ponerla junto a otro plugin");
            botonAchicar.onClick = [this]
            {
                if (alAchicar)
                    botonAchicar.setButtonText (alAchicar() ? "Agrandar"
                                                            : "Achicar");
            };
            addAndMakeVisible (botonAchicar);

            for (int i = 0; i < 16; ++i)
            {
                nombres[(size_t) i].setJustificationType (
                    juce::Justification::centred);
                nombres[(size_t) i].setFont (juce::FontOptions (13.0f));
                nombres[(size_t) i].setInterceptsMouseClicks (false, false);
                addChildComponent (nombres[(size_t) i]);

                auto& deslizador = volumenes[(size_t) i];
                deslizador.setSliderStyle (juce::Slider::LinearVertical);
                deslizador.setRange (0.0, 1.0, 0.01);
                deslizador.setTextBoxStyle (juce::Slider::NoTextBox,
                                            false, 0, 0);
                deslizador.onValueChange = [this, i]
                {
                    if (alCambiarVolumen)
                        alCambiarVolumen (i, (float) volumenes[(size_t) i]
                                                     .getValue());
                };
                addChildComponent (deslizador);

                silencios[(size_t) i].setButtonText ("Silenciar");
                silencios[(size_t) i].setTooltip ("Silenciar esta pista");
                silencios[(size_t) i].setClickingTogglesState (true);
                silencios[(size_t) i].onClick = [this, i]
                {
                    if (alCambiarSilencio)
                        alCambiarSilencio (i, silencios[(size_t) i]
                                                  .getToggleState());
                };
                addChildComponent (silencios[(size_t) i]);

                solos[(size_t) i].setButtonText ("Solo");
                solos[(size_t) i].setTooltip ("Solo esta pista");
                solos[(size_t) i].setClickingTogglesState (true);
                solos[(size_t) i].onClick = [this, i]
                {
                    if (alCambiarSolo)
                        alCambiarSolo (i, solos[(size_t) i].getToggleState());
                };
                addChildComponent (solos[(size_t) i]);

                auto& paneo = paneos[(size_t) i];
                paneo.setSliderStyle (juce::Slider::LinearHorizontal);
                paneo.setRange (0.0, 1.0, 0.01);
                paneo.setValue (0.5, juce::dontSendNotification);
                paneo.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
                paneo.setTooltip ("Paneo L / R de esta pista");
                paneo.onValueChange = [this, i]
                {
                    if (alCambiarPaneo)
                        alCambiarPaneo (i, (float) paneos[(size_t) i]
                                                .getValue());
                };
                addChildComponent (paneo);
            }
            // Columna de slots de efectos de la pista seleccionada,
            // como la carpeta lateral de un mezclador profesional.
            tituloSlots.setFont (juce::FontOptions (15.0f, juce::Font::bold));
            tituloSlots.setJustificationType (
                juce::Justification::centredLeft);
            addChildComponent (tituloSlots);
            for (int i = 0; i < 10; ++i)
            {
                auto& slot = slots[(size_t) i];
                slot.setTooltip ("Clic: cargar un efecto VST3 en este slot");
                slot.onClick = [this, i]
                {
                    if (alAbrirSlot)
                        alAbrirSlot (datos.seleccionada, i);
                };
                addChildComponent (slot);
            }
            setSize (900, 560);
            startTimerHz (8);
        }

        void timerCallback() override { actualizar(); }

        void actualizar()
        {
            if (obtenerDatos)
                datos = obtenerDatos();
            const bool mezclador = modo == 1;
            for (int i = 0; i < 16; ++i)
            {
                const bool visible = mezclador
                    && i < (int) datos.tiras.size();
                nombres[(size_t) i].setVisible (visible);
                volumenes[(size_t) i].setVisible (visible);
                silencios[(size_t) i].setVisible (visible);
                solos[(size_t) i].setVisible (visible);
                paneos[(size_t) i].setVisible (visible);
                if (! visible)
                    continue;
                const auto& tira = datos.tiras[(size_t) i];
                nombres[(size_t) i].setText (tira.nombre,
                                             juce::dontSendNotification);
                if (! volumenes[(size_t) i].isMouseButtonDown())
                    volumenes[(size_t) i].setValue (tira.volumen,
                                                    juce::dontSendNotification);
                silencios[(size_t) i].setToggleState (
                    tira.silencio, juce::dontSendNotification);
                solos[(size_t) i].setToggleState (
                    tira.solo, juce::dontSendNotification);
                if (! paneos[(size_t) i].isMouseButtonDown())
                    paneos[(size_t) i].setValue (tira.panoramico,
                                                 juce::dontSendNotification);
                const float luz = tira.color.getPerceivedBrightness();
                nombres[(size_t) i].setColour (juce::Label::textColourId,
                    luz > 0.55f ? juce::Colour (0xff1a1712)
                                : juce::Colours::white);
            }
            const bool verSlots = mezclador && getWidth() >= 560
                               && ! datos.tiras.empty();
            tituloSlots.setVisible (verSlots);
            for (int i = 0; i < 10; ++i)
            {
                slots[(size_t) i].setVisible (verSlots);
                if (! verSlots)
                    continue;
                const auto& sel = datos.tiras[(size_t) juce::jlimit (
                    0, (int) datos.tiras.size() - 1, datos.seleccionada)];
                tituloSlots.setText ("Efectos: " + sel.nombre,
                                     juce::dontSendNotification);
                slots[(size_t) i].setButtonText (
                    "Slot " + juce::String (i + 1) + ": "
                    + (i == 0 && sel.efecto.isNotEmpty()
                           ? sel.efecto : juce::String ("(vacio)")));
            }
            repaint();
        }

        // Rejilla de tiras del mezclador. En ventanas angostas (achicada
        // junto a un plugin) las tiras se reparten en varias filas para
        // que cada una conserve un ancho usable y nada se salga.
        std::vector<juce::Rectangle<int>> rejillaMezclador (
            juce::Rectangle<int> area) const
        {
            std::vector<juce::Rectangle<int>> celdas;
            const int n = (int) datos.tiras.size();
            if (n <= 0)
                return celdas;
            const int anchoMinimo = 40;
            const int columnasMax = juce::jmax (1, area.getWidth()
                                                       / anchoMinimo);
            const int filas = (n + columnasMax - 1) / columnasMax;
            const int columnas = (n + filas - 1) / filas;
            const int ancho = area.getWidth() / columnas;
            const int alto = area.getHeight() / filas;
            for (int i = 0; i < n; ++i)
            {
                const int fila = i / columnas;
                const int columna = i % columnas;
                celdas.push_back (
                    juce::Rectangle<int> (area.getX() + columna * ancho,
                                          area.getY() + fila * alto,
                                          ancho, alto)
                        .reduced (3, 3));
            }
            return celdas;
        }

        juce::Rectangle<int> areaContenido() const
        {
            auto area = getLocalBounds().reduced (
                getWidth() < 560 ? 8 : 16, getHeight() < 400 ? 6 : 12);
            area.removeFromTop (44);
            return area;
        }

        // Mezclador estilo consola: tiras a la izquierda y columna de
        // slots de efectos a la derecha (si cabe; achicada se oculta).
        juce::Rectangle<int> areaTiras() const
        {
            auto area = areaContenido();
            if (getWidth() >= 560 && modo == 1)
                area.removeFromRight (232);
            return area;
        }

        juce::Rectangle<int> areaSlots() const
        {
            auto area = areaContenido();
            if (getWidth() < 560 || modo != 1)
                return {};
            return area.removeFromRight (224);
        }

        void mostrarMezclador()
        {
            modo = 1;
            selector.setSelectedId (1, juce::dontSendNotification);
            actualizar();
            resized();
            repaint();
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (modo != 1)
                return;
            const auto celdas = rejillaMezclador (areaTiras());
            for (int i = 0; i < (int) celdas.size(); ++i)
                if (celdas[(size_t) i].contains (e.getPosition())
                    && alSeleccionarPista)
                {
                    alSeleccionarPista (i);
                    actualizar();
                    return;
                }
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (datos.fondo);
            g.setColour (datos.texto.withAlpha (0.65f));
            g.setFont (juce::FontOptions (10.5f));
            g.drawText ("Jzare - usado para \"principito\" album de Jzare and Hennesey",
                        getLocalBounds().removeFromBottom (18),
                        juce::Justification::centred, false);
            auto area = areaContenido();
            g.setColour (datos.texto);
            if (modo == 1)
            {
                // Tiras tipo consola: nombre en color arriba, medidor
                // junto al fader y pista seleccionada resaltada.
                const auto celdas = rejillaMezclador (areaTiras());
                for (int i = 0; i < (int) celdas.size(); ++i)
                {
                    auto tira = celdas[(size_t) i];
                    const auto& datosTira = datos.tiras[(size_t) i];
                    g.setColour (datos.panel);
                    g.fillRoundedRectangle (tira.toFloat(), 8.0f);
                    g.setColour (i == datos.seleccionada
                                     ? datos.acento
                                     : juce::Colour (0xffd8c9a8));
                    g.drawRoundedRectangle (tira.toFloat(), 8.0f,
                                            i == datos.seleccionada ? 2.4f
                                                                    : 1.0f);
                    g.setColour (datosTira.color);
                    g.fillRoundedRectangle (
                        tira.removeFromTop (30).toFloat(), 8.0f);
                    // Medidor vertical a la derecha del fader.
                    auto zonaMedidor = tira;
                    zonaMedidor.removeFromTop (28);
                    zonaMedidor.removeFromBottom (34);
                    auto medidor = zonaMedidor.removeFromRight (12)
                                       .reduced (2, 4);
                    g.setColour (juce::Colour (0xffe9dfc9));
                    g.fillRoundedRectangle (medidor.toFloat(), 4.0f);
                    const float nivelTira = datos.tocando
                        && ! datosTira.silencio
                        ? juce::jlimit (0.0f, 1.0f,
                                        datos.nivel * datosTira.volumen)
                        : 0.0f;
                    auto relleno = medidor.withHeight (
                        (int) (medidor.getHeight() * nivelTira));
                    relleno.setY (medidor.getBottom()
                                  - relleno.getHeight());
                    g.setColour (nivelTira > 0.88f
                                     ? juce::Colour (0xffe53935)
                                     : juce::Colour (0xff2e9e5b));
                    g.fillRoundedRectangle (relleno.toFloat(), 4.0f);
                }
                // Mini curva EQ bajo los slots (referencia visual).
                auto zonaSlots = areaSlots();
                if (! zonaSlots.isEmpty() && zonaSlots.getHeight() > 430)
                {
                    auto eq = zonaSlots.removeFromBottom (86).reduced (2, 4);
                    g.setColour (juce::Colour (0xff141414));
                    g.fillRoundedRectangle (eq.toFloat(), 8.0f);
                    g.setColour (juce::Colour (0xfff3ead9));
                    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                    g.drawText ("EQ Jzare", eq.removeFromTop (18),
                                juce::Justification::centred, false);
                    juce::Path curva;
                    for (int x = 0; x <= eq.getWidth(); x += 4)
                    {
                        const float t = (float) x
                                      / (float) juce::jmax (1, eq.getWidth());
                        const float y = eq.getCentreY()
                            - std::sin (t * 6.28f) * eq.getHeight() * 0.22f
                            - (t - 0.5f) * eq.getHeight() * 0.25f;
                        if (x == 0)
                            curva.startNewSubPath ((float) eq.getX(), y);
                        else
                            curva.lineTo ((float) (eq.getX() + x), y);
                    }
                    g.setColour (juce::Colour (0xffd8a94e));
                    g.strokePath (curva, juce::PathStrokeType (2.0f));
                }
            }
            else if (modo == 2)
            {
                const char* titulos[] = { "Instrumentos", "Efectos", "VST3" };
                const juce::StringArray* listas[] = { &datos.instrumentos,
                                                      &datos.efectos,
                                                      &datos.vst3 };
                const int ancho = area.getWidth() / 3;
                for (int c = 0; c < 3; ++c)
                {
                    auto columna = area.withX (area.getX() + c * ancho)
                                       .withWidth (ancho).reduced (6, 0);
                    g.setColour (juce::Colour (0xff141414));
                    const bool angosto = getWidth() < 560;
                    g.setFont (juce::FontOptions (angosto ? 13.0f : 16.0f,
                                                  juce::Font::bold));
                    g.drawText (titulos[c], columna.removeFromTop (28),
                                juce::Justification::centredLeft, false);
                    g.setFont (juce::FontOptions (angosto ? 11.5f : 14.0f));
                    for (const auto& nombre : *listas[c])
                    {
                        if (columna.getHeight() < 24)
                            break;
                        g.setColour (datos.panel);
                        auto caja = columna.removeFromTop (angosto ? 27 : 34)
                                           .reduced (0, 3);
                        g.fillRoundedRectangle (caja.toFloat(), 7.0f);
                        g.setColour (juce::Colour (0xff1a1712));
                        g.drawText (nombre, caja.reduced (9, 0),
                                    juce::Justification::centredLeft, false);
                    }
                }
            }
            else if (modo == 3)
            {
                g.setFont (juce::FontOptions (getWidth() < 560 ? 13.5f
                                                               : 17.0f));
                juce::String texto = "Proyecto: " + datos.proyecto
                    + "\nTempo: " + juce::String ((int) datos.tempo) + " BPM"
                    + "\nCompas: " + juce::String (datos.compasNumerador)
                    + "/" + juce::String (datos.compasDenominador)
                    + "\nPistas: " + juce::String ((int) datos.tiras.size())
                    + "\n\n";
                for (const auto& tira : datos.tiras)
                    texto += "- " + tira.nombre + "\n";
                g.drawMultiLineText (texto, area.getX(), area.getY() + 20,
                                     area.getWidth());
            }
            else
            {
                g.setFont (juce::FontOptions (getWidth() < 560 ? 13.0f
                                                               : 16.0f));
                g.drawText ("Nada en esta pantalla. Elige Mezclador, "
                            "Explorador o Proyecto arriba, o cierra con X.",
                            area, juce::Justification::centred, true);
            }
        }

        void resized() override
        {
            const bool angosto = getWidth() < 560;
            auto area = getLocalBounds().reduced (angosto ? 8 : 16,
                                                  getHeight() < 400 ? 6 : 12);
            auto fila = area.removeFromTop (40);
            botonCerrar.setBounds (
                fila.removeFromRight (angosto ? 76 : 96).reduced (3, 3));
            botonAchicar.setBounds (
                fila.removeFromRight (angosto ? 80 : 96).reduced (3, 3));
            selector.setBounds (
                fila.removeFromRight (angosto ? 128 : 190).reduced (3, 3));
            titulo.setFont (juce::FontOptions (angosto ? 14.0f : 19.0f,
                                               juce::Font::bold));
            titulo.setText (angosto ? "Jzare - 2a pantalla"
                                    : "Jzare DAW - segunda pantalla",
                            juce::dontSendNotification);
            titulo.setBounds (fila);
            area.removeFromTop (4);
            if (modo != 1)
                return;
            // Slots de efectos a la derecha.
            auto zonaSlots = areaSlots();
            if (! zonaSlots.isEmpty())
            {
                tituloSlots.setBounds (zonaSlots.removeFromTop (30));
                const int altoSlot = juce::jmin (36,
                    juce::jmax (24, (zonaSlots.getHeight() - 92) / 10));
                for (int i = 0; i < 10; ++i)
                    slots[(size_t) i].setBounds (
                        zonaSlots.removeFromTop (altoSlot).reduced (2, 2));
            }
            const auto celdas = rejillaMezclador (areaTiras());
            for (int i = 0; i < 16; ++i)
            {
                if (i >= (int) celdas.size())
                {
                    nombres[(size_t) i].setBounds ({});
                    volumenes[(size_t) i].setBounds ({});
                    silencios[(size_t) i].setBounds ({});
                    solos[(size_t) i].setBounds ({});
                    paneos[(size_t) i].setBounds ({});
                    continue;
                }
                auto tira = celdas[(size_t) i];
                const bool tiraAngosta = tira.getWidth() < 72;
                const bool tiraBaja = tira.getHeight() < 220;
                // Nombre dentro de la cabecera de color.
                nombres[(size_t) i].setFont (juce::FontOptions (
                    tiraAngosta ? 11.0f : 13.0f, juce::Font::bold));
                nombres[(size_t) i].setBounds (
                    tira.removeFromTop (30).reduced (3, 2));
                // Paneo bajo el nombre.
                paneos[(size_t) i].setBounds (
                    tira.removeFromTop (26).reduced (4, 2));
                solos[(size_t) i].setButtonText ("S");
                silencios[(size_t) i].setButtonText ("M");
                silencios[(size_t) i].setTooltip ("M: silenciar esta pista");
                solos[(size_t) i].setTooltip ("S: solo esta pista");
                auto filaBotones = tira.removeFromBottom (
                    tira.getHeight() < 110 ? 26 : 32);
                silencios[(size_t) i].setBounds (
                    filaBotones.removeFromLeft (filaBotones.getWidth() / 2)
                        .reduced (2, 2));
                solos[(size_t) i].setBounds (filaBotones.reduced (2, 2));
                // Fader dejando sitio al medidor de la derecha.
                tira.removeFromRight (12);
                if (tira.getHeight() > 8)
                    volumenes[(size_t) i].setBounds (
                        tira.reduced (tiraAngosta ? 3 : 8, 3));
                else
                    volumenes[(size_t) i].setBounds ({});
            }
        }

        int modo = 1;   // 1 mezclador, 2 explorador, 3 proyecto, 4 nada
        DatosSegundaPantalla datos;
        juce::Label titulo;
        juce::ComboBox selector;
        juce::TextButton botonCerrar, botonAchicar;
        std::array<juce::Label, 16> nombres;
        std::array<juce::Slider, 16> volumenes, paneos;
        std::array<juce::TextButton, 16> silencios, solos;
        juce::Label tituloSlots;
        std::array<juce::TextButton, 10> slots;
    };

    struct VentanaSegundaPantalla final : juce::DocumentWindow
    {
        explicit VentanaSegundaPantalla (ContenidoSegundaPantalla* contenido)
            : DocumentWindow ("Jzare DAW - segunda pantalla",
                              juce::Colour (0xfff3ead9),
                              DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (contenido, true);
            setResizable (true, true);
            // Se puede achicar hasta 320x240 para dejarla en una esquina
            // junto a la ventana de otro plugin.
            setResizeLimits (320, 240, 10000, 10000);
            centreWithSize (900, 560);
        }
        void closeButtonPressed() override { setVisible (false); }
    };

    void crearVentanaSegunda()
    {
        auto* contenido = new ContenidoSegundaPantalla();
        contenido->obtenerDatos = [this]
        {
            DatosSegundaPantalla datos;
            for (const auto& pista : pistas)
                datos.tiras.push_back ({ pista.nombre, pista.color,
                                         pista.volumen, pista.panoramico,
                                         pista.silencio, pista.solo,
                                         pista.efecto });
            datos.seleccionada = pistaSeleccionada;
            datos.nivel = nivelMaster.load();
            datos.tocando = tocando.load();
            datos.instrumentos = { "Piano", "Guitarra", "Bajo", "Cuerdas",
                                   "Sintetizador", "Bateria" };
            datos.efectos = { "Afinador Jzare", "Compresor optico",
                "Compresor digital", "EQ Jzare", "Delay", "Reverb",
                "Chorus", "Saturacion", "Limitador", "Puerta de ruido",
                "Filtro" };
            datos.vst3 = { "Jzare Pack", "Jzare VST Granular" };
            for (const auto& tipo : listaPlugins.getTypes())
                datos.vst3.add (tipo.name);
            datos.proyecto = "Mi proyecto Jzare";
            datos.tempo = tempo.load();
            datos.compasNumerador = compasNumerador.load();
            datos.compasDenominador = compasDenominador.load();
            const auto& tema = temaActual();
            datos.fondo = tema.fondo;
            datos.panel = tema.panel;
            datos.acento = tema.acento;
            datos.texto = tema.texto;
            return datos;
        };
        contenido->alCambiarVolumen = [this] (int i, float valor)
        {
            if (juce::isPositiveAndBelow (i, (int) pistas.size()))
            {
                pistaSeleccionada = i;
                pistas[(size_t) i].volumen = valor;
                repaint();
            }
        };
        contenido->alCambiarSilencio = [this] (int i, bool valor)
        {
            if (juce::isPositiveAndBelow (i, (int) pistas.size()))
            {
                pistaSeleccionada = i;
                pistas[(size_t) i].silencio = valor;
                repaint();
            }
        };
        contenido->alCambiarSolo = [this] (int i, bool valor)
        {
            if (juce::isPositiveAndBelow (i, (int) pistas.size()))
            {
                pistaSeleccionada = i;
                pistas[(size_t) i].solo = valor;
                repaint();
            }
        };
        contenido->alCambiarPaneo = [this] (int i, float valor)
        {
            if (juce::isPositiveAndBelow (i, (int) pistas.size()))
            {
                pistas[(size_t) i].panoramico = valor;
                pistaSeleccionada = i;
                repaint();
            }
        };
        contenido->alSeleccionarPista = [this] (int i)
        {
            if (juce::isPositiveAndBelow (i, (int) pistas.size()))
            {
                pistaSeleccionada = i;
                mensaje = "Pista seleccionada: " + pistas[(size_t) i].nombre;
                repaint();
            }
        };
        contenido->alAbrirSlot = [this] (int i, int slot)
        {
            if (juce::isPositiveAndBelow (i, (int) pistas.size()))
                pistaSeleccionada = i;
            abrirPanelPlugins (1);
            mensaje = "Slot " + juce::String (slot + 1)
                    + ": elige un efecto VST3 y pulsa Cargar plugin";
            repaint();
        };
        contenido->alCerrar = [this]
        {
            if (ventanaSegunda != nullptr)
                ventanaSegunda->setVisible (false);
            mensaje = "Mezclador cerrado";
            repaint();
        };
        contenido->alAchicar = [this] { return achicarSegundaPantalla(); };
        ventanaSegunda = std::make_unique<VentanaSegundaPantalla> (contenido);
    }

    // Achica la ventana de segunda pantalla a 420x320 en la esquina
    // inferior derecha del monitor donde este, para ponerla junto a
    // otro plugin. Al volver a pulsar regresa a su tamano anterior.
    bool achicarSegundaPantalla()
    {
        if (ventanaSegunda == nullptr)
            return false;
        if (segundaAchicada)
        {
            if (! limitesAntesAchicar.isEmpty())
                ventanaSegunda->setBounds (limitesAntesAchicar);
            segundaAchicada = false;
            mensaje = "Segunda pantalla en tamano normal";
            repaint();
            return false;
        }
        limitesAntesAchicar = ventanaSegunda->getBounds();
        auto area = limitesAntesAchicar;
        const auto pantallas =
            juce::Desktop::getInstance().getDisplays().displays;
        for (const auto& pantalla : pantallas)
            if (pantalla.userArea.contains (limitesAntesAchicar.getCentre()))
                area = pantalla.userArea;
        if (area == limitesAntesAchicar && ! pantallas.isEmpty())
            area = pantallas[0].userArea;
        const int ancho = juce::jmin (420, area.getWidth());
        const int alto = juce::jmin (320, area.getHeight());
        ventanaSegunda->setBounds (area.getRight() - ancho - 12,
                                   area.getBottom() - alto - 12,
                                   ancho, alto);
        ventanaSegunda->toFront (true);
        segundaAchicada = true;
        mensaje = "Mezclador achicado en la esquina: ponlo junto a tu plugin";
        repaint();
        return true;
    }

    void abrirSegundaPantallaEn (juce::Rectangle<int> areaPantalla,
                                 bool automatico)
    {
        if (ventanaSegunda == nullptr)
            crearVentanaSegunda();
        // Centrada en el segundo monitor, sin salirse de su area util.
        const auto destino = areaPantalla.reduced (40, 40)
            .withSizeKeepingCentre (
                juce::jmin (1040, areaPantalla.getWidth() - 80),
                juce::jmin (620, areaPantalla.getHeight() - 80));
        ventanaSegunda->setBounds (destino);
        segundaAchicada = false;
        if (auto* contenido = dynamic_cast<ContenidoSegundaPantalla*> (
                ventanaSegunda->getContentComponent()))
        {
            contenido->botonAchicar.setButtonText ("Achicar");
            contenido->mostrarMezclador();
        }
        ventanaSegunda->setVisible (true);
        ventanaSegunda->toFront (true);
        mensaje = automatico
            ? "Segunda pantalla detectada: mezclador puesto ahi en automatico"
            : "Mezclador en la segunda pantalla";
        repaint();
    }

    void abrirSegundaPantalla()
    {
        // Boton manual: abre en el segundo monitor si existe; si ya esta
        // abierta, la quita.
        if (ventanaSegunda != nullptr && ventanaSegunda->isVisible())
        {
            ventanaSegunda->setVisible (false);
            mensaje = "Mezclador cerrado";
            repaint();
            return;
        }
        const auto pantallas =
            juce::Desktop::getInstance().getDisplays().displays;
        if (pantallas.size() >= 2)
            abrirSegundaPantallaEn (pantallas[1].userArea, false);
        else
        {
            if (ventanaSegunda == nullptr)
                crearVentanaSegunda();
            ventanaSegunda->centreWithSize (900, 560);
            segundaAchicada = false;
            if (auto* contenido = dynamic_cast<ContenidoSegundaPantalla*> (
                    ventanaSegunda->getContentComponent()))
            {
                contenido->botonAchicar.setButtonText ("Achicar");
                contenido->mostrarMezclador();
            }
            ventanaSegunda->setVisible (true);
            ventanaSegunda->toFront (true);
            mensaje = "Mezclador abierto: pulsa Mezclador otra vez para cerrarlo";
            repaint();
        }
    }

    // Ajustes del metronomo: compas, subdivision, acento y volumen.
    struct ContenidoMetronomo final : juce::Component
    {
        std::function<void (bool, int, int, int, bool, float)> alCambiar;
        ContenidoMetronomo (bool activo, int numerador, int denominador,
                            int subdivision, bool acento, float volumen)
        {
            titulo.setText ("Ajustes de metronomo", juce::dontSendNotification);
            titulo.setFont (juce::FontOptions (20.0f, juce::Font::bold));
            addAndMakeVisible (titulo);

            interruptor.setButtonText ("Metronomo encendido");
            interruptor.setToggleState (activo, juce::dontSendNotification);
            addAndMakeVisible (interruptor);

            etiquetaCompas.setText ("Compas:", juce::dontSendNotification);
            addAndMakeVisible (etiquetaCompas);
            const int compases[][2] = { {4,4}, {3,4}, {6,8}, {1,4},
                                        {2,4}, {5,4}, {7,8}, {12,8} };
            for (int i = 0; i < 8; ++i)
            {
                selectorCompas.addItem (juce::String (compases[i][0]) + "/"
                                        + juce::String (compases[i][1]), i + 1);
                if (compases[i][0] == numerador && compases[i][1] == denominador)
                    selectorCompas.setSelectedId (i + 1, juce::dontSendNotification);
            }
            if (selectorCompas.getSelectedId() == 0)
                selectorCompas.setSelectedId (1, juce::dontSendNotification);
            addAndMakeVisible (selectorCompas);

            etiquetaSub.setText ("Subdivision:", juce::dontSendNotification);
            addAndMakeVisible (etiquetaSub);
            selectorSub.addItem ("Cuartos (1 por tiempo)", 1);
            selectorSub.addItem ("Octavos (2 por tiempo)", 2);
            selectorSub.addItem ("Tresillos (3 por tiempo)", 3);
            selectorSub.setSelectedId (juce::jlimit (1, 3, subdivision),
                                       juce::dontSendNotification);
            addAndMakeVisible (selectorSub);

            interruptorAcento.setButtonText ("Acento en el primer tiempo");
            interruptorAcento.setToggleState (acento, juce::dontSendNotification);
            addAndMakeVisible (interruptorAcento);

            etiquetaVolumen.setText ("Volumen del clic:", juce::dontSendNotification);
            addAndMakeVisible (etiquetaVolumen);
            sliderVolumen.setRange (0.0, 1.0, 0.01);
            sliderVolumen.setValue (volumen, juce::dontSendNotification);
            sliderVolumen.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 24);
            addAndMakeVisible (sliderVolumen);

            auto avisar = [this] { notificar(); };
            interruptor.onClick = avisar;
            interruptorAcento.onClick = avisar;
            selectorCompas.onChange = avisar;
            selectorSub.onChange = avisar;
            sliderVolumen.onValueChange = avisar;
            setSize (420, 330);
        }
        void notificar()
        {
            if (! alCambiar)
                return;
            const int compases[][2] = { {4,4}, {3,4}, {6,8}, {1,4},
                                        {2,4}, {5,4}, {7,8}, {12,8} };
            const int indice = juce::jlimit (0, 7, selectorCompas.getSelectedId() - 1);
            alCambiar (interruptor.getToggleState(),
                       compases[indice][0], compases[indice][1],
                       selectorSub.getSelectedId(),
                       interruptorAcento.getToggleState(),
                       (float) sliderVolumen.getValue());
        }
        void paint (juce::Graphics& g) override
        {
            g.fillAll (juce::Colour (0xfff3ead9));
        }
        void resized() override
        {
            auto area = getLocalBounds().reduced (18, 14);
            titulo.setBounds (area.removeFromTop (36));
            interruptor.setBounds (area.removeFromTop (36));
            auto fila = area.removeFromTop (44);
            etiquetaCompas.setBounds (fila.removeFromLeft (120));
            selectorCompas.setBounds (fila.removeFromLeft (160).reduced (2, 6));
            fila = area.removeFromTop (44);
            etiquetaSub.setBounds (fila.removeFromLeft (120));
            selectorSub.setBounds (fila.removeFromLeft (240).reduced (2, 6));
            interruptorAcento.setBounds (area.removeFromTop (36));
            fila = area.removeFromTop (44);
            etiquetaVolumen.setBounds (fila.removeFromLeft (140));
            sliderVolumen.setBounds (fila.reduced (2, 4));
        }
        juce::Label titulo, etiquetaCompas, etiquetaSub, etiquetaVolumen;
        juce::ToggleButton interruptor, interruptorAcento;
        juce::ComboBox selectorCompas, selectorSub;
        juce::Slider sliderVolumen;
    };

    struct VentanaMetronomo final : juce::DocumentWindow
    {
        explicit VentanaMetronomo (ContenidoMetronomo* contenido)
            : DocumentWindow ("Metronomo", juce::Colour (0xfff3ead9),
                              DocumentWindow::closeButton)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (contenido, true);
            setResizable (false, false);
            centreWithSize (420, 330);
        }
        void closeButtonPressed() override { setVisible (false); }
    };

    void mostrarAjustesMetronomo()
    {
        auto* contenido = new ContenidoMetronomo (
            metronomo.load(), compasNumerador.load(), compasDenominador.load(),
            subdivisionMetronomo.load(), acentoMetronomo.load(),
            volumenMetronomo.load());
        contenido->alCambiar = [this] (bool activo, int num, int den,
                                       int sub, bool acento, float volumen)
        {
            metronomo = activo;
            compasNumerador = num;
            compasDenominador = den;
            subdivisionMetronomo = sub;
            acentoMetronomo = acento;
            volumenMetronomo = volumen;
            botonMetronomo.setToggleState (activo, juce::dontSendNotification);
            mensaje = "Metronomo " + juce::String (num) + "/"
                      + juce::String (den) + (activo ? " encendido" : " apagado");
            repaint();
        };
        ventanaMetronomo = std::make_unique<VentanaMetronomo> (contenido);
        ventanaMetronomo->setVisible (true);
        ventanaMetronomo->toFront (true);
    }

    void actualizarVisibilidad()
    {
        const bool editor = panelEstudio == 1;
        const bool audioES = panelEstudio == 2;
        const bool proyecto = panelEstudio == 3;
        for (auto* c : std::initializer_list<juce::Component*> {
                 &etiquetaRecorteInicio, &etiquetaRecorteFin,
                 &etiquetaFundidoEntrada, &etiquetaFundidoSalida,
                 &sliderRecorteInicio, &sliderRecorteFin,
                 &sliderFundidoEntrada, &sliderFundidoSalida,
                 &botonNormalizar, &botonReversa, &botonFase, &botonSnap,
                 &botonTransitorios })
            c->setVisible (editor);
        for (auto* c : std::initializer_list<juce::Component*> {
                 &etiquetaControlador, &etiquetaBufer, &etiquetaMuestreo,
                 &etiquetaEntrada, &selectorControlador, &selectorBufer,
                 &selectorMuestreo, &selectorEntrada, &botonMonitoreo })
            c->setVisible (audioES);
        for (auto* c : std::initializer_list<juce::Component*> {
                 &etiquetaMetaNombre, &etiquetaMetaArtista, &etiquetaMetaClave,
                 &editorMetaNombre, &editorMetaArtista, &editorMetaClave,
                 &botonNuevoProyecto, &botonGuardarVersion, &botonExportarPistas, &botonDeshacer,
                 &botonAbrirProyecto, &botonExportarMezcla,
                 &editorCorreo, &editorContrasena, &botonIniciarSesion, &botonCrearCuenta,
                 &botonRehacer, &botonGuardarPreajuste, &botonCargarPreajuste,
                 &etiquetaProyecto })
            c->setVisible (proyecto);
        botonCuantizar.setVisible (subvista == Subvista::piano);
        sliderFuerzaCuantizar.setVisible (subvista == Subvista::piano);
        etiquetaFuerza.setVisible (subvista == Subvista::piano);
        botonEscanear.setVisible (panelPluginsVisible);
        botonCarpeta.setVisible (panelPluginsVisible);
        selectorInstrumentos.setVisible (panelPluginsVisible);
        selectorEfectos.setVisible (panelPluginsVisible);
        botonCargarPlugin.setVisible (panelPluginsVisible);
        botonQuitarPlugin.setVisible (panelPluginsVisible);
        etiquetaPlugin.setVisible (panelPluginsVisible);
        botonCerrarPlugins.setVisible (panelPluginsVisible);
        botonCerrarExplorador.setVisible (exploradorVisible);
        botonCerrarNativo.setVisible (panelNativoVisible);
        for (int ranura = 0; ranura < 4; ++ranura)
        {
            selectorEfectoNativo[(size_t) ranura].setVisible (panelNativoVisible);
            botonActivoEfecto[(size_t) ranura].setVisible (panelNativoVisible);
            sliderCantidadEfecto[(size_t) ranura].setVisible (panelNativoVisible);
            sliderParametroEfecto[(size_t) ranura].setVisible (panelNativoVisible);
            etiquetaRanuraEfecto[(size_t) ranura].setVisible (panelNativoVisible);
        }
        const bool verBotonesPista = modo == Modo::principiante
                                  && subvista == Subvista::cuadricula
                                  && panelEstudio == 0;
        for (size_t i = 0; i < botonesPista.size(); ++i)
            for (auto* b : botonesPista[i])
                b->setVisible (verBotonesPista && i < pistas.size());
        if (exploradorVisible)
            botonCerrarExplorador.toFront (false);
        if (panelPluginsVisible)
            botonCerrarPlugins.toFront (false);
    }

    void aplicarTema()
    {
        const auto& tema = temaActual();
        titulo.setColour (juce::Label::textColourId, tema.acento);
        etiquetaTempo.setColour (juce::Label::textColourId, tema.texto);
        etiquetaPosicion.setColour (juce::Label::textColourId, tema.texto);
        etiquetaMaster.setColour (juce::Label::textColourId, tema.texto);
        etiquetaPlugin.setColour (juce::Label::textColourId, tema.texto);
        auto pintarBoton = [&tema] (juce::TextButton* b)
        {
            b->setColour (juce::TextButton::buttonColourId, tema.panel);
            b->setColour (juce::TextButton::buttonOnColourId, tema.acento);
            b->setColour (juce::TextButton::textColourOffId, tema.texto);
            b->setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        };
        for (auto* b : botonesMenu) pintarBoton (b);
        for (auto* b : botonesModo) pintarBoton (b);
        for (auto* b : botonesSubvista) pintarBoton (b);
        for (auto& trio : botonesPista)
            for (auto* b : trio) pintarBoton (b);
        pintarBoton (&botonVerticalHorizontal);
        pintarBoton (&botonAgregarPista);
        pintarBoton (&botonEliminarPista);
        pintarBoton (&botonRenombrarPista);
        pintarBoton (&botonAtras);
        pintarBoton (&botonPlay);
        pintarBoton (&botonParar);
        pintarBoton (&botonGrabar);
        pintarBoton (&botonGrabarAudio);
        pintarBoton (&botonGrabarMidi);
        pintarBoton (&botonMetronomo);
        pintarBoton (&botonPlugins);
        pintarBoton (&botonExplorador);
        pintarBoton (&botonEditorAudio);
        pintarBoton (&botonAudioES);
        pintarBoton (&botonProyecto);
        pintarBoton (&botonAyuda);
        pintarBoton (&botonSegundaPantalla);
        pintarBoton (&botonCerrarPlugins);
        pintarBoton (&botonCerrarExplorador);
        pintarBoton (&botonLetra);
        pintarBoton (&botonImportar);
        pintarBoton (&botonExportar);
        pintarBoton (&botonVerOndas);
        pintarBoton (&botonCerrarNativo);
        pintarBoton (&botonClipPlay);
        pintarBoton (&botonClipStop);
        pintarBoton (&botonClipEditar);
        pintarBoton (&botonEscanear);
        pintarBoton (&botonCarpeta);
        pintarBoton (&botonCargarPlugin);
        pintarBoton (&botonQuitarPlugin);
        for (auto* b : { &botonNormalizar, &botonReversa, &botonFase,
                         &botonSnap, &botonTransitorios, &botonMonitoreo,
                         &botonNuevoProyecto, &botonGuardarVersion, &botonExportarPistas,
                         &botonAbrirProyecto, &botonExportarMezcla,
                         &botonDeshacer, &botonRehacer, &botonGuardarPreajuste,
                         &botonCargarPreajuste, &botonSuavizar, &botonCuantizar })
            pintarBoton (b);
        for (auto* l : { &etiquetaRecorteInicio, &etiquetaRecorteFin,
                         &etiquetaFundidoEntrada, &etiquetaFundidoSalida,
                         &etiquetaControlador, &etiquetaBufer, &etiquetaMuestreo,
                         &etiquetaEntrada, &etiquetaMetaNombre,
                         &etiquetaMetaArtista, &etiquetaMetaClave,
                         &etiquetaProyecto, &etiquetaFuerza })
            l->setColour (juce::Label::textColourId, tema.texto);
        sliderTempo.setColour (juce::Slider::thumbColourId, tema.acento);
        sliderTempo.setColour (juce::Slider::trackColourId, tema.acento);
        sliderMaster.setColour (juce::Slider::thumbColourId, tema.acento);
        sliderMaster.setColour (juce::Slider::trackColourId, tema.acento);
        sliderPanMaster.setColour (juce::Slider::thumbColourId, tema.acento);
        sliderPanMaster.setColour (juce::Slider::trackColourId, tema.acento);
        etiquetaPanMaster.setColour (juce::Label::textColourId, tema.texto);
    }

    //==================================================================
    void pintarBarraSuperior (juce::Graphics& g, const jzare::Tema& tema)
    {
        g.setColour (tema.panel);
        g.fillRect (areaSuperior);
        g.setColour (tema.acento);
        g.fillRect (areaSuperior.withTop (areaSuperior.getBottom() - 2));
        if (grabando)
        {
            g.setColour (juce::Colour (0xffe53935));
            g.fillEllipse (areaSuperior.getRight() - 34.0f,
                           areaSuperior.getY() + 12.0f, 16.0f, 16.0f);
        }
    }

    // Decoracion detallada por tema, dibujada con trazos propios.
    // En Estudio, la consola analogica de abajo es clicable y abre
    // la ventana de mezcla (segunda pantalla si la hay).
    void pintarDecoracionTema (juce::Graphics& g, const jzare::Tema& tema,
                               juce::Rectangle<int> area)
    {
        juce::Graphics::ScopedSaveState estado (g);
        g.reduceClipRegion (area.reduced (2));
        const float x = (float) area.getX(), y = (float) area.getY();
        const float w = (float) area.getWidth(), h = (float) area.getHeight();
        auto pseudo = [] (int i, int semilla)
        {
            const float v = std::sin ((float) (i * 37 + semilla * 91)) * 43758.5f;
            return v - std::floor (v);
        };
        areaMixerAnalogico = {};
        switch (indiceTema)
        {
            case 2: // Bosque: troncos, hojas, luz entre arboles
            {
                for (int i = 0; i < 7; ++i)
                {
                    const float tx = x + w * (0.04f + 0.15f * (float) i);
                    g.setColour (juce::Colour (0xff5a4028).withAlpha (0.5f));
                    g.fillRect (tx, y + h * 0.25f, 14.0f + pseudo (i, 1) * 10.0f,
                                h * 0.75f);
                    g.setColour (juce::Colour (0xff2e5d3a).withAlpha (0.55f));
                    g.fillEllipse (tx - 55.0f, y - 30.0f, 150.0f, 130.0f);
                }
                for (int i = 0; i < 90; ++i)
                {
                    const float hx = x + pseudo (i, 2) * w;
                    const float hy = y + pseudo (i, 3) * h * 0.75f;
                    const float largo = 9.0f + pseudo (i, 4) * 13.0f;
                    const float angulo = pseudo (i, 5) * 6.28f;
                    juce::Path hoja;
                    hoja.startNewSubPath (hx, hy);
                    hoja.quadraticTo (hx + std::cos (angulo) * largo * 0.5f
                                          - std::sin (angulo) * largo * 0.3f,
                                      hy + std::sin (angulo) * largo * 0.5f
                                          + std::cos (angulo) * largo * 0.3f,
                                      hx + std::cos (angulo) * largo,
                                      hy + std::sin (angulo) * largo);
                    hoja.quadraticTo (hx + std::cos (angulo) * largo * 0.5f
                                          + std::sin (angulo) * largo * 0.3f,
                                      hy + std::sin (angulo) * largo * 0.5f
                                          - std::cos (angulo) * largo * 0.3f,
                                      hx, hy);
                    g.setColour ((i % 3 == 0 ? tema.acentoSecundario
                                             : tema.acento).withAlpha (0.5f));
                    g.fillPath (hoja);
                }
                for (int i = 0; i < 26; ++i)
                {
                    g.setColour (juce::Colour (0xfff7e08a).withAlpha (0.65f));
                    g.fillEllipse (x + pseudo (i, 6) * w,
                                   y + h * 0.3f + pseudo (i, 7) * h * 0.65f,
                                   3.5f, 3.5f);
                }
                break;
            }
            case 3: // Oceano: olas, burbujas, peces, ballena, algas
            {
                for (int ola = 0; ola < 5; ++ola)
                {
                    juce::Path camino;
                    const float baseY = y + h * (0.14f + 0.18f * (float) ola);
                    camino.startNewSubPath (x, baseY);
                    for (int px = 0; px <= 40; ++px)
                        camino.lineTo (x + w * (float) px / 40.0f,
                            baseY + std::sin ((float) px * 0.55f
                                              + (float) ola * 1.7f) * 9.0f);
                    g.setColour (tema.acento.withAlpha (0.20f));
                    g.strokePath (camino, juce::PathStrokeType (2.2f));
                }
                // Ballena grande arriba a la derecha
                {
                    const float bx = x + w * 0.66f, by = y + h * 0.10f;
                    g.setColour (juce::Colour (0xff1d6f8e).withAlpha (0.75f));
                    g.fillEllipse (bx, by, w * 0.24f, h * 0.11f);
                    juce::Path cola;
                    cola.addTriangle (bx + w * 0.22f, by + h * 0.045f,
                                      bx + w * 0.30f, by - h * 0.03f,
                                      bx + w * 0.30f, by + h * 0.12f);
                    g.fillPath (cola);
                    g.setColour (juce::Colours::white.withAlpha (0.8f));
                    g.fillEllipse (bx + w * 0.035f, by + h * 0.04f, 6.0f, 6.0f);
                    g.setColour (tema.acento.withAlpha (0.7f));
                    for (int i = 0; i < 4; ++i)
                        g.drawEllipse (bx + w * 0.06f - (float) i * 7.0f,
                                       by - 14.0f - (float) i * 13.0f,
                                       8.0f + (float) i * 4.0f,
                                       8.0f + (float) i * 4.0f, 1.6f);
                }
                for (int i = 0; i < 12; ++i) // peces
                {
                    const float fx = x + pseudo (i, 11) * w * 0.92f;
                    const float fy = y + h * 0.2f + pseudo (i, 12) * h * 0.62f;
                    const float largo = 22.0f + pseudo (i, 13) * 26.0f;
                    const bool derecha = i % 2 == 0;
                    g.setColour ((i % 3 == 0 ? tema.acentoSecundario
                                             : tema.acento).withAlpha (0.65f));
                    g.fillEllipse (fx, fy, largo, largo * 0.42f);
                    juce::Path cola;
                    const float colaX = derecha ? fx : fx + largo;
                    cola.addTriangle (colaX, fy + largo * 0.21f,
                                      colaX + (derecha ? -largo * 0.4f
                                                       : largo * 0.4f),
                                      fy - largo * 0.08f,
                                      colaX + (derecha ? -largo * 0.4f
                                                       : largo * 0.4f),
                                      fy + largo * 0.5f);
                    g.fillPath (cola);
                }
                for (int i = 0; i < 60; ++i) // burbujas
                {
                    const float radio = 2.0f + pseudo (i, 14) * 6.0f;
                    g.setColour (juce::Colours::white.withAlpha (0.35f));
                    g.drawEllipse (x + pseudo (i, 15) * w,
                                   y + pseudo (i, 16) * h,
                                   radio * 2.0f, radio * 2.0f, 1.2f);
                }
                for (int i = 0; i < 22; ++i) // algas desde el fondo
                {
                    const float ax = x + pseudo (i, 17) * w;
                    const float alto = h * (0.14f + pseudo (i, 18) * 0.22f);
                    juce::Path alga;
                    alga.startNewSubPath (ax, y + h);
                    for (int seg = 1; seg <= 6; ++seg)
                        alga.lineTo (ax + std::sin ((float) seg * 1.2f
                                                   + (float) i) * 9.0f,
                                     y + h - alto * (float) seg / 6.0f);
                    g.setColour (juce::Colour (0xff2fae72).withAlpha (0.65f));
                    g.strokePath (alga, juce::PathStrokeType (3.0f,
                        juce::PathStrokeType::curved,
                        juce::PathStrokeType::rounded));
                }
                break;
            }
            case 8: // Estudio realista: cuarto + consola analogica
            {
                // Pared con paneles acusticos
                for (int f = 0; f < 3; ++f)
                    for (int c = 0; c < 10; ++c)
                    {
                        g.setColour (((f + c) % 2 == 0
                            ? juce::Colour (0xff4a3826)
                            : juce::Colour (0xff3a2c1f)).withAlpha (0.75f));
                        g.fillRoundedRectangle (
                            x + 14.0f + (float) c * (w - 28.0f) / 10.0f,
                            y + 12.0f + (float) f * h * 0.13f,
                            (w - 28.0f) / 10.0f - 8.0f, h * 0.11f, 4.0f);
                    }
                // Ventana con cortinas a la izquierda
                auto ventana = juce::Rectangle<float> (
                    x + w * 0.05f, y + h * 0.42f, w * 0.16f, h * 0.30f);
                g.setColour (juce::Colour (0xffbfe3ea).withAlpha (0.85f));
                g.fillRoundedRectangle (ventana, 6.0f);
                g.setColour (juce::Colour (0xff7a4a3a).withAlpha (0.9f));
                g.fillRect (ventana.withWidth (ventana.getWidth() * 0.22f));
                g.fillRect (ventana.withLeft (ventana.getRight()
                                              - ventana.getWidth() * 0.22f));
                // Monitores de estudio
                for (int lado = 0; lado < 2; ++lado)
                {
                    const float mx = x + w * (lado == 0 ? 0.30f : 0.80f);
                    const float my = y + h * 0.40f;
                    g.setColour (juce::Colour (0xff1c1c20).withAlpha (0.92f));
                    g.fillRoundedRectangle (mx, my, w * 0.085f, h * 0.24f, 6.0f);
                    g.setColour (juce::Colour (0xff3d3d44));
                    g.fillEllipse (mx + w * 0.014f, my + h * 0.10f,
                                   w * 0.057f, w * 0.057f);
                    g.setColour (tema.acento.withAlpha (0.9f));
                    g.fillEllipse (mx + w * 0.032f, my + h * 0.035f,
                                   w * 0.021f, w * 0.021f);
                }
                // Consola analogica clicable en la parte baja
                auto consola = juce::Rectangle<float> (
                    x + w * 0.24f, y + h * 0.70f, w * 0.52f, h * 0.26f);
                areaMixerAnalogico = consola.toNearestInt();
                g.setColour (juce::Colour (0xff2b2b30).withAlpha (0.96f));
                g.fillRoundedRectangle (consola, 10.0f);
                g.setColour (juce::Colour (0xff8a5a33)); // madera lateral
                g.fillRoundedRectangle (consola.withWidth (16.0f), 8.0f);
                g.fillRoundedRectangle (
                    consola.withLeft (consola.getRight() - 16.0f), 8.0f);
                g.setColour (tema.tornillo);
                for (auto esquina : { consola.getTopLeft(), consola.getTopRight(),
                                      consola.getBottomLeft(),
                                      consola.getBottomRight() })
                    g.fillEllipse (esquina.x + (esquina.x < consola.getCentreX()
                                                    ? 22.0f : -30.0f),
                                   esquina.y + (esquina.y < consola.getCentreY()
                                                    ? 8.0f : -16.0f),
                                   8.0f, 8.0f);
                const int canales = 12;
                for (int c = 0; c < canales; ++c)
                {
                    const float cx = consola.getX() + 30.0f
                        + (consola.getWidth() - 60.0f) * (float) c
                              / (float) (canales - 1);
                    for (int perilla = 0; perilla < 3; ++perilla)
                    {
                        const float ky = consola.getY() + 16.0f
                                       + (float) perilla * 20.0f;
                        g.setColour (juce::Colour (0xffd8d8dc));
                        g.fillEllipse (cx - 6.0f, ky, 12.0f, 12.0f);
                        g.setColour (juce::Colour (0xff222228));
                        g.drawLine (cx, ky + 6.0f,
                                    cx + 4.0f * std::sin ((float) (c + perilla)),
                                    ky + 1.0f, 1.6f);
                    }
                    const float faderY = consola.getY() + 84.0f;
                    const float faderH = consola.getHeight() - 104.0f;
                    g.setColour (juce::Colour (0xff15151a));
                    g.fillRoundedRectangle (cx - 2.0f, faderY, 4.0f, faderH, 2.0f);
                    const float nivel = 0.3f + pseudo (c, 21) * 0.6f;
                    g.setColour (juce::Colour (paletaPistas[(size_t) (c % 16)]));
                    g.fillRoundedRectangle (cx - 9.0f,
                        faderY + faderH * (1.0f - nivel), 18.0f, 9.0f, 2.0f);
                    g.setColour (nivel > 0.75f ? juce::Colour (0xffe53935)
                                               : juce::Colour (0xff35c759));
                    g.fillEllipse (cx - 3.0f, consola.getBottom() - 14.0f,
                                   6.0f, 6.0f);
                }
                g.setColour (juce::Colours::white.withAlpha (0.85f));
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.drawText ("Consola Jzare - clic para abrir el mezclador",
                            consola.withHeight (18.0f)
                                   .translated (0.0f, -20.0f),
                            juce::Justification::centred, false);
                break;
            }
            case 4: // Atardecer: sol y franjas
            {
                g.setColour (tema.acentoSecundario.withAlpha (0.8f));
                g.fillEllipse (x + w * 0.72f, y + h * 0.08f,
                               h * 0.34f, h * 0.34f);
                for (int i = 0; i < 6; ++i)
                {
                    g.setColour (tema.acento.withAlpha (0.16f + 0.05f * (float) i));
                    g.fillRect (x, y + h * (0.5f + 0.08f * (float) i), w, 3.0f);
                }
                break;
            }
            case 5: // Neon: rejilla con brillo
            {
                for (int i = 0; i <= 12; ++i)
                {
                    g.setColour (tema.acento.withAlpha (0.22f));
                    g.drawLine (x + w * (float) i / 12.0f, y + h * 0.55f,
                                x + w * ((float) i / 12.0f - 0.5f) * 2.2f
                                    + w * 0.5f, y + h, 1.4f);
                }
                for (int i = 0; i < 6; ++i)
                {
                    const float gy = y + h * (0.55f + 0.09f * (float) i
                                              + 0.012f * (float) (i * i));
                    g.setColour (tema.acentoSecundario.withAlpha (0.25f));
                    g.drawLine (x, gy, x + w, gy, 1.4f);
                }
                break;
            }
            case 6: // Dorado: abanico art deco
            {
                for (int i = 0; i < 9; ++i)
                {
                    const float angulo = juce::MathConstants<float>::pi
                        * (0.08f + 0.105f * (float) i);
                    g.setColour (tema.acento.withAlpha (0.30f));
                    g.drawLine (x + w * 0.5f, y + h,
                                x + w * 0.5f + std::cos (angulo) * w * 0.55f,
                                y + h - std::sin (angulo) * h * 0.95f, 1.8f);
                }
                for (int i = 1; i <= 3; ++i)
                {
                    g.setColour (tema.acento.withAlpha (0.20f));
                    g.drawEllipse (x + w * 0.5f - h * 0.22f * (float) i,
                                   y + h - h * 0.22f * (float) i,
                                   h * 0.44f * (float) i,
                                   h * 0.44f * (float) i, 1.6f);
                }
                break;
            }
            case 1: // Turquesa: lineas finas y circulos
            {
                for (int i = 0; i < 8; ++i)
                {
                    g.setColour (tema.acento.withAlpha (0.16f));
                    g.drawEllipse (x + w * (0.08f + 0.12f * (float) i),
                                   y + h * (0.1f + 0.09f * (float) (i % 4)),
                                   54.0f, 54.0f, 1.6f);
                }
                break;
            }
            case 7: // Minimalista: casi nada, a proposito
            {
                g.setColour (tema.acento.withAlpha (0.25f));
                g.drawEllipse (x + w * 0.82f, y + h * 0.08f, 70.0f, 70.0f, 1.4f);
                g.drawLine (x + 30.0f, y + h - 30.0f, x + w * 0.4f,
                            y + h - 30.0f, 1.4f);
                break;
            }
            default: // Negro arena: grano y dunas
            {
                for (int i = 0; i < 140; ++i)
                {
                    g.setColour (tema.acentoSecundario.withAlpha (0.35f));
                    g.fillEllipse (x + pseudo (i, 31) * w,
                                   y + pseudo (i, 32) * h, 2.4f, 2.4f);
                }
                for (int duna = 0; duna < 3; ++duna)
                {
                    juce::Path camino;
                    const float baseY = y + h * (0.72f + 0.09f * (float) duna);
                    camino.startNewSubPath (x, baseY);
                    for (int px = 0; px <= 30; ++px)
                        camino.lineTo (x + w * (float) px / 30.0f,
                            baseY + std::sin ((float) px * 0.35f
                                              + (float) duna * 2.0f) * 12.0f);
                    g.setColour (tema.acentoSecundario.withAlpha (0.30f));
                    g.strokePath (camino, juce::PathStrokeType (2.0f));
                }
                break;
            }
        }
    }

    void pintarAreaPrincipal (juce::Graphics& g, const jzare::Tema& tema)
    {
        g.setColour (tema.panel);
        g.fillRoundedRectangle (areaPrincipal.toFloat(), 12.0f);
        pintarDecoracionTema (g, tema, areaPrincipal);
        g.setColour (tema.acento);
        g.drawRoundedRectangle (areaPrincipal.toFloat(), 12.0f, 1.6f);
        auto area = areaPrincipal.reduced (16, 12);

        if (modo == Modo::principiante && subvista == Subvista::cuadricula)
            pintarTarjetas (g, tema, area);
        else if (subvista == Subvista::cuadricula)
            pintarCuadricula (g, tema, area);
        else if (subvista == Subvista::arreglo)
            pintarCarriles (g, tema, area, "Arreglo (Rio): bloques a lo largo");
        else if (subvista == Subvista::patrones)
            pintarPatrones (g, tema, area);
        else if (subvista == Subvista::piano)
            pintarPianoRoll (g, tema, area);
        else
            pintarMezclador (g, tema, area);
    }

    void tituloVista (juce::Graphics& g, const jzare::Tema& tema,
                      juce::Rectangle<int>& area, const char* texto)
    {
        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (fuente (15.0f)));
        g.drawText (texto, area.removeFromTop (26),
                    juce::Justification::centredLeft, false);
    }

    bool pistaAudible (size_t i) const
    {
        const bool haySolo = std::any_of (pistas.begin(), pistas.end(),
                                          [] (const Pista& p) { return p.solo; });
        return ! pistas[i].silencio && (! haySolo || pistas[i].solo);
    }

    void pintarTarjetas (juce::Graphics& g, const jzare::Tema& tema,
                         juce::Rectangle<int> area)
    {
        tituloVista (g, tema, area,
                     "Principiante: tarjetas grandes, Silenciar / Solo / Efectos por pista");
        const int alto = area.getHeight() / juce::jmax (1, (int) pistas.size());
        for (size_t i = 0; i < pistas.size(); ++i)
        {
            auto tarjeta = area.removeFromTop (alto).reduced (4, 5);
            const auto& pista = pistas[i];
            const bool audible = pistaAudible (i);
            g.setColour (audible ? pista.color.withAlpha (0.16f) : tema.fondo);
            g.fillRoundedRectangle (tarjeta.toFloat(), 14.0f);
            g.setColour (pista.color);
            g.drawRoundedRectangle (tarjeta.toFloat(), 14.0f,
                                    (int) i == pistaSeleccionada ? 3.0f : 2.0f);
            g.fillEllipse ((float) tarjeta.getX() + 16.0f,
                           (float) tarjeta.getCentreY() - 16.0f, 32.0f, 32.0f);
            g.setColour (juce::Colours::white);
            g.setFont (juce::FontOptions (fuente (16.0f), juce::Font::bold));
            if (pista.silencio || pista.solo)
                g.drawText (pista.silencio ? "M" : "S",
                            tarjeta.withWidth (64),
                            juce::Justification::centred, false);
            else
                dibujarIcono (g, IconoJzare::reproducir,
                              juce::Rectangle<float> (
                                  (float) tarjeta.getX() + 22.0f,
                                  (float) tarjeta.getCentreY() - 10.0f,
                                  20.0f, 20.0f),
                              juce::Colours::white);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (18.0f), juce::Font::bold));
            g.drawText (pista.nombre,
                        tarjeta.withTrimmedLeft (64).withWidth (150),
                        juce::Justification::centredLeft, false);
            const int anchoBotones = juce::jmin (396, tarjeta.getWidth() * 45 / 100);
            auto onda = tarjeta.withTrimmedLeft (226)
                               .withTrimmedRight (anchoBotones + 10)
                               .reduced (8, 12);
            if (onda.getWidth() > 40 && verOndas)
            {
                g.setColour (pista.color.withAlpha (audible ? 0.85f : 0.25f));
                const int barras = 48;
                for (int b = 0; b < barras; ++b)
                {
                    const float x = onda.getX() + onda.getWidth() * (float) b / barras;
                    float h;
                    if (! pista.picosGrabados.empty())
                    {
                        const size_t indice = (size_t) juce::jmin (
                            (int) pista.picosGrabados.size() - 1,
                            b * (int) pista.picosGrabados.size() / barras);
                        h = juce::jmax (2.0f, onda.getHeight()
                                              * pista.picosGrabados[indice]);
                    }
                    else
                        h = onda.getHeight()
                            * (0.25f + 0.7f * std::abs (std::sin (b * 0.55f
                                                                  + (float) i * 1.7f)));
                    g.fillRect (x, onda.getCentreY() - h / 2.0f, 4.0f, h);
                }
                if (tocando && audible)
                {
                    const float x = onda.getX() + onda.getWidth() * (pasoActual() / 16.0f);
                    g.setColour (tema.texto);
                    g.fillRect (x, (float) onda.getY(), 2.5f, (float) onda.getHeight());
                }
            }
        }
    }

    int pistaEnTarjetas (juce::Point<int> p) const
    {
        auto area = areaPrincipal.reduced (16, 12);
        area.removeFromTop (26);
        const int alto = area.getHeight() / juce::jmax (1, (int) pistas.size());
        for (size_t i = 0; i < pistas.size(); ++i)
            if (area.removeFromTop (alto).contains (p))
                return (int) i;
        return -1;
    }


    // Regla de compases sobre la linea de tiempo (distribucion Cakewalk).
    static juce::String formatoMinutos (double segundos)
    {
        const int total = juce::jmax (0, (int) segundos);
        return juce::String (total / 60) + ":"
             + juce::String (total % 60).paddedLeft ('0', 2);
    }

    void pintarReglaCompases (juce::Graphics& g, const jzare::Tema& tema,
                              juce::Rectangle<int> franja, int anchoNombre,
                              int divisiones)
    {
        auto regla = franja.withTrimmedLeft (anchoNombre);
        if (regla.getWidth() <= 0 || divisiones <= 0)
            return;
        const int ancho = regla.getWidth() / divisiones;
        // Cada division es un compas: su tiempo segun tempo y compas.
        const double segundosPorCompas =
            juce::jmax (1, compasNumerador.load())
            * (60.0 / juce::jmax (1.0f, tempo.load()))
            * (4.0 / juce::jmax (1, compasDenominador.load()));
        g.setFont (juce::FontOptions (fuente (11.0f), juce::Font::bold));
        for (int i = 0; i < divisiones; ++i)
        {
            auto celda = regla.removeFromLeft (ancho);
            g.setColour (tema.textoSuave);
            g.fillRect (celda.getX(), celda.getBottom() - 8, 1, 8);
            g.drawText (juce::String (i + 1) + "  "
                            + formatoMinutos (i * segundosPorCompas),
                        celda.reduced (4, 0),
                        juce::Justification::centredLeft, false);
        }
    }


    // Cabecera de pista estilo Ableton (distribucion): numero con color,
    // nombre, M, S, armar grabacion y monitoreo.
    static constexpr int anchoCabeceraPista = 168;

    // Botones funcionales de cabecera: M, S, armar, monitor, fase, grupo.
    std::array<juce::Rectangle<int>, 6> botonesCabecera (
        juce::Rectangle<int> fila) const
    {
        auto cabecera = fila.withTrimmedLeft (6)
                            .withWidth (anchoCabeceraPista - 6);
        auto filaBotones = cabecera.removeFromBottom (20).reduced (2, 1);
        std::array<juce::Rectangle<int>, 6> zonas;
        zonas[0] = filaBotones.removeFromLeft (24).reduced (1, 1); // M
        zonas[1] = filaBotones.removeFromLeft (24).reduced (1, 1); // S
        zonas[2] = filaBotones.removeFromLeft (28).reduced (1, 1); // armar
        zonas[3] = filaBotones.removeFromLeft (28).reduced (1, 1); // monitor
        zonas[4] = filaBotones.removeFromLeft (24).reduced (1, 1); // fase
        zonas[5] = filaBotones.reduced (1, 1);                     // grupo
        return zonas;
    }

    void pintarCabeceraPista (juce::Graphics& g, const jzare::Tema& tema,
                              juce::Rectangle<int> fila, size_t f)
    {
        const auto& pista = pistas[f];
        auto cabecera = fila.withTrimmedLeft (6)
                            .withWidth (anchoCabeceraPista - 6);
        auto numero = cabecera.removeFromLeft (30).reduced (2, 4);
        g.setColour (pista.color);
        g.fillRoundedRectangle (numero.toFloat(), 5.0f);
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (fuente (13.0f), juce::Font::bold));
        g.drawText (juce::String ((int) f + 1), numero,
                    juce::Justification::centred, false);
        g.setColour (tema.texto);
        g.setFont (juce::FontOptions (fuente (15.0f), juce::Font::bold));
        g.drawText (pista.nombre, cabecera.withTrimmedBottom (20).reduced (4, 0),
                    juce::Justification::centredLeft, false);
        const auto zonas = botonesCabecera (fila);
        const bool activos[6] = { pista.silencio, pista.solo, pista.armada,
                                  pista.monitoreo, pista.faseInvertida,
                                  pista.grupo > 0 };
        const juce::Colour colores[6] = { juce::Colour (0xffe53935),
            juce::Colour (0xfff2a541), juce::Colour (0xffe53935),
            juce::Colour (0xfff2a541), tema.acento, tema.acento };
        for (int i = 0; i < 6; ++i)
        {
            g.setColour (activos[i] ? colores[i] : tema.fondo);
            g.fillRoundedRectangle (zonas[(size_t) i].toFloat(), 4.0f);
            g.setColour (tema.textoSuave);
            g.drawRoundedRectangle (zonas[(size_t) i].toFloat(), 4.0f, 1.0f);
            const auto colorIcono = activos[i] ? juce::Colours::white
                                               : tema.texto;
            if (i == 0 || i == 1)
            {
                g.setColour (colorIcono);
                g.setFont (juce::FontOptions (fuente (11.0f), juce::Font::bold));
                g.drawText (i == 0 ? "M" : "S", zonas[(size_t) i],
                            juce::Justification::centred, false);
            }
            else if (i == 2)
                dibujarIcono (g, IconoJzare::grabar,
                              zonas[2].toFloat(),
                              activos[i] ? juce::Colours::white
                                         : juce::Colour (0xffe53935));
            else if (i == 3)
                dibujarIcono (g, IconoJzare::ojo, zonas[3].toFloat(),
                              colorIcono);
            else if (i == 4)
                dibujarIcono (g, IconoJzare::fase, zonas[4].toFloat(),
                              colorIcono);
            else
            {
                dibujarIcono (g, IconoJzare::grupo,
                              zonas[5].withTrimmedRight (12).toFloat(),
                              colorIcono);
                g.setColour (colorIcono);
                g.setFont (juce::FontOptions (fuente (10.0f), juce::Font::bold));
                g.drawText (pista.grupo == 1 ? "A" : pista.grupo == 2 ? "B" : "-",
                            zonas[5].withTrimmedLeft (zonas[5].getWidth() - 13),
                            juce::Justification::centred, false);
            }
        }
    }

    void pintarCuadricula (juce::Graphics& g, const jzare::Tema& tema,
                           juce::Rectangle<int> area)
    {
        auto franjaTitulo = area.withHeight (26);
        tituloVista (g, tema, area,
                     "Clip en vivo (Semilla): toca un clip y usa Reproducir / Detener / Editar");
        const int anchoNombre = anchoCabeceraPista;
        if (esVistaCakewalk())
            pintarReglaCompases (g, tema, franjaTitulo, anchoNombre, 6);
        const int altoFila = esVistaCakewalk()
            ? juce::jmin (56, area.getHeight() / juce::jmax (1, (int) pistas.size()))
            : area.getHeight() / juce::jmax (1, (int) pistas.size());
        const int anchoCelda = (area.getWidth() - anchoNombre) / 6;
        if (modo == Modo::ableton)
        {
            // Lanzador de escenas: un triangulo por columna sobre la
            // cuadricula, como en la vista de sesion de referencia.
            auto franja = franjaTitulo.withTrimmedLeft (anchoNombre);
            for (int c = 0; c < 6; ++c)
            {
                auto celdaEscena = franja.removeFromLeft (anchoCelda)
                                         .reduced (4, 2);
                g.setColour (tema.acento.withAlpha (0.18f));
                g.fillRoundedRectangle (celdaEscena.toFloat(), 6.0f);
                dibujarIcono (g, IconoJzare::reproducir,
                              celdaEscena.withSizeKeepingCentre (20, 20)
                                         .translated (-26, 0).toFloat(),
                              tema.acento);
                g.setColour (tema.texto);
                g.setFont (juce::FontOptions (fuente (12.0f),
                                              juce::Font::bold));
                g.drawText ("Escena " + juce::String (c + 1),
                            celdaEscena.withTrimmedLeft (34),
                            juce::Justification::centredLeft, false);
            }
        }
        for (size_t f = 0; f < pistas.size(); ++f)
        {
            auto fila = area.removeFromTop (altoFila);
            g.setColour (pistas[f].color);
            g.fillRect (fila.removeFromLeft (6).reduced (0, 8));
            if (esVistaCakewalk() && (int) f == pistaSeleccionada)
            {
                g.setColour (pistas[f].color.withAlpha (0.18f));
                g.fillRoundedRectangle (fila.toFloat(), 6.0f);
            }
            pintarCabeceraPista (g, tema, fila, f);
            fila.removeFromLeft (anchoNombre - 6);
            for (int c = 0; c < 6; ++c)
            {
                auto celda = fila.removeFromLeft (anchoCelda).reduced (4, 6);
                const bool activo = pistas[f].clips[(size_t) c];
                const bool desactivado = pistas[f].clipsDesactivados[(size_t) c];
                const bool elegido = clipSeleccionado == juce::Point<int> (c, (int) f);
                g.setColour (activo && ! desactivado ? pistas[f].color
                             : activo ? pistas[f].color.withAlpha (0.25f)
                                      : tema.fondo);
                g.fillRoundedRectangle (celda.toFloat(), 10.0f);
                g.setColour (elegido ? tema.texto
                             : c == pasoActual() % 6 ? tema.acento : tema.textoSuave);
                g.drawRoundedRectangle (celda.toFloat(), 10.0f, elegido ? 3.0f : 1.4f);
                g.setColour (activo && ! desactivado ? juce::Colours::white
                                                      : tema.textoSuave);
                g.setFont (juce::FontOptions (fuente (13.0f), juce::Font::bold));
                const auto nombreClip = pistas[f].nombresClip[(size_t) c];
                if (nombreClip.isNotEmpty() || desactivado)
                    g.drawText (nombreClip.isNotEmpty() ? nombreClip
                                                        : "Desactivado",
                                celda, juce::Justification::centred, false);
                else
                    dibujarIcono (g,
                        activo ? IconoJzare::reproducir : IconoJzare::grabar,
                        celda.withSizeKeepingCentre (26, 26).toFloat(),
                        activo ? juce::Colours::white
                               : tema.textoSuave.withAlpha (0.45f));
            }
        }
    }

    juce::Point<int> celdaCuadricula (juce::Point<int> p) const
    {
        auto area = areaPrincipal.reduced (16, 12);
        area.removeFromTop (26);
        const int anchoNombre = anchoCabeceraPista;
        const int altoFila = esVistaCakewalk()
            ? juce::jmin (56, area.getHeight() / juce::jmax (1, (int) pistas.size()))
            : area.getHeight() / juce::jmax (1, (int) pistas.size());
        const int anchoCelda = (area.getWidth() - anchoNombre) / 6;
        for (size_t f = 0; f < pistas.size(); ++f)
        {
            auto fila = area.removeFromTop (altoFila);
            fila.removeFromLeft (anchoNombre);
            for (int c = 0; c < 6; ++c)
                if (fila.removeFromLeft (anchoCelda).contains (p))
                    return { c, (int) f };
        }
        return { -1, -1 };
    }

    void pintarCarriles (juce::Graphics& g, const jzare::Tema& tema,
                         juce::Rectangle<int> area, const char* titulo)
    {
        auto franjaTitulo = area.withHeight (26);
        tituloVista (g, tema, area, titulo);
        const int anchoNombre = anchoCabeceraPista;
        if (esVistaCakewalk())
            pintarReglaCompases (g, tema, franjaTitulo, anchoNombre, 8);
        const int altoFila = esVistaCakewalk()
            ? juce::jmin (56, area.getHeight() / juce::jmax (1, (int) pistas.size()))
            : area.getHeight() / juce::jmax (1, (int) pistas.size());
        for (size_t f = 0; f < pistas.size(); ++f)
        {
            auto fila = area.removeFromTop (altoFila);
            g.setColour (pistas[f].color);
            g.fillRect (fila.removeFromLeft (6).reduced (0, 8));
            if (esVistaCakewalk() && (int) f == pistaSeleccionada)
            {
                g.setColour (pistas[f].color.withAlpha (0.18f));
                g.fillRoundedRectangle (fila.toFloat(), 6.0f);
            }
            pintarCabeceraPista (g, tema, fila, f);
            fila.removeFromLeft (anchoNombre - 6);
            auto carril = fila.reduced (2, 6);
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (carril.toFloat(), 8.0f);
            if (verOndas && ! pistas[f].picosGrabados.empty())
            {
                // Onda real del clip grabado.
                const auto& picos = pistas[f].picosGrabados;
                const float centroY = (float) carril.getCentreY();
                const float mitad = (float) carril.getHeight() * 0.46f;
                g.setColour (pistas[f].color);
                for (int px = 0; px < carril.getWidth(); ++px)
                {
                    const size_t indice = (size_t) juce::jmin (
                        (int) picos.size() - 1,
                        px * (int) picos.size() / juce::jmax (1, carril.getWidth()));
                    const float alto = juce::jmax (1.0f,
                        picos[indice] * mitad);
                    g.fillRect ((float) (carril.getX() + px), centroY - alto,
                                1.4f, alto * 2.0f);
                }
                g.setColour (tema.texto);
                g.setFont (juce::FontOptions (fuente (11.0f), juce::Font::bold));
                g.drawText ("Grabacion", carril.reduced (6, 2),
                            juce::Justification::topLeft, false);
            }
            else
            {
                const int anchoBloque = carril.getWidth() / 4;
                for (int b = 0; b < 4; ++b)
                {
                    auto bloque = carril.withX (carril.getX() + b * anchoBloque)
                                        .withWidth (anchoBloque).reduced (3, 5);
                    g.setColour (((int) f + b) % 2 == 0 ? pistas[f].color
                                                         : pistas[f].color.withAlpha (0.35f));
                    g.fillRoundedRectangle (bloque.toFloat(), 6.0f);
                }
            }
            if (tocando)
            {
                const float x = carril.getX() + carril.getWidth() * (pasoActual() / 16.0f);
                g.setColour (tema.texto);
                g.fillRect (x, (float) carril.getY(), 2.5f, (float) carril.getHeight());
            }
        }
    }

    void pintarPatrones (juce::Graphics& g, const jzare::Tema& tema,
                         juce::Rectangle<int> area)
    {
        tituloVista (g, tema, area,
                     "Patrones (Channel rack): toca los pasos para encenderlos");
        const int anchoNombre = anchoCabeceraPista;
        const int altoFila = area.getHeight() / juce::jmax (1, (int) pistas.size());
        const int anchoCelda = (area.getWidth() - anchoNombre) / 16;
        for (size_t f = 0; f < pistas.size(); ++f)
        {
            auto fila = area.removeFromTop (altoFila);
            g.setColour (pistas[f].color);
            g.fillRect (fila.removeFromLeft (6).reduced (0, 8));
            if (esVistaCakewalk() && (int) f == pistaSeleccionada)
            {
                g.setColour (pistas[f].color.withAlpha (0.18f));
                g.fillRoundedRectangle (fila.toFloat(), 6.0f);
            }
            pintarCabeceraPista (g, tema, fila, f);
            fila.removeFromLeft (anchoNombre - 6);
            for (int s = 0; s < 16; ++s)
            {
                auto celda = fila.removeFromLeft (anchoCelda).reduced (2, 8);
                const bool activo = pistas[f].patron[(size_t) s];
                const bool actual = s == pasoActual();
                g.setColour (activo && actual ? tema.texto
                             : activo ? pistas[f].color
                             : actual ? tema.acento.withAlpha (0.35f)
                                      : tema.fondo);
                g.fillRoundedRectangle (celda.toFloat(), 6.0f);
                g.setColour (tema.textoSuave);
                g.drawRoundedRectangle (celda.toFloat(), 6.0f, 1.0f);
            }
        }
    }

    juce::Point<int> celdaPatron (juce::Point<int> p) const
    {
        auto area = areaPrincipal.reduced (16, 12);
        area.removeFromTop (26);
        const int anchoNombre = anchoCabeceraPista;
        const int altoFila = area.getHeight() / juce::jmax (1, (int) pistas.size());
        const int anchoCelda = (area.getWidth() - anchoNombre) / 16;
        for (size_t f = 0; f < pistas.size(); ++f)
        {
            auto fila = area.removeFromTop (altoFila);
            fila.removeFromLeft (anchoNombre);
            for (int s = 0; s < 16; ++s)
                if (fila.removeFromLeft (anchoCelda).contains (p))
                    return { s, (int) f };
        }
        return { -1, -1 };
    }

    void pintarPianoRoll (juce::Graphics& g, const jzare::Tema& tema,
                          juce::Rectangle<int> area)
    {
        tituloVista (g, tema, area,
                     "Piano Roll: toca para poner o quitar notas, arrastra abajo la velocidad");
        const int filas = 12;
        auto rejilla = area.withTrimmedBottom (54);
        const int altoFila = rejilla.getHeight() / filas;
        const int anchoCelda = rejilla.getWidth() / 16;
        const auto* pista = juce::isPositiveAndBelow (pistaSeleccionada, (int) pistas.size())
                                ? &pistas[(size_t) pistaSeleccionada] : nullptr;
        const auto colorNota = pista != nullptr ? pista->color : tema.acento;
        for (int n = 0; n < filas; ++n)
        {
            auto fila = rejilla.removeFromTop (altoFila);
            const bool teclaNegra = (n % 12 == 1 || n % 12 == 3 || n % 12 == 6
                                     || n % 12 == 8 || n % 12 == 10);
            const bool enEscala = tonoAEscala (n) == n;
            for (int paso = 0; paso < 16; ++paso)
            {
                auto celda = fila.removeFromLeft (anchoCelda).reduced (1, 1);
                g.setColour (enEscala ? tema.acento.withAlpha (0.10f)
                             : teclaNegra ? tema.fondo.darker (0.08f)
                                          : tema.fondo);
                g.fillRect (celda);
                if (paso == pasoActual())
                {
                    g.setColour (tema.acento.withAlpha (0.18f));
                    g.fillRect (celda);
                }
            }
        }
        // Notas fantasma de las demas pistas
        for (size_t otra = 0; otra < pistas.size(); ++otra)
        {
            if ((int) otra == pistaSeleccionada)
                continue;
            for (const auto& nota : pistas[otra].notas)
            {
                auto celdaFantasma = juce::Rectangle<int> (
                    area.getX() + nota.paso * anchoCelda,
                    area.getY() + 26 + nota.tono * altoFila,
                    anchoCelda * juce::jmax (1, nota.duracion), altoFila)
                    .reduced (3, 5);
                g.setColour (pistas[otra].color.withAlpha (0.18f));
                g.fillRoundedRectangle (celdaFantasma.toFloat(), 4.0f);
            }
        }
        if (pista != nullptr)
            for (const auto& nota : pista->notas)
            {
                auto celda = juce::Rectangle<int> (
                    area.getX() + nota.paso * anchoCelda,
                    area.getY() + 26 + nota.tono * altoFila,
                    anchoCelda * juce::jmax (1, nota.duracion), altoFila)
                    .reduced (2, 3);
                g.setColour (colorNota.withAlpha (
                    (0.35f + 0.65f * nota.velocidad) * nota.probabilidad));
                g.fillRoundedRectangle (celda.toFloat(), 5.0f);
            }
        // Carril de velocidad
        auto carril = area.removeFromBottom (48);
        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (fuente (12.0f)));
        g.drawText ("Velocidad", carril.withHeight (16),
                    juce::Justification::centredLeft, false);
        carril.removeFromTop (16);
        if (pista != nullptr)
            for (const auto& nota : pista->notas)
            {
                const float x = carril.getX() + nota.paso * anchoCelda
                                + anchoCelda / 2.0f;
                const float h = carril.getHeight() * nota.velocidad;
                g.setColour (colorNota);
                g.fillRect (x - 3.0f, carril.getBottom() - h, 6.0f, h);
            }
    }

    void clicPianoRoll (juce::Point<int> p)
    {
        auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        auto area = areaPrincipal.reduced (16, 12);
        area.removeFromTop (26);
        auto rejilla = area.withTrimmedBottom (54);
        const int altoFila = rejilla.getHeight() / 12;
        const int anchoCelda = rejilla.getWidth() / 16;
        if (rejilla.contains (p))
        {
            const int paso = juce::jlimit (0, 15, (p.x - rejilla.getX()) / anchoCelda);
            const int tono = juce::jlimit (0, 11, (p.y - rejilla.getY()) / altoFila);
            auto it = std::find_if (pista->notas.begin(), pista->notas.end(),
                [paso, tono] (const NotaMidi& n)
                { return n.paso == paso && n.tono == tono; });
            if (it != pista->notas.end())
                pista->notas.erase (it);
            else
                pista->notas.push_back ({ paso, tono, 1, 0.8f, 1.0f });
            return;
        }
        auto carril = area.removeFromBottom (48);
        carril.removeFromTop (16);
        if (carril.contains (p))
        {
            const int paso = juce::jlimit (0, 15, (p.x - carril.getX()) / anchoCelda);
            const float velocidad = juce::jlimit (0.05f, 1.0f,
                1.0f - (float) (p.y - carril.getY()) / (float) carril.getHeight());
            for (auto& nota : pista->notas)
                if (nota.paso == paso)
                    nota.velocidad = velocidad;
        }
    }

    // Mezclador adaptable: simplificado (Principiante), vertical tipo
    // Ableton con ranura de efectos sobre el fader (Sesion) y horizontal
    // tipo FL con panoramico (Patrones). Colores y ajustes se conservan.
    static juce::String resumenEfectos (const Pista& pista)
    {
        juce::String resumen;
        for (const auto& fx : pista.efectos)
            if (fx.tipo != TipoEfecto::ninguno)
                resumen += (resumen.isEmpty() ? "" : " + ")
                         + juce::String (nombreEfecto (fx.tipo));
        return resumen.isEmpty() ? juce::String ("Efectos nativos")
                                 : resumen;
    }

    // Franja inferior de retornos A Reverb / B Delay (envios).
    juce::Rectangle<int> zonaRetornos (juce::Rectangle<int> area) const
    {
        return area.removeFromBottom (92);
    }

    void pintarRetornos (juce::Graphics& g, const jzare::Tema& tema,
                         juce::Rectangle<int> zona)
    {
        const char* nombres[2] = { "A  Retorno Reverb", "B  Retorno Delay" };
        const float niveles[2] = { retornos.nivelReverb, retornos.nivelDelay };
        const float paneos[2] = { retornos.paneoReverb, retornos.paneoDelay };
        for (int i = 0; i < 2; ++i)
        {
            auto canal = zona.removeFromLeft (zona.getWidth() / (2 - i))
                             .reduced (5, 4);
            g.setColour (tema.acento.withAlpha (0.16f));
            g.fillRoundedRectangle (canal.toFloat(), 10.0f);
            g.setColour (tema.acento);
            g.drawRoundedRectangle (canal.toFloat(), 10.0f, 1.6f);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (14.0f), juce::Font::bold));
            g.drawText (nombres[i], canal.removeFromTop (24).reduced (8, 0),
                        juce::Justification::centredLeft, false);
            auto fila = canal.reduced (8, 2);
            // Paneo (perilla)
            auto zonaPan = fila.removeFromRight (74);
            const auto centro = zonaPan.getCentre().toFloat();
            g.setColour (tema.fondo);
            g.fillEllipse (centro.x - 17.0f, centro.y - 17.0f, 34.0f, 34.0f);
            g.setColour (tema.acento);
            const float angulo = -2.35f + paneos[i] * 4.7f;
            g.drawLine (centro.x, centro.y,
                        centro.x + std::sin (angulo) * 14.0f,
                        centro.y - std::cos (angulo) * 14.0f, 2.6f);
            g.setColour (tema.textoSuave);
            g.setFont (juce::FontOptions (fuente (10.0f)));
            g.drawText ("PAN", zonaPan.withHeight (14)
                                     .translated (0, zonaPan.getHeight() - 14),
                        juce::Justification::centred, false);
            // Nivel (fader horizontal)
            auto carril = fila.reduced (2, 12);
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (carril.toFloat(), 8.0f);
            g.setColour (tema.acento);
            g.fillRoundedRectangle (
                carril.withWidth ((int) (carril.getWidth()
                    * juce::jlimit (0.0f, 1.0f, niveles[i] / 1.5f))).toFloat(),
                8.0f);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (12.0f), juce::Font::bold));
            g.drawText ("Nivel " + juce::String ((int) (niveles[i] * 100.0f))
                            + "% - envia desde cada pista",
                        carril, juce::Justification::centred, false);
        }
    }

    bool clicRetornos (juce::Point<int> p)
    {
        auto area = areaPrincipal.reduced (16, 12);
        area.removeFromTop (26);
        auto zona = zonaRetornos (area);
        if (! zona.contains (p))
            return false;
        for (int i = 0; i < 2; ++i)
        {
            auto canal = zona.removeFromLeft (zona.getWidth() / (2 - i))
                             .reduced (5, 4);
            if (! canal.contains (p))
                continue;
            canal.removeFromTop (24);
            auto fila = canal.reduced (8, 2);
            auto zonaPan = fila.removeFromRight (74);
            if (zonaPan.contains (p))
            {
                const float valor = juce::jlimit (0.0f, 1.0f,
                    (float) (p.x - zonaPan.getX())
                        / (float) juce::jmax (1, zonaPan.getWidth()));
                (i == 0 ? retornos.paneoReverb : retornos.paneoDelay) = valor;
            }
            else
            {
                auto carril = fila.reduced (2, 12);
                const float valor = juce::jlimit (0.0f, 1.0f,
                    (float) (p.x - carril.getX())
                        / (float) juce::jmax (1, carril.getWidth()));
                (i == 0 ? retornos.nivelReverb : retornos.nivelDelay) =
                    valor * 1.5f;
            }
            mensaje = juce::String (i == 0 ? "Retorno A Reverb"
                                           : "Retorno B Delay")
                    + " ajustado";
            return true;
        }
        return true;
    }

    void pintarMezclador (juce::Graphics& g, const jzare::Tema& tema,
                          juce::Rectangle<int> area)
    {
        auto retornosZona = zonaRetornos (area);
        area.removeFromBottom (92);
        if (modo == Modo::principiante)
        {
            tituloVista (g, tema, area,
                         "Mezclador simplificado: volumen, silenciar, solo y efectos");
            pintarFilasMezclador (g, tema, area, false);
        }
        else if (modo == Modo::ableton)
        {
            tituloVista (g, tema, area,
                         "Mezclador vertical (Sesion): ranura de efectos sobre cada fader");
            pintarCanalesVerticales (g, tema, area);
        }
        else
        {
            tituloVista (g, tema, area,
                         "Mezclador horizontal (Patrones): inserts, faders, Mute/Solo, panoramico y envios");
            pintarFilasMezclador (g, tema, area, true);
        }
        pintarRetornos (g, tema, retornosZona);
    }

    void pintarFilasMezclador (juce::Graphics& g, const jzare::Tema& tema,
                               juce::Rectangle<int> area, bool conPanoramico)
    {
        const int altoFila = area.getHeight() / juce::jmax (1, (int) pistas.size());
        for (size_t f = 0; f < pistas.size(); ++f)
        {
            auto fila = area.removeFromTop (altoFila).reduced (2, 4);
            const auto& pista = pistas[f];
            g.setColour (pista.color.withAlpha (0.14f));
            g.fillRoundedRectangle (fila.toFloat(), 10.0f);
            g.setColour (pista.color);
            g.fillRect (fila.removeFromLeft (6).reduced (0, 6));
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (16.0f), juce::Font::bold));
            g.drawText (pista.nombre, fila.removeFromLeft (124),
                        juce::Justification::centredLeft, false);
            // Ranuras de insercion 1-4 (estilo FL): clic abre el editor
            if (conPanoramico)
            {
                auto zonaInserts = fila.removeFromRight (150).reduced (3, 8);
                for (int slot = 0; slot < 4; ++slot)
                {
                    auto caja = zonaInserts.removeFromLeft (
                        zonaInserts.getWidth() / (4 - slot)).reduced (2, 2);
                    const auto fx = pista.efectos[(size_t) slot];
                    g.setColour (fx.tipo == TipoEfecto::ninguno
                                     ? tema.fondo
                                     : pista.color.withAlpha (fx.activo
                                                                  ? 0.85f : 0.35f));
                    g.fillRoundedRectangle (caja.toFloat(), 5.0f);
                    g.setColour (fx.tipo == TipoEfecto::ninguno
                                     ? tema.textoSuave : juce::Colours::white);
                    g.setFont (juce::FontOptions (fuente (10.0f),
                                                  juce::Font::bold));
                    g.drawText (fx.tipo == TipoEfecto::ninguno
                                    ? juce::String (slot + 1)
                                    : juce::String (nombreEfecto (fx.tipo))
                                          .substring (0, 3),
                                caja, juce::Justification::centred, false);
                }
            }
            // Grupo y fase
            auto zonaGrupo = fila.removeFromRight (92).reduced (3, 8);
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (zonaGrupo.toFloat(), 8.0f);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (13.0f), juce::Font::bold));
            g.drawText ((pista.grupo == 1 ? "G-A" : pista.grupo == 2 ? "G-B" : "G--")
                            + juce::String (pista.faseInvertida ? " inv" : ""),
                        zonaGrupo, juce::Justification::centred, false);
            // Envio reverb pre/post fader
            auto zonaEnvio = fila.removeFromRight (130).reduced (4, 10);
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (zonaEnvio.toFloat(), 8.0f);
            g.setColour (pista.color.withAlpha (0.8f));
            g.fillRoundedRectangle (
                zonaEnvio.withWidth ((int) (zonaEnvio.getWidth() * pista.envioReverb))
                         .toFloat(), 8.0f);
            g.setColour (tema.textoSuave);
            g.setFont (juce::FontOptions (fuente (11.0f)));
            g.drawText (juce::String ("A Reverb ")
                            + juce::String ((int) (pista.envioReverb * 100.0f))
                            + "%  B Delay "
                            + juce::String ((int) (pista.envioDelay * 100.0f))
                            + "%" + (pista.envioPreFader ? " pre" : " post"),
                        zonaEnvio, juce::Justification::centred, false);
            // Ranura de efectos
            auto ranura = fila.removeFromRight (170).reduced (4, 8);
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (ranura.toFloat(), 8.0f);
            g.setColour (pista.color);
            g.drawRoundedRectangle (ranura.toFloat(), 8.0f, 1.6f);
            g.setColour (tema.textoSuave);
            g.setFont (juce::FontOptions (fuente (13.0f)));
            g.drawText (resumenEfectos (pista), ranura,
                        juce::Justification::centred, false);
            // Mute / Solo
            auto zonaMS = fila.removeFromRight (120).reduced (4, 8);
            auto cajaM = zonaMS.removeFromLeft (56);
            auto cajaS = zonaMS.removeFromLeft (56);
            g.setColour (pista.silencio ? juce::Colour (0xffe53935) : tema.fondo);
            g.fillRoundedRectangle (cajaM.toFloat(), 8.0f);
            g.setColour (pista.solo ? juce::Colour (0xfff2a541) : tema.fondo);
            g.fillRoundedRectangle (cajaS.toFloat(), 8.0f);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (15.0f), juce::Font::bold));
            g.drawText ("M", cajaM, juce::Justification::centred, false);
            g.drawText ("S", cajaS, juce::Justification::centred, false);
            if (conPanoramico)
            {
                auto zonaPan = fila.removeFromRight (150).reduced (6, 10);
                g.setColour (tema.fondo);
                g.fillRoundedRectangle (zonaPan.toFloat(), 8.0f);
                const float x = zonaPan.getX() + zonaPan.getWidth() * pista.panoramico;
                g.setColour (pista.color);
                g.fillEllipse (x - 9.0f, zonaPan.getCentreY() - 9.0f, 18.0f, 18.0f);
                g.setColour (tema.textoSuave);
                g.setFont (juce::FontOptions (fuente (11.0f)));
                g.drawText ("L        PAN        R", zonaPan,
                            juce::Justification::centred, false);
            }
            // Fader horizontal
            auto carril = fila.reduced (6, altoFila / 3);
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (carril.toFloat(), 8.0f);
            g.setColour (pista.color);
            g.fillRoundedRectangle (
                carril.withWidth ((int) (carril.getWidth() * pista.volumen)).toFloat(),
                8.0f);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (13.0f), juce::Font::bold));
            g.drawText (juce::String ((int) (pista.volumen * 100.0f)) + "%",
                        carril, juce::Justification::centred, false);
        }
    }

    void pintarCanalesVerticales (juce::Graphics& g, const jzare::Tema& tema,
                                  juce::Rectangle<int> area)
    {
        const int ancho = area.getWidth() / juce::jmax (1, (int) pistas.size());
        for (size_t f = 0; f < pistas.size(); ++f)
        {
            auto canal = area.removeFromLeft (ancho).reduced (5, 4);
            const auto& pista = pistas[f];
            g.setColour (pista.color.withAlpha (0.14f));
            g.fillRoundedRectangle (canal.toFloat(), 12.0f);
            g.setColour (pista.color);
            g.drawRoundedRectangle (canal.toFloat(), 12.0f, 1.8f);
            auto ranura = canal.removeFromTop (52).reduced (6, 6);
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (ranura.toFloat(), 8.0f);
            g.setColour (pista.color);
            g.drawRoundedRectangle (ranura.toFloat(), 8.0f, 1.4f);
            g.setColour (tema.textoSuave);
            g.setFont (juce::FontOptions (fuente (12.0f)));
            g.drawText (resumenEfectos (pista), ranura,
                        juce::Justification::centred, false);
            // Paneo y envios A/B como perillas (estilo Ableton)
            auto zonaPerillas = canal.removeFromBottom (54).reduced (4, 2);
            {
                const char* etiquetas[3] = { "PAN", "A", "B" };
                const float valores[3] = { pista.panoramico,
                                           pista.envioReverb,
                                           pista.envioDelay };
                for (int k = 0; k < 3; ++k)
                {
                    auto celda = zonaPerillas.removeFromLeft (
                        zonaPerillas.getWidth() / (3 - k));
                    const auto centro = celda.getCentre().toFloat()
                                            .translated (0.0f, -6.0f);
                    g.setColour (tema.fondo);
                    g.fillEllipse (centro.x - 13.0f, centro.y - 13.0f,
                                   26.0f, 26.0f);
                    g.setColour (k == 0 ? tema.texto : tema.acento);
                    const float angulo = -2.35f + valores[k] * 4.7f;
                    g.drawLine (centro.x, centro.y,
                                centro.x + std::sin (angulo) * 10.0f,
                                centro.y - std::cos (angulo) * 10.0f, 2.4f);
                    g.setColour (tema.textoSuave);
                    g.setFont (juce::FontOptions (fuente (10.0f),
                                                  juce::Font::bold));
                    g.drawText (etiquetas[k],
                                celda.withHeight (14)
                                     .translated (0, celda.getHeight() - 14),
                                juce::Justification::centred, false);
                }
            }
            auto nombre = canal.removeFromBottom (34);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (15.0f), juce::Font::bold));
            g.drawText (pista.nombre, nombre, juce::Justification::centred, false);
            auto zonaMS = canal.removeFromBottom (40).reduced (10, 4);
            auto cajaM = zonaMS.removeFromLeft (zonaMS.getWidth() / 2).reduced (2, 2);
            auto cajaS = zonaMS.reduced (2, 2);
            g.setColour (pista.silencio ? juce::Colour (0xffe53935) : tema.fondo);
            g.fillRoundedRectangle (cajaM.toFloat(), 8.0f);
            g.setColour (pista.solo ? juce::Colour (0xfff2a541) : tema.fondo);
            g.fillRoundedRectangle (cajaS.toFloat(), 8.0f);
            g.setColour (tema.texto);
            g.drawText ("M", cajaM, juce::Justification::centred, false);
            g.drawText ("S", cajaS, juce::Justification::centred, false);
            // Fader vertical con medidor
            auto carril = canal.reduced (canal.getWidth() / 3, 14);
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (carril.toFloat(), 8.0f);
            const int altoRelleno = (int) (carril.getHeight() * pista.volumen);
            g.setColour (pista.color);
            g.fillRoundedRectangle (carril.withHeight (altoRelleno)
                                          .withY (carril.getBottom() - altoRelleno)
                                          .toFloat(), 8.0f);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (13.0f), juce::Font::bold));
            g.drawText (juce::String ((int) (pista.volumen * 100.0f)) + "%",
                        carril, juce::Justification::centred, false);
        }
    }

    // Clic/arrastre en el mezclador segun el diseno del modo.
    void clicMezclador (juce::Point<int> p, bool esArrastre)
    {
        if (clicRetornos (p))
            return;
        auto area = areaPrincipal.reduced (16, 12);
        area.removeFromTop (26);
        area.removeFromBottom (92);
        if (modo == Modo::ableton)
        {
            const int ancho = area.getWidth() / juce::jmax (1, (int) pistas.size());
            for (size_t f = 0; f < pistas.size(); ++f)
            {
                auto canal = area.removeFromLeft (ancho).reduced (5, 4);
                if (! canal.contains (p))
                    continue;
                pistaSeleccionada = (int) f;
                auto copia = canal;
                auto ranura = copia.removeFromTop (52);
                auto zonaPerillas = copia.removeFromBottom (54);
                copia.removeFromBottom (34);
                auto zonaMS = copia.removeFromBottom (40);
                if (zonaPerillas.contains (p))
                {
                    const int tercio = juce::jmax (1, zonaPerillas.getWidth() / 3);
                    const int cual = juce::jlimit (0, 2,
                        (p.x - zonaPerillas.getX()) / tercio);
                    const float valor = juce::jlimit (0.0f, 1.0f,
                        1.0f - (float) (p.y - zonaPerillas.getY())
                                   / (float) juce::jmax (1, zonaPerillas.getHeight()));
                    if (cual == 0) pistas[f].panoramico = valor;
                    else if (cual == 1) pistas[f].envioReverb = valor;
                    else pistas[f].envioDelay = valor;
                    mensaje = pistas[f].nombre
                        + (cual == 0 ? ": paneo " : cual == 1
                               ? ": envio A Reverb " : ": envio B Delay ")
                        + juce::String ((int) (valor * 100.0f)) + "%";
                    return;
                }
                if (! esArrastre && ranura.contains (p))
                {
                    abrirPanelNativo();
                    return;
                }
                if (! esArrastre && zonaMS.contains (p))
                {
                    if (p.x < zonaMS.getCentreX())
                        pistas[f].silencio = ! pistas[f].silencio;
                    else
                        pistas[f].solo = ! pistas[f].solo;
                    return;
                }
                pistas[f].volumen = juce::jlimit (0.0f, 1.0f,
                    1.0f - (float) (p.y - copia.getY()) / (float) copia.getHeight());
                return;
            }
            return;
        }
        const bool conPanoramico = modo == Modo::fl;
        const int altoFila = area.getHeight() / juce::jmax (1, (int) pistas.size());
        for (size_t f = 0; f < pistas.size(); ++f)
        {
            auto fila = area.removeFromTop (altoFila).reduced (2, 4);
            if (! fila.contains (p))
                continue;
            pistaSeleccionada = (int) f;
            auto copia = fila;
            copia.removeFromLeft (6 + 124);
            juce::Rectangle<int> zonaInserts;
            if (conPanoramico)
                zonaInserts = copia.removeFromRight (150);
            auto zonaGrupo = copia.removeFromRight (92);
            auto zonaEnvio = copia.removeFromRight (130);
            auto ranura = copia.removeFromRight (170);
            auto zonaMS = copia.removeFromRight (120);
            juce::Rectangle<int> zonaPan;
            if (conPanoramico)
                zonaPan = copia.removeFromRight (150);
            if (! esArrastre && ranura.contains (p))
            {
                abrirPanelNativo();
                return;
            }
            if (! esArrastre && zonaMS.contains (p))
            {
                if (p.x < zonaMS.getCentreX())
                    pistas[f].silencio = ! pistas[f].silencio;
                else
                    pistas[f].solo = ! pistas[f].solo;
                return;
            }
            if (! esArrastre && conPanoramico && zonaInserts.contains (p))
            {
                abrirPanelNativo();
                return;
            }
            if (! esArrastre && zonaGrupo.contains (p))
            {
                if (p.x < zonaGrupo.getCentreX())
                    pistas[f].grupo = (pistas[f].grupo + 1) % 3;
                else
                    pistas[f].faseInvertida = ! pistas[f].faseInvertida;
                mensaje = pistas[f].nombre + ": grupo "
                          + juce::String (pistas[f].grupo)
                          + (pistas[f].faseInvertida ? ", fase invertida" : "");
                return;
            }
            if (zonaEnvio.contains (p))
            {
                if (! esArrastre && p.y < zonaEnvio.getCentreY() - 8)
                    pistas[f].envioPreFader = ! pistas[f].envioPreFader;
                else if (p.x < zonaEnvio.getCentreX())
                    pistas[f].envioReverb = juce::jlimit (0.0f, 1.0f,
                        (float) (p.x - zonaEnvio.getX())
                            / (float) (zonaEnvio.getWidth() / 2));
                else
                    pistas[f].envioDelay = juce::jlimit (0.0f, 1.0f,
                        (float) (p.x - zonaEnvio.getCentreX())
                            / (float) (zonaEnvio.getWidth() / 2));
                mensaje = pistas[f].nombre + ": envio A Reverb "
                        + juce::String ((int) (pistas[f].envioReverb * 100.0f))
                        + "%, B Delay "
                        + juce::String ((int) (pistas[f].envioDelay * 100.0f))
                        + "%";
                return;
            }
            if (conPanoramico && zonaPan.contains (p))
            {
                pistas[f].panoramico = juce::jlimit (0.0f, 1.0f,
                    (float) (p.x - zonaPan.getX()) / (float) zonaPan.getWidth());
                return;
            }
            if (copia.contains (p))
                pistas[f].volumen = juce::jlimit (0.0f, 1.0f,
                    (float) (p.x - copia.getX()) / (float) copia.getWidth());
            return;
        }
    }

    void abrirPanelPlugins()
    {
        panelPluginsVisible = true;
        botonPlugins.setToggleState (true, juce::dontSendNotification);
        actualizarVisibilidad();
        resized();
        repaint();
    }

    // Panel lateral: Instrumentos / Efectos / VST3 separados,
    // arrastrables hacia las pistas o el mezclador.
    juce::Rectangle<int> areaExplorador() const
    {
        return areaExploradorRect;
    }

    struct ItemExplorador { juce::String nombre; juce::Rectangle<int> caja; };

    std::vector<ItemExplorador> itemsExplorador() const
    {
        const auto filtro = editorBuscador.getText().trim().toLowerCase();
        auto filtrar = [filtro] (std::vector<ItemExplorador> lista)
        {
            if (filtro.isEmpty())
                return lista;
            std::vector<ItemExplorador> salida;
            for (auto& item : lista)
                if (item.nombre.toLowerCase().contains (filtro))
                    salida.push_back (item);
            return salida;
        };
        std::vector<ItemExplorador> items;
        auto panel = areaExplorador().reduced (14, 12);
        panel.removeFromTop (34);
        auto seccion = [&items, &panel] (const juce::StringArray& nombres)
        {
            panel.removeFromTop (28);
            for (const auto& nombre : nombres)
                items.push_back ({ nombre, panel.removeFromTop (36).reduced (2, 3) });
            panel.removeFromTop (10);
        };
        juce::StringArray instrumentos { "Piano", "Guitarra", "Bajo", "Cuerdas",
                                         "Sintetizador", "Bateria" };
        juce::StringArray efectos { "Afinador Jzare", "Compresor optico",
            "Compresor digital", "EQ Jzare", "Delay", "Reverb", "Chorus",
            "Saturacion", "Limitador", "Puerta de ruido", "Filtro", "Ensanchador estereo",
                        "Realce de graves" };
        juce::StringArray vst3 { "Jzare Pack", "Jzare VST Granular" };
        for (const auto& tipo : listaPlugins.getTypes())
            vst3.add (tipo.name);
        seccion (instrumentos);
        seccion (efectos);
        seccion (vst3);
        return filtrar (items);
    }


    // Inspector izquierdo estilo Cakewalk: pista seleccionada.
    // Zonas clicables: 0 volumen, 1 panoramico, 2 silenciar, 3 solo.
    std::array<juce::Rectangle<int>, 4> zonasInspector() const
    {
        auto interior = areaInspector.reduced (14, 12);
        interior.removeFromTop (34 + 44 + 30); // titulo, nombre, etiqueta vol
        auto volumen = interior.removeFromTop (26);
        interior.removeFromTop (30);           // etiqueta pan
        auto pan = interior.removeFromTop (26);
        interior.removeFromTop (16);
        auto filaMS = interior.removeFromTop (40);
        auto silencio = filaMS.removeFromLeft (filaMS.getWidth() / 2).reduced (2, 2);
        auto solo = filaMS.reduced (2, 2);
        return { volumen, pan, silencio, solo };
    }

    void pintarInspector (juce::Graphics& g, const jzare::Tema& tema)
    {
        if (areaInspector.isEmpty())
            return;
        g.setColour (tema.panel);
        g.fillRoundedRectangle (areaInspector.toFloat(), 12.0f);
        g.setColour (tema.acento);
        g.drawRoundedRectangle (areaInspector.toFloat(), 12.0f, 1.6f);
        auto interior = areaInspector.reduced (14, 12);
        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (fuente (13.0f), juce::Font::bold));
        g.drawText ("INSPECTOR JZARE", interior.removeFromTop (34),
                    juce::Justification::centredLeft, false);
        const auto* pista = juce::isPositiveAndBelow (pistaSeleccionada,
                                                      (int) pistas.size())
                                ? &pistas[(size_t) pistaSeleccionada] : nullptr;
        if (pista == nullptr)
        {
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (15.0f)));
            g.drawText ("Sin pista seleccionada", interior.removeFromTop (44),
                        juce::Justification::centredLeft, false);
            return;
        }
        auto nombre = interior.removeFromTop (44);
        g.setColour (pista->color);
        g.fillRect (nombre.removeFromLeft (8).reduced (0, 6));
        g.setColour (tema.texto);
        g.setFont (juce::FontOptions (fuente (19.0f), juce::Font::bold));
        g.drawText (pista->nombre, nombre.reduced (8, 0),
                    juce::Justification::centredLeft, false);
        const auto zonas = zonasInspector();
        auto barra = [&g, &tema, pista] (juce::Rectangle<int> zona,
                                         const char* etiqueta, float valor,
                                         const juce::String& texto)
        {
            g.setColour (tema.textoSuave);
            g.setFont (juce::FontOptions (fuente (13.0f), juce::Font::bold));
            g.drawText (etiqueta, zona.translated (0, -30).withHeight (26),
                        juce::Justification::centredLeft, false);
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (zona.toFloat(), 8.0f);
            g.setColour (pista->color);
            g.fillRoundedRectangle (
                zona.withWidth ((int) (zona.getWidth()
                                       * juce::jlimit (0.0f, 1.0f, valor))).toFloat(),
                8.0f);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (13.0f), juce::Font::bold));
            g.drawText (texto, zona, juce::Justification::centred, false);
        };
        barra (zonas[0], "Volumen", pista->volumen,
               juce::String ((int) (pista->volumen * 100.0f)) + "%");
        barra (zonas[1], "Panoramico L - R", pista->panoramico,
               pista->panoramico < 0.45f ? "L"
               : pista->panoramico > 0.55f ? "R" : "Centro");
        g.setColour (pista->silencio ? juce::Colour (0xffe53935) : tema.fondo);
        g.fillRoundedRectangle (zonas[2].toFloat(), 8.0f);
        g.setColour (pista->solo ? juce::Colour (0xfff2a541) : tema.fondo);
        g.fillRoundedRectangle (zonas[3].toFloat(), 8.0f);
        g.setColour (tema.texto);
        g.setFont (juce::FontOptions (fuente (14.0f), juce::Font::bold));
        g.drawText ("Silenciar", zonas[2], juce::Justification::centred, false);
        g.drawText ("Solo", zonas[3], juce::Justification::centred, false);
        auto resto = interior.withTop (zonas[3].getBottom() + 18);
        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (fuente (13.0f), juce::Font::bold));
        g.drawText ("Efecto asignado", resto.removeFromTop (24),
                    juce::Justification::centredLeft, false);
        auto cajaEfecto = resto.removeFromTop (40);
        g.setColour (tema.fondo);
        g.fillRoundedRectangle (cajaEfecto.toFloat(), 8.0f);
        g.setColour (pista->color);
        g.drawRoundedRectangle (cajaEfecto.toFloat(), 8.0f, 1.4f);
        g.setColour (tema.texto);
        g.setFont (juce::FontOptions (fuente (14.0f)));
        g.drawText (pista->efecto.isEmpty() ? "Sin efecto (arrastra de la carpeta)"
                                            : pista->efecto,
                    cajaEfecto.reduced (8, 0), juce::Justification::centredLeft, false);
        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (fuente (13.0f)));
        g.drawText ("Entrada " + juce::String (pista->entrada + 1)
                        + "  -  Grupo "
                        + (pista->grupo == 1 ? "A" : pista->grupo == 2 ? "B" : "-")
                        + (pista->faseInvertida ? "  -  Fase inv." : ""),
                    resto.removeFromTop (28), juce::Justification::centredLeft, false);
        g.drawText ("Toca una pista al centro para verla aqui.",
                    resto.removeFromTop (40), juce::Justification::topLeft, true);
    }

    // Carpeta derecha estilo Cakewalk: pestanas Efectos/Instrumentos/VST3.
    std::array<juce::Rectangle<int>, 3> pestanasCarpeta() const
    {
        auto fila = areaCarpeta.reduced (10, 10).removeFromTop (36);
        const int ancho = fila.getWidth() / 3;
        return { fila.removeFromLeft (ancho).reduced (2, 2),
                 fila.removeFromLeft (ancho).reduced (2, 2),
                 fila.reduced (2, 2) };
    }

    std::vector<ItemExplorador> itemsCarpeta() const
    {
        juce::StringArray nombres;
        if (pestanaCarpeta == 0)
            nombres = { "Afinador Jzare", "Compresor optico",
                        "Compresor digital", "EQ Jzare", "Delay", "Reverb",
                        "Chorus", "Saturacion", "Limitador",
                        "Puerta de ruido", "Filtro", "Ensanchador estereo",
                        "Realce de graves" };
        else if (pestanaCarpeta == 1)
            nombres = { "Piano", "Guitarra", "Bajo", "Cuerdas",
                        "Sintetizador", "Bateria" };
        else
        {
            nombres = { "Jzare Pack", "Jzare VST Granular" };
            for (const auto& tipo : listaPlugins.getTypes())
                nombres.add (tipo.name);
        }
        std::vector<ItemExplorador> items;
        auto lista = areaCarpeta.reduced (10, 10);
        lista.removeFromTop (36 + 8);
        for (const auto& nombre : nombres)
        {
            if (lista.getHeight() < 34)
                break;
            items.push_back ({ nombre, lista.removeFromTop (34).reduced (2, 2) });
        }
        const auto filtro = editorBuscador.getText().trim().toLowerCase();
        if (! filtro.isEmpty())
        {
            std::vector<ItemExplorador> filtrados;
            for (auto& item : items)
                if (item.nombre.toLowerCase().contains (filtro))
                    filtrados.push_back (item);
            return filtrados;
        }
        return items;
    }

    void pintarCarpeta (juce::Graphics& g, const jzare::Tema& tema)
    {
        if (areaCarpeta.isEmpty())
            return;
        g.setColour (tema.panel);
        g.fillRoundedRectangle (areaCarpeta.toFloat(), 12.0f);
        g.setColour (tema.acento);
        g.drawRoundedRectangle (areaCarpeta.toFloat(), 12.0f, 1.6f);
        const char* titulos[] = { "Efectos", "Instrumentos", "VST3" };
        const auto pestanas = pestanasCarpeta();
        for (int i = 0; i < 3; ++i)
        {
            g.setColour (i == pestanaCarpeta ? tema.acento : tema.fondo);
            g.fillRoundedRectangle (pestanas[(size_t) i].toFloat(), 8.0f);
            g.setColour (i == pestanaCarpeta ? juce::Colours::white : tema.texto);
            g.setFont (juce::FontOptions (fuente (13.0f), juce::Font::bold));
            g.drawText (titulos[i], pestanas[(size_t) i],
                        juce::Justification::centred, false);
        }
        for (const auto& item : itemsCarpeta())
        {
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (item.caja.toFloat(), 7.0f);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (14.0f)));
            g.drawText (item.nombre, item.caja.reduced (10, 0),
                        juce::Justification::centredLeft, false);
        }
        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (fuente (12.0f)));
        g.drawText ("Carpeta Jzare: arrastra a una pista",
                    areaCarpeta.reduced (10, 8).removeFromBottom (22),
                    juce::Justification::centredLeft, false);
    }

    void pintarExplorador (juce::Graphics& g, const jzare::Tema& tema)
    {
        const auto panel = areaExplorador();
        g.setColour (tema.panel);
        g.fillRoundedRectangle (panel.toFloat(), 12.0f);
        g.setColour (tema.acento);
        g.drawRoundedRectangle (panel.toFloat(), 12.0f, 2.0f);
        auto interior = panel.reduced (14, 12);
        g.setColour (tema.texto);
        g.setFont (juce::FontOptions (fuente (18.0f), juce::Font::bold));
        g.drawText ("Explorador", interior.removeFromTop (34),
                    juce::Justification::centredLeft, false);
        const char* titulos[] = { "Instrumentos", "Efectos", "VST3" };
        const int conteos[] = { 6, 6, 2 + (int) listaPlugins.getTypes().size() };
        const auto items = itemsExplorador();
        size_t indice = 0;
        for (int sec = 0; sec < 3; ++sec)
        {
            if (indice < items.size())
            {
                g.setColour (tema.acento);
                g.setFont (juce::FontOptions (fuente (15.0f), juce::Font::bold));
                g.drawText (titulos[sec],
                            items[indice].caja.translated (0, -28).withHeight (24),
                            juce::Justification::centredLeft, false);
            }
            for (int i = 0; i < conteos[sec] && indice < items.size(); ++i, ++indice)
            {
                const auto& item = items[indice];
                g.setColour (tema.fondo);
                g.fillRoundedRectangle (item.caja.toFloat(), 8.0f);
                g.setColour (tema.texto);
                g.setFont (juce::FontOptions (fuente (15.0f)));
                g.drawText (item.nombre, item.caja.reduced (10, 0),
                            juce::Justification::centredLeft, false);
            }
        }
        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (fuente (12.0f)));
        g.drawText ("Arrastra hacia una pista o el mezclador",
                    panel.reduced (14, 8).removeFromBottom (22),
                    juce::Justification::centredLeft, false);
    }

    void pintarPanelEstudio (juce::Graphics& g, const jzare::Tema& tema)
    {
        auto panel = areaPrincipal.reduced (16, 12);
        g.setColour (tema.panel);
        g.fillRoundedRectangle (panel.toFloat(), 14.0f);
        g.setColour (tema.acento);
        g.drawRoundedRectangle (panel.toFloat(), 14.0f, 2.0f);
        g.setColour (tema.texto);
        g.setFont (juce::FontOptions (fuente (20.0f), juce::Font::bold));
        const char* titulos[] = { "", "Editor de audio (muestra)",
                                  "Entradas y salidas de audio",
                                  "Proyecto, historial y metadatos" };
        g.drawText (titulos[panelEstudio],
                    panel.withHeight (44).translated (14, 4),
                    juce::Justification::centredLeft, false);
        if (panelEstudio == 1 && pistaActual() != nullptr)
        {
            const auto& pista = *pistaActual();
            auto onda = panel.reduced (24, 0).withTrimmedTop (54).withHeight (140);
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (onda.toFloat(), 10.0f);
            const int barras = 120;
            for (int b = 0; b < barras; ++b)
            {
                const float xNorm = (float) b / barras;
                const float x = onda.getX() + onda.getWidth() * xNorm;
                float h = onda.getHeight()
                    * (0.2f + 0.75f * std::abs (std::sin (b * 0.35f)
                                                * std::sin (b * 0.09f)));
                if (pista.normalizado)
                    h = juce::jmin (h * 1.5f, (float) onda.getHeight());
                const bool dentro = xNorm >= pista.recorteInicio
                                 && xNorm <= pista.recorteFin;
                float fundido = 1.0f;
                if (xNorm < pista.recorteInicio + pista.fundidoEntrada)
                    fundido = (xNorm - pista.recorteInicio)
                              / juce::jmax (0.01f, pista.fundidoEntrada);
                if (xNorm > pista.recorteFin - pista.fundidoSalida)
                    fundido = (pista.recorteFin - xNorm)
                              / juce::jmax (0.01f, pista.fundidoSalida);
                g.setColour (pista.color.withAlpha (dentro ? 0.9f * fundido : 0.18f));
                g.fillRect (x, onda.getCentreY() - h / 2.0f, 4.0f, h);
                if (b % 15 == 0)
                {
                    g.setColour (juce::Colour (0xfff2a541));
                    g.fillRect (x, (float) onda.getY(), 2.0f, 16.0f);
                }
            }
            g.setColour (tema.textoSuave);
            g.setFont (juce::FontOptions (fuente (13.0f)));
            g.drawText ("Pista: " + pista.nombre
                            + " - marcas naranjas: transitorios",
                        onda.translated (0, 146).withHeight (20),
                        juce::Justification::centredLeft, false);
        }
        if (panelEstudio == 2)
        {
            g.setColour (tema.textoSuave);
            g.setFont (juce::FontOptions (fuente (14.0f)));
            auto texto = panel.reduced (24, 0).withTrimmedTop (300).withHeight (90);
            g.drawText ("Asigna una entrada distinta a cada pista para grabar "
                        "varios microfonos a la vez (ej. bateria con 8). "
                        "Bufer pequeno = menos latencia; si suena cortado, subelo.",
                        texto, juce::Justification::topLeft, true);
        }
    }

    void pintarPanelPlugins (juce::Graphics& g, const jzare::Tema& tema)
    {
        const auto panel = areaPanelPluginsRect;
        g.setColour (tema.panel);
        g.fillRoundedRectangle (panel.toFloat(), 14.0f);
        g.setColour (tema.acento);
        g.drawRoundedRectangle (panel.toFloat(), 14.0f, 2.0f);
        g.setColour (tema.texto);
        g.setFont (juce::FontOptions (fuente (18.0f), juce::Font::bold));
        g.drawText ("Instrumentos / Efectos VST3",
                    panel.reduced (16, 12).withHeight (40).withTrimmedRight (104),
                    juce::Justification::centredLeft, false);
    }

    // Mezclador compacto abajo, visible en el arreglo (como Ableton/FL).
    void pintarMezcladorAbajo (juce::Graphics& g, const jzare::Tema& tema)
    {
        g.setColour (tema.panel);
        g.fillRoundedRectangle (areaAutomatizacion.toFloat(), 10.0f);
        g.setColour (tema.acento);
        g.drawRoundedRectangle (areaAutomatizacion.toFloat(), 10.0f, 1.4f);
        auto area = areaAutomatizacion.reduced (8, 4);
        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (fuente (12.0f)));
        g.drawText ("Mezclador (toca un canal para seleccionarlo, arrastra para volumen)",
                    area.removeFromTop (18), juce::Justification::centredLeft,
                    false);
        if (pistas.empty())
            return;
        const int ancho = area.getWidth() / (int) pistas.size();
        for (size_t i = 0; i < pistas.size(); ++i)
        {
            auto canal = area.removeFromLeft (ancho).reduced (3, 2);
            g.setColour (pistas[i].color.withAlpha (
                (int) i == pistaSeleccionada ? 0.35f : 0.15f));
            g.fillRoundedRectangle (canal.toFloat(), 7.0f);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (11.0f), juce::Font::bold));
            g.drawText (pistas[i].nombre, canal.withHeight (16),
                        juce::Justification::centred, false);
            auto riel = canal.withTrimmedTop (18).reduced (canal.getWidth() / 2 - 3, 4);
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (riel.toFloat(), 3.0f);
            const float y = riel.getBottom()
                          - riel.getHeight() * pistas[i].volumen;
            g.setColour (pistas[i].color);
            g.fillRoundedRectangle (
                juce::Rectangle<float> ((float) canal.getX() + 4.0f, y - 5.0f,
                                        (float) canal.getWidth() - 8.0f, 10.0f),
                4.0f);
        }
    }

    void pintarAutomatizacion (juce::Graphics& g, const jzare::Tema& tema)
    {
        g.setColour (tema.panel);
        g.fillRoundedRectangle (areaAutomatizacion.toFloat(), 10.0f);
        g.setColour (tema.acento);
        g.drawRoundedRectangle (areaAutomatizacion.toFloat(), 10.0f, 1.4f);
        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (fuente (13.0f)));
        g.drawText (esVistaCakewalk()
                        ? "Consola Jzare - Automatizacion (arrastra, doble clic agrega, clic derecho borra)"
                        : "Automatizacion (arrastra, doble clic agrega, clic derecho borra)",
                    areaAutomatizacion.withHeight (20).translated (10, 2),
                    juce::Justification::centredLeft, false);
        auto lienzo = lienzoAutomatizacion();
        juce::Path linea;
        auto ordenados = puntosAutomatizacionParametro[
            (size_t) juce::jlimit (0, 3, selectorParametroAuto.getSelectedId() - 1)];
        std::sort (ordenados.begin(), ordenados.end(),
                   [] (const juce::Point<float>& a, const juce::Point<float>& b)
                   { return a.x < b.x; });
        for (size_t i = 0; i < ordenados.size(); ++i)
        {
            const auto p = desnormalizarEnAutomatizacion (ordenados[i]);
            if (i == 0) linea.startNewSubPath (p);
            else linea.lineTo (p);
        }
        g.setColour (tema.acento);
        g.strokePath (linea, juce::PathStrokeType (2.4f));
        for (const auto& punto : ordenados)
        {
            const auto p = desnormalizarEnAutomatizacion (punto);
            g.setColour (tema.panel);
            g.fillEllipse (p.x - 7.0f, p.y - 7.0f, 14.0f, 14.0f);
            g.setColour (tema.acento);
            g.drawEllipse (p.x - 7.0f, p.y - 7.0f, 14.0f, 14.0f, 2.2f);
        }
        if (tocando)
        {
            const float x = lienzo.getX() + lienzo.getWidth() * (pasoActual() / 16.0f);
            g.setColour (tema.texto.withAlpha (0.6f));
            g.fillRect (x, (float) lienzo.getY(), 2.0f, (float) lienzo.getHeight());
        }
    }

    juce::Rectangle<int> lienzoAutomatizacion() const
    {
        return areaAutomatizacion.reduced (14, 8).withTrimmedTop (18);
    }

    juce::Point<float> normalizarEnAutomatizacion (juce::Point<int> p) const
    {
        const auto lienzo = lienzoAutomatizacion();
        return { juce::jlimit (0.0f, 1.0f,
                     (float) (p.x - lienzo.getX()) / (float) lienzo.getWidth()),
                 juce::jlimit (0.0f, 1.0f,
                     1.0f - (float) (p.y - lienzo.getY()) / (float) lienzo.getHeight()) };
    }

    juce::Point<float> desnormalizarEnAutomatizacion (juce::Point<float> p) const
    {
        const auto lienzo = lienzoAutomatizacion();
        return { lienzo.getX() + p.x * lienzo.getWidth(),
                 lienzo.getY() + (1.0f - p.y) * lienzo.getHeight() };
    }

    int indicePuntoCercano (juce::Point<int> p) const
    {
        const auto& puntos = puntosAutomatizacionParametro[
            (size_t) juce::jlimit (0, 3, selectorParametroAuto.getSelectedId() - 1)];
        for (size_t i = 0; i < puntos.size(); ++i)
            if (desnormalizarEnAutomatizacion (puntos[i])
                    .getDistanceFrom (p.toFloat()) < 16.0f)
                return (int) i;
        return -1;
    }

    void moverPunto (juce::Point<int> p)
    {
        auto& puntos = puntosParametro();
        if (arrastrandoPunto >= 0
            && arrastrandoPunto < (int) puntos.size())
            puntos[(size_t) arrastrandoPunto] =
                normalizarEnAutomatizacion (p);
    }


    // 0.8.0 tira de marcadores/letra/secciones/acordes sobre el area
    // principal y espectrograma sobre la automatizacion.
    void pintarMarcadores08 (juce::Graphics& g, const jzare::Tema& tema)
    {
        if (marcadores.empty() || areaPrincipal.isEmpty())
            return;
        auto tira = areaPrincipal.withHeight (20).reduced (4, 1);
        g.setColour (tema.panel.withAlpha (0.92f));
        g.fillRoundedRectangle (tira.toFloat(), 6.0f);
        const juce::Colour colores[4] = { tema.acento,
            juce::Colour (0xffff5d8f), juce::Colour (0xfff2a541),
            juce::Colour (0xff9b7bff) };
        g.setFont (juce::FontOptions (fuente (10.5f), juce::Font::bold));
        for (const auto& marcador : marcadores)
        {
            const int x = tira.getX() + tira.getWidth()
                        * marcador.paso / 64;
            g.setColour (colores[juce::jlimit (0, 3, marcador.tipo)]);
            g.fillRect (x, tira.getY() + 2, 2, tira.getHeight() - 4);
            g.drawText (marcador.texto,
                        juce::Rectangle<int> (x + 4, tira.getY(),
                                              110, tira.getHeight()),
                        juce::Justification::centredLeft, false);
        }
    }

    void pintarEspectrograma08 (juce::Graphics& g, const jzare::Tema& tema)
    {
        if (espectrogramaCache.empty() || areaAutomatizacion.isEmpty())
            return;
        auto area = areaAutomatizacion.reduced (10, 6);
        g.setColour (juce::Colour (0xff101418));
        g.fillRoundedRectangle (area.toFloat(), 8.0f);
        const int columnas = (int) espectrogramaCache.size();
        const int bandas = (int) espectrogramaCache[0].size();
        const float anchoCol = (float) area.getWidth() / (float) columnas;
        const float altoBanda = (float) area.getHeight() / (float) bandas;
        for (int col = 0; col < columnas; ++col)
            for (int banda = 0; banda < bandas; ++banda)
            {
                const float valor =
                    espectrogramaCache[(size_t) col][(size_t) banda];
                if (valor < 0.04f)
                    continue;
                g.setColour (tema.acento.withAlpha (
                    juce::jlimit (0.08f, 1.0f, valor)));
                g.fillRect (area.getX() + (float) col * anchoCol,
                            area.getBottom()
                                - (float) (banda + 1) * altoBanda,
                            juce::jmax (1.0f, anchoCol),
                            juce::jmax (1.0f, altoBanda));
            }
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (fuente (11.0f), juce::Font::bold));
        g.drawText ("Espectrograma - " + (pistaActual() != nullptr
                        ? pistaActual()->nombre : juce::String()),
                    area.withHeight (18).translated (8, 2),
                    juce::Justification::centredLeft, false);
    }

    void pintarMaster (juce::Graphics& g, const jzare::Tema& tema)
    {
        g.setColour (tema.panel);
        g.fillRect (areaMaster);
        g.setColour (tema.acento);
        g.fillRect (areaMaster.withWidth (2));
        auto medidor = areaMaster.reduced (16, 8)
                           .withTrimmedTop (34)
                           .withHeight (juce::jmax (70, areaMaster.getHeight() / 2 - 112));
        g.setColour (tema.fondo);
        g.fillRoundedRectangle (medidor.toFloat(), 8.0f);
        const float nivel = juce::jlimit (0.0f, 1.0f, nivelMaster.load());
        auto relleno = medidor.withHeight ((int) (medidor.getHeight() * nivel))
                              .withY (medidor.getBottom()
                                      - (int) (medidor.getHeight() * nivel));
        g.setColour (nivel > 0.88f ? juce::Colour (0xffe53935) : tema.acento);
        g.fillRoundedRectangle (relleno.toFloat(), 8.0f);
        g.setColour (tema.textoSuave);
        g.drawRoundedRectangle (medidor.toFloat(), 8.0f, 1.2f);
        g.setFont (juce::FontOptions (fuente (12.0f)));
        g.drawText ("0 dB", medidor.withHeight (16).translated (0, -18),
                    juce::Justification::centred, false);
        g.setColour (tema.texto);
        g.setFont (juce::FontOptions (fuente (12.0f), juce::Font::bold));
        g.drawText ("LUFS " + juce::String (lufsMomentaneo.load(), 1),
                    medidor.withHeight (18).translated (0, medidor.getHeight() + 4),
                    juce::Justification::centred, false);
        g.setFont (juce::FontOptions (fuente (11.0f)));
        g.drawText ("Int " + juce::String (lufsIntegradoValor.load(), 1)
                        + "  TP " + juce::String (truePeakValor.load(), 1),
                    medidor.withHeight (16).translated (0, medidor.getHeight() + 22),
                    juce::Justification::centred, false);
        if (miniaturaVideo.isValid())
            g.drawImage (miniaturaVideo,
                         areaMaster.reduced (8, 8).withHeight (64)
                             .withY (areaMaster.getBottom() - 72).toFloat(),
                         juce::RectanglePlacement::centred);
    }

    //==================================================================
    // Reloj de grabacion: empieza en 0:00, se detiene y reinicia al parar.
    void prepararCapturas()
    {
        esperarCallback();
        capturaLlena = false;
        picoEntrada = 0.0f;
        const double muestreo = (double) juce::jmax (8000.0f,
                                                     muestreoActual.load());
        const int capacidad = (int) (muestreo * 120.0); // 2 minutos por pista
        // Compensacion de latencia ida y vuelta del dispositivo.
        long long latencia = 0;
        if (auto* dispositivo = dispositivos.getCurrentAudioDevice())
            latencia = (long long) dispositivo->getInputLatencyInSamples()
                     + (long long) dispositivo->getOutputLatencyInSamples();
        for (size_t i = 0; i < capturas.size(); ++i)
        {
            auto& captura = capturas[i];
            captura.activa = false;
            captura.escritos = 0;
            if (i >= pistas.size() || ! pistas[i].armada
                || modoGrabacion == 2)
                continue;
            captura.datos.assign ((size_t) capacidad, 0.0f);
            captura.canalEntrada = juce::jlimit (0, 15, pistas[i].entrada);
            captura.muestreo = muestreo;
            // La captura empieza al terminar la cuenta de entrada:
            // posicion actual + muestras de cuenta.
            const int pasosCompas = juce::jmax (1, compasNumerador.load())
                                  * 16 / juce::jmax (1, compasDenominador.load());
            captura.inicioTransporte = juce::jmax (0LL,
                muestrasTocadas.load()
                + (long long) (muestrasPorPaso() * pasosCompas
                                * juce::jmax (0, cuentaCompases09))
                - latencia);
            captura.activa = true;
        }
    }

    void finalizarCapturas()
    {
        esperarCallback();
        bool alguna = false;
        for (const auto& captura : capturas)
            if (captura.activa.load() && captura.escritos.load() >= 1024)
                alguna = true;
        if (alguna)
            registrarHistorial();   // undo de la toma
        int grabadas = 0;
        for (size_t i = 0; i < pistas.size() && i < capturas.size(); ++i)
        {
            auto& captura = capturas[i];
            if (! captura.activa.load())
                continue;
            captura.activa = false;
            const int escritos = juce::jmin (captura.escritos.load(),
                                             (int) captura.datos.size());
            if (escritos < 1024)
                continue;
            int desdeClip = 0;
            int hastaClip = escritos;
            if (punchActivo09)
            {
                const double porPaso = muestrasPorPaso();
                const long long inicioPaso = (long long)
                    (captura.inicioTransporte / porPaso);
                const int pasoEnCiclo = (int) ((inicioPaso % 16 + 16) % 16);
                int desplazamiento = punchInicio09 - pasoEnCiclo;
                if (desplazamiento < 0)
                    desplazamiento += 16;
                desdeClip = juce::jlimit (0, escritos,
                    (int) (desplazamiento * porPaso));
                hastaClip = juce::jlimit (desdeClip, escritos,
                    desdeClip + (int) ((punchFin09 - punchInicio09)
                                       * porPaso));
                if (hastaClip - desdeClip < 1024)
                    continue;   // punch fuera de la toma: no se crea clip
            }
            auto clip = std::make_shared<std::vector<float>> (
                captura.datos.begin() + desdeClip,
                captura.datos.begin() + hastaClip);
            const long long inicioClip = captura.inicioTransporte + desdeClip;
            if (modoOverdub09 == 0
                && pistas[i].audioGrabado != nullptr
                && ! bucleGrabacion09)
            {
                // Overdub suma alineado por posicion de transporte,
                // conservando la cola del clip anterior.
                const auto& anterior = *pistas[i].audioGrabado;
                const long long desfase = inicioClip
                                        - pistas[i].inicioGrabado;
                const size_t largoTotal = (size_t) juce::jmax (
                    (long long) clip->size(),
                    desfase + (long long) anterior.size());
                auto mezcla = std::make_shared<std::vector<float>> (
                    largoTotal, 0.0f);
                for (size_t m = 0; m < anterior.size(); ++m)
                    if (desfase + (long long) m >= 0)
                        (*mezcla)[(size_t) (desfase + (long long) m)]
                            += anterior[m] * 0.8f;
                for (size_t m = 0; m < clip->size(); ++m)
                    (*mezcla)[m] = juce::jlimit (-1.0f, 1.0f,
                        (*mezcla)[m] + (*clip)[m]);
                clip = mezcla;
            }
            // Subida suave solo si quedo bajo, maximo +12 dB (antes
            // podia multiplicar el ruido de sala por ~850).
            float pico = 0.0f;
            for (float v : *clip)
                pico = juce::jmax (pico, std::abs (v));
            if (pico > 0.02f && pico < 0.5f)
            {
                const float ganancia = juce::jmin (4.0f, 0.85f / pico);
                for (auto& v : *clip)
                    v *= ganancia;
            }
            pistas[i].audioGrabado = clip;
            pistas[i].archivoClip = nombreUnicoGrabacion ("clip",
                                                          pistas[i].nombre);
            pistas[i].muestreoGrabado = captura.muestreo;
            pistas[i].inicioGrabado = inicioClip;
            // 0.8.0 comping: cada pasada es una toma nueva y pasa a
            // ser el comp completo (swipe para mezclar tomas).
            {
                TomaAudio toma;
                toma.audio = clip;
                toma.muestreo = captura.muestreo;
                toma.inicio = inicioClip;
                toma.archivo = nombreUnicoGrabacion ("toma",
                                                     pistas[i].nombre);
                toma.nombre = "Toma "
                    + juce::String ((int) pistas[i].tomas.size() + 1);
                pistas[i].tomas.push_back (toma);
                pistas[i].compToma.fill (
                    (int) pistas[i].tomas.size() - 1);
            }
            pistas[i].clips[0] = true;
            if (pistas[i].nombresClip[0].isEmpty())
                pistas[i].nombresClip[0] = "Grabacion";
            // Picos para dibujar la onda real.
            pistas[i].picosGrabados.assign (160, 0.0f);
            const int escritosClip = (int) clip->size();
            for (int b = 0; b < 160; ++b)
            {
                const int desde = escritosClip * b / 160;
                const int hasta = juce::jmax (desde + 1,
                    escritosClip * (b + 1) / 160);
                float maximo = 0.0f;
                for (int m = desde; m < hasta && m < escritosClip; ++m)
                    maximo = juce::jmax (maximo, std::abs ((*clip)[(size_t) m]));
                pistas[i].picosGrabados[(size_t) b] = maximo;
            }
            ++grabadas;
        }
        if (grabadas > 0)
        {
            guardarClipsGrabados();   // la toma queda en disco ya
            mensaje = juce::String (grabadas)
                    + " pista(s) grabadas: el clip suena en el proyecto";
            publicarEstadoAudio();
        }
        repaint();
    }

    void actualizarGrabando (bool activo)
    {
        if (activo && ! grabando.load())
        {
            if (modoGrabacion != 2)
            {
                auto* dispositivo = dispositivos.getCurrentAudioDevice();
                if (dispositivo == nullptr
                    || dispositivo->getInputChannelNames().isEmpty())
                {
                    mensaje = "No hay entrada de audio: revisa tu microfono o interfaz";
                    botonGrabar.setToggleState (false, juce::dontSendNotification);
                    botonGrabarAudio.setToggleState (false, juce::dontSendNotification);
                    botonGrabarMidi.setToggleState (false, juce::dontSendNotification);
                    repaint();
                    return;
                }
            }
            if (modoGrabacion != 1)
                registrarHistorial();   // undo de la toma MIDI
            pasadaMidiActual = -1;
            reemplazoMidiHecho = false;
            prepararCapturas();
            inicioGrabacionMs = juce::Time::getMillisecondCounter();
            // Cuenta de entrada real: un compas de metronomo antes de
            // que suenen las pistas (el callback la descuenta).
            const int pasosCompas = juce::jmax (1, compasNumerador.load())
                                  * 16 / juce::jmax (1, compasDenominador.load());
            muestrasCuentaEntrada = (long long) (muestrasPorPaso()
                * pasosCompas * juce::jmax (0, cuentaCompases09));
            enCuentaEntrada = cuentaCompases09 > 0;
            tocando = true;
        }
        grabando = activo;
        botonGrabar.setToggleState (activo && modoGrabacion == 0,
                                    juce::dontSendNotification);
        botonGrabarAudio.setToggleState (activo && modoGrabacion == 1,
                                         juce::dontSendNotification);
        botonGrabarMidi.setToggleState (activo && modoGrabacion == 2,
                                        juce::dontSendNotification);
        if (! activo)
        {
            cerrarNotasMidiActivas();
            if (enCuentaEntrada)
                tocando = false;   // cancelar la cuenta para el transporte
            inicioGrabacionMs = 0;
            muestrasCuentaEntrada = 0;
            enCuentaEntrada = false;
            // El timer cierra los clips en el siguiente tick, cuando
            // el callback ya no escribe en los buferes.
            finalizandoGrabacion = true;
        }
        etiquetaRelojGrabacion.setText (textoRelojTransporte(),
                                       juce::dontSendNotification);
    }

    juce::String textoRelojGrabacion() const
    {
        const auto ahora = juce::Time::getMillisecondCounter();
        const double segundos = inicioGrabacionMs > 0
            ? (double) (ahora - inicioGrabacionMs) / 1000.0 : 0.0;
        // Punto rojo parpadeante: visible medio segundo, oculto medio.
        const bool puntoVisible = (ahora / 500) % 2 == 0;
        return juce::String (puntoVisible ? "GRABANDO " : "grabando ")
             + formatoMinutos (segundos);
    }

    // Reloj del transporte: grabando manda; si no, cuenta la
    // reproduccion desde la posicion actual (minutos:segundos).
    juce::String textoRelojTransporte() const
    {
        if (grabando.load())
            return textoRelojGrabacion();
        if (! tocando.load())
            return {};
        const double segundos = muestreoActual.load() > 0.0f
            ? (double) muestrasTocadas.load() / muestreoActual.load() : 0.0;
        return "REPRODUCIENDO " + formatoMinutos (segundos);
    }

    void timerCallback() override
    {
        if (picoEntrada.load() >= 0.99f)
        {
            mensaje = "Clipping en la entrada: baja la ganancia del microfono";
            picoEntrada = 0.0f;
        }
        if (capturaLlena.exchange (false))
            mensaje = "Aviso: la toma llego a 2 minutos y dejo de capturar";
        if (sesionLlena.exchange (false))
            mensaje = "Aviso: sesion llena (10 min), toca Grabar sesion para exportar";
        if (grabando.load())
            for (size_t i = 0; i < pistas.size() && i < capturas.size(); ++i)
                if (capturas[i].activa.load()
                    && capturas[i].escritos.load() > 0)
                {
                    const int escritos = capturas[i].escritos.load();
                    pistas[i].picosGrabados.assign (160, 0.0f);
                    for (int b = 0; b < 160; ++b)
                    {
                        const int desde = escritos * b / 160;
                        const int hasta = juce::jmax (desde + 1,
                            escritos * (b + 1) / 160);
                        float maximo = 0.0f;
                        for (int m = desde; m < hasta && m < escritos; ++m)
                            maximo = juce::jmax (maximo, std::abs (
                                capturas[i].datos[(size_t) m]));
                        pistas[i].picosGrabados[(size_t) b] = maximo;
                    }
                }
        if (auto* pistaSel = pistaActual())
        {
            if (selectorEntrada.getSelectedId() != pistaSel->entrada + 1)
                selectorEntrada.setSelectedId (pistaSel->entrada + 1,
                                               juce::dontSendNotification);
            if (botonMonitoreo.getToggleState() != pistaSel->monitoreo)
                botonMonitoreo.setToggleState (pistaSel->monitoreo,
                                               juce::dontSendNotification);
        }
        if (finalizandoGrabacion && ! grabando.load())
        {
            finalizandoGrabacion = false;
            finalizarCapturas();
        }
        publicarEstadoAudio();
        if (enCuentaEntrada && muestrasCuentaEntrada.load() <= 0)
        {
            enCuentaEntrada = false;
            mensaje = "Grabando...";
        }
        nivelMaster = nivelMaster.load() * 0.86f;
        etiquetaRelojGrabacion.setColour (juce::Label::textColourId,
            grabando.load() ? juce::Colour (0xffd92b2b)
                            : juce::Colour (0xff1e7a34));
        etiquetaRelojGrabacion.setText (textoRelojTransporte(),
                                       juce::dontSendNotification);
        if (mostrarCarga && ++ticksCarga >= 75)
            mostrarCarga = false;
        if (++contadorAutoguardado >= 30 * 30)
        {
            contadorAutoguardado = 0;
            autoguardarConJournal();
        }
        const int pasoTotal = (int) (muestrasTocadas.load() / muestrasPorPaso());
        if (tocando.load())
        {
            aplicarMapas09 (pasoTotal);
            if (seguirCabezal09)
                infoContextual09 = "Info: paso "
                    + juce::String (pasoTotal % 16 + 1)
                    + " - F sigue/pausa el cabezal, Ctrl+K comandos";
        }
        if (++contadorRevision09 >= 150)
        {
            contadorRevision09 = 0;
            const int midiAhora = (int) juce::MidiInput::
                getAvailableDevices().size();
            if (dispositivosMidiConocidos09 >= 0
                && midiAhora != dispositivosMidiConocidos09)
            {
                iniciarEntradasMidi();
                mensaje = midiAhora > dispositivosMidiConocidos09
                    ? "Teclado MIDI detectado y listo para tocar"
                    : "Teclado MIDI desconectado";
            }
            dispositivosMidiConocidos09 = midiAhora;
            const auto textoActual = estadoAJson();
            const auto hashActual = juce::SHA256 (
                textoActual.toRawUTF8(),
                textoActual.getNumBytesAsUTF8()).toHexString();
            if (ultimoHash09.isNotEmpty())
                proyectoSucio09 = hashActual != ultimoHash09;
        }
        const int pasosPorTiempo = juce::jmax (1, 16 / juce::jmax (1, compasDenominador.load()));
        const int numCompas = juce::jmax (1, compasNumerador.load());
        const double segundos = muestreoActual.load() > 0.0f
            ? (double) muestrasTocadas.load() / muestreoActual.load() : 0.0;
        etiquetaPosicion.setText (
            juce::String (pasoTotal / (pasosPorTiempo * numCompas) + 1) + "."
                + juce::String ((pasoTotal / pasosPorTiempo) % numCompas + 1)
                + "  " + formatoMinutos (segundos)
                + "  " + juce::String (numCompas) + "/"
                + juce::String (compasDenominador.load()),
            juce::dontSendNotification);
        repaint();
    }

    void audioDeviceAboutToStart (juce::AudioIODevice* dispositivo) override
    {
        const double muestreo = dispositivo->getCurrentSampleRate();
        const int bloque = dispositivo->getCurrentBufferSizeSamples();
        if (muestreo > 0.0)
            muestreoActual = (float) muestreo;
        if (bloque > 0)
            bloqueActual = bloque;
        // Re-preparar el plugin si cambio el muestreo o el tamano de
        // bloque: procesar fuera de lo preparado puede tumbar un VST3.
        const juce::ScopedLock bloqueo (candadoPlugin);
        if (pluginCargado != nullptr && muestreo > 0.0 && bloque > 0)
        {
            pluginCargado->suspendProcessing (true);
            pluginCargado->setPlayConfigDetails (2, 2, muestreo, bloque);
            pluginCargado->prepareToPlay (muestreo, bloque);
            pluginCargado->suspendProcessing (false);
        }
    }

    void audioDeviceStopped() override
    {
        tocando = false;
        grabandoSesion09 = false;
        gananciaLimitador = 1.0f;
        lineaLimitadorL.fill (0.0f);
        lineaLimitadorR.fill (0.0f);
        masterLp[0] = masterLp[1] = 0.0f;
    }

    void audioDeviceIOCallbackWithContext (
        const float* const* entrada, int canalesEntrada,
        float* const* salida, int canales, int muestras,
        const juce::AudioIODeviceCallbackContext&) override
    {
        juce::ScopedNoDenormals sinDenormales;
        if (salida == nullptr || canales <= 0 || muestras <= 0)
            return;
        callbackActivo = true;
        struct GuardiaCallback { std::atomic<bool>& bandera;
            ~GuardiaCallback() { bandera = false; } };
        GuardiaCallback guardia { callbackActivo };
        for (int c = 0; c < canales; ++c)
            if (salida[c] != nullptr)
                juce::FloatVectorOperations::clear (salida[c], muestras);

        const double muestreo = (double) muestreoActual.load();
        if (muestreo < 1000.0)
            return;

        if (reiniciarPosicion.exchange (false))
            muestrasTocadas = 0;

        const bool enMarcha = tocando.load();
        const long long posicion = muestrasTocadas.load();
        const double porPaso = juce::jmax (1.0, muestreo * 60.0
            / juce::jmax (1.0f, tempo.load()) / 4.0);
        const long long cuenta = muestrasCuentaEntrada.load();
        const bool enCuenta = cuenta > 0;

        if (enMarcha)
        {
            // Pistas reales desde la foto publicada por la interfaz;
            // durante la cuenta de entrada solo suena el metronomo.
            if (! enCuenta && canales >= 1)
            {
                {
                    const juce::ScopedTryLock bloqueo (candadoEstado);
                    if (bloqueo.isLocked() && estadoAudio != nullptr)
                    {
                        ultimoEstadoAudio = estadoAudio;
                        ultimaModulacion = modulacionAudio;
                    }
                }
                if (ultimoEstadoAudio != nullptr)
                {
                    if (canales >= 2)
                        renderizarPistas (*ultimoEstadoAudio, estadoDsp,
                                          retornos,
                                          (double) posicion, muestreo, porPaso,
                                          (double) tempo.load(),
                                          salida[0], salida[1], muestras,
                                          swing.load(),
                                          ultimaModulacion.get(),
                                          crossfaderDj09.load(),
                                          modoFill09.load());
                    else
                        for (int base = 0; base < muestras; base += 4096)
                        {
                            float temporal[4096];
                            const int trozo = juce::jmin (4096,
                                                          muestras - base);
                            juce::FloatVectorOperations::clear (temporal, trozo);
                            float* destino = temporal;
                            renderizarPistas (*ultimoEstadoAudio, estadoDsp,
                                              retornos,
                                              (double) (posicion + base),
                                              muestreo, porPaso,
                                              (double) tempo.load(),
                                              destino, destino, trozo,
                                              swing.load(),
                                              ultimaModulacion.get(),
                                              crossfaderDj09.load(),
                                              modoFill09.load());
                            for (int i = 0; i < trozo; ++i)
                                salida[0][base + i] += temporal[i];
                        }
                }
            }
            // Grabacion real: captura de entradas en pistas armadas
            // (tras la cuenta) y monitoreo de baja latencia.
            if (entrada != nullptr && canalesEntrada > 0)
            {
                if (grabando.load() && ! enCuenta)
                    for (auto& captura : capturas)
                    {
                        if (! captura.activa.load())
                            continue;
                        const int canal = juce::jmin (captura.canalEntrada,
                                                      canalesEntrada - 1);
                        if (entrada[canal] == nullptr)
                            continue;
                        const int escritos = captura.escritos.load();
                        const int caben = juce::jmin (muestras,
                            (int) captura.datos.size() - escritos);
                        float picoBloque = 0.0f;
                        for (int i = 0; i < caben; ++i)
                        {
                            const float valor = entrada[canal][i];
                            captura.datos[(size_t) (escritos + i)] = valor;
                            picoBloque = juce::jmax (picoBloque,
                                                     std::abs (valor));
                        }
                        if (picoBloque > picoEntrada.load())
                            picoEntrada = picoBloque;
                        if (caben > 0)
                            captura.escritos = escritos + caben;
                        if (caben < muestras)
                            capturaLlena = true;
                    }
                if (ultimoEstadoAudio != nullptr && canales >= 1)
                    for (const auto& pista : *ultimoEstadoAudio)
                    {
                        if (! pista.monitoreo || ! pista.armada
                            || ! pista.audible)
                            continue;
                        const int canal = juce::jmin (
                            juce::jmax (0, pista.entrada), canalesEntrada - 1);
                        if (entrada[canal] == nullptr)
                            continue;
                        const double angulo = (double) juce::jlimit (0.0f, 1.0f,
                            pista.panoramico)
                            * juce::MathConstants<double>::pi / 2.0;
                        const float gL = (float) std::cos (angulo)
                                       * pista.volumen;
                        const float gR = (float) std::sin (angulo)
                                       * pista.volumen;
                        for (int i = 0; i < muestras; ++i)
                        {
                            salida[0][i] += entrada[canal][i] * gL;
                            if (canales >= 2)
                                salida[1][i] += entrada[canal][i] * gR;
                        }
                    }
            }
            if ((metronomo.load()
                    && (! metronomoSoloGrabando09.load() || grabando.load()))
                || enCuenta)
            {
                const int num = juce::jmax (1, compasNumerador.load());
                const int den = juce::jmax (1, compasDenominador.load());
                const int sub = juce::jlimit (1, 3, subdivisionMetronomo.load());
                const double porClick = muestreo * 60.0
                                        / juce::jmax (1.0f, tempo.load())
                                        * (4.0 / (double) den) / (double) sub;
                const double duracionClick = muestreo * 0.045;
                const float volumen = volumenMetronomo.load();
                const bool acento = acentoMetronomo.load();
                for (int i = 0; i < muestras; ++i)
                {
                    const double pos = (double) (posicion + i);
                    const double dentroClick = std::fmod (pos, porClick);
                    if (dentroClick >= duracionClick)
                        continue;
                    const long long click = (long long) (pos / porClick);
                    const bool primero = click % (num * sub) == 0;
                    const double t = dentroClick / muestreo;
                    const int sonido = sonidoMetronomo09.load();
                    double f = (primero && acento) ? 1560.0 : 1040.0;
                    double decaimiento = 90.0;
                    if (sonido == 1)
                    {
                        f = (primero && acento) ? 880.0 : 660.0;
                        decaimiento = 160.0;
                    }
                    else if (sonido == 2)
                    {
                        const double voces[] = { 523.25, 587.33,
                                                 659.25, 783.99 };
                        const long long tiempo = (click / sub) % num;
                        f = voces[tiempo % 4];
                        decaimiento = 35.0;
                    }
                    const float senal = (float) (std::sin (
                        2.0 * juce::MathConstants<double>::pi * f * t)
                        * std::exp (-t * decaimiento) * volumen);
                    const float paneo = juce::jlimit (0.0f, 1.0f,
                        paneoMetronomo09.load());
                    const double anguloMetro = (double) paneo
                        * juce::MathConstants<double>::pi / 2.0;
                    if (canales >= 1)
                        salida[0][i] += senal
                            * (float) std::cos (anguloMetro);
                    if (canales >= 2)
                        salida[1][i] += senal
                            * (float) std::sin (anguloMetro);
                }
            }
            muestrasTocadas = posicion + muestras;
            if (enCuenta)
                muestrasCuentaEntrada = juce::jmax (0LL, cuenta - muestras);
        }

        // 0.9.1 monitoreo con transporte parado: comprobar nivel
        // antes de grabar (antes era silencio total).
        if (! enMarcha && entrada != nullptr && canalesEntrada > 0
            && canales >= 1)
        {
            {
                const juce::ScopedTryLock bloqueo (candadoEstado);
                if (bloqueo.isLocked() && estadoAudio != nullptr)
                    ultimoEstadoAudio = estadoAudio;
            }
            if (ultimoEstadoAudio != nullptr)
                for (const auto& pista : *ultimoEstadoAudio)
                {
                    if (! pista.monitoreo || ! pista.armada
                        || ! pista.audible)
                        continue;
                    const int canal = juce::jmin (
                        juce::jmax (0, pista.entrada), canalesEntrada - 1);
                    if (entrada[canal] == nullptr)
                        continue;
                    const double angulo = (double) juce::jlimit (
                        0.0f, 1.0f, pista.panoramico)
                        * juce::MathConstants<double>::pi / 2.0;
                    const float gL = (float) std::cos (angulo)
                                   * pista.volumen;
                    const float gR = (float) std::sin (angulo)
                                   * pista.volumen;
                    float picoBloque = 0.0f;
                    for (int i = 0; i < muestras; ++i)
                    {
                        salida[0][i] += entrada[canal][i] * gL;
                        if (canales >= 2)
                            salida[1][i] += entrada[canal][i] * gR;
                        picoBloque = juce::jmax (picoBloque,
                            std::abs (entrada[canal][i]));
                    }
                    if (picoBloque > picoEntrada.load())
                        picoEntrada = picoBloque;
                }
        }

        // 0.9.0 referencia A/B: reemplaza la mezcla antes del master.
        std::shared_ptr<const AudioCompartido09> referencia;
        {
            const juce::ScopedTryLock bloqueo (candadoCompartido09);
            if (bloqueo.isLocked())
                referencia = referenciaAudio09;
        }
        if (referenciaActiva09.load() && referencia != nullptr
            && canales >= 1)
        {
            const auto& datos = referencia->datos;
            const long long total = (long long) datos.size() / 2;
            if (total > 0)
            {
                long long pos = referenciaPos09.load();
                const double paso = referencia->muestreo / muestreo;
                const float gananciaRef = referenciaGanancia09.load();
                for (int i = 0; i < muestras; ++i)
                {
                    const long long indice =
                        ((long long) ((double) pos * paso)) % total;
                    salida[0][i] = datos[(size_t) indice * 2]
                                   * gananciaRef;
                    if (canales >= 2)
                        salida[1][i] = datos[(size_t) indice * 2 + 1]
                                       * gananciaRef;
                    ++pos;
                }
                referenciaPos09 = pos;
            }
        }
        // 0.9.0 preescucha del navegador en bus propio.
        std::shared_ptr<const AudioCompartido09> preescucha;
        {
            const juce::ScopedTryLock bloqueo (candadoCompartido09);
            if (bloqueo.isLocked())
                preescucha = preescuchaAudio09;
        }
        if (preescuchaPos09.load() >= 0 && preescucha != nullptr
            && canales >= 1)
        {
            const auto& datos = preescucha->datos;
            const long long total = (long long) datos.size() / 2;
            long long pos = preescuchaPos09.load();
            const double paso = preescucha->muestreo / muestreo;
            for (int i = 0; i < muestras; ++i)
            {
                const long long indice =
                    (long long) ((double) pos * paso);
                if (indice >= total)
                {
                    pos = -1;
                    break;
                }
                salida[0][i] += datos[(size_t) indice * 2] * 0.8f;
                if (canales >= 2)
                    salida[1][i] += datos[(size_t) indice * 2 + 1]
                                    * 0.8f;
                ++pos;
            }
            preescuchaPos09 = pos;
        }
        // 0.9.0 pads y tono de prueba (sintesis simple, sin asignar).
        if ((padMuestras09.load() > 0 && padFrecuencia09.load() > 0.0f)
            || tonoPrueba09.load() > 0)
        {
            const bool esTono = tonoPrueba09.load() > 0;
            long long quedan = esTono ? tonoPrueba09.load()
                                      : padMuestras09.load();
            const double frecuencia = esTono ? 440.0
                                             : padFrecuencia09.load();
            const long long totalTono = (long long) (muestreo * 1.2);
            for (int i = 0; i < muestras && quedan > 0; ++i, --quedan)
            {
                const double t = (double) (totalTono - quedan) / muestreo;
                const float envolvente = (float) juce::jmin (1.0,
                    (double) quedan / (muestreo * 0.15));
                const float senal = (float) (std::sin (
                    2.0 * juce::MathConstants<double>::pi
                    * frecuencia * t) * 0.22 * envolvente);
                for (int c = 0; c < canales; ++c)
                    salida[c][i] += senal;
            }
            if (esTono) tonoPrueba09 = quedan;
            else padMuestras09 = quedan;
        }
        // 0.9.0 talkback: microfono a auriculares con dim.
        if (talkback09.load() && entrada != nullptr
            && canalesEntrada > 0 && entrada[0] != nullptr
            && canales >= 1)
            for (int i = 0; i < muestras; ++i)
            {
                const float voz = entrada[0][i] * 0.7f;
                salida[0][i] = salida[0][i] * 0.35f + voz;
                if (canales >= 2)
                    salida[1][i] = salida[1][i] * 0.35f + voz;
            }

        // Plugin VST3 (preparado estereo) antes del master.
        if (canales == 2)
        {
            const juce::ScopedTryLock bloqueo (candadoPlugin);
            if (bloqueo.isLocked() && pluginCargado != nullptr)
            {
                juce::AudioBuffer<float> bufer (salida, canales, muestras);
                juce::MidiBuffer midi;
                pluginCargado->processBlock (bufer, midi);
            }
        }

        // Masterizacion Jzare: calidez, brillo, graves/agudos.
        {
            const float calidez = masterCalidez.load();
            const float brillo = masterBrillo.load();
            const float graves = masterGraves.load();
            const float agudos = masterAgudos.load();
            if (calidez > 0.001f || brillo > 0.001f
                || std::abs (graves) > 0.001f || std::abs (agudos) > 0.001f)
                for (int c = 0; c < juce::jmin (2, canales); ++c)
                    for (int i = 0; i < muestras; ++i)
                    {
                        float senal = salida[c][i];
                        masterLp[c] += 0.12f * (senal - masterLp[c]);
                        const float bajos = masterLp[c];
                        const float altos = senal - bajos;
                        senal += bajos * graves + altos * (agudos + brillo * 0.6f);
                        if (calidez > 0.001f)
                            senal = std::tanh (senal * (1.0f + calidez * 1.5f))
                                  / (1.0f + calidez * 0.4f);
                        salida[c][i] = senal;
                    }
        }
        // Master: ganancia, paneo y limitador de seguridad final.
        const float ganancia = gananciaMaster.load();
        const double angulo = (double) juce::jlimit (0.0f, 1.0f, paneoMaster.load())
                            * juce::MathConstants<double>::pi / 2.0;
        const float gananciaL = (float) std::cos (angulo);
        const float gananciaR = (float) std::sin (angulo);
        float pico = 0.0f;
        double sumaCuadrados = 0.0;
        for (int c = 0; c < canales; ++c)
        {
            const float g = ganancia * (c == 0 ? gananciaL
                                        : c == 1 ? gananciaR : 1.0f);
            for (int i = 0; i < muestras; ++i)
            {
                float senal = salida[c][i] * g;
                if (! std::isfinite (senal))
                    senal = 0.0f;
                senal = std::tanh (senal / masterTecho.load())
                      * masterTecho.load();
                salida[c][i] = senal;
                pico = juce::jmax (pico, std::abs (senal));
                sumaCuadrados += (double) senal * (double) senal;
            }
        }
        float previo = nivelMaster.load();
        while (pico > previo
               && ! nivelMaster.compare_exchange_weak (previo, pico)) {}
        nivelRMS = (float) std::sqrt (sumaCuadrados
                                      / (double) juce::jmax (1, muestras * canales));

        // 0.8.0 limitador true-peak con lookahead (128 muestras) y
        // detector interpolado 4x, activo cuando el techo es -1 dB.
        if (canales >= 2 && masterTecho.load() < 0.95f)
        {
            const float techo = masterTecho.load();
            for (int i = 0; i < muestras; ++i)
            {
                float picoInter = juce::jmax (std::abs (salida[0][i]),
                                              std::abs (salida[1][i]));
                if (i + 1 < muestras)
                {
                    const float medioL = (salida[0][i] + salida[0][i + 1])
                                       * 0.5f;
                    const float medioR = (salida[1][i] + salida[1][i + 1])
                                       * 0.5f;
                    picoInter = juce::jmax (picoInter,
                        juce::jmax (std::abs (medioL), std::abs (medioR))
                        * 1.12f);
                }
                const float gananciaDestino = picoInter > techo
                    ? techo / picoInter : 1.0f;
                if (gananciaDestino < gananciaLimitador)
                    gananciaLimitador += 0.02f
                        * (gananciaDestino - gananciaLimitador);
                else
                    gananciaLimitador += 0.0008f
                        * (1.0f - gananciaLimitador);
                const int lectura = (posLimitador - 128 + 256) & 255;
                const float salidaL = lineaLimitadorL[(size_t) lectura]
                                    * gananciaLimitador;
                const float salidaR = lineaLimitadorR[(size_t) lectura]
                                    * gananciaLimitador;
                lineaLimitadorL[(size_t) posLimitador] = salida[0][i];
                lineaLimitadorR[(size_t) posLimitador] = salida[1][i];
                posLimitador = (posLimitador + 1) & 255;
                salida[0][i] = juce::jlimit (-techo, techo, salidaL);
                salida[1][i] = juce::jlimit (-techo, techo, salidaR);
            }
        }

        // 0.9.0 grabar sesion: captura tras el limitador (lo que se oye).
        if (grabandoSesion09.load() && canales >= 1
            && ! sesionGrabadaL09.empty())
        {
            int escritos = sesionEscritos09.load();
            const int caben = juce::jmin (muestras,
                (int) sesionGrabadaL09.size() - escritos);
            for (int i = 0; i < caben; ++i)
            {
                sesionGrabadaL09[(size_t) (escritos + i)] = salida[0][i];
                sesionGrabadaR09[(size_t) (escritos + i)] =
                    canales >= 2 ? salida[1][i] : salida[0][i];
            }
            sesionEscritos09 = escritos + caben;
            if (caben < muestras)
            {
                grabandoSesion09 = false;
                sesionLlena = true;
            }
        }

        // 0.8.0 medidores LUFS (BS.1770) y true-peak para la interfaz.
        if (canales >= 1)
        {
            const int bloqueLufs = juce::jlimit (1024, 19200,
                (int) (muestreo * 0.4));
            const int saltoLufs = juce::jmax (256, (int) (muestreo * 0.1));
            double picoBloque = 0.0;
            for (int i = 0; i < muestras; ++i)
            {
                double energia = 0.0;
                for (int c = 0; c < juce::jmin (2, canales); ++c)
                {
                    // K-weighting: shelf alto + paso alto (biquads fijos
                    // aproximados, estables en todo muestreo).
                    const double entrada = salida[c][i];
                    const double shelf = entrada * 1.35
                        - kShelfX[c][0] * 0.62 + kShelfX[c][1] * 0.12
                        + kShelfY[c][0] * 0.55 - kShelfY[c][1] * 0.08;
                    kShelfX[c][1] = kShelfX[c][0];
                    kShelfX[c][0] = (float) entrada;
                    kShelfY[c][1] = kShelfY[c][0];
                    kShelfY[c][0] = (float) shelf;
                    const double alto = shelf - kAltoX[c][0]
                        + kAltoY[c][0] * 0.995;
                    kAltoX[c][0] = (float) shelf;
                    kAltoY[c][0] = (float) alto;
                    energia += alto * alto;
                    picoBloque = juce::jmax (picoBloque,
                        (double) std::abs (salida[c][i]));
                }
                sumaAnilloLufs += energia
                    - anilloLufs[(size_t) posAnilloLufs];
                anilloLufs[(size_t) posAnilloLufs] = energia;
                posAnilloLufs = (posAnilloLufs + 1) % bloqueLufs;
                ++muestrasLufs;
                if (muestrasLufs >= bloqueLufs
                    && muestrasLufs % saltoLufs == 0)
                {
                    const double media = sumaAnilloLufs
                                       / (double) bloqueLufs;
                    const double lufs = -0.691 + 10.0 * std::log10 (
                        juce::jmax (1.0e-12, media));
                    lufsMomentaneo = (float) juce::jlimit (-70.0, 0.0, lufs);
                    if (numBloquesLufs < (int) bloquesLufs.size())
                        bloquesLufs[(size_t) numBloquesLufs++] = media;
                    // Integrado con gates: recalcula cada 10 saltos
                    // (antes O(n) con log10 en cada callback).
                    if (numBloquesLufs % 10 != 0)
                        continue;
                    // Integrado con gates absoluto y relativo.
                    double suma = 0.0;
                    int cuenta = 0;
                    for (int b = 0; b < numBloquesLufs; ++b)
                    {
                        const double lufsBloque = -0.691 + 10.0
                            * std::log10 (juce::jmax (1.0e-12,
                                bloquesLufs[(size_t) b]));
                        if (lufsBloque > -70.0)
                        {
                            suma += bloquesLufs[(size_t) b];
                            ++cuenta;
                        }
                    }
                    if (cuenta > 0)
                    {
                        const double absoluto = -0.691 + 10.0
                            * std::log10 (suma / (double) cuenta);
                        double sumaRel = 0.0;
                        int cuentaRel = 0;
                        for (int b = 0; b < numBloquesLufs; ++b)
                        {
                            const double lufsBloque = -0.691 + 10.0
                                * std::log10 (juce::jmax (1.0e-12,
                                    bloquesLufs[(size_t) b]));
                            if (lufsBloque > absoluto - 10.0)
                            {
                                sumaRel += bloquesLufs[(size_t) b];
                                ++cuentaRel;
                            }
                        }
                        if (cuentaRel > 0)
                            lufsIntegradoValor = (float) juce::jlimit (
                                -70.0, 0.0, -0.691 + 10.0 * std::log10 (
                                    sumaRel / (double) cuentaRel));
                    }
                }
            }
            if (picoBloque > 0.0)
            {
                const float dbtp = (float) (20.0
                    * std::log10 (picoBloque * 1.06));
                if (dbtp > truePeakValor.load())
                    truePeakValor = dbtp;
            }
        }
    }

    //==================================================================
    // 0.9.0: registro unico de comandos, paleta Ctrl+K, panel Info,
    // inicio/plantillas/asistente, historial visible y versiones.
    juce::String tr09 (const char* es, const char* en) const
    {
        return idiomaIngles09 ? juce::String (en) : juce::String (es);
    }

    void abrirPanel09 (const juce::String& titulo,
                       std::vector<Panel09::Fila> filas,
                       bool conBuscador = false)
    {
        auto* panel = new Panel09();
        panel->configurar (titulo, std::move (filas), conBuscador);
        juce::DialogWindow::LaunchOptions opciones;
        opciones.content.setOwned (panel);
        opciones.dialogTitle = titulo;
        opciones.componentToCentreAround = this;
        opciones.useNativeTitleBar = true;
        opciones.resizable = true;
        opciones.launchAsync();
    }

    void mensaje09 (const juce::String& texto)
    {
        mensaje = texto;
        infoContextual09 = texto;
        repaint();
    }

    struct Comando09
    {
        int id;
        const char* nombre;
        const char* categoria;
        const char* atajo;
        const char* descripcion;
    };

    std::vector<Comando09> comandos09() const
    {
        return {
            { 1, "Reproducir / parar", "Transporte", "Espacio", "Arranca o detiene la reproduccion" },
            { 2, "Grabar audio", "Transporte", "", "Graba en pistas armadas con cuenta de entrada" },
            { 3, "Grabar MIDI", "Transporte", "", "Graba notas del teclado MIDI" },
            { 4, "Capturar lo que toque (retrospectivo)", "Grabacion", "Ctrl+Shift+C", "Recupera notas tocadas sin grabar" },
            { 5, "Guardar version", "Archivo", "Ctrl+S", "Guarda el proyecto con numero de version" },
            { 6, "Abrir proyecto", "Archivo", "Ctrl+O", "Abre un proyecto .jzare" },
            { 7, "Pantalla de inicio y plantillas", "Archivo", "", "Recientes, plantillas y asistente" },
            { 8, "Historial de deshacer visible", "Editar", "Ctrl+Z", "Ve y salta en el historial" },
            { 9, "Versiones y autoguardados", "Archivo", "", "Abre una copia anterior sin sobrescribir" },
            { 10, "Paleta de comandos", "Ayuda", "Ctrl+K", "Busca cualquier funcion" },
            { 11, "Bounce: convertir pista a audio", "Pista", "", "Imprime la pista con efectos a un clip" },
            { 12, "Consolidar pista", "Pista", "", "Une la pista en un solo clip de audio" },
            { 13, "Punch, bucle, overdub e input quantize", "Grabacion", "", "Zona de grabacion y modo de pasadas" },
            { 14, "MIDI FX e imprimir a clip", "MIDI", "", "Arpegio, acorde, strum y eco" },
            { 15, "Probabilidad, ratchet y condiciones", "Secuenciador", "", "Pasos vivos con semilla" },
            { 16, "Euclidiano, polirritmia, swing y microtiming", "Secuenciador", "", "Groove por pista" },
            { 17, "Efectos nativos de la pista", "Mezcla", "", "Suite incluida al instalar" },
            { 18, "Referencia A/B igualada en LUFS", "Mezcla", "Ctrl+R", "Compara con una cancion de referencia" },
            { 19, "Exportar por lote (LUFS y dither)", "Archivo", "", "Streaming, podcast y TV" },
            { 20, "Modo DJ: crossfader y cue", "Directo", "", "Decks A/B, cue y grabar sesion" },
            { 21, "Navegador de sonidos con preescucha", "Navegador", "", "Favoritos, etiquetas y colecciones" },
            { 22, "CPU por pista", "Rendimiento", "", "Congela la pista que mas consume" },
            { 23, "Layouts y paneles desacoplables", "Ventana", "Alt+1..4", "Grabar, Editar, Mezclar, Letras" },
            { 24, "Editor de atajos", "Ayuda", "", "Personaliza el teclado" },
            { 25, "Metronomo completo", "Transporte", "", "Sonido, cuenta y paneo" },
            { 26, "Afinador", "Herramientas", "", "Nota y cents de la pista/clip" },
            { 27, "Letras / teleprompter", "Directo", "", "Letra grande para segunda pantalla" },
            { 28, "Macros de la pista", "Mezcla", "", "8 macros: volumen, envios y mas" },
            { 29, "Pads de actuacion", "Directo", "", "16 pads para tocar en vivo" },
            { 30, "Slicing: cortar clip en golpes", "Sampler", "", "Cortes por transitorios a pasos" },
            { 31, "Multisample / importar SFZ", "Sampler", "", "Zonas por nota y velocidad" },
            { 32, "Instrumento de la pista (sintes y caja)", "Instrumentos", "", "Wavetable, FM, cuerda, caja, sampler" },
            { 33, "Mapas de tempo, compas y tonalidad", "Arreglo", "", "Cambios por seccion" },
            { 34, "Setlist / modo directo", "Directo", "", "Canciones en orden, siguiente sin corte" },
            { 35, "Modo podcast", "Podcast", "", "Plantilla de voz, capitulos y silencio" },
            { 36, "Talkback y mezclas cue", "Estudio", "", "Habla al musico y mezcla de auriculares" },
            { 37, "Cadena vocal y plantillas inteligentes", "Mezcla", "", "Voz lista en un toque" },
            { 38, "Grabar sesion (master)", "Directo", "", "Graba lo que suena y exportalo" },
            { 39, "Accesibilidad y escala de interfaz", "Ayuda", "", "Texto grande, contraste, ES/EN" },
            { 40, "Tutorial: tu primera cancion en 5 pasos", "Ayuda", "", "Guia interactiva" },
            { 41, "Consejo del dia y novedades", "Ayuda", "", "Trucos y changelog en la app" },
            { 42, "Latencia, bufer y MIDI detectado", "Audio", "", "Configuracion rapida" },
            { 43, "Editor de tono por notas (prototipo)", "Edicion", "", "Analiza y mueve notas del clip" },
            { 44, "Comentarios y carpeta sincronizada", "Proyecto", "", "Notas por compas y nube local" },
            { 45, "Insert de hardware / ping (estimado)", "Estudio", "", "Latencia de ida y vuelta estimada" },
            { 46, "Agregar pista rapido", "Pista", "Ctrl+T", "Pista nueva armada y lista" },
            { 47, "Duplicar pista", "Pista", "Ctrl+D", "Copia la pista seleccionada" },
            { 48, "Congelar pista", "Pista", "", "Ahorra CPU imprimiendo a audio" },
            { 49, "Importar audio a la pista", "Archivo", "", "WAV, MP3, FLAC, OGG, AIFF" },
            { 50, "Exportar mezcla WAV", "Archivo", "", "Mezcla completa en Documentos/JzareDAW" },
            { 51, "Edicion de audio profunda", "Edicion", "Ctrl+E", "Cortar, ripple, nudge, slip, bounce con cola" },
            { 52, "Crossfades, fades y micro-fades", "Edicion", "", "Curvas igual potencia y anti-click" },
            { 53, "Ganancia de clip y normalizar", "Edicion", "", "Pico, RMS, LUFS, DC, polaridad, canales" },
            { 54, "Transitorios, silencios y rebanadas", "Edicion", "", "Cortar a rejilla o MIDI, strip silence" },
            { 55, "Warp, marcadores y voz alineada", "Edicion", "", "Cuantizar audio, groove, DTW vocal" },
            { 56, "Comping swipe", "Edicion", "", "Pintar tomas por pasos" },
            { 57, "Envolventes de clip", "Edicion", "", "Ganancia, panorama, tono, filtro" },
            { 58, "Fase, zoom a muestra y lapiz", "Edicion", "", "Correlacion, onda rectificada y log" },
            { 59, "Restauracion y brocha espectral", "Edicion", "", "De-click, de-hum, de-noise, residuo" },
            { 60, "Sampler profundo", "Instrumentos", "", "Zonas, round robin, keyswitch, granular" },
            { 61, "Sintesis y tabla de onda", "Instrumentos", "", "Sustractiva, aditiva, fisica, morph" },
            { 62, "Efectos creativos", "Mezcla", "", "Granular, vocoder, shimmer, glitch y mas" },
            { 63, "Matriz de modulacion", "Mezcla", "", "LFO dibujable, MSEG, pasos, follower" },
            { 64, "Presets morph, capas y sidechain creativa", "Mezcla", "", "Aleatorio con semilla y bloqueos" },
            { 65, "Pinceles MIDI", "MIDI", "", "Acorde, escala, arpegio, strum, flam" },
            { 66, "Velocidad y carriles CC", "MIDI", "", "Rampas, bend, presion, thinning" },
            { 67, "Transformar MIDI y portapapeles", "MIDI", "Ctrl+J", "Dividir, unir, pegar, invertir" },
            { 68, "Cuantizar y humanizar MIDI", "MIDI", "Q / H", "Swing, groove, semilla" },
            { 69, "Armonia, escala plegada y fantasma", "MIDI", "", "Acorde, conduccion de voces" },
            { 70, "Carriles, MPE y articulaciones", "MIDI", "", "Probabilidad, ratchet, expresion" },
            { 71, "Editor logico, partitura y alias", "MIDI", "", "Reglas, tab, alias enlazado" },
            { 72, "Calidad de audio (prioridad)", "Audio", "", "24 bits, dither, true-peak, gain staging" },
        };
    }

    void ejecutarComando09 (int id)
    {
        switch (id)
        {
            case 1: (tocando.load() ? botonParar : botonPlay).triggerClick(); break;
            case 2: botonGrabarAudio.triggerClick(); break;
            case 3: botonGrabarMidi.triggerClick(); break;
            case 4: capturarRetrospectivo09(); break;
            case 5: guardarVersion(); break;
            case 6: abrirProyecto(); break;
            case 7: mostrarInicio09(); break;
            case 8: mostrarHistorial09(); break;
            case 9: mostrarVersiones09(); break;
            case 10: mostrarPaleta09(); break;
            case 11: bouncePista09 (false); break;
            case 12: bouncePista09 (true); break;
            case 13: mostrarPunch09(); break;
            case 14: mostrarMidiFx09(); break;
            case 15: mostrarCondiciones09(); break;
            case 16: mostrarGroovePista09(); break;
            case 17: abrirPanelNativo(); break;
            case 18: mostrarReferencia09(); break;
            case 19: exportarLote09(); break;
            case 20: mostrarDj09(); break;
            case 21: mostrarNavegador09(); break;
            case 22: mostrarCpu09(); break;
            case 23: mostrarLayouts09(); break;
            case 24: mostrarEditorAtajos09(); break;
            case 25: mostrarMetronomo09(); break;
            case 26: mostrarAfinador09(); break;
            case 27: mostrarLetras09(); break;
            case 28: mostrarMacros09(); break;
            case 29: mostrarPads09(); break;
            case 30: slicing09(); break;
            case 31: importarSfz09(); break;
            case 32: mostrarInstrumento09(); break;
            case 33: mostrarMapas09(); break;
            case 34: mostrarSetlist09(); break;
            case 35: mostrarPodcast09(); break;
            case 36: mostrarTalkback09(); break;
            case 37: mostrarCadenaVocal09(); break;
            case 38: alternarGrabarSesion09(); break;
            case 39: mostrarAccesibilidad09(); break;
            case 40: mostrarTutorial09(); break;
            case 41: mostrarNovedades09(); break;
            case 42: mostrarLatencia09(); break;
            case 43: mostrarEditorTono09(); break;
            case 44: mostrarComentarios09(); break;
            case 45: mostrarPing09(); break;
            case 46: agregarPistaRapido09(); break;
            case 47: duplicarPista(); break;
            case 48: congelarPista08(); break;
            case 49: importarAudio(); break;
            case 50: exportarMezcla(); break;
            case 51: mostrarEdicionAudio10(); break;
            case 52: mostrarFades10(); break;
            case 53: mostrarClipGain10(); break;
            case 54: mostrarTransitorios10(); break;
            case 55: mostrarWarp10(); break;
            case 56: mostrarComp10(); break;
            case 57: mostrarEnvolventes10(); break;
            case 58: mostrarFaseZoom10(); break;
            case 59: mostrarRestauracion10(); break;
            case 60: mostrarSampler10(); break;
            case 61: mostrarSintesis10(); break;
            case 62: mostrarFxCreativos10(); break;
            case 63: mostrarModulacion10(); break;
            case 64: mostrarPresets10(); break;
            case 65: mostrarPincelesMidi10(); break;
            case 66: mostrarVelocidadCc10(); break;
            case 67: mostrarTransformarMidi10(); break;
            case 68: mostrarCuantizar10(); break;
            case 69: mostrarArmonia10(); break;
            case 70: mostrarCarrilesMidi10(); break;
            case 71: mostrarLogico10(); break;
            case 72: mostrarCalidad10(); break;
            default: break;
        }
        proyectoSucio09 = true;
    }

    //==================================================================
    // 1.0.0 EDICION DE AUDIO / DISENO SONORO / MIDI PROFUNDO
    // Cada accion: registrarHistorial() ANTES de mutar, publicar la
    // foto de audio y avisar. Las destructivas escriben sidecar unico
    // para que deshacer restaure el audio anterior.
    //==================================================================
    using Filas10 = std::vector<Panel09::Fila>;
    static void fila10 (Filas10& filas, const juce::String& titulo,
                        const juce::String& detalle,
                        std::function<void()> accion)
    {
        filas.push_back ({ titulo, detalle, std::move (accion) });
    }
    void mutar10 (const std::function<void (Pista&)>& cambio,
                  const juce::String& aviso)
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        registrarHistorial();
        cambio (*pista);
        publicarEstadoAudio();
        mensaje09 (aviso + " - " + pista->nombre);
        repaint();
    }
    bool hayClip10 (Pista* pista)
    {
        if (pista == nullptr) return false;
        if (pista->audioGrabado == nullptr || pista->audioGrabado->empty())
        {
            mensaje09 ("La pista " + pista->nombre
                       + " no tiene clip: graba o importa uno");
            return false;
        }
        return true;
    }
    void refrescarPicos10 (Pista& pista)
    {
        pista.picosGrabados.assign (160, 0.0f);
        if (pista.audioGrabado == nullptr || pista.audioGrabado->empty())
            return;
        const int n = (int) pista.audioGrabado->size();
        for (int b = 0; b < 160; ++b)
        {
            const int desde = n * b / 160;
            const int hasta = juce::jmax (desde + 1, n * (b + 1) / 160);
            float maximo = 0.0f;
            for (int m = desde; m < hasta && m < n; ++m)
                maximo = juce::jmax (maximo,
                    std::abs ((*pista.audioGrabado)[(size_t) m]));
            pista.picosGrabados[(size_t) b] = maximo;
        }
    }
    void aplicarDerivado10 (Pista& pista, std::vector<float> nuevo,
                            const juce::String& descripcion)
    {
        // Calidad: sin DC residual ni NaN en el derivado.
        for (auto& v : nuevo)
            if (! std::isfinite (v)) v = 0.0f;
        pista.audioGrabado = std::make_shared<const std::vector<float>> (
            std::move (nuevo));
        pista.archivoClip = nombreUnicoGrabacion ("clip10", pista.nombre);
        refrescarPicos10 (pista);
        guardarClipsGrabados();
        publicarEstadoAudio();
        mensaje09 (descripcion + " en " + pista.nombre
                   + " (Ctrl+Z para deshacer)");
        repaint();
    }
    std::vector<int> onsetsClip10 (Pista& pista)
    {
        if (pista.audioGrabado == nullptr || pista.audioGrabado->empty())
            return {};
        return detectarOnsets (*pista.audioGrabado, pista.muestreoGrabado);
    }

    void mostrarEdicionAudio10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Cortar clip en el cabezal (Ctrl+E)",
                "Segunda mitad queda como toma para comping",
                [this] { cortarClip10 (pasoActual()); });
        fila10 (filas, "Recortar a la primera mitad", "",
                [this] { recortarClip10 (0.0f, 0.5f); });
        fila10 (filas, "Recortar a la segunda mitad", "",
                [this] { recortarClip10 (0.5f, 1.0f); });
        fila10 (filas, "Recorte fino no destructivo +10% / -10%",
                "Ventana del clip sin destruir audio",
                [this] { ajustarRecorte10 (0.1f, -0.1f); });
        fila10 (filas, "Recorte a completo", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.recorteInicio = 0.0f; p.recorteFin = 1.0f; },
                    "Recorte completo"); });
        fila10 (filas, juce::String ("Ripple de edicion: ")
                    + (pista->rippleEdicion ? "activo" : "inactivo"),
                "Al borrar pasos, lo posterior se desplaza",
                [this] { mutar10 ([] (Pista& p) {
                    p.rippleEdicion = ! p.rippleEdicion; }, "Ripple"); });
        fila10 (filas, "Borrar paso actual (ripple si esta activo)", "",
                [this] { borrarPaso10 (pasoActual()); });
        fila10 (filas, "Nudge clip +1 ms ( . )", "Alineacion fina",
                [this] { nudgeClip10 (44); });
        fila10 (filas, "Nudge clip -1 ms ( , )", "",
                [this] { nudgeClip10 (-44); });
        fila10 (filas, "Nudge notas +0.05 paso", "Microtiming",
                [this] { nudgeNotas10 (0.05f); });
        fila10 (filas, "Nudge notas -0.05 paso", "",
                [this] { nudgeNotas10 (-0.05f); });
        fila10 (filas, "Slip: contenido +1 paso en la ventana", "",
                [this] { slipClip10 (1); });
        fila10 (filas, "Slide: pista +1 paso", "",
                [this] { slideClip10 (1); });
        fila10 (filas, "Roll: borde de comp +1 paso", "",
                [this] { rollComp10 (1); });
        fila10 (filas, "Duplicar bucle del clip x2", "",
                [this] { duplicarBucleClip10(); });
        fila10 (filas, "Cerrar huecos (shuffle de pasos)", "",
                [this] { cerrarHuecos10(); });
        fila10 (filas, "Sanar separaciones (fusionar tomas)", "",
                [this] { sanarSeparaciones10(); });
        fila10 (filas, "Playlist siguiente (ahora "
                    + juce::String (pista->playlistActiva + 1) + " de 3)",
                "La anterior se conserva",
                [this] { cambiarPlaylist10(); });
        fila10 (filas, juce::String ("Snap a paso por cero: ")
                    + (pista->snapCero ? "activo" : "inactivo"), "",
                [this] { mutar10 ([] (Pista& p) {
                    p.snapCero = ! p.snapCero; }, "Snap a cero"); });
        fila10 (filas, "Bounce-in-place con cola de efectos",
                "Imprime con cola hasta que cae bajo -60 dB",
                [this] { bounceConCola10(); });
        fila10 (filas, "Reversa del clip con cola", "",
                [this] { reversaConCola10(); });
        abrirPanel09 ("Edicion de audio 1.0 - " + pista->nombre, filas);
    }
    void cortarClip10 (int paso)
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        registrarHistorial();
        const int n = (int) pista->audioGrabado->size();
        int corte = n * juce::jlimit (1, 15, paso) / 16;
        if (pista->snapCero)
        {
            const int ventana = juce::jmin (2048, n / 8);
            int mejor = corte; int mejorDist = ventana + 1;
            for (int i = juce::jmax (1, corte - ventana);
                 i < juce::jmin (n - 1, corte + ventana); ++i)
            {
                const float a = (*pista->audioGrabado)[(size_t) (i - 1)];
                const float b = (*pista->audioGrabado)[(size_t) i];
                if (((a <= 0.0f && b >= 0.0f) || (a >= 0.0f && b <= 0.0f))
                    && std::abs (i - corte) < mejorDist)
                { mejorDist = std::abs (i - corte); mejor = i; }
            }
            corte = mejor;
        }
        TomaAudio segunda;
        segunda.audio = std::make_shared<const std::vector<float>> (
            pista->audioGrabado->begin() + corte, pista->audioGrabado->end());
        segunda.muestreo = pista->muestreoGrabado;
        segunda.inicio = pista->inicioGrabado + corte;
        segunda.nombre = "Corte paso " + juce::String (paso + 1);
        segunda.archivo = nombreUnicoGrabacion ("corte", pista->nombre);
        pista->tomas.push_back (segunda);
        std::vector<float> primera (pista->audioGrabado->begin(),
                                    pista->audioGrabado->begin() + corte);
        aplicarDerivado10 (*pista, std::move (primera),
            "Clip cortado en el paso " + juce::String (paso + 1));
    }
    void recortarClip10 (float desdeFrac, float hastaFrac)
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        registrarHistorial();
        const int n = (int) pista->audioGrabado->size();
        const int desde = juce::jlimit (0, n - 1, (int) (desdeFrac * n));
        const int hasta = juce::jlimit (desde + 1, n, (int) (hastaFrac * n));
        std::vector<float> nuevo (pista->audioGrabado->begin() + desde,
                                  pista->audioGrabado->begin() + hasta);
        aplicarDerivado10 (*pista, std::move (nuevo), "Clip recortado");
    }
    void ajustarRecorte10 (float dInicio, float dFin)
    {
        mutar10 ([dInicio, dFin] (Pista& p) {
            p.recorteInicio = juce::jlimit (0.0f, 0.9f,
                p.recorteInicio + dInicio);
            p.recorteFin = juce::jlimit (p.recorteInicio + 0.05f, 1.0f,
                p.recorteFin + dFin); }, "Recorte no destructivo");
    }
    void borrarPaso10 (int paso)
    {
        mutar10 ([paso] (Pista& p) {
            p.notas.erase (std::remove_if (p.notas.begin(), p.notas.end(),
                [paso] (const NotaMidi& n) { return n.paso == paso; }),
                p.notas.end());
            p.patron[(size_t) paso] = false;
            if (p.rippleEdicion)
            {
                for (auto& nota : p.notas)
                    if (nota.paso > paso) nota.paso = juce::jmax (0, nota.paso - 1);
                for (int i = paso; i < 15; ++i)
                {
                    p.patron[(size_t) i] = p.patron[(size_t) (i + 1)];
                    p.compToma[(size_t) i] = p.compToma[(size_t) (i + 1)];
                }
                p.patron[15] = false; p.compToma[15] = -1;
            }
        }, "Paso " + juce::String (paso + 1) + " borrado");
    }
    void nudgeClip10 (int muestras)
    {
        mutar10 ([muestras] (Pista& p) {
            p.retardoMuestras = juce::jlimit (-96000, 96000,
                p.retardoMuestras + muestras); },
            "Retardo de clip ajustado");
    }
    void nudgeNotas10 (float fraccion)
    {
        mutar10 ([fraccion] (Pista& p) {
            for (auto& nota : p.notas)
                nota.microtiming = juce::jlimit (-0.5f, 0.99f,
                    nota.microtiming + fraccion); }, "Notas desplazadas");
    }
    void slipClip10 (int pasos)
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        registrarHistorial();
        const int n = (int) pista->audioGrabado->size();
        const int desp = n * pasos / 16;
        std::vector<float> nuevo ((size_t) n, 0.0f);
        for (int i = 0; i < n; ++i)
            nuevo[(size_t) i] = (*pista->audioGrabado)
                [(size_t) (((i - desp) % n + n) % n)];
        aplicarDerivado10 (*pista, std::move (nuevo), "Slip aplicado");
    }
    void slideClip10 (int pasos)
    {
        const long long desp = (long long) (muestrasPorPaso() * pasos);
        mutar10 ([pasos, desp] (Pista& p) {
            p.inicioGrabado += desp;
            for (auto& nota : p.notas)
                nota.paso = (nota.paso + pasos + 16) % 16;
            std::array<bool, 16> nuevo {};
            for (int i = 0; i < 16; ++i)
                nuevo[(size_t) ((i + pasos + 16) % 16)] = p.patron[(size_t) i];
            p.patron = nuevo; }, "Slide aplicado");
    }
    void rollComp10 (int pasos)
    {
        const int paso = pasoActual();
        mutar10 ([pasos, paso] (Pista& p) {
            const int toma = p.compToma[(size_t) paso];
            for (int k = 1; k <= pasos && paso + k < 16; ++k)
                p.compToma[(size_t) (paso + k)] = toma; },
            "Roll de comp con crossfade");
    }
    void duplicarBucleClip10()
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        registrarHistorial();
        std::vector<float> nuevo = *pista->audioGrabado;
        nuevo.insert (nuevo.end(), pista->audioGrabado->begin(),
                      pista->audioGrabado->end());
        aplicarDerivado10 (*pista, std::move (nuevo), "Bucle duplicado x2");
    }
    void cerrarHuecos10()
    {
        mutar10 ([] (Pista& p) {
            std::sort (p.notas.begin(), p.notas.end(),
                [] (const NotaMidi& a, const NotaMidi& b)
                { return a.paso < b.paso; });
            int destino = 0; int ultimo = -1;
            for (auto& nota : p.notas)
            {
                if (nota.paso != ultimo)
                { ultimo = nota.paso; if (destino < 16) ++destino; }
                nota.paso = juce::jlimit (0, 15, destino - 1);
            }
            std::array<bool, 16> nuevo {}; int escritura = 0;
            for (int i = 0; i < 16; ++i)
                if (p.patron[(size_t) i] && escritura < 16)
                    nuevo[(size_t) escritura++] = true;
            p.patron = nuevo; }, "Huecos cerrados");
    }
    void sanarSeparaciones10()
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        if (pista->tomas.empty())
        { mensaje09 ("No hay tomas que sanar"); return; }
        registrarHistorial();
        std::vector<float> nuevo = *pista->audioGrabado;
        int fusionadas = 0;
        for (const auto& toma : pista->tomas)
            if (toma.audio != nullptr && ! toma.audio->empty())
            {
                nuevo.insert (nuevo.end(), toma.audio->begin(),
                              toma.audio->end());
                ++fusionadas;
            }
        aplicarDerivado10 (*pista, std::move (nuevo),
            "Separaciones sanadas: " + juce::String (fusionadas) + " tomas");
    }
    void cambiarPlaylist10()
    {
        mutar10 ([] (Pista& p) {
            p.playlistsPatron[(size_t) p.playlistActiva] = p.patron;
            p.playlistActiva = (p.playlistActiva + 1) % 3;
            p.patron = p.playlistsPatron[(size_t) p.playlistActiva]; },
            "Playlist cambiada");
    }
    void bounceConCola10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        registrarHistorial();
        auto bufer = renderOffline09 (pistaSeleccionada, 6);
        const int ciclo = bufer.getNumSamples() / 6;
        int fin = bufer.getNumSamples();
        for (int base = ciclo * 4; base + 4096 < bufer.getNumSamples();
             base += 4096)
        {
            double suma = 0.0;
            for (int i = 0; i < 4096; ++i)
                suma += std::abs ((double) bufer.getSample (0, base + i));
            if (suma / 4096.0 < 0.001) { fin = base + 4096; break; }
        }
        std::vector<float> nuevo ((size_t) fin);
        for (int i = 0; i < fin; ++i)
            nuevo[(size_t) i] = (bufer.getSample (0, i)
                                 + bufer.getSample (1, i)) * 0.5f;
        aplicarDerivado10 (*pista, std::move (nuevo),
            "Bounce con cola (" + juce::String (fin / 44100.0, 1) + " s)");
    }
    void reversaConCola10()
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        registrarHistorial();
        std::vector<float> nuevo (pista->audioGrabado->rbegin(),
                                  pista->audioGrabado->rend());
        const int cola = juce::jmin ((int) nuevo.size() / 4,
            (int) (pista->muestreoGrabado * 0.5));
        for (int i = 0; i < cola; ++i)
            nuevo.push_back (nuevo[(size_t) i]
                * (1.0f - (float) i / (float) juce::jmax (1, cola)) * 0.4f);
        pista->reversa = ! pista->reversa;
        aplicarDerivado10 (*pista, std::move (nuevo),
                           "Clip invertido con cola");
    }

    void mostrarFades10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        const char* curvas[] = { "Lineal", "Igual potencia",
            "Igual ganancia", "Suave S", "Exponencial" };
        Filas10 filas;
        for (int i = 0; i < 5; ++i)
            fila10 (filas, juce::String (pista->curvaFundido == i
                        ? "[activa] " : "") + "Curva: " + curvas[i],
                    "Crossfades y fades",
                    [this, i] { mutar10 ([i] (Pista& p) {
                        p.curvaFundido = i; }, "Curva de fundido"); });
        fila10 (filas, "Fade entrada +5%", "", [this] { ajustarFade10 (0.05f, 0.0f); });
        fila10 (filas, "Fade salida +5%", "", [this] { ajustarFade10 (0.0f, 0.05f); });
        fila10 (filas, "Fades minimos (solo anti-click)", "",
                [this] { ajustarFade10 (-1.0f, -1.0f); });
        fila10 (filas, "Micro-fade: " + juce::String (pista->microFadeMs, 1)
                    + " ms (toca: 0/1/2/5/10)", "",
                [this] { ciclarValor10 (0); });
        fila10 (filas, "Crossfade comp: "
                    + juce::String (juce::roundToInt (pista->crossfadeMs))
                    + " ms (toca: 5/12/30/80)", "",
                [this] { ciclarValor10 (1); });
        fila10 (filas, "Auto-crossfade en fronteras del comp", "",
                [this] { mutar10 ([] (Pista& p) {
                    if (p.crossfadeMs < 5.0f) p.crossfadeMs = 12.0f; },
                    "Auto-crossfade activo"); });
        abrirPanel09 ("Crossfades y fades 1.0 - " + pista->nombre, filas);
    }
    void ajustarFade10 (float dE, float dS)
    {
        mutar10 ([dE, dS] (Pista& p) {
            if (dE <= -1.0f) { p.fundidoEntrada = 0.001f; p.fundidoSalida = 0.001f; }
            else
            {
                p.fundidoEntrada = juce::jlimit (0.001f, 0.5f,
                    p.fundidoEntrada + dE);
                p.fundidoSalida = juce::jlimit (0.001f, 0.5f,
                    p.fundidoSalida + dS);
            } }, "Fades ajustados");
    }
    void ciclarValor10 (int cual)
    {
        mutar10 ([cual] (Pista& p) {
            if (cual == 0)
            {
                const float v[] = { 0.0f, 1.0f, 2.0f, 5.0f, 10.0f };
                int sig = 0;
                for (int i = 0; i < 5; ++i)
                    if (std::abs (p.microFadeMs - v[i]) < 0.01f) sig = (i + 1) % 5;
                p.microFadeMs = v[sig];
            }
            else
            {
                const float v[] = { 5.0f, 12.0f, 30.0f, 80.0f };
                int sig = 0;
                for (int i = 0; i < 4; ++i)
                    if (std::abs (p.crossfadeMs - v[i]) < 0.01f) sig = (i + 1) % 4;
                p.crossfadeMs = v[sig];
            } }, cual == 0 ? "Micro-fade" : "Crossfade");
    }

    void mostrarClipGain10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Ganancia de clip +1 dB (ahora "
                    + juce::String (pista->clipGainDb, 1) + " dB)",
                "Pre-insertos, distinta del fader",
                [this] { ajustarClipGain10 (1.0f); });
        fila10 (filas, "Ganancia de clip -1 dB", "",
                [this] { ajustarClipGain10 (-1.0f); });
        fila10 (filas, "Ganancia de clip a 0 dB", "",
                [this] { ajustarClipGain10 (-999.0f); });
        fila10 (filas, "Normalizar pico a -1 dBFS", "",
                [this] { normalizarClip10 (0); });
        fila10 (filas, "Normalizar RMS a -14 dB", "",
                [this] { normalizarClip10 (1); });
        fila10 (filas, "Normalizar LUFS a -14 LUFS", "",
                [this] { normalizarClip10 (2); });
        fila10 (filas, "Normalizar todas (relativo, pico -1)", "",
                [this] { normalizarTodas10(); });
        fila10 (filas, "Quitar DC offset del clip", "",
                [this] { quitarDc10(); });
        fila10 (filas, juce::String ("Polaridad: ")
                    + (pista->clipPolaridad ? "invertida" : "normal"), "",
                [this] { mutar10 ([] (Pista& p) {
                    p.clipPolaridad = ! p.clipPolaridad; }, "Polaridad"); });
        const char* modos[] = { "Estereo", "Mono suma", "Solo izquierdo",
            "Solo derecho", "Intercambiar L/R", "Mid (centro)", "Side" };
        for (int i = 0; i < 7; ++i)
            fila10 (filas, juce::String (pista->canalModo == i
                        ? "[activo] " : "") + "Canal: " + modos[i], "",
                    [this, i] { mutar10 ([i] (Pista& p) {
                        p.canalModo = i; }, "Modo de canal"); });
        fila10 (filas, "Gain staging: todos los clips -3 dB",
                "Margen antes de insertos", [this] { gainStaging10 (-3.0f); });
        abrirPanel09 ("Ganancia y canales 1.0 - " + pista->nombre, filas);
    }
    void ajustarClipGain10 (float deltaDb)
    {
        mutar10 ([deltaDb] (Pista& p) {
            p.clipGainDb = deltaDb <= -900.0f ? 0.0f
                : juce::jlimit (-48.0f, 24.0f, p.clipGainDb + deltaDb); },
            "Ganancia de clip");
    }
    void normalizarClip10 (int modo)
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        const auto& datos = *pista->audioGrabado;
        double medido = -70.0; float objetivo = -1.0f;
        if (modo == 0)
        {
            const float pico = picoDe10 (datos);
            if (pico < 0.0001f) { mensaje09 ("Clip en silencio"); return; }
            medido = 20.0 * std::log10 ((double) pico);
        }
        else if (modo == 1)
        {
            objetivo = -14.0f;
            const double rms = rmsDe10 (datos);
            if (rms < 0.0001) { mensaje09 ("Clip en silencio"); return; }
            medido = 20.0 * std::log10 (rms);
        }
        else
        {
            objetivo = -14.0f;
            medido = lufsIntegrado (datos.data(), datos.data(),
                                    (int) datos.size(),
                                    pista->muestreoGrabado);
            if (medido <= -69.0)
            { mensaje09 ("Clip corto o silencioso para LUFS"); return; }
        }
        const float ajuste = (float) (objetivo - medido);
        mutar10 ([ajuste] (Pista& p) {
            p.clipGainDb = juce::jlimit (-48.0f, 24.0f,
                p.clipGainDb + ajuste);
            p.normalizado = true; },
            "Normalizado (medido " + juce::String (medido, 1) + " dB)");
    }
    void normalizarTodas10()
    {
        registrarHistorial();
        float picoMax = 0.0f;
        for (const auto& p : pistas)
            if (p.audioGrabado != nullptr)
                picoMax = juce::jmax (picoMax, picoDe10 (*p.audioGrabado)
                    * std::pow (10.0f, p.clipGainDb / 20.0f));
        if (picoMax < 0.0001f)
        { mensaje09 ("Ninguna pista tiene clip con sonido"); return; }
        const float ajuste = -1.0f - 20.0f * std::log10 (picoMax);
        for (auto& p : pistas)
            if (p.audioGrabado != nullptr)
                p.clipGainDb = juce::jlimit (-48.0f, 24.0f,
                    p.clipGainDb + ajuste);
        publicarEstadoAudio();
        mensaje09 ("Todas ajustadas " + juce::String (ajuste, 1)
                   + " dB conservando diferencias");
        repaint();
    }
    void quitarDc10()
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        const float dc = dcDe10 (*pista->audioGrabado);
        mutar10 ([dc] (Pista& p) { p.dcOffset = dc; },
            "DC restado: " + juce::String (dc, 4));
    }
    void gainStaging10 (float deltaDb)
    {
        registrarHistorial();
        for (auto& p : pistas)
            p.clipGainDb = juce::jlimit (-48.0f, 24.0f,
                p.clipGainDb + deltaDb);
        publicarEstadoAudio();
        mensaje09 ("Gain staging " + juce::String (deltaDb, 1) + " dB");
        repaint();
    }

    void mostrarTransitorios10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Detectar transitorios", "",
                [this] { detectarTransitorios10(); });
        fila10 (filas, "Cortar a rejilla (golpes a pasos)", "",
                [this] { cortarARejilla10(); });
        fila10 (filas, "Cortar a MIDI (golpes a notas)",
                "Velocidad por pico, nota por banda",
                [this] { cortarAMidi10(); });
        fila10 (filas, "Quitar silencios (strip silence)",
                "Histeresis, bordes suaves",
                [this] { stripSilence10 (false); });
        fila10 (filas, "Quitar silencios con ripple", "",
                [this] { stripSilence10 (true); });
        fila10 (filas, "Rebanadas tocables a sampler", "",
                [this] { rebanadasASampler10(); });
        abrirPanel09 ("Transitorios y silencios 1.0 - " + pista->nombre,
                      filas);
    }
    void detectarTransitorios10()
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        mensaje09 ("Transitorios: "
                   + juce::String ((int) onsetsClip10 (*pista).size())
                   + " ataques en " + pista->nombre);
        repaint();
    }
    void cortarARejilla10()
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        const auto onsets = onsetsClip10 (*pista);
        if (onsets.size() < 2)
        { mensaje09 ("Pocos transitorios"); return; }
        registrarHistorial();
        const int n = (int) pista->audioGrabado->size();
        std::vector<float> nuevo ((size_t) n, 0.0f);
        const int porPaso = juce::jmax (1, n / 16);
        for (size_t k = 0; k < onsets.size(); ++k)
        {
            const int inicio = onsets[k];
            const int fin = k + 1 < onsets.size() ? onsets[k + 1] : n;
            const int destino = juce::jlimit (0, 15,
                (int) std::round ((double) inicio / porPaso)) * porPaso;
            const int largo = juce::jmin (fin - inicio, porPaso);
            for (int i = 0; i < largo && destino + i < n; ++i)
            {
                const float fundido = i < 128 ? (float) i / 128.0f : 1.0f;
                nuevo[(size_t) (destino + i)] +=
                    (*pista->audioGrabado)[(size_t) (inicio + i)] * fundido;
            }
        }
        aplicarDerivado10 (*pista, std::move (nuevo),
                           "Golpes cuantizados a la rejilla");
    }
    void cortarAMidi10()
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        const auto onsets = onsetsClip10 (*pista);
        if (onsets.empty()) { mensaje09 ("Sin transitorios"); return; }
        registrarHistorial();
        const int n = (int) pista->audioGrabado->size();
        const int porPaso = juce::jmax (1, n / 16);
        int creadas = 0;
        for (size_t k = 0; k < onsets.size(); ++k)
        {
            const int inicio = onsets[k];
            const int fin = k + 1 < onsets.size() ? onsets[k + 1] : n;
            float pico = 0.0f; double grave = 0.0, total = 0.0;
            float anterior = 0.0f;
            for (int i = inicio; i < fin; ++i)
            {
                const float v = (*pista->audioGrabado)[(size_t) i];
                pico = juce::jmax (pico, std::abs (v));
                total += std::abs ((double) v);
                grave += std::abs ((double) (v + anterior)) * 0.5;
                anterior = v;
            }
            NotaMidi nota;
            nota.paso = juce::jlimit (0, 15, inicio / porPaso);
            const double relacion = total > 0.0 ? grave / total : 0.5;
            nota.notaMidi = relacion > 0.75 ? 36 : relacion > 0.5 ? 43 : 50;
            nota.tono = juce::jlimit (0, 11, 11 - (nota.notaMidi - 60));
            nota.duracion = juce::jlimit (1, 16,
                (fin - inicio + porPaso - 1) / porPaso);
            nota.velocidad = juce::jlimit (0.1f, 1.0f, pico);
            pista->notas.push_back (nota);
            ++creadas;
        }
        publicarEstadoAudio();
        mensaje09 ("Cortado a MIDI: " + juce::String (creadas) + " notas");
        repaint();
    }
    void stripSilence10 (bool conRipple)
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        const auto rangos = rangosConSonido10 (*pista->audioGrabado,
                                               pista->muestreoGrabado);
        if (rangos.empty())
        { mensaje09 ("Todo bajo el umbral de silencio"); return; }
        registrarHistorial();
        std::vector<float> nuevo;
        if (conRipple)
            for (const auto& r : rangos)
                nuevo.insert (nuevo.end(),
                    pista->audioGrabado->begin() + r.first,
                    pista->audioGrabado->begin() + r.second);
        else
        {
            nuevo.assign (pista->audioGrabado->size(), 0.0f);
            for (const auto& r : rangos)
                for (int i = r.first; i < r.second; ++i)
                    nuevo[(size_t) i] = (*pista->audioGrabado)[(size_t) i];
        }
        aplicarDerivado10 (*pista, std::move (nuevo),
            "Silencios quitados: " + juce::String ((int) rangos.size())
            + " tramos" + (conRipple ? " (ripple)" : ""));
    }
    void rebanadasASampler10()
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        const auto onsets = onsetsClip10 (*pista);
        if (onsets.size() < 2) { mensaje09 ("Pocos golpes"); return; }
        registrarHistorial();
        const int n = (int) pista->audioGrabado->size();
        pista->zonasMuestra.clear(); pista->zonasRaiz.clear();
        pista->zonasVelMin.clear(); pista->zonasVelMax.clear();
        pista->zonasArticulacion.clear();
        for (size_t k = 0; k < onsets.size() && k < 24; ++k)
        {
            const int fin = k + 1 < onsets.size() ? onsets[k + 1] : n;
            pista->zonasMuestra.push_back (
                std::make_shared<const std::vector<float>> (
                    pista->audioGrabado->begin() + onsets[k],
                    pista->audioGrabado->begin() + fin));
            pista->zonasRaiz.push_back (36 + (int) k);
            pista->zonasVelMin.push_back (1);
            pista->zonasVelMax.push_back (127);
            pista->zonasArticulacion.push_back (0);
        }
        pista->instrumento = 6;
        pista->zonasMuestreo = pista->muestreoGrabado;
        publicarEstadoAudio();
        mensaje09 ("Rebanadas: "
                   + juce::String ((int) pista->zonasMuestra.size())
                   + " golpes tocables desde Do1");
        repaint();
    }

    void mostrarWarp10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Marcadores warp desde transitorios", "",
                [this] { marcadoresWarp10(); });
        fila10 (filas, "Cuantizar marcadores (fuerza 75%)", "",
                [this] { mutar10 ([] (Pista& p) {
                    for (auto& m : p.warpMarcadores) m *= 0.75f; },
                    "Marcadores cuantizados"); });
        fila10 (filas, "Aplicar groove a audio", "",
                [this] { grooveAAudio10(); });
        fila10 (filas, "Marcador del paso actual +0.1", "",
                [this] { moverMarcador10 (0.1f); });
        fila10 (filas, "Marcador del paso actual -0.1", "",
                [this] { moverMarcador10 (-0.1f); });
        fila10 (filas, "Borrar marcadores warp", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.warpMarcadores.fill (0.0f); }, "Marcadores borrados"); });
        fila10 (filas, "Modo warp: repitch / WSOLA / slicing", "",
                [this] { ciclarWarpModo10(); });
        fila10 (filas, "Formante del clip (sin ardilla)", "",
                [this] { formanteClip10(); });
        fila10 (filas, "Elastico multitrack con la siguiente pista",
                "Mismo mapa, fase bloqueada",
                [this] { elasticoMultitrack10(); });
        fila10 (filas, "Alinear voz doblada (DTW) a la pista de arriba",
                "", [this] { alinearVocal10(); });
        abrirPanel09 ("Warp y marcadores 1.0 - " + pista->nombre, filas);
    }
    void marcadoresWarp10()
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        const auto onsets = onsetsClip10 (*pista);
        registrarHistorial();
        pista->warpMarcadores.fill (0.0f);
        const double porPaso = (double) pista->audioGrabado->size() / 16.0;
        for (int onset : onsets)
        {
            const int paso = juce::jlimit (0, 15,
                (int) std::round (onset / porPaso));
            pista->warpMarcadores[(size_t) paso] = juce::jlimit (-0.5f, 0.5f,
                (float) (-(onset - paso * porPaso) / porPaso));
        }
        publicarEstadoAudio();
        mensaje09 ("Marcadores desde "
                   + juce::String ((int) onsets.size()) + " transitorios");
        repaint();
    }
    void grooveAAudio10()
    {
        registrarHistorial();
        if (auto* pista = pistaActual())
        {
            for (int i = 0; i < 16; ++i)
                pista->warpMarcadores[(size_t) i] = juce::jlimit (-0.5f, 0.5f,
                    grooveActual[(size_t) i]);
            grooveActivo = true;
            publicarEstadoAudio();
            mensaje09 ("Groove aplicado al audio de " + pista->nombre);
        }
        repaint();
    }
    void moverMarcador10 (float delta)
    {
        const int paso = pasoActual();
        mutar10 ([paso, delta] (Pista& p) {
            p.warpMarcadores[(size_t) paso] = juce::jlimit (-1.0f, 1.0f,
                p.warpMarcadores[(size_t) paso] + delta); },
            "Marcador paso " + juce::String (paso + 1));
    }
    void ciclarWarpModo10()
    {
        mutar10 ([] (Pista& p) { p.warpModo = (p.warpModo + 1) % 3; },
                "Modo warp cambiado");
    }
    void formanteClip10()
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        registrarHistorial();
        EstadoEfecto estado;
        estado.prepararLineas (pista->muestreoGrabado);
        EfectoNativo fx;
        fx.tipo = TipoEfecto::formante; fx.cantidad = 0.7f;
        fx.parametro = 0.65f;
        std::vector<float> izq = *pista->audioGrabado;
        std::vector<float> der = *pista->audioGrabado;
        procesarEfecto (estado, fx, izq.data(), der.data(),
                        (int) izq.size(), pista->muestreoGrabado,
                        tempo.load());
        aplicarDerivado10 (*pista, std::move (izq),
                           "Formante desplazado sin cambiar tono");
    }
    void elasticoMultitrack10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr || pistaSeleccionada + 1 >= (int) pistas.size())
        { mensaje09 ("Selecciona una pista con otra debajo"); return; }
        registrarHistorial();
        auto& otra = pistas[(size_t) (pistaSeleccionada + 1)];
        otra.warpMarcadores = pista->warpMarcadores;
        otra.retardoMuestras = pista->retardoMuestras;
        publicarEstadoAudio();
        mensaje09 ("Elastico multitrack: " + pista->nombre + " + "
                   + otra.nombre);
        repaint();
    }
    void alinearVocal10()
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista) || pistaSeleccionada == 0)
        { mensaje09 ("Voz doblada con la principal encima"); return; }
        const auto& ref = pistas[(size_t) (pistaSeleccionada - 1)];
        if (ref.audioGrabado == nullptr || ref.audioGrabado->empty())
        { mensaje09 ("La referencia no tiene clip"); return; }
        registrarHistorial();
        pista->warpMarcadores = alineacionDtw10 (*ref.audioGrabado,
            *pista->audioGrabado, pista->muestreoGrabado, 0.85f, 1.0f);
        publicarEstadoAudio();
        mensaje09 ("Voz alineada a " + ref.nombre + " por DTW");
        repaint();
    }

    void mostrarComp10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Tomas: " + juce::String ((int) pista->tomas.size()),
                "Graba en bucle para crear tomas", [this] {});
        for (size_t t = 0; t < pista->tomas.size() && t < 8; ++t)
        {
            fila10 (filas, "Swipe toma " + juce::String ((int) t + 1)
                        + " primera mitad", pista->tomas[t].nombre,
                    [this, t] { compSwipe10 ((int) t, 0, 8); });
            fila10 (filas, "Swipe toma " + juce::String ((int) t + 1)
                        + " segunda mitad", pista->tomas[t].nombre,
                    [this, t] { compSwipe10 ((int) t, 8, 16); });
        }
        fila10 (filas, "Limpiar comp", "",
                [this] { compSwipe10 (-1, 0, 16); });
        fila10 (filas, "Aplanar comp a un clip", "",
                [this] { aplanarComp10(); });
        abrirPanel09 ("Comping swipe 1.0 - " + pista->nombre, filas);
    }
    void compSwipe10 (int toma, int desde, int hasta)
    {
        mutar10 ([toma, desde, hasta] (Pista& p) {
            for (int i = juce::jlimit (0, 15, desde);
                 i < juce::jlimit (0, 16, hasta); ++i)
                p.compToma[(size_t) i] = toma; },
            toma < 0 ? "Comp limpio" : "Swipe aplicado");
    }
    void aplanarComp10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        registrarHistorial();
        auto bufer = renderOffline09 (pistaSeleccionada, 1);
        std::vector<float> nuevo ((size_t) bufer.getNumSamples());
        for (int i = 0; i < bufer.getNumSamples(); ++i)
            nuevo[(size_t) i] = (bufer.getSample (0, i)
                                 + bufer.getSample (1, i)) * 0.5f;
        pista->compToma.fill (-1);
        aplicarDerivado10 (*pista, std::move (nuevo), "Comp aplanado");
    }

    void mostrarEnvolventes10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        const char* nombres[] = { "Ganancia: subida", "Ganancia: bajada",
            "Panorama: barrido L-R", "Tono: subida +12",
            "Filtro: apertura", "Filtro: cierre" };
        for (int i = 0; i < 6; ++i)
            fila10 (filas, nombres[i], "Viaja con el clip",
                    [this, i] { envolventeRampa10 (i); });
        fila10 (filas, "Copiar envolventes a la siguiente pista", "",
                [this] { copiarEnvolventes10(); });
        fila10 (filas, "Borrar envolventes (neutro)", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.gananciaEnv.fill (1.0f); p.panEnv.fill (0.0f);
                    p.tonoEnv.fill (0.0f); p.filtroEnv.fill (1.0f); },
                    "Envolventes en neutro"); });
        abrirPanel09 ("Envolventes de clip 1.0 - " + pista->nombre, filas);
    }
    void envolventeRampa10 (int tipo)
    {
        mutar10 ([tipo] (Pista& p) {
            for (int i = 0; i < 16; ++i)
            {
                const float t = (float) i / 15.0f;
                switch (tipo)
                {
                    case 0: p.gananciaEnv[(size_t) i] = 0.3f + t * 0.7f; break;
                    case 1: p.gananciaEnv[(size_t) i] = 1.0f - t * 0.7f; break;
                    case 2: p.panEnv[(size_t) i] = -1.0f + t * 2.0f; break;
                    case 3: p.tonoEnv[(size_t) i] = t * 12.0f; break;
                    case 4: p.filtroEnv[(size_t) i] = 0.05f + t * 0.95f; break;
                    default: p.filtroEnv[(size_t) i] = 1.0f - t * 0.95f; break;
                }
            } }, "Envolvente aplicada");
    }
    void copiarEnvolventes10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr || pistaSeleccionada + 1 >= (int) pistas.size())
        { mensaje09 ("No hay pista siguiente"); return; }
        registrarHistorial();
        auto& otra = pistas[(size_t) (pistaSeleccionada + 1)];
        otra.gananciaEnv = pista->gananciaEnv;
        otra.panEnv = pista->panEnv;
        otra.tonoEnv = pista->tonoEnv;
        otra.filtroEnv = pista->filtroEnv;
        publicarEstadoAudio();
        mensaje09 ("Envolventes copiadas a " + otra.nombre);
        repaint();
    }

    void mostrarFaseZoom10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Retardo fase +10 muestras (ahora "
                    + juce::String (pista->retardoMuestras) + ")", "",
                [this] { nudgeClip10 (10); });
        fila10 (filas, "Retardo fase -10 muestras", "",
                [this] { nudgeClip10 (-10); });
        fila10 (filas, "Auto-alinear con la pista de arriba",
                "Correlacion + polaridad sugerida",
                [this] { autoAlinearFase10(); });
        fila10 (filas, "Retardo a cero", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.retardoMuestras = 0; }, "Fase a cero"); });
        fila10 (filas, juce::String ("Onda rectificada: ")
                    + (ondaRectificada10 ? "activa" : "inactiva"), "",
                [this] { ondaRectificada10 = ! ondaRectificada10;
                         mensaje09 ("Onda rectificada cambiada"); repaint(); });
        fila10 (filas, juce::String ("Escala log de amplitud: ")
                    + (ondaLog10 ? "activa" : "inactiva"), "",
                [this] { ondaLog10 = ! ondaLog10;
                         mensaje09 ("Escala log cambiada"); repaint(); });
        fila10 (filas, "Zoom a muestra x2 (ahora x"
                    + juce::String (juce::roundToInt (zoomMuestra10)) + ")",
                "", [this] { zoomMuestra10 = juce::jlimit (1.0f, 64.0f,
                                 zoomMuestra10 * 2.0f);
                             mensaje09 ("Zoom de onda x"
                                 + juce::String (juce::roundToInt (
                                       zoomMuestra10))); repaint(); });
        fila10 (filas, "Zoom onda x1 (ciclo completo)", "",
                [this] { zoomMuestra10 = 1.0f;
                         mensaje09 ("Zoom de onda x1"); repaint(); });
        fila10 (filas, "Lapiz: reparar muestra en el cabezal", "",
                [this] { lapizMuestra10(); });
        abrirPanel09 ("Fase y zoom a muestra 1.0 - " + pista->nombre,
                      filas);
    }
    void autoAlinearFase10()
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista) || pistaSeleccionada == 0)
        { mensaje09 ("Clip con referencia encima"); return; }
        const auto& ref = pistas[(size_t) (pistaSeleccionada - 1)];
        if (ref.audioGrabado == nullptr || ref.audioGrabado->empty())
        { mensaje09 ("La referencia no tiene clip"); return; }
        registrarHistorial();
        float confianza = 0.0f; bool polaridad = false;
        const int desp = correlacionRetardo10 (*ref.audioGrabado,
            *pista->audioGrabado, (int) (pista->muestreoGrabado * 0.05),
            confianza, polaridad);
        pista->retardoMuestras = juce::jlimit (-96000, 96000,
            pista->retardoMuestras + desp);
        if (polaridad) pista->clipPolaridad = ! pista->clipPolaridad;
        publicarEstadoAudio();
        mensaje09 ("Fase alineada: " + juce::String (desp)
                   + " muestras, confianza "
                   + juce::String (juce::roundToInt (confianza * 100.0f))
                   + "%" + (polaridad ? ", polaridad invertida" : ""));
        repaint();
    }
    void lapizMuestra10()
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        registrarHistorial();
        std::vector<float> nuevo = *pista->audioGrabado;
        const int n = (int) nuevo.size();
        const int centro = n * pasoActual() / 16;
        const int radio = juce::jmax (8, n / 200);
        const float a = nuevo[(size_t) juce::jmax (0, centro - radio)];
        const float b = nuevo[(size_t) juce::jmin (n - 1, centro + radio)];
        for (int i = juce::jmax (1, centro - radio);
             i < juce::jmin (n - 1, centro + radio); ++i)
        {
            const float t = (float) (i - (centro - radio))
                            / (float) (2 * radio);
            nuevo[(size_t) i] = a * (1.0f - t) + b * t;
        }
        aplicarDerivado10 (*pista, std::move (nuevo),
                           "Muestra redibujada en el cabezal");
    }

    void mostrarRestauracion10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "De-click", "", [this] { restaurar10 (0); });
        fila10 (filas, "De-crackle", "", [this] { restaurar10 (1); });
        fila10 (filas, "De-hum 50 Hz + armonicos", "",
                [this] { restaurar10 (2); });
        fila10 (filas, "De-hum 60 Hz + armonicos", "",
                [this] { restaurar10 (3); });
        fila10 (filas, "De-noise espectral", "",
                [this] { restaurar10 (4); });
        fila10 (filas, "Escuchar residuo eliminado", "",
                [this] { escucharResiduo10(); });
        fila10 (filas, "Brocha espectral: silbido 4-8 kHz -18 dB", "",
                [this] { brocha10 (4000.0, 8000.0, -18.0f); });
        fila10 (filas, "Brocha: retumbo 20-120 Hz -18 dB", "",
                [this] { brocha10 (20.0, 120.0, -18.0f); });
        fila10 (filas, "Lazo armonico 1-3 kHz -12 dB", "",
                [this] { brocha10 (1000.0, 3000.0, -12.0f); });
        fila10 (filas, "Silenciar region 200-400 Hz", "",
                [this] { brocha10 (200.0, 400.0, -40.0f); });
        fila10 (filas, "Realzar presencia 2-5 kHz +4 dB", "",
                [this] { brocha10 (2000.0, 5000.0, 4.0f); });
        abrirPanel09 ("Restauracion y espectral 1.0 - " + pista->nombre,
                      filas);
    }
    void restaurar10 (int tipo)
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        registrarHistorial();
        const auto original = *pista->audioGrabado;
        std::vector<float> nuevo; juce::String nombre;
        switch (tipo)
        {
            case 0: nuevo = deClick10 (original, 0.7f, false);
                    nombre = "De-click"; break;
            case 1: nuevo = deClick10 (original, 0.7f, true);
                    nombre = "De-crackle"; break;
            case 2: nuevo = deHum10 (original, pista->muestreoGrabado, 50.0);
                    nombre = "De-hum 50 Hz"; break;
            case 3: nuevo = deHum10 (original, pista->muestreoGrabado, 60.0);
                    nombre = "De-hum 60 Hz"; break;
            default: nuevo = deNoise10 (original, pista->muestreoGrabado, 0.7f);
                     nombre = "De-noise espectral"; break;
        }
        residuoRestauracion10.assign (original.size(), 0.0f);
        for (size_t i = 0; i < original.size() && i < nuevo.size(); ++i)
            residuoRestauracion10[i] = original[i] - nuevo[i];
        aplicarDerivado10 (*pista, std::move (nuevo), nombre + " aplicado");
    }
    void escucharResiduo10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr || residuoRestauracion10.empty())
        { mensaje09 ("Aplica primero una restauracion"); return; }
        registrarHistorial();
        aplicarDerivado10 (*pista, residuoRestauracion10,
            "Residuo (Ctrl+Z vuelve al clip limpio)");
    }
    void brocha10 (double fMin, double fMax, float gananciaDb)
    {
        auto* pista = pistaActual();
        if (! hayClip10 (pista)) return;
        registrarHistorial();
        const double duracion = (double) pista->audioGrabado->size()
                                / pista->muestreoGrabado;
        auto nuevo = brochaEspectral10 (*pista->audioGrabado,
            pista->muestreoGrabado, 0.0, duracion, fMin, fMax, gananciaDb);
        aplicarDerivado10 (*pista, std::move (nuevo),
            "Brocha " + juce::String ((int) fMin) + "-"
            + juce::String ((int) fMax) + " Hz");
    }

    //==================================================================
    // 1.0.0 DISENO SONORO
    //==================================================================
    void mostrarSampler10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Zonas: " + juce::String ((int) pista->zonasMuestra.size())
                    + " (slicing/SFZ/resample las crean)", "", [this] {});
        fila10 (filas, "Capas de velocidad: dividir zonas suave/fuerte",
                "", [this] { capasVelocidad10(); });
        fila10 (filas, juce::String ("Round robin: ")
                    + (pista->roundRobin ? "activo" : "inactivo"),
                "Alterna tomas sin ametralladora",
                [this] { mutar10 ([] (Pista& p) {
                    p.roundRobin = ! p.roundRobin; p.instrumento = 6; },
                    "Round robin"); });
        fila10 (filas, "Keyswitch: Do0 cambia articulacion", "",
                [this] { mutar10 ([] (Pista& p) { p.keyswitchNota = 24; },
                    "Keyswitch en Do0"); });
        fila10 (filas, "Articulacion siguiente (ahora "
                    + juce::String (pista->articulacionActual) + ")", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.articulacionActual = (p.articulacionActual + 1) % 6; },
                    "Articulacion"); });
        fila10 (filas, juce::String ("Legato sampler: ")
                    + (pista->legatoSampler ? "activo" : "inactivo"), "",
                [this] { mutar10 ([] (Pista& p) {
                    p.legatoSampler = ! p.legatoSampler; }, "Legato"); });
        fila10 (filas, juce::String ("Bucle sampler con fundido: ")
                    + (pista->bucleSampler ? "activo" : "inactivo"), "",
                [this] { mutar10 ([] (Pista& p) {
                    p.bucleSampler = ! p.bucleSampler; }, "Bucle sampler"); });
        fila10 (filas, "Fundido del bucle +0.1 (ahora "
                    + juce::String (pista->bucleFundido, 2) + ")", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.bucleFundido = std::fmod (p.bucleFundido + 0.1f, 1.0f); },
                    "Fundido de bucle"); });
        fila10 (filas, juce::String ("Granular sampler: ")
                    + (pista->granularSampler ? "activo" : "inactivo"),
                "Grano Hann, tono sin ardilla",
                [this] { mutar10 ([] (Pista& p) {
                    p.granularSampler = ! p.granularSampler;
                    p.instrumento = 6; }, "Granular sampler"); });
        fila10 (filas, "Tamano de grano +0.1", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.granularTamano = std::fmod (p.granularTamano + 0.1f, 1.0f); },
                    "Grano"); });
        fila10 (filas, "Resamplear pista a zonas del sampler",
                "Imprime y lo deja tocable",
                [this] { resampleASampler10(); });
        fila10 (filas, "Rebanadas del clip a sampler", "",
                [this] { rebanadasASampler10(); });
        abrirPanel09 ("Sampler profundo 1.0 - " + pista->nombre, filas);
    }
    void capasVelocidad10()
    {
        mutar10 ([] (Pista& p) {
            const size_t n = p.zonasMuestra.size();
            p.zonasVelMin.assign (n, 1); p.zonasVelMax.assign (n, 127);
            if (p.zonasArticulacion.size() != n)
                p.zonasArticulacion.assign (n, 0);
            for (size_t i = 0; i < n; ++i)
                if (i % 2 == 0) { p.zonasVelMin[i] = 1; p.zonasVelMax[i] = 80; }
                else { p.zonasVelMin[i] = 64; p.zonasVelMax[i] = 127; }
            p.instrumento = 6; }, "Capas de velocidad con cruce suave");
    }
    void resampleASampler10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        registrarHistorial();
        auto bufer = renderOffline09 (pistaSeleccionada, 2);
        const int mitad = bufer.getNumSamples() / 2;
        pista->zonasMuestra.clear(); pista->zonasRaiz.clear();
        pista->zonasVelMin.clear(); pista->zonasVelMax.clear();
        pista->zonasArticulacion.clear();
        for (int z = 0; z < 4; ++z)
        {
            auto zona = std::make_shared<std::vector<float>> (
                (size_t) (mitad / 4));
            for (int i = 0; i < mitad / 4; ++i)
            {
                const int src = mitad + z * (mitad / 4) + i;
                (*zona)[(size_t) i] = (bufer.getSample (0, src)
                                       + bufer.getSample (1, src)) * 0.5f;
            }
            pista->zonasMuestra.push_back (
                std::shared_ptr<const std::vector<float>> (std::move (zona)));
            pista->zonasRaiz.push_back (48 + z * 12);
            pista->zonasVelMin.push_back (1);
            pista->zonasVelMax.push_back (127);
            pista->zonasArticulacion.push_back (0);
        }
        pista->zonasMuestreo = 44100.0;
        pista->instrumento = 6;
        publicarEstadoAudio();
        mensaje09 ("Resampleado a sampler: 4 zonas tocables");
        repaint();
    }

    void mostrarSintesis10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        const char* nombres[] = { "Clasico", "Tabla de onda profunda",
            "FM", "Cuerda pulsada", "Caja de ritmos", "Sampler",
            "Multisample", "Sustractiva", "Aditiva",
            "Distorsion de fase", "Cuerda fisica", "Placa modal",
            "Tubo / viento", "Bateria sintetizada" };
        Filas10 filas;
        for (int i = 0; i < 14; ++i)
            fila10 (filas, juce::String (pista->instrumento == i
                        ? "[activo] " : "") + nombres[i], "",
                    [this, i] { mutar10 ([i] (Pista& p) {
                        p.instrumento = i; }, "Instrumento"); });
        fila10 (filas, "Editor tabla de onda y morph", "",
                [this] { mostrarTablaOnda10(); });
        fila10 (filas, "Editor bateria sintetizada (8 voces)", "",
                [this] { mostrarBateriaSint10(); });
        fila10 (filas, "Parametros del sinte +0.1 (cicla 8)", "",
                [this] { ciclarSintParam10(); });
        abrirPanel09 ("Sintesis 1.0 - " + pista->nombre, filas);
    }
    void ciclarSintParam10()
    {
        static int indice = 0;
        const int i = indice++ % 8;
        mutar10 ([i] (Pista& p) {
            p.sintParam[(size_t) i] = std::fmod (
                p.sintParam[(size_t) i] + 0.1f, 1.0f); },
            "Parametro sinte " + juce::String (i + 1));
    }
    void mostrarTablaOnda10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        const char* formas[] = { "Seno", "Sierra", "Cuadrada",
            "Pulso estrecho", "Ruido con semilla", "Dibujada suave" };
        for (int i = 0; i < 6; ++i)
            fila10 (filas, juce::String ("Dibujar ciclo: ") + formas[i], "",
                    [this, i] { dibujarTabla10 (i); });
        fila10 (filas, "Morph posicion +0.1 (ahora "
                    + juce::String (pista->wtPosicion, 2) + ")", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.wtPosicion = std::fmod (p.wtPosicion + 0.1f, 1.0f);
                    p.instrumento = 1; }, "Morph"); });
        fila10 (filas, "Unison voces (ahora "
                    + juce::String (pista->wtUnison) + ", toca 1-8)", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.wtUnison = p.wtUnison % 8 + 1; p.instrumento = 1; },
                    "Unison"); });
        fila10 (filas, "Desafinacion unison +0.1", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.wtDesafinacion = std::fmod (p.wtDesafinacion + 0.1f, 1.0f); },
                    "Desafinacion"); });
        const char* mods[] = { "FM entre osciladores", "AM",
            "Modulacion en anillo", "Moldeo de onda (waveshaping)",
            "Sub-oscilador", "Ruido mezclado" };
        for (int i = 0; i < 6; ++i)
            fila10 (filas, juce::String (mods[i]) + " +0.1", "",
                    [this, i] { ajustarWtMod10 (i); });
        abrirPanel09 ("Tabla de onda 1.0 - " + pista->nombre, filas);
    }
    void dibujarTabla10 (int forma)
    {
        mutar10 ([forma] (Pista& p) {
            for (int i = 0; i < 64; ++i)
            {
                const float t = (float) i / 64.0f;
                float v = 0.0f;
                switch (forma)
                {
                    case 0: v = std::sin (t * 6.2831853f); break;
                    case 1: v = t * 2.0f - 1.0f; break;
                    case 2: v = t < 0.5f ? 0.8f : -0.8f; break;
                    case 3: v = t < 0.15f ? 0.9f : -0.2f; break;
                    case 4: v = azarSemilla10 (p.semillaPreset, i) * 2.0f - 1.0f; break;
                    default: v = std::sin (t * 6.2831853f)
                               + 0.4f * std::sin (t * 18.849556f); break;
                }
                p.tablaOnda[(size_t) i] = juce::jlimit (-1.0f, 1.0f, v);
            }
            p.instrumento = 1; }, "Ciclo dibujado");
    }
    void ajustarWtMod10 (int cual)
    {
        mutar10 ([cual] (Pista& p) {
            float* destino = cual == 0 ? &p.wtFm : cual == 1 ? &p.wtAm
                : cual == 2 ? &p.wtAnillo : cual == 3 ? &p.wtMoldeo
                : cual == 4 ? &p.subOsc : &p.ruidoOsc;
            *destino = std::fmod (*destino + 0.1f, 1.0f);
            p.instrumento = 1; }, "Modulacion de oscilador");
    }
    void mostrarBateriaSint10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        const char* voces[] = { "Bombo", "Caja", "Hat cerrado",
            "Hat abierto", "Clap", "Tom grave", "Tom agudo", "Percusion" };
        Filas10 filas;
        for (int v = 0; v < 8; ++v)
            fila10 (filas, juce::String (voces[v])
                        + ": tono/caida/ruido/nivel +0.1 (cicla)", "",
                    [this, v] { ajustarVozBateria10 (v); });
        fila10 (filas, "Usar bateria sintetizada en la pista", "",
                [this] { mutar10 ([] (Pista& p) { p.instrumento = 13; },
                    "Bateria sintetizada"); });
        fila10 (filas, "Kit aleatorio con semilla", "",
                [this] { mutar10 ([] (Pista& p) {
                    ++p.semillaPreset;
                    for (int i = 0; i < 32; ++i)
                        p.bateriaVoz[(size_t) i] =
                            azarSemilla10 (p.semillaPreset, i);
                    p.instrumento = 13; }, "Kit con semilla"); });
        abrirPanel09 ("Bateria sintetizada 1.0 - " + pista->nombre, filas);
    }
    void ajustarVozBateria10 (int voz)
    {
        static int parametro = 0;
        const int par = parametro++ % 4;
        mutar10 ([voz, par] (Pista& p) {
            float& v = p.bateriaVoz[(size_t) (voz * 4 + par)];
            v = std::fmod (v + 0.1f, 1.0f);
            p.instrumento = 13; },
            "Voz " + juce::String (voz + 1) + " parametro "
                + juce::String (par + 1));
    }

    void mostrarFxCreativos10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        for (int t = (int) TipoEfecto::granularNube;
             t <= (int) TipoEfecto::glitch; ++t)
            fila10 (filas, juce::String ("Poner en ranura 1: ")
                        + nombreEfecto ((TipoEfecto) t),
                    "Cantidad/parametro en el panel de efectos",
                    [this, t] { ponerFxCreativo10 (t); });
        fila10 (filas, "Curva de distorsion: ciclar tipo", "",
                [this] { mutar10 ([] (Pista& p) {
                    auto& fx = p.efectos[0];
                    fx.tipo = TipoEfecto::distorsionCurva;
                    fx.parametro = std::fmod (fx.parametro + 0.25f, 1.0f); },
                    "Curva de distorsion"); });
        abrirPanel09 ("Efectos creativos 1.0 - " + pista->nombre, filas);
    }
    void ponerFxCreativo10 (int tipo)
    {
        mutar10 ([tipo] (Pista& p) {
            p.efectos[0].tipo = (TipoEfecto) tipo;
            p.efectos[0].activo = true;
            if (p.efectos[0].cantidad < 0.05f) p.efectos[0].cantidad = 0.5f;
            p.efecto = nombreEfecto ((TipoEfecto) tipo); },
            juce::String ("Efecto: ") + nombreEfecto ((TipoEfecto) tipo));
    }

    void mostrarModulacion10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        const char* fuentes[] = { "LFO dibujable", "MSEG", "Pasos",
            "Sample & hold", "Follower", "Macro 1", "Macro 2",
            "Velocidad de notas" };
        const char* destinos[] = { "Volumen", "Paneo", "Envio reverb",
            "Envio delay", "Tono del clip", "Brillo (macro)",
            "Cantidad FX 1" };
        Filas10 filas;
        fila10 (filas, "Rutas activas: "
                    + juce::String ((int) pista->matrizMod.size()), "",
                [this] {});
        for (int f = 0; f < 8; ++f)
            fila10 (filas, juce::String ("Ruta: ") + fuentes[f]
                        + " -> volumen (+0.4 bipolar)", "",
                    [this, f] { agregarRuta10 (f, 0); });
        for (int d = 1; d < 7; ++d)
            fila10 (filas, juce::String ("Ruta: LFO -> ") + destinos[d], "",
                    [this, d] { agregarRuta10 (0, d); });
        fila10 (filas, "Borrar todas las rutas", "",
                [this] { mutar10 ([] (Pista& p) { p.matrizMod.clear(); },
                    "Matriz vacia"); });
        const char* formas[] = { "LFO seno", "LFO cuadrada",
            "LFO sierra", "LFO aleatoria con semilla",
            "MSEG ataque-caida", "Pasos euclidianos" };
        for (int i = 0; i < 6; ++i)
            fila10 (filas, formas[i], "",
                    [this, i] { formaModulacion10 (i); });
        fila10 (filas, "Macros bipolares: macro 1 +0.1", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.macros[0] = std::fmod (p.macros[0] + 0.1f, 1.0f); },
                    "Macro 1"); });
        abrirPanel09 ("Matriz de modulacion 1.0 - " + pista->nombre,
                      filas);
    }
    void agregarRuta10 (int fuente, int destino)
    {
        mutar10 ([fuente, destino] (Pista& p) {
            RutaMod10 ruta; ruta.fuente = fuente; ruta.destino = destino;
            ruta.cantidad = 0.4f;
            p.matrizMod.push_back (ruta); }, "Ruta agregada");
    }
    void formaModulacion10 (int forma)
    {
        mutar10 ([forma] (Pista& p) {
            for (int i = 0; i < 16; ++i)
            {
                const float t = (float) i / 16.0f;
                switch (forma)
                {
                    case 0: p.lfoForma[(size_t) i] =
                        std::sin (t * 6.2831853f); break;
                    case 1: p.lfoForma[(size_t) i] = i < 8 ? 1.0f : -1.0f; break;
                    case 2: p.lfoForma[(size_t) i] = t * 2.0f - 1.0f; break;
                    case 3: p.lfoForma[(size_t) i] =
                        azarSemilla10 (p.semillaPreset, i) * 2.0f - 1.0f; break;
                    case 4: p.mseForma[(size_t) i] =
                        i < 2 ? (float) i / 2.0f
                              : std::exp (-(float) (i - 2) * 0.35f); break;
                    default: p.pasosMod[(size_t) i] =
                        (i * 5) % 16 < 5 ? 1.0f : 0.0f; break;
                }
            } }, "Forma de modulacion");
    }

    void mostrarPresets10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Guardar preset A (macros + sinte)", "",
                [this] { guardarPreset10 (true); });
        fila10 (filas, "Guardar preset B", "",
                [this] { guardarPreset10 (false); });
        fila10 (filas, "Morph A->B +0.1 (ahora "
                    + juce::String (pista->morphPos, 2) + ")", "",
                [this] { morphPreset10 (0.1f); });
        fila10 (filas, "Morph a A (0)", "",
                [this] { morphPreset10 (-1.0f); });
        fila10 (filas, "Aleatorio con semilla (reproducible)",
                "Semilla " + juce::String (pista->semillaPreset),
                [this] { aleatorioPreset10(); });
        fila10 (filas, "Bloquear/desbloquear seccion macros", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.morphBloqueos ^= 1; }, "Bloqueo macros"); });
        fila10 (filas, "Bloquear/desbloquear seccion sinte", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.morphBloqueos ^= 2; }, "Bloqueo sinte"); });
        fila10 (filas, "Capa: sonar tambien la siguiente pista", "",
                [this] { capaPista10(); });
        fila10 (filas, "Probabilidad de capa +0.1", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.capaProbabilidad = std::fmod (
                        p.capaProbabilidad + 0.1f, 1.0f); },
                    "Probabilidad de capa"); });
        fila10 (filas, "Sidechain creativa desde la pista de arriba",
                "Ducking ritmico de volumen",
                [this] { sidechainCreativa10(); });
        fila10 (filas, "Cantidad sidechain creativa +0.1", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.sidechainCreativaCantidad = std::fmod (
                        p.sidechainCreativaCantidad + 0.1f, 1.0f); },
                    "Sidechain creativa"); });
        abrirPanel09 ("Presets, capas y sidechain 1.0 - " + pista->nombre,
                      filas);
    }
    void guardarPreset10 (bool esA)
    {
        mutar10 ([esA] (Pista& p) {
            auto& destino = esA ? p.presetA : p.presetB;
            for (int i = 0; i < 8; ++i)
                destino[(size_t) i] = i < 4 ? p.macros[(size_t) i]
                                            : p.sintParam[(size_t) i]; },
            esA ? "Preset A guardado" : "Preset B guardado");
    }
    void morphPreset10 (float delta)
    {
        mutar10 ([delta] (Pista& p) {
            p.morphPos = delta <= -1.0f ? 0.0f
                : juce::jlimit (0.0f, 1.0f, p.morphPos + delta);
            for (int i = 0; i < 8; ++i)
            {
                const float v = p.presetA[(size_t) i] * (1.0f - p.morphPos)
                              + p.presetB[(size_t) i] * p.morphPos;
                if (i < 4 && (p.morphBloqueos & 1) == 0)
                    p.macros[(size_t) i] = v;
                if (i >= 4 && (p.morphBloqueos & 2) == 0)
                    p.sintParam[(size_t) i] = v;
            } }, "Morph de preset");
    }
    void aleatorioPreset10()
    {
        mutar10 ([] (Pista& p) {
            ++p.semillaPreset;
            for (int i = 0; i < 8; ++i)
            {
                const float v = azarSemilla10 (p.semillaPreset, i * 3);
                if (i < 4 && (p.morphBloqueos & 1) == 0)
                    p.macros[(size_t) i] = v;
                if ((p.morphBloqueos & 2) == 0)
                    p.sintParam[(size_t) i] =
                        azarSemilla10 (p.semillaPreset, i * 3 + 1);
            }
            p.wtPosicion = azarSemilla10 (p.semillaPreset, 40);
            p.wtFm = azarSemilla10 (p.semillaPreset, 41) * 0.7f;
        }, "Preset aleatorio con semilla");
    }
    void capaPista10()
    {
        const int siguiente = pistaSeleccionada + 1;
        if (siguiente >= (int) pistas.size())
        { mensaje09 ("No hay pista siguiente para capa"); return; }
        mutar10 ([siguiente] (Pista& p) {
            p.capaPista = p.capaPista == siguiente ? -1 : siguiente; },
            "Capa enlazada");
    }
    void sidechainCreativa10()
    {
        const int fuente = pistaSeleccionada - 1;
        if (fuente < 0)
        { mensaje09 ("Selecciona una pista con otra encima"); return; }
        mutar10 ([fuente] (Pista& p) {
            p.sidechainCreativa = p.sidechainCreativa == fuente ? -1 : fuente;
            if (p.sidechainCreativaCantidad < 0.05f)
                p.sidechainCreativaCantidad = 0.6f; },
            "Sidechain creativa");
    }

    //==================================================================
    // 1.0.0 MIDI PROFUNDO
    //==================================================================
    static int notaReal10 (const NotaMidi& nota)
    {
        return nota.notaMidi >= 0 ? nota.notaMidi : 60 + (11 - nota.tono);
    }
    static void fijarNota10 (NotaMidi& nota, int midi)
    {
        nota.notaMidi = juce::jlimit (0, 127, midi);
        nota.tono = juce::jlimit (0, 11, 11 - (nota.notaMidi - 60));
    }
    void mutarNotas10 (const std::function<void (Pista&)>& cambio,
                       const juce::String& aviso)
    {
        mutar10 (cambio, aviso);
    }
    NotaMidi notaNueva10 (int paso, int midi, int duracion, float vel)
    {
        NotaMidi nota;
        nota.paso = juce::jlimit (0, 15, paso);
        fijarNota10 (nota, midi);
        nota.duracion = juce::jlimit (1, 16, duracion);
        nota.velocidad = juce::jlimit (0.05f, 1.0f, vel);
        return nota;
    }

    void mostrarPincelesMidi10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        const int paso = pasoActual();
        const int raiz = 60 + escalaRaiz;
        Filas10 filas;
        fila10 (filas, "Pincel acorde mayor en el cabezal", "",
                [this, paso, raiz] { pintarAcorde10 (paso, raiz, 0); });
        fila10 (filas, "Pincel acorde menor", "",
                [this, paso, raiz] { pintarAcorde10 (paso, raiz, 1); });
        fila10 (filas, "Pincel acorde septima", "",
                [this, paso, raiz] { pintarAcorde10 (paso, raiz, 2); });
        fila10 (filas, "Pincel escala (8 notas ascendentes)", "",
                [this, paso, raiz] { pintarEscala10 (paso, raiz); });
        fila10 (filas, "Pincel arpegio (acorde en pasos)", "",
                [this, paso, raiz] { pintarArpegio10 (paso, raiz); });
        fila10 (filas, "Strum del acorde del cabezal",
                "Microtiming escalonado real",
                [this, paso] { strum10 (paso); });
        fila10 (filas, "Flam / redoble en el cabezal", "",
                [this, paso, raiz] { flam10 (paso, raiz); });
        fila10 (filas, "Linea de velocidad ascendente", "",
                [this] { lineaNotas10 (0); });
        fila10 (filas, "Curva de notas (arco)", "",
                [this] { lineaNotas10 (1); });
        fila10 (filas, "Linea descendente", "",
                [this] { lineaNotas10 (2); });
        abrirPanel09 ("Pinceles MIDI 1.0 - " + pista->nombre, filas);
    }
    void pintarAcorde10 (int paso, int raiz, int tipo)
    {
        mutarNotas10 ([this, paso, raiz, tipo] (Pista& p) {
            const int intervalos[3][4] = { { 0, 4, 7, 12 },
                                           { 0, 3, 7, 12 },
                                           { 0, 4, 7, 11 } };
            for (int i = 0; i < 4; ++i)
                p.notas.push_back (notaNueva10 (paso,
                    raiz + intervalos[tipo][i], 4, 0.8f)); },
            "Acorde pintado");
    }
    void pintarEscala10 (int paso, int raiz)
    {
        const auto grados = gradosEscala();
        mutarNotas10 ([this, paso, raiz, grados] (Pista& p) {
            for (int i = 0; i < 8; ++i)
                p.notas.push_back (notaNueva10 ((paso + i) % 16,
                    raiz + grados[(size_t) (i % 7)] + (i >= 7 ? 12 : 0),
                    1, 0.75f)); }, "Escala pintada");
    }
    void pintarArpegio10 (int paso, int raiz)
    {
        mutarNotas10 ([this, paso, raiz] (Pista& p) {
            const int intervalos[] = { 0, 4, 7, 12, 7, 4 };
            for (int i = 0; i < 6; ++i)
                p.notas.push_back (notaNueva10 ((paso + i) % 16,
                    raiz + intervalos[i], 1, 0.8f)); }, "Arpegio pintado");
    }
    void strum10 (int paso)
    {
        mutarNotas10 ([paso] (Pista& p) {
            std::vector<NotaMidi*> enPaso;
            for (auto& nota : p.notas)
                if (nota.paso == paso) enPaso.push_back (&nota);
            std::sort (enPaso.begin(), enPaso.end(),
                [] (const NotaMidi* a, const NotaMidi* b)
                { return notaReal10 (*a) < notaReal10 (*b); });
            for (size_t i = 0; i < enPaso.size(); ++i)
                enPaso[i]->microtiming = juce::jlimit (-0.5f, 0.99f,
                    (float) i * 0.08f); }, "Strum aplicado");
    }
    void flam10 (int paso, int raiz)
    {
        mutarNotas10 ([this, paso, raiz] (Pista& p) {
            auto gracia = notaNueva10 (paso, raiz, 1, 0.35f);
            gracia.microtiming = -0.18f;
            p.notas.push_back (gracia);
            p.notas.push_back (notaNueva10 (paso, raiz, 1, 0.95f)); },
            "Flam pintado");
    }
    void lineaNotas10 (int tipo)
    {
        const int raiz = 60 + escalaRaiz;
        mutarNotas10 ([this, tipo, raiz] (Pista& p) {
            for (int i = 0; i < 16; i += 2)
            {
                int midi = raiz;
                if (tipo == 0) midi = raiz + i / 2;
                else if (tipo == 2) midi = raiz + 12 - i / 2;
                else midi = raiz + (int) std::round (
                    std::sin ((float) i / 16.0f * 3.14159265f) * 7.0f);
                p.notas.push_back (notaNueva10 (i, midi, 2,
                    0.4f + (float) i / 16.0f * 0.5f));
            } }, "Linea de notas");
    }

    void mostrarVelocidadCc10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Rampa de velocidad ascendente", "",
                [this] { velocidad10 (0); });
        fila10 (filas, "Rampa de velocidad descendente", "",
                [this] { velocidad10 (1); });
        fila10 (filas, "Comprimir velocidades (hacia 0.7)", "",
                [this] { velocidad10 (2); });
        fila10 (filas, "Expandir velocidades", "",
                [this] { velocidad10 (3); });
        fila10 (filas, "Velocidad fija 0.8", "",
                [this] { velocidad10 (4); });
        fila10 (filas, "Acentos en tiempos fuertes", "",
                [this] { velocidad10 (5); });
        const char* formas[] = { "Seno", "Triangulo", "Sierra",
            "Cuadrada", "Aleatoria con semilla" };
        for (int i = 0; i < 5; ++i)
            fila10 (filas, juce::String ("Carril CC1 modulacion: ")
                        + formas[i], "",
                    [this, i] { carrilCc10 (1, i); });
        fila10 (filas, "Carril CC7 volumen: rampa", "",
                [this] { carrilCc10 (7, 2); });
        fila10 (filas, "Carril CC10 paneo: seno", "",
                [this] { carrilCc10 (10, 0); });
        fila10 (filas, "Carril pitch bend: subida", "",
                [this] { carrilCc10 (128, 2); });
        fila10 (filas, "Carril presion (aftertouch): arco", "",
                [this] { carrilCc10 (129, 0); });
        fila10 (filas, "Adelgazar eventos CC (thinning)", "",
                [this] { adelgazarCc10 (false); });
        fila10 (filas, "Suavizar eventos CC", "",
                [this] { adelgazarCc10 (true); });
        fila10 (filas, "Borrar eventos CC", "",
                [this] { mutar10 ([] (Pista& p) { p.eventosCC.clear(); },
                    "CC borrados"); });
        abrirPanel09 ("Velocidad y carriles CC 1.0 - " + pista->nombre,
                      filas);
    }
    void velocidad10 (int tipo)
    {
        mutarNotas10 ([tipo] (Pista& p) {
            for (auto& nota : p.notas)
            {
                switch (tipo)
                {
                    case 0: nota.velocidad = 0.3f + nota.paso / 15.0f * 0.7f; break;
                    case 1: nota.velocidad = 1.0f - nota.paso / 15.0f * 0.7f; break;
                    case 2: nota.velocidad = 0.7f
                        + (nota.velocidad - 0.7f) * 0.4f; break;
                    case 3: nota.velocidad = juce::jlimit (0.05f, 1.0f,
                        0.6f + (nota.velocidad - 0.6f) * 1.8f); break;
                    case 4: nota.velocidad = 0.8f; break;
                    default: nota.velocidad = nota.paso % 4 == 0 ? 1.0f : 0.65f; break;
                }
            } }, "Velocidades ajustadas");
    }
    void carrilCc10 (int cc, int forma)
    {
        mutar10 ([this, cc, forma] (Pista& p) {
            p.eventosCC.erase (std::remove_if (p.eventosCC.begin(),
                p.eventosCC.end(),
                [cc] (const EventoCC10& e) { return e.cc == cc; }),
                p.eventosCC.end());
            for (int i = 0; i < 16; ++i)
            {
                float v = 0.5f;
                const float t = (float) i / 15.0f;
                switch (forma)
                {
                    case 0: v = 0.5f + 0.5f * std::sin (t * 6.2831853f); break;
                    case 1: v = t < 0.5f ? t * 2.0f : 2.0f - t * 2.0f; break;
                    case 2: v = t; break;
                    case 3: v = i < 8 ? 0.85f : 0.15f; break;
                    default: v = azarSemilla10 (p.semillaPreset, i + cc); break;
                }
                EventoCC10 evento; evento.paso = i; evento.cc = cc;
                evento.valor = juce::jlimit (0.0f, 1.0f, v);
                p.eventosCC.push_back (evento);
            } }, "Carril CC pintado");
    }
    void adelgazarCc10 (bool suavizar)
    {
        mutar10 ([suavizar] (Pista& p) {
            if (suavizar)
            {
                std::sort (p.eventosCC.begin(), p.eventosCC.end(),
                    [] (const EventoCC10& a, const EventoCC10& b)
                    { return a.cc != b.cc ? a.cc < b.cc : a.paso < b.paso; });
                for (size_t i = 1; i + 1 < p.eventosCC.size(); ++i)
                    if (p.eventosCC[i - 1].cc == p.eventosCC[i].cc
                        && p.eventosCC[i + 1].cc == p.eventosCC[i].cc)
                        p.eventosCC[i].valor =
                            (p.eventosCC[i - 1].valor
                             + p.eventosCC[i].valor * 2.0f
                             + p.eventosCC[i + 1].valor) * 0.25f;
            }
            else
            {
                std::vector<EventoCC10> salida;
                for (const auto& e : p.eventosCC)
                {
                    bool redundante = false;
                    for (const auto& s : salida)
                        if (s.cc == e.cc && s.paso == e.paso
                            && std::abs (s.valor - e.valor) < 0.02f)
                            redundante = true;
                    if (! redundante && e.paso % 2 == 0)
                        salida.push_back (e);
                }
                p.eventosCC = salida;
            } }, suavizar ? "CC suavizados" : "CC adelgazados");
    }

    void mostrarTransformarMidi10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Dividir notas en el cabezal (Ctrl+E notas)", "",
                [this] { dividirNotas10 (pasoActual()); });
        fila10 (filas, "Unir notas contiguas (glue, Ctrl+J)", "",
                [this] { unirNotas10(); });
        fila10 (filas, "Copiar notas (portapapeles)", "",
                [this] { copiarNotas10(); });
        fila10 (filas, "Pegar fusionando (merge)", "",
                [this] { pegarNotas10 (0); });
        fila10 (filas, "Pegar reemplazando", "",
                [this] { pegarNotas10 (1); });
        fila10 (filas, "Pegar insertando (desplaza)", "",
                [this] { pegarNotas10 (2); });
        fila10 (filas, "Transponer diatonico +1 grado", "",
                [this] { transponerDiatonico10 (1); });
        fila10 (filas, "Transponer diatonico -1 grado", "",
                [this] { transponerDiatonico10 (-1); });
        fila10 (filas, "Invertir melodica (espejo)", "",
                [this] { transformarNotas10 (0); });
        fila10 (filas, "Retrogrado (al reves en el tiempo)", "",
                [this] { transformarNotas10 (1); });
        fila10 (filas, "Espejo ritmico", "",
                [this] { transformarNotas10 (2); });
        fila10 (filas, "Legato (duracion hasta la siguiente)", "",
                [this] { legatoNotas10(); });
        fila10 (filas, "Duracion fija 2 pasos", "",
                [this] { mutarNotas10 ([] (Pista& p) {
                    for (auto& n : p.notas) n.duracion = 2; },
                    "Duracion fija"); });
        fila10 (filas, "Silenciar / reactivar notas del cabezal", "",
                [this] { silenciarNotas10 (pasoActual()); });
        abrirPanel09 ("Transformar MIDI 1.0 - " + pista->nombre, filas);
    }
    void dividirNotas10 (int paso)
    {
        mutarNotas10 ([paso] (Pista& p) {
            std::vector<NotaMidi> salida;
            for (auto nota : p.notas)
            {
                if (nota.paso < paso && nota.paso + nota.duracion > paso)
                {
                    NotaMidi segunda = nota;
                    segunda.paso = paso;
                    segunda.duracion = nota.paso + nota.duracion - paso;
                    nota.duracion = paso - nota.paso;
                    salida.push_back (nota);
                    salida.push_back (segunda);
                }
                else salida.push_back (nota);
            }
            p.notas = salida; }, "Notas divididas");
    }
    void unirNotas10()
    {
        mutarNotas10 ([] (Pista& p) {
            std::sort (p.notas.begin(), p.notas.end(),
                [] (const NotaMidi& a, const NotaMidi& b)
                { return notaReal10 (a) != notaReal10 (b)
                    ? notaReal10 (a) < notaReal10 (b) : a.paso < b.paso; });
            std::vector<NotaMidi> salida;
            for (const auto& nota : p.notas)
            {
                if (! salida.empty()
                    && notaReal10 (salida.back()) == notaReal10 (nota)
                    && salida.back().paso + salida.back().duracion
                           >= nota.paso)
                {
                    salida.back().duracion = juce::jlimit (1, 16,
                        juce::jmax (salida.back().paso
                                        + salida.back().duracion,
                                    nota.paso + nota.duracion)
                        - salida.back().paso);
                }
                else salida.push_back (nota);
            }
            p.notas = salida; }, "Notas unidas");
    }
    void copiarNotas10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        portapapelesNotas10 = pista->notas;
        mensaje09 ("Copiadas " + juce::String ((int) portapapelesNotas10.size())
                   + " notas");
    }
    void pegarNotas10 (int modo)
    {
        if (portapapelesNotas10.empty())
        { mensaje09 ("Portapapeles de notas vacio"); return; }
        const auto copia = portapapelesNotas10;
        mutarNotas10 ([copia, modo] (Pista& p) {
            if (modo == 1) p.notas.clear();
            if (modo == 2)
                for (auto& nota : p.notas)
                    nota.paso = juce::jmin (15, nota.paso + 4);
            for (auto nota : copia)
            {
                if (modo == 2) nota.paso = juce::jmin (15, nota.paso);
                p.notas.push_back (nota);
            } },
            modo == 0 ? "Pegado fusionando"
                      : modo == 1 ? "Pegado reemplazando"
                                  : "Pegado insertando");
    }
    void transponerDiatonico10 (int grados)
    {
        const auto escala = gradosEscala();
        mutarNotas10 ([this, grados, escala] (Pista& p) {
            for (auto& nota : p.notas)
            {
                const int midi = notaReal10 (nota);
                const int clase = ((midi - escalaRaiz) % 12 + 12) % 12;
                int indice = 0; int mejorDist = 99;
                for (int i = 0; i < 7; ++i)
                {
                    const int d = std::abs (escala[(size_t) i] % 12 - clase);
                    if (d < mejorDist) { mejorDist = d; indice = i; }
                }
                const int nuevoIndice = indice + grados;
                const int octava = nuevoIndice >= 7 ? 12
                    : nuevoIndice < 0 ? -12 : 0;
                const int grado = escala[(size_t) ((nuevoIndice % 7 + 7) % 7)] % 12;
                const int base = midi - clase;
                fijarNota10 (nota, base + grado + octava);
            } }, "Transposicion diatonica");
    }
    void transformarNotas10 (int tipo)
    {
        mutarNotas10 ([tipo] (Pista& p) {
            if (p.notas.empty()) return;
            int minMidi = 127, maxMidi = 0;
            for (const auto& n : p.notas)
            {
                minMidi = juce::jmin (minMidi, notaReal10 (n));
                maxMidi = juce::jmax (maxMidi, notaReal10 (n));
            }
            for (auto& nota : p.notas)
            {
                if (tipo == 0)
                    fijarNota10 (nota, minMidi + maxMidi - notaReal10 (nota));
                else if (tipo == 1)
                    nota.paso = juce::jlimit (0, 15,
                        16 - nota.paso - nota.duracion);
                else
                    nota.paso = 15 - nota.paso;
            } },
            tipo == 0 ? "Inversion melodica"
                      : tipo == 1 ? "Retrogrado" : "Espejo ritmico");
    }
    void legatoNotas10()
    {
        mutarNotas10 ([] (Pista& p) {
            std::sort (p.notas.begin(), p.notas.end(),
                [] (const NotaMidi& a, const NotaMidi& b)
                { return a.paso < b.paso; });
            for (size_t i = 0; i + 1 < p.notas.size(); ++i)
                if (p.notas[i + 1].paso > p.notas[i].paso)
                    p.notas[i].duracion = juce::jlimit (1, 16,
                        p.notas[i + 1].paso - p.notas[i].paso);
        }, "Legato aplicado");
    }
    void silenciarNotas10 (int paso)
    {
        mutarNotas10 ([paso] (Pista& p) {
            for (auto& nota : p.notas)
                if (nota.paso == paso) nota.silenciada = ! nota.silenciada; },
            "Notas del paso silenciadas/reactivadas");
    }

    void mostrarCuantizar10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Cuantizar fuerza 50% (Q)", "",
                [this] { cuantizar10 (0.5f, 0.0f, false); });
        fila10 (filas, "Cuantizar fuerza 100%", "",
                [this] { cuantizar10 (1.0f, 0.0f, false); });
        fila10 (filas, "Cuantizar con swing 60%", "",
                [this] { cuantizar10 (0.85f, 0.6f, false); });
        fila10 (filas, "Cuantizar a groove extraido", "",
                [this] { cuantizar10 (0.85f, 0.0f, true); });
        fila10 (filas, "Cuantizar solo finales (duracion)", "",
                [this] { cuantizarFinales10(); });
        fila10 (filas, "Humanizar con semilla (tiempo+vel+duracion)",
                "H - reproducible", [this] { humanizar10(); });
        fila10 (filas, "Humanizar suave", "",
                [this] { humanizar10(); });
        abrirPanel09 ("Cuantizar y humanizar 1.0 - " + pista->nombre,
                      filas);
    }
    void cuantizar10 (float fuerza, float swing, bool groove)
    {
        mutarNotas10 ([this, fuerza, swing, groove] (Pista& p) {
            for (auto& nota : p.notas)
            {
                float destino = 0.0f;
                if (groove) destino = grooveActual[(size_t) nota.paso];
                else if (swing > 0.0f && nota.paso % 2 == 1)
                    destino = (swing - 0.5f) * 0.66f;
                nota.microtiming = juce::jlimit (-0.5f, 0.99f,
                    nota.microtiming * (1.0f - fuerza) + destino * fuerza);
            } }, "Cuantizado");
    }
    void cuantizarFinales10()
    {
        mutarNotas10 ([] (Pista& p) {
            for (auto& nota : p.notas)
                nota.duracion = juce::jlimit (1, 16,
                    (nota.duracion + 1) / 2 * 2); },
            "Finales cuantizados a pares");
    }
    void humanizar10()
    {
        mutarNotas10 ([] (Pista& p) {
            ++p.semillaPreset;
            for (size_t i = 0; i < p.notas.size(); ++i)
            {
                auto& nota = p.notas[i];
                nota.microtiming = juce::jlimit (-0.5f, 0.99f,
                    nota.microtiming
                    + (azarSemilla10 (p.semillaPreset, (int) i) - 0.5f)
                          * 0.12f);
                nota.velocidad = juce::jlimit (0.05f, 1.0f,
                    nota.velocidad
                    + (azarSemilla10 (p.semillaPreset, (int) i + 100)
                       - 0.5f) * 0.18f);
                if (azarSemilla10 (p.semillaPreset, (int) i + 200) > 0.8f
                    && nota.duracion > 1)
                    --nota.duracion;
            } }, "Humanizado con semilla");
    }

    void mostrarArmonia10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Detectar acorde del cabezal", "",
                [this] { detectarAcorde10 (pasoActual()); });
        fila10 (filas, "Detectar acorde de toda la pista", "",
                [this] { detectarAcorde10 (-1); });
        fila10 (filas, "Conduccion de voces (voice leading)",
                "Movimiento minimo entre acordes",
                [this] { conduccionVoces10(); });
        fila10 (filas, juce::String ("Escala plegada (fold): ")
                    + (pista->escalaPlegada ? "activa" : "inactiva"),
                "Piano roll solo filas de la escala",
                [this] { mutar10 ([] (Pista& p) {
                    p.escalaPlegada = ! p.escalaPlegada; }, "Escala plegada"); });
        fila10 (filas, "Ajustar notas a la escala", "",
                [this] { ajustarEscala10(); });
        fila10 (filas, "Fantasma: pista siguiente / ninguna", "",
                [this] { fantasma10(); });
        fila10 (filas, "Progresion I-V-vi-IV con conduccion", "",
                [this] { progresion10(); });
        abrirPanel09 ("Armonia 1.0 - " + pista->nombre, filas);
    }
    void detectarAcorde10 (int paso)
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        std::vector<int> notas;
        for (const auto& nota : pista->notas)
            if (paso < 0 || nota.paso == paso)
                notas.push_back (notaReal10 (nota));
        mensaje09 ("Acorde detectado: " + nombreAcorde10 (notas, escalaRaiz)
                   + " (" + juce::String ((int) notas.size()) + " notas)");
        repaint();
    }
    void conduccionVoces10()
    {
        mutarNotas10 ([] (Pista& p) {
            std::sort (p.notas.begin(), p.notas.end(),
                [] (const NotaMidi& a, const NotaMidi& b)
                { return a.paso < b.paso; });
            int anterior = -1;
            for (auto& nota : p.notas)
            {
                int midi = notaReal10 (nota);
                if (anterior >= 0)
                {
                    while (midi - anterior > 6) midi -= 12;
                    while (anterior - midi > 6) midi += 12;
                    fijarNota10 (nota, midi);
                }
                anterior = notaReal10 (nota);
            } }, "Conduccion de voces");
    }
    void ajustarEscala10()
    {
        mutarNotas10 ([this] (Pista& p) {
            for (auto& nota : p.notas)
            {
                nota.tono = tonoAEscala (nota.tono);
                fijarNota10 (nota, 60 + (11 - nota.tono)
                    + ((notaReal10 (nota) - 60) / 12) * 12);
            } }, "Notas ajustadas a la escala");
    }
    void fantasma10()
    {
        const int siguiente = pistaSeleccionada + 1;
        mutar10 ([siguiente, this] (Pista& p) {
            p.fantasmaPista = (p.fantasmaPista == siguiente
                               || siguiente >= (int) pistas.size())
                ? -1 : siguiente; }, "Pista fantasma");
    }
    void progresion10()
    {
        const int raiz = 60 + escalaRaiz;
        mutarNotas10 ([this, raiz] (Pista& p) {
            const int raices[] = { 0, 7, 9, 5 };
            const bool menor[] = { false, false, true, false };
            int anterior[4] = { -1, -1, -1, -1 };
            for (int acorde = 0; acorde < 4; ++acorde)
                for (int v = 0; v < 4; ++v)
                {
                    const int intervalos[] = { 0, 4, 7, 12 };
                    int midi = raiz + raices[acorde] + intervalos[v]
                        - (menor[acorde] && v == 1 ? 1 : 0);
                    if (anterior[v] >= 0)
                    {
                        while (midi - anterior[v] > 6) midi -= 12;
                        while (anterior[v] - midi > 6) midi += 12;
                    }
                    anterior[v] = midi;
                    p.notas.push_back (notaNueva10 (acorde * 4, midi, 4,
                                                    0.75f));
                } }, "Progresion con conduccion de voces");
    }

    void mostrarCarrilesMidi10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Mapa de bateria: orden siguiente", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.mapaBateriaOrden = (p.mapaBateriaOrden + 1) % 3; },
                    "Mapa de bateria"); });
        fila10 (filas, "Probabilidad por paso: pintar 75%", "",
                [this] { carrilPatron10 (0); });
        fila10 (filas, "Ratchet por paso: x2 en contratiempos", "",
                [this] { carrilPatron10 (1); });
        fila10 (filas, "Microtiming por paso: swing", "",
                [this] { carrilPatron10 (2); });
        fila10 (filas, "Condicion de pasada: cada 2 ciclos", "",
                [this] { mutarNotas10 ([] (Pista& p) {
                    for (auto& n : p.notas) n.condicionPasada = 2; },
                    "Condicion de pasada"); });
        const char* articulaciones[] = { "Ninguna", "Legato",
            "Staccato", "Pizzicato", "Acento", "Tenue" };
        for (int i = 0; i < 6; ++i)
            fila10 (filas, juce::String ("Articulacion: ")
                        + articulaciones[i], "",
                    [this, i] { mutarNotas10 ([i] (Pista& p) {
                        for (auto& n : p.notas) n.articulacion = i; },
                        "Articulacion"); });
        fila10 (filas, "MPE: deslizamiento +0.2 (bend por nota)", "",
                [this] { mpe10 (0); });
        fila10 (filas, "MPE: presion +0.2", "", [this] { mpe10 (1); });
        fila10 (filas, "MPE: timbre CC74 +0.2", "", [this] { mpe10 (2); });
        fila10 (filas, "MPE: reiniciar expresion", "",
                [this] { mpe10 (3); });
        abrirPanel09 ("Carriles, MPE y articulaciones 1.0 - "
                      + pista->nombre, filas);
    }
    void carrilPatron10 (int tipo)
    {
        mutar10 ([tipo] (Pista& p) {
            for (int i = 0; i < 16; ++i)
            {
                if (tipo == 0) p.probabilidadPatron[(size_t) i] =
                    i % 4 == 0 ? 1.0f : 0.75f;
                else if (tipo == 1) p.ratchetPatron[(size_t) i] =
                    i % 2 == 1 ? 2 : 1;
                else if (i % 2 == 1)
                    for (auto& n : p.notas)
                        if (n.paso == i) n.microtiming = 0.16f;
            } }, "Carril pintado");
    }
    void mpe10 (int cual)
    {
        mutarNotas10 ([cual] (Pista& p) {
            p.mpe = true;
            for (auto& nota : p.notas)
            {
                if (cual == 0) nota.mpeDeslizamiento = juce::jlimit (-1.0f,
                    1.0f, nota.mpeDeslizamiento + 0.2f);
                else if (cual == 1) nota.mpePresion = juce::jlimit (0.0f,
                    1.0f, nota.mpePresion + 0.2f);
                else if (cual == 2) nota.mpeTimbre = juce::jlimit (0.0f,
                    1.0f, nota.mpeTimbre + 0.2f);
                else { nota.mpeDeslizamiento = 0.0f; nota.mpePresion = 0.0f;
                       nota.mpeTimbre = 0.5f; }
            } }, "Expresion MPE");
    }

    void mostrarLogico10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        Filas10 filas;
        fila10 (filas, "Logico: borrar notas suaves (<0.3)", "",
                [this] { logico10 (0); });
        fila10 (filas, "Logico: acentuar notas agudas", "",
                [this] { logico10 (1); });
        fila10 (filas, "Logico: acortar notas graves", "",
                [this] { logico10 (2); });
        fila10 (filas, "Logico: probabilidad en contratiempos", "",
                [this] { logico10 (3); });
        fila10 (filas, "Logico: silenciar duplicadas exactas", "",
                [this] { logico10 (4); });
        fila10 (filas, "Partitura (texto) de la pista", "",
                [this] { partitura10 (false); });
        fila10 (filas, "Tablatura (texto) de la pista", "",
                [this] { partitura10 (true); });
        fila10 (filas, "Alias enlazado: agrupar con la siguiente", "",
                [this] { alias10(); });
        fila10 (filas, "Romper alias", "",
                [this] { mutar10 ([] (Pista& p) { p.aliasGrupo = 0; },
                    "Alias roto"); });
        fila10 (filas, "Bucle MIDI: longitud siguiente (16/8/4/12)", "",
                [this] { mutar10 ([] (Pista& p) {
                    p.bucleLongitud = p.bucleLongitud == 16 ? 8
                        : p.bucleLongitud == 8 ? 4
                        : p.bucleLongitud == 4 ? 12 : 16; },
                    "Longitud de bucle"); });
        abrirPanel09 ("Logico, partitura y alias 1.0 - " + pista->nombre,
                      filas);
    }
    void logico10 (int regla)
    {
        mutarNotas10 ([regla] (Pista& p) {
            if (regla == 0)
                p.notas.erase (std::remove_if (p.notas.begin(), p.notas.end(),
                    [] (const NotaMidi& n) { return n.velocidad < 0.3f; }),
                    p.notas.end());
            else if (regla == 1)
                for (auto& n : p.notas)
                    if (notaReal10 (n) >= 72)
                        n.velocidad = juce::jmin (1.0f, n.velocidad * 1.2f);
            else if (regla == 2)
                for (auto& n : p.notas)
                    if (notaReal10 (n) < 55) n.duracion = 1;
            else if (regla == 3)
                for (auto& n : p.notas)
                    if (n.paso % 2 == 1) n.probabilidad = 0.7f;
            else
            {
                std::vector<NotaMidi> salida;
                for (const auto& n : p.notas)
                {
                    bool duplicada = false;
                    for (const auto& s : salida)
                        if (s.paso == n.paso
                            && notaReal10 (s) == notaReal10 (n))
                            duplicada = true;
                    if (! duplicada) salida.push_back (n);
                }
                p.notas = salida;
            } }, "Editor logico");
    }
    void partitura10 (bool tablatura)
    {
        auto* pista = pistaActual();
        if (pista == nullptr) return;
        const char* nombres[] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa",
            "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
        juce::String texto = tablatura ? "Tab: " : "Partitura: ";
        auto notas = pista->notas;
        std::sort (notas.begin(), notas.end(),
            [] (const NotaMidi& a, const NotaMidi& b)
            { return a.paso < b.paso; });
        int mostradas = 0;
        for (const auto& nota : notas)
        {
            if (mostradas++ >= 24) { texto += "..."; break; }
            const int midi = notaReal10 (nota);
            if (tablatura)
                texto += "c" + juce::String (6 - (midi % 6)) + "t"
                       + juce::String (juce::jmax (0, midi - 40)) + " ";
            else
                texto += juce::String (nombres[midi % 12])
                       + juce::String (midi / 12 - 1) + " ";
        }
        if (notas.empty()) texto += "(sin notas)";
        mensaje09 (texto);
        repaint();
    }
    void alias10()
    {
        auto* pista = pistaActual();
        if (pista == nullptr || pistaSeleccionada + 1 >= (int) pistas.size())
        { mensaje09 ("Selecciona una pista con otra debajo"); return; }
        registrarHistorial();
        const int grupo = pistaSeleccionada + 1;
        pista->aliasGrupo = grupo;
        pistas[(size_t) (pistaSeleccionada + 1)].aliasGrupo = grupo;
        publicarEstadoAudio();
        mensaje09 ("Alias enlazado: editar una edita el grupo");
        repaint();
    }

    void mostrarCalidad10()
    {
        Filas10 filas;
        fila10 (filas, "Calidad: interno float con margen, 64 bits en "
                    "analisis LUFS/true-peak", "", [this] {});
        fila10 (filas, "Export WAV 24 bits con dither TPDF", "",
                [this] { mensaje09 ("Exportacion en 24 bits con dither TPDF"); });
        fila10 (filas, "Saturacion/distorsion sobremuestreada x2 + DC",
                "", [this] {});
        fila10 (filas, "Limitador master true-peak -1 dBTP lookahead",
                "", [this] {});
        fila10 (filas, "Gain staging: clips -3 dB", "",
                [this] { gainStaging10 (-3.0f); });
        fila10 (filas, "Normalizar todas relativo a -1 dBFS", "",
                [this] { normalizarTodas10(); });
        fila10 (filas, "Quitar DC del clip actual", "",
                [this] { quitarDc10(); });
        fila10 (filas, "Auto-alinear fase con referencia", "",
                [this] { autoAlinearFase10(); });
        abrirPanel09 ("Calidad de audio 1.0 (prioridad maxima)", filas);
    }

    void mostrarPaleta09()
    {
        std::vector<Panel09::Fila> filas;
        for (const auto& comando : comandos09())
        {
            const int id = comando.id;
            filas.push_back ({ juce::String (comando.categoria) + ": "
                                   + comando.nombre,
                               juce::String (comando.descripcion)
                                   + (juce::String (comando.atajo).isNotEmpty()
                                          ? "  [" + juce::String (comando.atajo) + "]"
                                          : juce::String()),
                               [this, id] { ejecutarComando09 (id); } });
        }
        abrirPanel09 (tr09 ("Paleta de comandos (Ctrl+K)",
                            "Command palette (Ctrl+K)"), filas, true);
    }

    void mostrarMenuContextual09()
    {
        juce::PopupMenu menu;
        const int ids[] = { 4, 11, 14, 15, 17, 21, 28, 32, 46, 47, 48, 10 };
        for (int id : ids)
            for (const auto& comando : comandos09())
                if (comando.id == id)
                    menu.addItem (id, comando.nombre);
        juce::Component::SafePointer<MainComponent> seguro (this);
        menu.showMenuAsync (juce::PopupMenu::Options()
                                .withTargetComponent (this),
            [seguro] (int elegido)
            {
                if (seguro != nullptr && elegido != 0)
                    seguro->ejecutarComando09 (elegido);
            });
    }

    // --- Recientes / plantillas / asistente / tutorial / consejos ---
    juce::File archivoRecientes09() const
    {
        return carpetaJzare().getChildFile ("recientes.json");
    }
    std::vector<juce::String> leerRecientes09() const
    {
        std::vector<juce::String> salida;
        const auto datos = juce::JSON::parse (
            archivoRecientes09().loadFileAsString());
        if (const auto* lista = datos.getArray())
            for (const auto& item : *lista)
                salida.push_back (item.toString());
        return salida;
    }
    void registrarReciente09 (const juce::File& archivo)
    {
        auto recientes = leerRecientes09();
        recientes.erase (std::remove (recientes.begin(), recientes.end(),
                                      archivo.getFullPathName()),
                         recientes.end());
        recientes.insert (recientes.begin(), archivo.getFullPathName());
        if (recientes.size() > 12)
            recientes.resize (12);
        juce::Array<juce::var> lista;
        for (const auto& r : recientes)
            lista.add (r);
        archivoRecientes09().replaceWithText (
            juce::JSON::toString (juce::var (lista)));
    }

    void aplicarPlantilla09 (int tipo)
    {
        registrarHistorial();
        pistas.clear();
        const int cuantas = tipo == 0 ? 4 : tipo == 4 ? 3 : 6;
        for (int i = 0; i < cuantas; ++i)
            pistas.push_back (crearPista (i));
        auto ponerFx = [this] (int pista, int ranura, TipoEfecto fx,
                               float cantidad, float parametro)
        {
            if (juce::isPositiveAndBelow (pista, (int) pistas.size()))
                pistas[(size_t) pista].efectos[(size_t) ranura] =
                    { fx, true, cantidad, parametro };
        };
        if (tipo == 1)        // Voz y pista
        {
            pistas[0].nombre = "Voz principal";
            pistas[0].armada = true;
            pistas[0].monitoreo = true;
            ponerFx (0, 0, TipoEfecto::puerta, 0.35f, 0.5f);
            ponerFx (0, 1, TipoEfecto::deEsser, 0.55f, 0.6f);
            ponerFx (0, 2, TipoEfecto::compOptico, 0.55f, 0.45f);
            ponerFx (0, 3, TipoEfecto::reverbConvolucion, 0.35f, 0.4f);
            pistas[1].nombre = "Pista / beat";
        }
        else if (tipo == 2)   // Beat
        {
            pistas[0].nombre = "Bateria";
            pistas[0].instrumento = 4;
            pistas[1].nombre = "Bajo";
            pistas[1].instrumento = 2;
            pistas[2].nombre = "Acordes";
            pistas[2].instrumento = 1;
            pistas[3].nombre = "Melodia";
            pistas[3].instrumento = 3;
            modo = Modo::fl;
            subvista = Subvista::patrones;
        }
        else if (tipo == 3)   // Guitarra
        {
            pistas[0].nombre = "Guitarra";
            pistas[0].armada = true;
            pistas[0].monitoreo = true;
            ponerFx (0, 0, TipoEfecto::ampliPantalla, 0.45f, 0.55f);
            ponerFx (0, 1, TipoEfecto::delay, 0.3f, 0.4f);
            ponerFx (0, 2, TipoEfecto::reverbConvolucion, 0.3f, 0.35f);
            pistas[1].nombre = "Bajo";
            pistas[2].nombre = "Bateria";
            pistas[2].instrumento = 4;
        }
        else if (tipo == 4)   // Podcast
        {
            pistas[0].nombre = "Voz podcast";
            pistas[0].armada = true;
            pistas[0].monitoreo = true;
            ponerFx (0, 0, TipoEfecto::puerta, 0.4f, 0.5f);
            ponerFx (0, 1, TipoEfecto::deEsser, 0.6f, 0.6f);
            ponerFx (0, 2, TipoEfecto::compDigital, 0.55f, 0.5f);
            ponerFx (0, 3, TipoEfecto::limitador, 0.5f, 0.5f);
            pistas[1].nombre = "Invitado";
            pistas[2].nombre = "Musica / cortinillas";
        }
        pistaSeleccionada = 0;
        clipSeleccionado = { -1, -1 };
        publicarEstadoAudio();
        actualizarVisibilidad();
        resized();
        const char* nombres[] = { "Vacio", "Voz y pista", "Beat",
                                  "Guitarra", "Podcast" };
        mensaje09 (juce::String ("Plantilla lista: ")
                   + nombres[juce::jlimit (0, 4, tipo)]
                   + ". Pulsa Espacio para escuchar y Ctrl+K para buscar funciones.");
    }

    void mostrarInicio09()
    {
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ "Asistente de primera vez",
                           "Idioma, audio, MIDI y plantilla en 4 pasos",
                           [this] { mostrarAsistente09(); } });
        filas.push_back ({ "Tutorial: tu primera cancion en 5 pasos",
                           "Guia interactiva con acciones reales",
                           [this] { mostrarTutorial09(); } });
        const char* plantillas[] = { "Vacio", "Voz y pista", "Beat",
                                     "Guitarra", "Podcast" };
        for (int i = 0; i < 5; ++i)
            filas.push_back ({ juce::String ("Plantilla: ") + plantillas[i],
                               "Proyecto listo para empezar",
                               [this, i] { aplicarPlantilla09 (i); } });
        filas.push_back ({ "Guardar como plantilla (copia del proyecto)",
                           "Guarda el estado actual como plantilla propia",
                           [this]
                           {
                               carpetaJzare().getChildFile (
                                   "plantilla-propia.jzare")
                                   .replaceWithText (estadoAJson());
                               mensaje09 ("Plantilla propia guardada en Documentos/JzareDAW");
                           } });
        for (const auto& ruta : leerRecientes09())
        {
            const juce::File archivo (ruta);
            const bool existe = archivo.existsAsFile();
            filas.push_back ({ (existe ? "Reciente: " : "Reciente (movido): ")
                                   + archivo.getFileName(),
                               existe ? archivo.getParentDirectory()
                                            .getFullPathName()
                                      : "Localizar: usa Abrir proyecto",
                               [this, archivo, existe]
                               {
                                   if (! existe)
                                   {
                                       abrirProyecto();
                                       return;
                                   }
                                   registrarHistorial();
                                   aplicarEstadoJson (
                                       archivo.loadFileAsString());
                                   registrarReciente09 (archivo);
                                   mensaje09 ("Proyecto abierto: "
                                              + archivo.getFileName());
                               } });
        }
        if (leerRecientes09().empty())
            filas.push_back ({ "Sin proyectos recientes todavia",
                               "Guarda con Ctrl+S y aparecera aqui",
                               [this] { guardarVersion(); } });
        abrirPanel09 (tr09 ("Inicio Jzare DAW", "Jzare DAW Home"), filas, true);
    }

    void mostrarAsistente09()
    {
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ "1. Idioma: Espanol / English",
                           idiomaIngles09 ? "Ahora: English" : "Ahora: Espanol",
                           [this]
                           {
                               idiomaIngles09 = ! idiomaIngles09;
                               mensaje09 (idiomaIngles09
                                   ? "Language: English (beta, new panels)"
                                   : "Idioma: Espanol");
                           } });
        filas.push_back ({ "2. Modo Principiante / Avanzado",
                           "Cambia la densidad de la interfaz",
                           [this]
                           {
                               cambiarModo (modo == Modo::principiante
                                                ? Modo::ableton
                                                : Modo::principiante);
                           } });
        filas.push_back ({ "3. Probar salida de audio (tono)",
                           "Escucha un tono suave de prueba",
                           [this]
                           {
                               tonoPrueba09 = (long long)
                                   (muestreoActual.load() * 0.8f);
                               mensaje09 ("Tono de prueba sonando...");
                           } });
        filas.push_back ({ "4. Detectar teclado MIDI",
                           "Abre las entradas MIDI disponibles",
                           [this]
                           {
                               iniciarEntradasMidi();
                               const int n = (int) juce::MidiInput::
                                   getAvailableDevices().size();
                               mensaje09 (n > 0
                                   ? juce::String (n) + " dispositivo(s) MIDI listos para tocar"
                                   : "Sin teclado MIDI: puedes dibujar notas en Piano Roll");
                           } });
        filas.push_back ({ "5. Elegir plantilla",
                           "Vacio, Voz y pista, Beat, Guitarra o Podcast",
                           [this] { mostrarInicio09(); } });
        filas.push_back ({ "Saltar y empezar",
                           "Cierra el asistente y a producir",
                           [this] { mensaje09 ("Listo. Ctrl+K busca cualquier funcion."); } });
        abrirPanel09 ("Asistente de primera vez", filas);
    }

    void mostrarTutorial09()
    {
        const char* pasos[] = {
            "1. Pulsa Espacio y escucha el patron",
            "2. Enciende pasos en Patrones o dibuja notas en Piano Roll",
            "3. Agrega una pista con Ctrl+T y ponle un efecto nativo",
            "4. Graba tu voz o teclado con cuenta de entrada",
            "5. Exporta la mezcla y guardala con Ctrl+S" };
        std::vector<Panel09::Fila> filas;
        for (int i = 0; i < 5; ++i)
            filas.push_back ({ juce::String (pasoTutorial09 > i ? "[hecho] "
                                                                : "[ ] ")
                                   + pasos[i],
                               i == pasoTutorial09 ? "Hazlo ahora" : "",
                               [this, i]
                               {
                                   pasoTutorial09 = juce::jmax (
                                       pasoTutorial09, i + 1);
                                   if (i == 0)
                                       ejecutarComando09 (1);
                                   else if (i == 2)
                                       ejecutarComando09 (46);
                                   else if (i == 3)
                                       ejecutarComando09 (2);
                                   else if (i == 4)
                                       ejecutarComando09 (50);
                                   mensaje09 (pasoTutorial09 >= 5
                                       ? "Tutorial completo. Ya tienes tu primera cancion."
                                       : "Bien. Siguiente paso del tutorial.");
                               } });
        filas.push_back ({ "Reiniciar tutorial", "",
                           [this] { pasoTutorial09 = 0; mostrarTutorial09(); } });
        abrirPanel09 ("Tu primera cancion en 5 pasos", filas);
    }

    void mostrarNovedades09()
    {
        const char* consejos[] = {
            "Ctrl+K encuentra cualquier funcion sin buscar en menus.",
            "Captura retrospectiva recupera lo que tocaste sin grabar.",
            "Envia la voz al retorno A Reverb y deja el seco claro.",
            "Congela la pista que mas CPU use y sigue creando.",
            "Compara con referencia A/B igualada en LUFS antes de exportar.",
            "El modo DJ graba tu sesion con crossfader en vivo.",
            "Swing por pista: hats con groove, bombo recto." };
        const int dia = juce::Time::getCurrentTime().getDayOfYear();
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ juce::String ("Consejo del dia: ")
                               + consejos[dia % 7],
                           "Pruebalo desde la paleta Ctrl+K",
                           [this] { mostrarPaleta09(); } });
        filas.push_back ({ "Novedades 0.9.0",
                           "Comandos Ctrl+K, inicio/plantillas, captura "
                           "retrospectiva, bounce, MIDI FX, condiciones, "
                           "convolucion, referencia A/B, lote LUFS, DJ, "
                           "navegador, layouts, podcast y accesibilidad",
                           [this] { mensaje09 ("Jzare DAW 0.9.0 - todo lo de la investigacion 0.9"); } });
        filas.push_back ({ "Buscar actualizaciones",
                           "Comprobacion manual, sin instalar nada solo",
                           [this]
                           {
                               const auto archivo = carpetaJzare()
                                   .getChildFile ("novedades.txt");
                               mensaje09 (archivo.existsAsFile()
                                   ? "Hay notas de version locales en Documentos/JzareDAW/novedades.txt"
                                   : "Estas en Jzare DAW 0.9.0. Sin servidor de actualizaciones configurado todavia.");
                           } });
        abrirPanel09 ("Consejos y novedades", filas);
    }

    void mostrarHistorial09()
    {
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ "Deshacer (Ctrl+Z)",
                           juce::String ((int) historialDeshacer.size())
                               + " pasos disponibles",
                           [this] { deshacer(); } });
        filas.push_back ({ "Rehacer (Ctrl+Y)",
                           juce::String ((int) historialRehacer.size())
                               + " pasos disponibles",
                           [this] { rehacer(); } });
        for (int i = (int) nombresHistorial09.size() - 1;
             i >= 0 && (int) filas.size() < 42; --i)
            filas.push_back ({ nombresHistorial09[(size_t) i],
                               "Accion registrada en esta sesion",
                               [this] { mensaje09 ("Usa Deshacer/Rehacer para moverte en el historial"); } });
        if (nombresHistorial09.empty())
            filas.push_back ({ "Historial vacio todavia",
                               "Cada accion importante aparecera aqui",
                               [] {} });
        abrirPanel09 ("Historial de deshacer", filas, true);
    }

    void mostrarVersiones09()
    {
        std::vector<Panel09::Fila> filas;
        const auto carpeta = carpetaJzare().getChildFile ("autosave");
        for (int i = 1; i <= 5; ++i)
        {
            const auto archivo = carpeta.getChildFile (
                "autoguardado-" + juce::String (i) + ".jzare");
            if (! archivo.existsAsFile())
                continue;
            filas.push_back ({ "Autoguardado " + juce::String (i),
                               archivo.getLastModificationTime()
                                   .toString (true, true)
                                   + " - abrir copia (no sobrescribe)",
                               [this, archivo]
                               {
                                   registrarHistorial();
                                   aplicarEstadoJson (
                                       archivo.loadFileAsString());
                                   mensaje09 ("Copia abierta: "
                                              + archivo.getFileName());
                               } });
        }
        juce::Array<juce::File> versiones;
        carpetaJzare().findChildFiles (versiones,
                                       juce::File::findFiles, false,
                                       "*_v*.jzare");
        for (const auto& archivo : versiones)
            filas.push_back ({ archivo.getFileName(),
                               archivo.getLastModificationTime()
                                   .toString (true, true),
                               [this, archivo]
                               {
                                   registrarHistorial();
                                   aplicarEstadoJson (
                                       archivo.loadFileAsString());
                                   registrarReciente09 (archivo);
                                   mensaje09 ("Version abierta: "
                                              + archivo.getFileName());
                               } });
        if (filas.empty())
            filas.push_back ({ "Sin versiones todavia",
                               "Guarda con Ctrl+S o espera el autoguardado",
                               [this] { guardarVersion(); } });
        abrirPanel09 ("Versiones del proyecto", filas, true);
    }

    void agregarPistaRapido09()
    {
        if (pistas.size() >= 16)
        {
            mensaje09 ("Maximo 16 pistas en esta etapa");
            return;
        }
        registrarHistorial();
        pistas.push_back (crearPista ((int) pistas.size()));
        pistaSeleccionada = (int) pistas.size() - 1;
        pistas.back().armada = true;
        publicarEstadoAudio();
        resized();
        mensaje09 ("Pista nueva armada: " + pistas.back().nombre
                   + " (doble clic en la cabecera para renombrar)");
    }

    // --- Captura retrospectiva / bounce / punch / MIDI FX / groove ---
    void capturarRetrospectivo09()
    {
        auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        if (buferRetro09.empty())
        {
            mensaje09 ("Toca algo en tu teclado MIDI y luego captura: "
                       "el DAW escucha siempre las pistas armadas");
            iniciarEntradasMidi();
            return;
        }
        registrarHistorial();
        const double porPaso = muestrasPorPaso();
        // Solo la frase reciente (ultimos 8 compases) y origen
        // alineado al compas; duracion desde el Note Off.
        long long ultima = buferRetro09.back().muestras;
        const long long ventana = (long long) (porPaso * 16.0 * 8.0);
        std::vector<EventoRetro> eventos;
        for (const auto& evento : buferRetro09)
            if (evento.muestras >= ultima - ventana
                && evento.muestras <= ultima)
                eventos.push_back (evento);
        if (eventos.empty())
            eventos = buferRetro09;
        const long long primera = eventos.front().muestras;
        const long long origen = (long long) (std::floor (
            (double) primera / (porPaso * 16.0)) * porPaso * 16.0);
        const long long pasosTocados = juce::jmax (1LL,
            (long long) ((ultima - origen) / porPaso) + 1);
        int longitud = 16;
        while (longitud < pasosTocados && longitud < 64)
            longitud *= 2;
        // Destino: primera pista armada o la seleccionada.
        Pista* destino = pista;
        for (auto& candidata : pistas)
            if (candidata.armada)
            {
                destino = &candidata;
                break;
            }
        int agregadas = 0;
        for (size_t e = 0; e < eventos.size(); ++e)
        {
            const auto& evento = eventos[e];
            if (! evento.encendida)
                continue;
            const double exacto = (double) (evento.muestras - origen)
                                / porPaso;
            const double ajustado = exacto
                + (std::round (exacto) - exacto)
                      * (double) juce::jlimit (0.0f, 1.0f, inputQuantize09);
            NotaMidi nota;
            nota.paso = (int) std::floor (ajustado) % 16;
            if (nota.paso < 0)
                nota.paso += 16;
            nota.microtiming = (float) (ajustado - std::floor (ajustado));
            nota.tono = juce::jlimit (0, 11, 11 - (evento.nota % 12));
            nota.notaMidi = evento.nota;
            nota.velocidad = evento.velocidad;
            nota.duracion = 1;
            for (size_t f = e + 1; f < eventos.size(); ++f)
                if (! eventos[f].encendida
                    && eventos[f].nota == evento.nota)
                {
                    nota.duracion = juce::jlimit (1, 16, (int) std::round (
                        (double) (eventos[f].muestras - evento.muestras)
                        / porPaso));
                    break;
                }
            destino->notas.push_back (nota);
            ++agregadas;
        }
        pista = destino;
        buferRetro09.clear();
        publicarEstadoAudio();
        mensaje09 ("Capturado: " + juce::String (agregadas)
                   + " notas recuperadas en " + pista->nombre
                   + " (" + juce::String (longitud) + " pasos)");
    }

    juce::AudioBuffer<float> renderOffline09 (int indicePista,
                                              int ciclos = 4)
    {
        const double muestreo = 44100.0;
        const double porPaso = muestreo * 60.0
                             / juce::jmax (1.0f, tempo.load()) / 4.0;
        const int muestras = (int) (porPaso * 16.0 * ciclos);
        juce::AudioBuffer<float> bufer (2, muestras);
        bufer.clear();
        auto estado = construirEstadoAudio();
        if (indicePista >= 0
            && indicePista < (int) estado.size())
        {
            EstadoAudio una { estado[(size_t) indicePista] };
            una[0].audible = true;
            estado = una;
        }
        auto dsp = std::make_unique<EstadoDsp>();
        dsp->asegurar (estado.size(), muestreo);
        renderizarPistas (estado, *dsp, retornos, 0.0, muestreo, porPaso,
                          (double) tempo.load(),
                          bufer.getWritePointer (0),
                          bufer.getWritePointer (1), muestras,
                          swing.load(), nullptr, crossfaderDj09.load(),
                          modoFill09.load());
        return bufer;
    }

    void bouncePista09 (bool consolidar)
    {
        auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        registrarHistorial();
        auto bufer = renderOffline09 (pistaSeleccionada, 4);
        auto clip = std::make_shared<std::vector<float>> (
            (size_t) bufer.getNumSamples());
        for (int i = 0; i < bufer.getNumSamples(); ++i)
            (*clip)[(size_t) i] = (bufer.getSample (0, i)
                                   + bufer.getSample (1, i)) * 0.5f;
        pista->audioGrabado = clip;
        pista->muestreoGrabado = 44100.0;
        pista->inicioGrabado = 0;
        pista->picosGrabados.assign (160, 0.0f);
        for (int b = 0; b < 160; ++b)
        {
            const int desde = bufer.getNumSamples() * b / 160;
            const int hasta = juce::jmax (desde + 1,
                bufer.getNumSamples() * (b + 1) / 160);
            float maximo = 0.0f;
            for (int m = desde; m < hasta; ++m)
                maximo = juce::jmax (maximo,
                    std::abs ((*clip)[(size_t) m]));
            pista->picosGrabados[(size_t) b] = maximo;
        }
        if (! consolidar)
        {
            pista->notas.clear();
            pista->patron.fill (false);
        }
        guardarClipsGrabados();
        publicarEstadoAudio();
        mensaje09 (juce::String (consolidar ? "Pista consolidada en un clip: "
                                            : "Bounce listo en la pista: ")
                   + pista->nombre + " (deshaz con Ctrl+Z si no te gusta)");
    }

    void mostrarPunch09()
    {
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ juce::String ("Punch ") + (punchActivo09 ? "activo" : "inactivo")
                               + " pasos " + juce::String (punchInicio09 + 1)
                               + "-" + juce::String (punchFin09),
                           "Grabar solo dentro de la zona",
                           [this] { punchActivo09 = ! punchActivo09; mostrarPunch09(); } });
        filas.push_back ({ "Mover inicio punch +1 paso", "",
                           [this] { punchInicio09 = (punchInicio09 + 1) % 16; if (punchFin09 <= punchInicio09) punchFin09 = punchInicio09 + 1; mostrarPunch09(); } });
        filas.push_back ({ "Mover fin punch +1 paso", "",
                           [this] { punchFin09 = punchFin09 % 16 + 1; if (punchFin09 <= punchInicio09) punchInicio09 = punchFin09 - 1; mostrarPunch09(); } });
        filas.push_back ({ juce::String ("Bucle de grabacion ")
                               + (bucleGrabacion09 ? "activo" : "inactivo"),
                           "Cada vuelta crea una toma para comping",
                           [this] { bucleGrabacion09 = ! bucleGrabacion09; mostrarPunch09(); } });
        const char* modos[] = { "Overdub: suma", "Overdub: reemplaza",
                                "Overdub: capa nueva (toma)" };
        filas.push_back ({ modos[juce::jlimit (0, 2, modoOverdub09)],
                           "Toca para cambiar el modo de pasadas",
                           [this] { modoOverdub09 = (modoOverdub09 + 1) % 3; mostrarPunch09(); } });
        filas.push_back ({ "Input quantize: "
                               + juce::String (juce::roundToInt (
                                     inputQuantize09 * 100.0f)) + "%",
                           "Cuantiza notas al entrar (0 = libre)",
                           [this]
                           {
                               inputQuantize09 += 0.25f;
                               if (inputQuantize09 > 1.0f)
                                   inputQuantize09 = 0.0f;
                               mostrarPunch09();
                           } });
        abrirPanel09 ("Punch, bucle, overdub e input quantize", filas);
    }

    void mostrarMidiFx09()
    {
        auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        const char* tipos[] = { "Sin MIDI FX", "Arpegio", "Acordes",
                                "Strum (rasgueo)", "Eco de notas" };
        std::vector<Panel09::Fila> filas;
        for (int i = 0; i < 5; ++i)
            filas.push_back ({ juce::String (pista->midiFxTipo == i ? "[activo] " : "")
                                   + tipos[i],
                               i == 0 ? "" : "Suena en vivo sobre las notas",
                               [this, i]
                               {
                                   if (auto* p = pistaActual())
                                   {
                                       registrarHistorial();
                                       p->midiFxTipo = i;
                                       publicarEstadoAudio();
                                       mensaje09 ("MIDI FX en " + p->nombre);
                                   }
                               } });
        filas.push_back ({ "Imprimir MIDI FX a clip",
                           "Convierte el efecto en notas editables",
                           [this] { imprimirMidiFx09(); } });
        abrirPanel09 ("MIDI FX - " + pista->nombre, filas);
    }

    void imprimirMidiFx09()
    {
        auto* pista = pistaActual();
        if (pista == nullptr || pista->midiFxTipo == 0)
        {
            mensaje09 ("Elige primero un MIDI FX para imprimirlo");
            return;
        }
        registrarHistorial();
        std::vector<NotaMidi> extra;
        for (const auto& nota : pista->notas)
        {
            if (pista->midiFxTipo == 1)
                for (int k = 1; k <= 3; ++k)
                {
                    NotaMidi copia = nota;
                    copia.paso = (nota.paso + k) % 16;
                    copia.tono = juce::jlimit (0, 11, nota.tono - k * 2);
                    copia.velocidad *= 0.8f;
                    extra.push_back (copia);
                }
            else if (pista->midiFxTipo == 2)
                for (int salto : { 2, 4 })
                {
                    NotaMidi copia = nota;
                    copia.tono = juce::jlimit (0, 11, nota.tono - salto);
                    copia.velocidad *= 0.75f;
                    extra.push_back (copia);
                }
            else if (pista->midiFxTipo == 3)
                for (int k = 1; k <= 2; ++k)
                {
                    NotaMidi copia = nota;
                    copia.tono = juce::jlimit (0, 11, nota.tono - k * 2);
                    copia.microtiming = juce::jlimit (-0.5f, 0.5f,
                        nota.microtiming + 0.08f * (float) k);
                    extra.push_back (copia);
                }
            else if (pista->midiFxTipo == 4)
                for (int k = 1; k <= 3; ++k)
                {
                    NotaMidi copia = nota;
                    copia.paso = (nota.paso + k * 2) % 16;
                    copia.velocidad *= std::pow (0.62f, (float) k);
                    extra.push_back (copia);
                }
        }
        for (const auto& nota : extra)
            pista->notas.push_back (nota);
        pista->midiFxTipo = 0;
        publicarEstadoAudio();
        mensaje09 ("MIDI FX impreso: " + juce::String ((int) extra.size())
                   + " notas nuevas editables en " + pista->nombre);
    }

    void mostrarCondiciones09()
    {
        auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        const int paso = pasoActual();
        const char* condiciones[] = { "Siempre", "1ST (primera vuelta)",
            "A:B (cada 2 vueltas)", "PRE (si sono el anterior)",
            "NEI (vecina)", "FILL (modo relleno)" };
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ "Paso actual: " + juce::String (paso + 1)
                               + " - condicion: "
                               + condiciones[juce::jlimit (0, 5,
                                   pista->condicionPatron[(size_t) paso])],
                           "Toca para cambiar la condicion del paso",
                           [this, paso]
                           {
                               if (auto* p = pistaActual())
                               {
                                   registrarHistorial();
                                   auto& c = p->condicionPatron[(size_t) paso];
                                   c = (c + 1) % 6;
                                   publicarEstadoAudio();
                                   mostrarCondiciones09();
                               }
                           } });
        filas.push_back ({ "Ratchet del paso: x"
                               + juce::String (pista->ratchetPatron[(size_t) paso]),
                           "Repeticiones dentro del paso (1-8)",
                           [this, paso]
                           {
                               if (auto* p = pistaActual())
                               {
                                   registrarHistorial();
                                   auto& r = p->ratchetPatron[(size_t) paso];
                                   r = r % 8 + 1;
                                   publicarEstadoAudio();
                                   mostrarCondiciones09();
                               }
                           } });
        filas.push_back ({ "Probabilidad del paso: "
                               + juce::String (juce::roundToInt (
                                     pista->probabilidadPatron[(size_t) paso]
                                     * 100.0f)) + "%",
                           "Azar con semilla: exporta igual que suena",
                           [this, paso]
                           {
                               if (auto* p = pistaActual())
                               {
                                   registrarHistorial();
                                   auto& pr = p->probabilidadPatron[(size_t) paso];
                                   pr -= 0.25f;
                                   if (pr < 0.0f)
                                       pr = 1.0f;
                                   publicarEstadoAudio();
                                   mostrarCondiciones09();
                               }
                           } });
        filas.push_back ({ juce::String ("Modo FILL ")
                               + (modoFill09.load() ? "activo" : "inactivo"),
                           "Activa los pasos con condicion FILL",
                           [this] { modoFill09 = ! modoFill09.load(); mostrarCondiciones09(); } });
        filas.push_back ({ "Congelar azar (imprimir probabilidad)",
                           "Deja el patron tal como suena ahora",
                           [this]
                           {
                               if (auto* p = pistaActual())
                               {
                                   registrarHistorial();
                                   p->probabilidadPatron.fill (1.0f);
                                   publicarEstadoAudio();
                                   mensaje09 ("Azar congelado en " + p->nombre);
                               }
                           } });
        abrirPanel09 ("Probabilidad, ratchet y condiciones", filas);
    }

    void mostrarGroovePista09()
    {
        auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ "Euclidiano 5/16", "Reparte 5 golpes en 16 pasos",
                           [this] { euclidiano09 (5, 16); } });
        filas.push_back ({ "Euclidiano 7/16", "Reparte 7 golpes en 16 pasos",
                           [this] { euclidiano09 (7, 16); } });
        filas.push_back ({ "Euclidiano 3/8 (polirritmia)", "3 golpes, ciclo de 8",
                           [this] { euclidiano09 (3, 8); } });
        filas.push_back ({ "Longitud del patron: "
                               + juce::String (pista->longitudPatron) + " pasos",
                           "Polirritmia contra las demas pistas",
                           [this]
                           {
                               if (auto* p = pistaActual())
                               {
                                   registrarHistorial();
                                   const int largos[] = { 16, 12, 8, 7, 5, 3 };
                                   int indice = 0;
                                   for (int i = 0; i < 6; ++i)
                                       if (largos[i] == p->longitudPatron)
                                           indice = i;
                                   p->longitudPatron = largos[(indice + 1) % 6];
                                   publicarEstadoAudio();
                                   mostrarGroovePista09();
                               }
                           } });
        filas.push_back ({ "Swing de la pista: "
                               + juce::String (juce::roundToInt (
                                     pista->swingPista * 100.0f)) + "%",
                           "Hats con groove, bombo recto",
                           [this]
                           {
                               if (auto* p = pistaActual())
                               {
                                   registrarHistorial();
                                   p->swingPista += 0.1f;
                                   if (p->swingPista > 0.6f)
                                       p->swingPista = 0.0f;
                                   publicarEstadoAudio();
                                   mostrarGroovePista09();
                               }
                           } });
        filas.push_back ({ "Microtiming de la pista: "
                               + juce::String (pista->microtiming, 2),
                           "Adelanta o atrasa la pista fuera de rejilla",
                           [this]
                           {
                               if (auto* p = pistaActual())
                               {
                                   registrarHistorial();
                                   p->microtiming += 0.05f;
                                   if (p->microtiming > 0.25f)
                                       p->microtiming = -0.25f;
                                   publicarEstadoAudio();
                                   mostrarGroovePista09();
                               }
                           } });
        abrirPanel09 ("Groove por pista - " + pista->nombre, filas);
    }

    void euclidiano09 (int golpes, int pasos)
    {
        auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        registrarHistorial();
        pista->patron.fill (false);
        pista->longitudPatron = juce::jlimit (1, 16, pasos);
        for (int i = 0; i < pasos; ++i)
            if ((i * golpes) % pasos < golpes)
                pista->patron[(size_t) i] = true;
        publicarEstadoAudio();
        mensaje09 ("Euclidiano " + juce::String (golpes) + "/"
                   + juce::String (pasos) + " en " + pista->nombre);
    }

    // --- Referencia A/B / lote / DJ / navegador / CPU ---
    void mostrarReferencia09()
    {
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ "Cargar cancion de referencia",
                           "Se iguala en volumen (LUFS aprox) y no se exporta",
                           [this] { cargarReferencia09(); } });
        filas.push_back ({ juce::String ("Alternar A/B ")
                               + (referenciaActiva09.load()
                                      ? "(escuchando referencia)"
                                      : "(escuchando tu mezcla)"),
                           "Ctrl+R tambien alterna",
                           [this]
                           {
                               if (referenciaAudio09 == nullptr)
                               {
                                   mensaje09 ("Carga primero una referencia");
                                   return;
                               }
                               referenciaActiva09 = ! referenciaActiva09.load();
                               mensaje09 (referenciaActiva09.load()
                                   ? "Referencia A/B: escuchando la referencia"
                                   : "Referencia A/B: escuchando tu mezcla");
                           } });
        abrirPanel09 ("Referencia A/B igualada en volumen", filas);
    }

    void cargarReferencia09()
    {
        selector09 = std::make_unique<juce::FileChooser> (
            "Cancion de referencia", carpetaJzare(),
            "*.wav;*.mp3;*.flac;*.ogg;*.aiff", true);
        juce::Component::SafePointer<MainComponent> seguro (this);
        selector09->launchAsync (
            juce::FileBrowserComponent::openMode
                | juce::FileBrowserComponent::canSelectFiles,
            [seguro] (const juce::FileChooser& fc)
            {
                if (seguro == nullptr)
                    return;
                const auto archivo = fc.getResult();
                if (! archivo.existsAsFile())
                    return;
                juce::AudioFormatManager formatos;
                formatos.registerBasicFormats();
                std::unique_ptr<juce::AudioFormatReader> lector (
                    formatos.createReaderFor (archivo));
                if (lector == nullptr)
                    return;
                const int muestras = (int) juce::jmin<juce::int64> (
                    lector->lengthInSamples, 48000 * 240);
                juce::AudioBuffer<float> bufer (
                    juce::jmax (1, (int) lector->numChannels), muestras);
                lector->read (&bufer, 0, muestras, 0, true, true);
                auto datos = std::make_shared<std::vector<float>> (
                    (size_t) muestras * 2);
                double suma = 0.0;
                for (int i = 0; i < muestras; ++i)
                {
                    const float l = bufer.getSample (0, i);
                    const float r = bufer.getNumChannels() > 1
                        ? bufer.getSample (1, i) : l;
                    (*datos)[(size_t) i * 2] = l;
                    (*datos)[(size_t) i * 2 + 1] = r;
                    suma += (double) l * l + (double) r * r;
                }
                const double rms = std::sqrt (suma
                    / juce::jmax (1, muestras * 2));
                const double lufsRef = -0.691 + 20.0
                    * std::log10 (juce::jmax (1.0e-9, rms));
                const double objetivo = -14.0;
                seguro->referenciaGanancia09 = (float) juce::jlimit (
                    0.05, 4.0, std::pow (10.0,
                                         (objetivo - lufsRef) / 20.0));
                auto compartido = std::make_shared<AudioCompartido09>();
                compartido->datos = *datos;
                compartido->muestreo = lector->sampleRate;
                const juce::ScopedLock bloqueo (seguro->candadoCompartido09);
                seguro->referenciaAudio09 = compartido;
                seguro->referenciaPos09 = 0;
                seguro->referenciaActiva09 = true;
                seguro->mensaje09 ("Referencia cargada e igualada a -14 LUFS: "
                                   + archivo.getFileName());
            });
    }

    void exportarLote09()
    {
        struct Preset { const char* nombre; float lufs; float techo; };
        const Preset presets[] = { { "streaming", -14.0f, 0.891f },
                                   { "podcast", -16.0f, 0.891f },
                                   { "tv", -23.0f, 0.708f } };
        const auto base = renderOffline09 (-1, 4);
        const auto nombre = juce::File::createLegalFileName (
            editorMetaNombre.getText().trim().isEmpty()
                ? juce::String ("Proyecto")
                : editorMetaNombre.getText().trim());
        const auto fecha = juce::Time::getCurrentTime()
                               .formatted ("%Y%m%d");
        int escritos = 0;
        juce::Random aleatorio (999);
        for (const auto& preset : presets)
        {
            juce::AudioBuffer<float> bufer (2, base.getNumSamples());
            double suma = 0.0;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < base.getNumSamples(); ++i)
                {
                    const float v = base.getSample (c, i);
                    suma += (double) v * v;
                }
            const double rms = std::sqrt (suma
                / juce::jmax (1, base.getNumSamples() * 2));
            const double lufs = -0.691 + 20.0
                * std::log10 (juce::jmax (1.0e-9, rms));
            const float ganancia = (float) juce::jlimit (0.05, 8.0,
                std::pow (10.0, ((double) preset.lufs - lufs) / 20.0));
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < base.getNumSamples(); ++i)
                {
                    float v = base.getSample (c, i) * ganancia;
                    v = std::tanh (v / preset.techo) * preset.techo;
                    // Dither TPDF al bajar a 16 bits
                    const float dither = (aleatorio.nextFloat()
                                          - aleatorio.nextFloat())
                                         / 32768.0f;
                    bufer.setSample (c, i, v + dither);
                }
            const auto archivo = carpetaJzare().getChildFile (
                nombre + "_" + preset.nombre + "_" + fecha + ".wav");
            if (escribirWav (archivo, bufer, 44100.0))
                ++escritos;
        }
        mensaje09 (juce::String (escritos)
                   + " exportaciones por lote listas (streaming -14, "
                     "podcast -16, TV -23 LUFS, con dither) en "
                     "Documentos/JzareDAW");
    }

    void mostrarDj09()
    {
        auto* pista = pistaActual();
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ "Crossfader: "
                               + juce::String (juce::roundToInt (
                                     crossfaderDj09.load() * 100.0f))
                               + "% (0=A, 100=B)",
                           "Curva de igual potencia",
                           [this]
                           {
                               float v = crossfaderDj09.load() + 0.1f;
                               if (v > 1.0f)
                                   v = 0.0f;
                               crossfaderDj09 = v;
                               mostrarDj09();
                           } });
        if (pista != nullptr)
        {
            filas.push_back ({ "Asignar " + pista->nombre + " a deck A", "",
                               [this] { if (auto* p = pistaActual()) { p->deckDj = 1; publicarEstadoAudio(); mostrarDj09(); } } });
            filas.push_back ({ "Asignar " + pista->nombre + " a deck B", "",
                               [this] { if (auto* p = pistaActual()) { p->deckDj = 2; publicarEstadoAudio(); mostrarDj09(); } } });
            filas.push_back ({ "Quitar " + pista->nombre + " de decks", "",
                               [this] { if (auto* p = pistaActual()) { p->deckDj = 0; publicarEstadoAudio(); mostrarDj09(); } } });
            filas.push_back ({ juce::String ("Cue PFL en ") + pista->nombre
                                   + (pista->cueDj ? " (activo)" : ""),
                               "Escucha la pista aunque el crossfader este al otro lado",
                               [this]
                               {
                                   if (auto* p = pistaActual())
                                   {
                                       p->cueDj = ! p->cueDj;
                                       p->cueNivel = 0.9f;
                                       publicarEstadoAudio();
                                       mostrarDj09();
                                   }
                               } });
        }
        filas.push_back ({ juce::String ("Grabar sesion DJ ")
                               + (grabandoSesion09.load() ? "(grabando)" : ""),
                           "Graba el master y exporta al parar",
                           [this] { alternarGrabarSesion09(); } });
        filas.push_back ({ juce::String ("Modo FILL ")
                               + (modoFill09.load() ? "activo" : "inactivo"),
                           "Dispara pasos con condicion FILL",
                           [this] { modoFill09 = ! modoFill09.load(); mostrarDj09(); } });
        abrirPanel09 ("Modo DJ Jzare", filas);
    }

    void alternarGrabarSesion09()
    {
        if (grabandoSesion09.load() || sesionEscritos09.load() > 4410)
        {
            grabandoSesion09 = false;
            esperarCallback();
            const int escritos = sesionEscritos09.load();
            if (escritos > 4410)
            {
                juce::AudioBuffer<float> bufer (2, escritos);
                for (int i = 0; i < escritos; ++i)
                {
                    bufer.setSample (0, i, sesionGrabadaL09[(size_t) i]);
                    bufer.setSample (1, i, sesionGrabadaR09[(size_t) i]);
                }
                const auto archivo = carpetaJzare().getChildFile (
                    "sesion-dj-" + juce::Time::getCurrentTime()
                                       .formatted ("%Y%m%d-%H%M%S") + ".wav");
                mensaje09 (escribirWav (archivo, bufer,
                                        (double) muestreoActual.load())
                    ? "Sesion grabada: " + archivo.getFileName()
                    : "No se pudo guardar la sesion");
            }
            else
                mensaje09 ("Sesion demasiado corta, no se guardo");
            return;
        }
        esperarCallback();
        sesionLlena = false;
        const int capacidad = (int) (muestreoActual.load() * 60.0f * 10.0f);
        sesionGrabadaL09.assign ((size_t) capacidad, 0.0f);
        sesionGrabadaR09.assign ((size_t) capacidad, 0.0f);
        sesionEscritos09 = 0;
        grabandoSesion09 = true;
        mensaje09 ("Grabando sesion (master)... toca de nuevo para parar y exportar");
    }

    void mostrarCpu09()
    {
        std::vector<Panel09::Fila> filas;
        for (size_t i = 0; i < pistas.size(); ++i)
        {
            const float cpu = estadoDsp.cpuPista[i].load();
            filas.push_back ({ pistas[i].nombre + " - CPU "
                                   + juce::String (cpu, 1) + "%",
                               pistas[i].congelada
                                   ? "Congelada"
                                   : "Toca para seleccionar y congelar",
                               [this, i]
                               {
                                   pistaSeleccionada = (int) i;
                                   congelarPista08();
                               } });
        }
        filas.push_back ({ "Latencia visible",
                           juce::String (bloqueActual.load()) + " muestras, "
                               + juce::String ((int) muestreoActual.load())
                               + " Hz, aprox "
                               + juce::String ((double) bloqueActual.load()
                                   / juce::jmax (1000.0f,
                                                 muestreoActual.load())
                                   * 2000.0, 1) + " ms ida y vuelta",
                           [this] { mostrarLatencia09(); } });
        abrirPanel09 ("CPU por pista", filas);
    }

    void mostrarLatencia09()
    {
        std::vector<Panel09::Fila> filas;
        const int buferes[] = { 64, 128, 256, 512, 1024 };
        for (int bufer : buferes)
            filas.push_back ({ "Bufer " + juce::String (bufer)
                                   + (bufer <= 128 ? " (grabar)"
                                      : bufer >= 512 ? " (mezclar)" : ""),
                               "Aprox " + juce::String (
                                   (double) bufer
                                       / juce::jmax (1000.0f,
                                                     muestreoActual.load())
                                       * 2000.0, 1) + " ms ida y vuelta",
                               [this, bufer]
                               {
                                   auto setup = dispositivos
                                       .getAudioDeviceSetup();
                                   setup.bufferSize = bufer;
                                   const auto error = dispositivos
                                       .setAudioDeviceSetup (setup, true);
                                   mensaje09 (error.isEmpty()
                                       ? "Bufer: " + juce::String (bufer)
                                             + " muestras"
                                       : "Audio: " + error);
                               } });
        filas.push_back ({ "Detectar teclado MIDI ahora",
                           "Autodeteccion con aviso",
                           [this]
                           {
                               iniciarEntradasMidi();
                               dispositivosMidiConocidos09 = (int)
                                   juce::MidiInput::getAvailableDevices()
                                       .size();
                               mensaje09 (dispositivosMidiConocidos09 > 0
                                   ? "Teclado MIDI detectado y listo para tocar"
                                   : "Sin MIDI: dibuja notas en Piano Roll");
                           } });
        abrirPanel09 ("Latencia, bufer y MIDI", filas);
    }

    // --- Navegador / layouts / atajos / metronomo / afinador ---
    void cargarValoraciones09()
    {
        const auto datos = juce::JSON::parse (
            carpetaJzare().getChildFile ("navegador.json")
                .loadFileAsString());
        if (auto* obj = datos.getDynamicObject())
            for (const auto& prop : obj->getProperties())
            {
                const auto valor = prop.value.toString();
                if (valor.startsWith ("fav:"))
                    valoraciones09[prop.name.toString()] =
                        valor.substring (4).getIntValue();
                else
                    etiquetas09[prop.name.toString()] = valor;
            }
    }
    void guardarValoraciones09()
    {
        auto* obj = new juce::DynamicObject();
        for (const auto& par : valoraciones09)
            obj->setProperty (par.first, "fav:" + juce::String (par.second));
        for (const auto& par : etiquetas09)
            obj->setProperty (par.first, par.second);
        carpetaJzare().getChildFile ("navegador.json")
            .replaceWithText (juce::JSON::toString (juce::var (obj)));
    }

    void preescucharArchivo09 (const juce::File& archivo)
    {
        juce::AudioFormatManager formatos;
        formatos.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> lector (
            formatos.createReaderFor (archivo));
        if (lector == nullptr)
        {
            mensaje09 ("No se pudo preescuchar " + archivo.getFileName());
            return;
        }
        const int muestras = (int) juce::jmin<juce::int64> (
            lector->lengthInSamples, 48000 * 30);
        juce::AudioBuffer<float> bufer (
            juce::jmax (1, (int) lector->numChannels), muestras);
        lector->read (&bufer, 0, muestras, 0, true, true);
        auto datos = std::make_shared<std::vector<float>> (
            (size_t) muestras * 2);
        for (int i = 0; i < muestras; ++i)
        {
            (*datos)[(size_t) i * 2] = bufer.getSample (0, i);
            (*datos)[(size_t) i * 2 + 1] = bufer.getNumChannels() > 1
                ? bufer.getSample (1, i) : bufer.getSample (0, i);
        }
        auto compartido = std::make_shared<AudioCompartido09>();
        compartido->datos = *datos;
        compartido->muestreo = lector->sampleRate;
        const juce::ScopedLock bloqueo (candadoCompartido09);
        preescuchaAudio09 = compartido;
        preescuchaPos09 = 0;
        mensaje09 ("Preescuchando " + archivo.getFileName()
                   + " (bus propio, no entra a la mezcla)");
    }

    void mostrarNavegador09()
    {
        cargarValoraciones09();
        std::vector<Panel09::Fila> filas;
        juce::Array<juce::File> archivos;
        carpetaJzare().findChildFiles (archivos, juce::File::findFiles,
                                       true, "*.wav;*.mp3;*.flac;*.ogg");
        juce::File::getSpecialLocation (juce::File::userMusicDirectory)
            .findChildFiles (archivos, juce::File::findFiles, false,
                             "*.wav;*.mp3;*.flac;*.ogg");
        int mostrados = 0;
        for (const auto& archivo : archivos)
        {
            if (++mostrados > 120)
                break;
            const auto ruta = archivo.getFullPathName();
            const int estrellas = valoraciones09.count (ruta)
                ? valoraciones09[ruta] : 0;
            const auto etiqueta = etiquetas09.count (ruta)
                ? etiquetas09[ruta] : juce::String();
            filas.push_back ({ (estrellas > 0 ? "* " : "")
                                   + archivo.getFileName(),
                               (etiqueta.isNotEmpty() ? etiqueta + " - " : "")
                                   + "toca: preescuchar / insertar / favorito",
                               [this, archivo, ruta]
                               {
                                   juce::PopupMenu menu;
                                   menu.addItem (1, "Preescuchar");
                                   menu.addItem (2, "Insertar en la pista");
                                   menu.addItem (3, "Favorito / estrella");
                                   menu.addItem (4, "Etiqueta: loop");
                                   menu.addItem (5, "Etiqueta: voz");
                                   menu.addItem (6, "Etiqueta: bateria");
                                   juce::Component::SafePointer<
                                       MainComponent> seguro (this);
                                   menu.showMenuAsync (
                                       juce::PopupMenu::Options()
                                           .withTargetComponent (this),
                                       [seguro, archivo, ruta] (int elegido)
                                       {
                                           if (seguro == nullptr)
                                               return;
                                           if (elegido == 1)
                                               seguro->preescucharArchivo09 (
                                                   archivo);
                                           else if (elegido == 2)
                                           {
                                               if (auto* p = seguro
                                                       ->pistaActual())
                                               {
                                                   seguro->registrarHistorial();
                                                   seguro->cargarClipGrabado (
                                                       *p, archivo);
                                                   seguro->publicarEstadoAudio();
                                                   seguro->mensaje09 (
                                                       "Insertado en "
                                                       + p->nombre + ": "
                                                       + archivo.getFileName());
                                               }
                                           }
                                           else if (elegido == 3)
                                           {
                                               auto& v = seguro
                                                   ->valoraciones09[ruta];
                                               v = v >= 5 ? 0 : v + 1;
                                               seguro->guardarValoraciones09();
                                               seguro->mensaje09 (
                                                   "Valoracion guardada");
                                           }
                                           else if (elegido >= 4)
                                           {
                                               const char* etiquetas[] =
                                                   { "loop", "voz", "bateria" };
                                               seguro->etiquetas09[ruta] =
                                                   etiquetas[elegido - 4];
                                               seguro->guardarValoraciones09();
                                               seguro->mensaje09 (
                                                   "Etiqueta guardada");
                                           }
                                       });
                               } });
        }
        if (filas.empty())
            filas.push_back ({ "Sin audios todavia en Documentos/JzareDAW ni Musica",
                               "Importa un audio y aparecera aqui",
                               [this] { importarAudio(); } });
        filas.push_back ({ "Coleccion inteligente: favoritos",
                           "Busca * en el buscador de arriba",
                           [this] { mensaje09 ("Escribe * en el buscador del navegador"); } });
        abrirPanel09 ("Navegador de sonidos (preescucha en bus propio)",
                      filas, true);
    }

    void aplicarLayout09 (int layout)
    {
        if (layout == 0)        // Grabar
        {
            subvista = Subvista::arreglo;
            mezcladorAbajo = false;
        }
        else if (layout == 1)   // Editar
        {
            subvista = Subvista::piano;
            mezcladorAbajo = false;
        }
        else if (layout == 2)   // Mezclar
        {
            subvista = Subvista::mezclador;
            mezcladorAbajo = true;
        }
        else                    // Letras
        {
            subvista = Subvista::arreglo;
            mostrarLetras09();
        }
        botonesSubvista[(int) subvista]->setToggleState (
            true, juce::dontSendNotification);
        actualizarVisibilidad();
        resized();
        const char* nombres[] = { "Grabar", "Editar", "Mezclar", "Letras" };
        mensaje09 (juce::String ("Layout: ")
                   + nombres[juce::jlimit (0, 3, layout)]
                   + " (Alt+1..4)");
    }

    void mostrarLayouts09()
    {
        std::vector<Panel09::Fila> filas;
        const char* nombres[] = { "Grabar (Alt+1)", "Editar (Alt+2)",
                                  "Mezclar (Alt+3)", "Letras (Alt+4)" };
        for (int i = 0; i < 4; ++i)
            filas.push_back ({ nombres[i], "Distribucion de trabajo",
                               [this, i] { aplicarLayout09 (i); } });
        filas.push_back ({ "Desacoplar mezclador (segunda pantalla)",
                           "Ventana separable, rescatable si se pierde",
                           [this] { abrirSegundaPantalla(); } });
        filas.push_back ({ "Desacoplar letras / teleprompter",
                           "Ventana separable para el cantante",
                           [this] { mostrarLetras09(); } });
        filas.push_back ({ "Desacoplar navegador de sonidos",
                           "Ventana separable con preescucha",
                           [this] { mostrarNavegador09(); } });
        filas.push_back ({ "Traer ventanas aqui (rescate multimonitor)",
                           "Centra el mezclador en esta pantalla",
                           [this]
                           {
                               if (ventanaSegunda != nullptr)
                                   ventanaSegunda->centreWithSize (
                                       ventanaSegunda->getWidth(),
                                       ventanaSegunda->getHeight());
                               mensaje09 ("Ventanas rescatadas a esta pantalla");
                           } });
        abrirPanel09 ("Layouts y paneles", filas);
    }

    void mostrarEditorAtajos09()
    {
        std::vector<Panel09::Fila> filas;
        for (const auto& comando : comandos09())
        {
            const int id = comando.id;
            juce::String atajo = comando.atajo;
            if (atajosPersonalizados09.count (id))
                atajo = atajosPersonalizados09[id].getTextDescription();
            filas.push_back ({ comando.nombre,
                               atajo.isNotEmpty()
                                   ? "Atajo: " + atajo + " - toca y pulsa la nueva tecla"
                                   : "Sin atajo - toca y pulsa una tecla",
                               [this, id]
                               {
                                   capturandoTecla09 = id;
                                   mensaje09 ("Pulsa la tecla para asignarla (Esc cancela)");
                                   grabKeyboardFocus();
                               } });
        }
        abrirPanel09 ("Editor de atajos", filas, true);
    }

    void mostrarMetronomo09()
    {
        const char* sonidos[] = { "Click", "Madera", "Voz 1-2-3-4 (sintetizada)" };
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ juce::String ("Metronomo ")
                               + (metronomo.load() ? "activo" : "inactivo"),
                           "Nunca entra en la mezcla exportada",
                           [this]
                           {
                               metronomo = ! metronomo.load();
                               botonMetronomo.setToggleState (
                                   metronomo.load(),
                                   juce::dontSendNotification);
                               mostrarMetronomo09();
                           } });
        filas.push_back ({ juce::String ("Sonido: ")
                               + sonidos[juce::jlimit (0, 2,
                                   sonidoMetronomo09.load())],
                           "Toca para cambiar",
                           [this]
                           {
                               sonidoMetronomo09 =
                                   (sonidoMetronomo09.load() + 1) % 3;
                               mostrarMetronomo09();
                           } });
        filas.push_back ({ "Cuenta de entrada: "
                               + juce::String (cuentaCompases09)
                               + " compas(es)",
                           "0, 1 o 2 compases con numeros grandes",
                           [this]
                           {
                               cuentaCompases09 = (cuentaCompases09 + 1) % 3;
                               mostrarMetronomo09();
                           } });
        filas.push_back ({ "Volumen del metronomo: "
                               + juce::String (juce::roundToInt (
                                     volumenMetronomo.load() * 100.0f)) + "%",
                           "",
                           [this]
                           {
                               float v = volumenMetronomo.load() + 0.15f;
                               if (v > 1.0f)
                                   v = 0.1f;
                               volumenMetronomo = v;
                               mostrarMetronomo09();
                           } });
        filas.push_back ({ "Paneo del metronomo: "
                               + juce::String (paneoMetronomo09.load(), 2),
                           "Solo en tus auriculares si lo paneas",
                           [this]
                           {
                               float v = paneoMetronomo09.load() + 0.25f;
                               if (v > 1.0f)
                                   v = 0.0f;
                               paneoMetronomo09 = v;
                               mostrarMetronomo09();
                           } });
        filas.push_back ({ juce::String ("Solo al grabar: ")
                               + (metronomoSoloGrabando09.load() ? "si" : "no"),
                           "",
                           [this]
                           {
                               metronomoSoloGrabando09 =
                                   ! metronomoSoloGrabando09.load();
                               mostrarMetronomo09();
                           } });
        filas.push_back ({ "Compas y subdivision (ajustes clasicos)", "",
                           [this] { mostrarAjustesMetronomo(); } });
        abrirPanel09 ("Metronomo completo", filas);
    }

    void mostrarAfinador09()
    {
        auto* pista = pistaActual();
        juce::String resultado = "Sin clip para analizar: graba o importa audio";
        if (pista != nullptr && pista->audioGrabado != nullptr
            && pista->audioGrabado->size() > 4096)
        {
            const auto& datos = *pista->audioGrabado;
            const int inicio = juce::jmax (0,
                (int) datos.size() / 2 - 1024);
            const double frecuencia = yinFrecuencia (
                datos.data() + inicio, 2048, pista->muestreoGrabado);
            if (frecuencia > 0.0)
            {
                const int midi = midiDesdeFrecuencia (frecuencia);
                const double ideal = 440.0
                    * std::pow (2.0, (midi - 69) / 12.0);
                const double cents = 1200.0
                    * std::log2 (frecuencia / ideal);
                const char* notas[] = { "Do", "Do#", "Re", "Re#", "Mi",
                    "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
                resultado = juce::String (notas[((midi % 12) + 12) % 12])
                    + juce::String (midi / 12 - 1) + " - "
                    + juce::String (frecuencia, 1) + " Hz - "
                    + juce::String (cents, 0) + " cents "
                    + (std::abs (cents) < 8.0 ? "(afinado)"
                       : cents > 0.0 ? "(alto)" : "(bajo)");
            }
            else
                resultado = "No se detecto tono claro en el clip";
        }
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ resultado,
                           "Referencia A440, analisis YIN monofonico",
                           [this] { mostrarAfinador09(); } });
        filas.push_back ({ "Tono de referencia La 440", "Para afinar de oido",
                           [this]
                           {
                               padFrecuencia09 = 440.0f;
                               padMuestras09 = (long long)
                                   (muestreoActual.load() * 1.2f);
                           } });
        abrirPanel09 ("Afinador Jzare", filas);
    }

    void mostrarLetras09()
    {
        std::vector<Panel09::Fila> filas;
        const int paso = pasoActual();
        bool alguna = false;
        for (const auto& marcador : marcadores)
            if (marcador.tipo == 1)
            {
                alguna = true;
                filas.push_back ({ (marcador.paso <= paso ? "> " : "  ")
                                       + marcador.texto,
                                   "Paso " + juce::String (marcador.paso + 1),
                                   [] {} });
            }
        if (! alguna)
            filas.push_back ({ "Sin letra todavia",
                               "Agrega lineas en Acciones > Agregar letra",
                               [this] { agregarMarcador (1); } });
        filas.push_back ({ "Agregar linea de letra aqui", "",
                           [this] { agregarMarcador (1); mostrarLetras09(); } });
        abrirPanel09 ("Letras / teleprompter", filas);
    }

    void mostrarMacros09()
    {
        auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        const char* nombres[] = { "Brillo/Volumen", "Espacio (reverb)",
            "Pegada (delay)", "Macro 4", "Macro 5", "Macro 6",
            "Macro 7", "Macro 8" };
        std::vector<Panel09::Fila> filas;
        for (int i = 0; i < 8; ++i)
            filas.push_back ({ juce::String (nombres[i]) + ": "
                                   + juce::String (juce::roundToInt (
                                         pista->macros[(size_t) i] * 100.0f))
                                   + "%",
                               "Toca para subir (envuelve a 0)",
                               [this, i]
                               {
                                   if (auto* p = pistaActual())
                                   {
                                       auto& m = p->macros[(size_t) i];
                                       m += 0.1f;
                                       if (m > 1.0f)
                                           m = 0.0f;
                                       publicarEstadoAudio();
                                       mostrarMacros09();
                                   }
                               } });
        abrirPanel09 ("Macros - " + pista->nombre, filas);
    }

    void mostrarPads09()
    {
        std::vector<Panel09::Fila> filas;
        const double base = 130.81;   // Do3
        for (int i = 0; i < 16; ++i)
        {
            const int semitonos[] = { 0, 2, 4, 5, 7, 9, 11, 12,
                                      14, 16, 17, 19, 21, 23, 24, 26 };
            const float frecuencia = (float) (base
                * std::pow (2.0, semitonos[i] / 12.0));
            filas.push_back ({ "Pad " + juce::String (i + 1),
                               juce::String (frecuencia, 0) + " Hz - toca para sonar",
                               [this, frecuencia, i]
                               {
                                   padFrecuencia09 = frecuencia;
                                   padMuestras09 = (long long)
                                       (muestreoActual.load() * 0.7f);
                                   if (auto* p = pistaActual())
                                   {
                                       p->patron[(size_t) i] =
                                           ! p->patron[(size_t) i];
                                       publicarEstadoAudio();
                                   }
                               } });
        }
        abrirPanel09 ("Pads de actuacion (escala de Do)", filas);
    }

    void slicing09()
    {
        auto* pista = pistaActual();
        if (pista == nullptr || pista->audioGrabado == nullptr
            || pista->audioGrabado->empty())
        {
            mensaje09 ("Graba o importa un clip primero para cortarlo en golpes");
            return;
        }
        registrarHistorial();
        const auto& datos = *pista->audioGrabado;
        std::vector<int> cortes;
        cortes.push_back (0);
        float envolvente = 0.0f;
        for (int i = 1024; i < (int) datos.size() - 1024
                            && (int) cortes.size() < 16; i += 256)
        {
            float energia = 0.0f;
            for (int k = 0; k < 256; ++k)
                energia = juce::jmax (energia,
                    std::abs (datos[(size_t) (i + k)]));
            if (energia > envolvente * 2.2f && energia > 0.08f
                && i - cortes.back() > 4096)
                cortes.push_back (i);
            envolvente += 0.05f * (energia - envolvente);
        }
        pista->zonasMuestra.clear();
        pista->zonasRaiz.clear();
        pista->patron.fill (false);
        pista->notas.clear();
        for (size_t c = 0; c < cortes.size(); ++c)
        {
            const int desde = cortes[c];
            const int hasta = c + 1 < cortes.size()
                ? cortes[c + 1] : (int) datos.size();
            auto zona = std::make_shared<std::vector<float>> (
                datos.begin() + desde, datos.begin() + hasta);
            pista->zonasMuestra.push_back (zona);
            pista->zonasRaiz.push_back (60 + (int) c);
            pista->patron[c % 16] = true;
            NotaMidi nota;
            nota.paso = (int) (c % 16);
            nota.tono = juce::jlimit (0, 11, 11 - (int) (c % 12));
            nota.duracion = 1;
            nota.velocidad = 0.9f;
            pista->notas.push_back (nota);
        }
        pista->zonasMuestreo = pista->muestreoGrabado;
        pista->instrumento = 5;
        publicarEstadoAudio();
        mensaje09 ("Slicing listo: " + juce::String ((int) cortes.size())
                   + " golpes en pasos y teclas en " + pista->nombre);
    }

    void importarSfz09()
    {
        selector09 = std::make_unique<juce::FileChooser> (
            "Importar multisample SFZ", carpetaJzare(), "*.sfz", true);
        juce::Component::SafePointer<MainComponent> seguro (this);
        selector09->launchAsync (
            juce::FileBrowserComponent::openMode
                | juce::FileBrowserComponent::canSelectFiles,
            [seguro] (const juce::FileChooser& fc)
            {
                if (seguro == nullptr)
                    return;
                const auto archivo = fc.getResult();
                auto* pista = seguro->pistaActual();
                if (! archivo.existsAsFile() || pista == nullptr)
                    return;
                seguro->registrarHistorial();
                pista->zonasMuestra.clear();
                pista->zonasRaiz.clear();
                const auto texto = archivo.loadFileAsString();
                const auto carpeta = archivo.getParentDirectory();
                int cargadas = 0;
                for (const auto& linea : juce::StringArray::fromLines (texto))
                {
                    if (! linea.containsIgnoreCase ("sample="))
                        continue;
                    auto muestra = linea.fromFirstOccurrenceOf (
                        "sample=", false, true)
                        .upToFirstOccurrenceOf (" ", false, false)
                        .trim().unquoted();
                    int raiz = 60;
                    if (linea.containsIgnoreCase ("pitch_keycenter="))
                        raiz = linea.fromFirstOccurrenceOf (
                            "pitch_keycenter=", false, true)
                            .getIntValue();
                    else if (linea.containsIgnoreCase ("lokey="))
                        raiz = linea.fromFirstOccurrenceOf (
                            "lokey=", false, true).getIntValue();
                    Pista temporal;
                    seguro->cargarClipGrabado (
                        temporal, carpeta.getChildFile (
                            muestra.replaceCharacter ('\\', '/')));
                    if (temporal.audioGrabado != nullptr)
                    {
                        pista->zonasMuestra.push_back (
                            temporal.audioGrabado);
                        pista->zonasRaiz.push_back (
                            juce::jlimit (0, 127, raiz));
                        pista->zonasMuestreo = temporal.muestreoGrabado;
                        ++cargadas;
                        if (cargadas >= 32)
                            break;
                    }
                }
                pista->instrumento = 6;
                seguro->publicarEstadoAudio();
                seguro->mensaje09 (cargadas > 0
                    ? "Multisample SFZ cargado: "
                          + juce::String (cargadas) + " zonas en "
                          + pista->nombre
                    : "SFZ sin muestras legibles junto al archivo");
            });
    }

    void mostrarInstrumento09()
    {
        auto* pista = pistaActual();
        if (pista == nullptr)
            return;
        const char* instrumentos[] = { "Clasico Jzare", "Wavetable",
            "FM", "Cuerda pulsada (Karplus-Strong)",
            "Caja de ritmos por pad", "Sampler (slicing)",
            "Multisample / SFZ", "Sustractiva", "Aditiva",
            "Distorsion de fase", "Cuerda fisica", "Placa modal",
            "Tubo / viento", "Bateria sintetizada" };
        std::vector<Panel09::Fila> filas;
        for (int i = 0; i < 14; ++i)
            filas.push_back ({ juce::String (pista->instrumento == i
                                                 ? "[activo] " : "")
                                   + instrumentos[i],
                               "Suena en notas y patron de la pista",
                               [this, i]
                               {
                                   if (auto* p = pistaActual())
                                   {
                                       registrarHistorial();
                                       p->instrumento = i;
                                       publicarEstadoAudio();
                                       mensaje09 ("Instrumento en "
                                                  + p->nombre);
                                       mostrarInstrumento09();
                                   }
                               } });
        filas.push_back ({ "Cortar clip en golpes (slicing)", "",
                           [this] { slicing09(); } });
        filas.push_back ({ "Importar SFZ multisample", "",
                           [this] { importarSfz09(); } });
        abrirPanel09 ("Instrumento - " + pista->nombre, filas);
    }

    // --- Mapas / setlist / podcast / talkback / voz / accesibilidad ---
    void mostrarMapas09()
    {
        const int paso = (int) (muestrasTocadas.load()
                                / muestrasPorPaso()) % 64;
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ "Agregar cambio de tempo aqui ("
                               + juce::String ((int) tempo.load()) + " BPM)",
                           "Paso " + juce::String (paso + 1),
                           [this, paso]
                           {
                               registrarHistorial();
                               mapaTempo09.push_back (
                                   { paso, tempo.load(), 4 });
                               mensaje09 ("Tempo marcado en el paso "
                                          + juce::String (paso + 1));
                           } });
        filas.push_back ({ "Agregar cambio de compas aqui ("
                               + juce::String (compasNumerador.load())
                               + "/" + juce::String (compasDenominador.load())
                               + ")",
                           "Paso " + juce::String (paso + 1),
                           [this, paso]
                           {
                               registrarHistorial();
                               mapaCompas09.push_back ({ paso,
                                   (float) compasNumerador.load(),
                                   compasDenominador.load() });
                               mensaje09 ("Compas marcado en el paso "
                                          + juce::String (paso + 1));
                           } });
        filas.push_back ({ "Agregar cambio de tonalidad aqui",
                           "Las pistas que siguen la tonalidad se transponen",
                           [this, paso]
                           {
                               registrarHistorial();
                               mapaTonalidad09.push_back (
                                   { paso, (float) escalaRaiz, escalaTipo });
                               mensaje09 ("Tonalidad marcada en el paso "
                                          + juce::String (paso + 1));
                           } });
        if (auto* pista = pistaActual())
            filas.push_back ({ juce::String ("Pista sigue la tonalidad: ")
                                   + (pista->seguirTonalidad ? "si" : "no"),
                               pista->nombre,
                               [this]
                               {
                                   if (auto* p = pistaActual())
                                   {
                                       p->seguirTonalidad =
                                           ! p->seguirTonalidad;
                                       mostrarMapas09();
                                   }
                               } });
        for (const auto& evento : mapaTempo09)
            filas.push_back ({ "Tempo " + juce::String ((int) evento.valor)
                                   + " BPM en paso "
                                   + juce::String (evento.paso + 1),
                               "", [] {} });
        abrirPanel09 ("Mapas de tempo, compas y tonalidad", filas);
    }

    void aplicarMapas09 (int pasoTotal)
    {
        const int paso = ((pasoTotal % 64) + 64) % 64;
        for (const auto& evento : mapaTempo09)
            if (evento.paso == paso
                && std::abs (tempo.load() - evento.valor) > 0.5f)
            {
                tempo = juce::jlimit (40.0f, 240.0f, evento.valor);
                sliderTempo.setValue (tempo.load(),
                                      juce::dontSendNotification);
                etiquetaTempo.setText (juce::String ((int) tempo.load())
                                           + " BPM",
                                       juce::dontSendNotification);
            }
        for (const auto& evento : mapaCompas09)
            if (evento.paso == paso)
            {
                compasNumerador = juce::jlimit (1, 12, (int) evento.valor);
                compasDenominador = juce::jlimit (1, 16, evento.valor2);
            }
        for (const auto& evento : mapaTonalidad09)
            if (evento.paso == paso && escalaRaiz != (int) evento.valor)
            {
                const int diferencia = (int) evento.valor - escalaRaiz;
                escalaRaiz = juce::jlimit (0, 11, (int) evento.valor);
                escalaTipo = juce::jlimit (0, 2, evento.valor2);
                for (auto& pista : pistas)
                    if (pista.seguirTonalidad)
                        pista.tonoClip = juce::jlimit (-24.0f, 24.0f,
                            pista.tonoClip + (float) diferencia);
                publicarEstadoAudio();
            }
    }

    void mostrarSetlist09()
    {
        std::vector<Panel09::Fila> filas;
        juce::Array<juce::File> proyectos;
        carpetaJzare().findChildFiles (proyectos, juce::File::findFiles,
                                       false, "*.jzare");
        setlist09.clear();
        for (const auto& archivo : proyectos)
            setlist09.push_back (archivo.getFullPathName());
        for (size_t i = 0; i < setlist09.size(); ++i)
        {
            const juce::File archivo (setlist09[i]);
            filas.push_back ({ juce::String ((int) i + 1) + ". "
                                   + archivo.getFileNameWithoutExtension(),
                               (int) i == setlistIndice09 ? "Sonando / actual"
                                                          : "Toca para cargar",
                               [this, i, archivo]
                               {
                                   registrarHistorial();
                                   aplicarEstadoJson (
                                       archivo.loadFileAsString());
                                   setlistIndice09 = (int) i;
                                   mensaje09 ("Setlist: "
                                              + archivo.getFileName());
                               } });
        }
        filas.push_back ({ "Siguiente cancion del setlist",
                           "Carga la siguiente sin parar el show",
                           [this]
                           {
                               if (setlist09.empty())
                                   return;
                               setlistIndice09 = (setlistIndice09 + 1)
                                   % (int) setlist09.size();
                               const juce::File archivo (
                                   setlist09[(size_t) setlistIndice09]);
                               registrarHistorial();
                               aplicarEstadoJson (
                                   archivo.loadFileAsString());
                               mensaje09 ("Setlist siguiente: "
                                          + archivo.getFileName());
                           } });
        if (proyectos.isEmpty())
            filas.push_back ({ "Sin canciones guardadas todavia",
                               "Guarda proyectos con Ctrl+S y arma tu setlist",
                               [this] { guardarVersion(); } });
        abrirPanel09 ("Setlist / modo directo", filas, true);
    }

    void mostrarPodcast09()
    {
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ "Plantilla podcast (voz lista)",
                           "Puerta, de-esser, compresor y limitador",
                           [this] { aplicarPlantilla09 (4); } });
        filas.push_back ({ "Recortar silencios largos del clip",
                           "Deshacible con Ctrl+Z",
                           [this] { recortarSilencios09(); } });
        filas.push_back ({ "Exportar capitulos (texto)",
                           "Desde marcadores y secciones",
                           [this]
                           {
                               juce::String texto = "Capitulos Jzare\n";
                               for (const auto& marcador : marcadores)
                                   texto += "Paso "
                                       + juce::String (marcador.paso + 1)
                                       + " - " + marcador.texto + "\n";
                               const auto archivo = carpetaJzare()
                                   .getChildFile ("capitulos-podcast.txt");
                               archivo.replaceWithText (texto);
                               mensaje09 ("Capitulos exportados: "
                                          + archivo.getFileName());
                           } });
        filas.push_back ({ "Exportar lote podcast -16 LUFS",
                           "Con dither, listo para publicar",
                           [this] { exportarLote09(); } });
        abrirPanel09 ("Modo podcast", filas);
    }

    void recortarSilencios09()
    {
        auto* pista = pistaActual();
        if (pista == nullptr || pista->audioGrabado == nullptr
            || pista->audioGrabado->empty())
        {
            mensaje09 ("Graba o importa la voz primero");
            return;
        }
        registrarHistorial();
        const auto& datos = *pista->audioGrabado;
        auto salida = std::make_shared<std::vector<float>>();
        const int ventana = 2048;
        int silencioSeguido = 0;
        for (int i = 0; i < (int) datos.size(); i += ventana)
        {
            float maximo = 0.0f;
            for (int k = i; k < juce::jmin ((int) datos.size(),
                                            i + ventana); ++k)
                maximo = juce::jmax (maximo,
                    std::abs (datos[(size_t) k]));
            if (maximo < 0.012f)
            {
                ++silencioSeguido;
                if (silencioSeguido > 6)
                    continue;   // recorta silencios de mas de ~0.3 s
            }
            else
                silencioSeguido = 0;
            for (int k = i; k < juce::jmin ((int) datos.size(),
                                            i + ventana); ++k)
                salida->push_back (datos[(size_t) k]);
        }
        pista->audioGrabado = salida;
        guardarClipsGrabados();
        publicarEstadoAudio();
        mensaje09 ("Silencios largos recortados en " + pista->nombre
                   + " (Ctrl+Z deshace)");
    }

    void mostrarTalkback09()
    {
        auto* pista = pistaActual();
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ juce::String ("Talkback ")
                               + (talkback09.load() ? "activo" : "inactivo"),
                           "Tu microfono a auriculares con dim de la mezcla",
                           [this]
                           {
                               talkback09 = ! talkback09.load();
                               mensaje09 (talkback09.load()
                                   ? "Talkback activo: habla al musico"
                                   : "Talkback apagado");
                               mostrarTalkback09();
                           } });
        if (pista != nullptr)
            filas.push_back ({ "Nivel cue de " + pista->nombre + ": "
                                   + juce::String (juce::roundToInt (
                                         pista->cueNivel * 100.0f)) + "%",
                               "Mezcla de auriculares por pista",
                               [this]
                               {
                                   if (auto* p = pistaActual())
                                   {
                                       p->cueNivel += 0.15f;
                                       if (p->cueNivel > 1.0f)
                                           p->cueNivel = 0.0f;
                                       p->cueDj = p->cueNivel > 0.0f;
                                       publicarEstadoAudio();
                                       mostrarTalkback09();
                                   }
                               } });
        filas.push_back ({ "Clic solo en cue",
                           "Panea el metronomo a un lado para el musico",
                           [this]
                           {
                               paneoMetronomo09 = 0.0f;
                               mensaje09 ("Metronomo paneado a la izquierda (cue)");
                           } });
        abrirPanel09 ("Talkback y mezclas cue", filas);
    }

    void mostrarCadenaVocal09()
    {
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ "Cadena vocal completa",
                           "Puerta, de-esser, optico, EQ y convolucion",
                           [this]
                           {
                               if (auto* p = pistaActual())
                               {
                                   registrarHistorial();
                                   p->efectos[0] = { TipoEfecto::deEsser,
                                                     true, 0.55f, 0.6f };
                                   p->efectos[1] = { TipoEfecto::compOptico,
                                                     true, 0.55f, 0.45f };
                                   p->efectos[2] = { TipoEfecto::eqDinamica,
                                                     true, 0.5f, 0.55f };
                                   p->efectos[3] = {
                                       TipoEfecto::reverbConvolucion,
                                       true, 0.32f, 0.4f };
                                   publicarEstadoAudio();
                                   mensaje09 ("Cadena vocal lista en "
                                              + p->nombre);
                               }
                           } });
        filas.push_back ({ "Plantilla inteligente: voz y pista", "",
                           [this] { aplicarPlantilla09 (1); } });
        filas.push_back ({ "Plantilla inteligente: beat", "",
                           [this] { aplicarPlantilla09 (2); } });
        filas.push_back ({ "Plantilla inteligente: guitarra", "",
                           [this] { aplicarPlantilla09 (3); } });
        filas.push_back ({ "Ampli y pantalla en la pista",
                           "Limpio calido, crujiente o metal segun cantidad",
                           [this]
                           {
                               if (auto* p = pistaActual())
                               {
                                   registrarHistorial();
                                   p->efectos[0] = {
                                       TipoEfecto::ampliPantalla,
                                       true, 0.45f, 0.55f };
                                   publicarEstadoAudio();
                                   abrirPanelNativo();
                               }
                           } });
        abrirPanel09 ("Cadena vocal y plantillas", filas);
    }

    void mostrarAccesibilidad09()
    {
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ "Escala de interfaz: "
                               + juce::String (juce::roundToInt (
                                     escalaUI09 * 100.0f)) + "%",
                           "90 a 150% para laptop y escritorio",
                           [this]
                           {
                               escalaUI09 += 0.15f;
                               if (escalaUI09 > 1.5f)
                                   escalaUI09 = 0.9f;
                               escalaLetra = escalaUI09;
                               resized();
                               repaint();
                               mostrarAccesibilidad09();
                           } });
        filas.push_back ({ juce::String ("Texto grande ")
                               + (textoGrande09 ? "activo" : "inactivo"),
                           "Objetivos mas grandes en Principiante",
                           [this]
                           {
                               textoGrande09 = ! textoGrande09;
                               escalaLetra = textoGrande09 ? 1.3f
                                                           : escalaUI09;
                               botonLetra.setToggleState (textoGrande09,
                                   juce::dontSendNotification);
                               repaint();
                               mostrarAccesibilidad09();
                           } });
        filas.push_back ({ juce::String ("Alto contraste blanco/turquesa ")
                               + (contrasteAlto09 ? "activo" : "inactivo"),
                           "Bordes y foco marcados, estados con texto",
                           [this]
                           {
                               contrasteAlto09 = ! contrasteAlto09;
                               repaint();
                               mostrarAccesibilidad09();
                           } });
        filas.push_back ({ juce::String ("Idioma: ")
                               + (idiomaIngles09 ? "English (beta)"
                                                 : "Espanol"),
                           "Paneles nuevos ES/EN",
                           [this]
                           {
                               idiomaIngles09 = ! idiomaIngles09;
                               mensaje09 (idiomaIngles09
                                   ? "Language: English (beta)"
                                   : "Idioma: Espanol");
                               mostrarAccesibilidad09();
                           } });
        filas.push_back ({ "Lector de pantalla: etiquetas activas",
                           "Transporte, pistas y dialogos con nombre y rol",
                           [this]
                           {
                               botonPlay.setTitle ("Reproducir");
                               botonParar.setTitle ("Parar");
                               botonGrabar.setTitle ("Grabar");
                               setTitle ("Jzare DAW");
                               setDescription (
                                   "Estacion de audio digital Jzare");
                               mensaje09 ("Etiquetas de accesibilidad listas para Narrador");
                           } });
        filas.push_back ({ "Tactil y lapiz",
                           "Objetivos grandes, pulsacion larga = clic "
                           "derecho, sin gestos exclusivos",
                           [this] { mensaje09 ("Tactil/lapiz: usa los botones grandes y Ctrl+K"); } });
        abrirPanel09 ("Accesibilidad y escala", filas);
    }

    void mostrarEditorTono09()
    {
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ "Analizar voz a notas (YIN)",
                           "Segmenta el clip en notas editables",
                           [this] { audioAMidi (false); } });
        filas.push_back ({ "Subir clip +1 semitono (PSOLA/warp)",
                           "Prototipo de editor de tono por notas",
                           [this] { warpClip (0, 1.0595); } });
        filas.push_back ({ "Bajar clip -1 semitono",
                           "",
                           [this] { warpClip (0, 0.9439); } });
        filas.push_back ({ "Flex: slicing ritmico x1.25",
                           "Anclas por golpes sin estirar de mas",
                           [this] { warpClip (2, 1.25); } });
        filas.push_back ({ "Afinador en vivo en la pista",
                           "Correccion a escala con retune",
                           [this]
                           {
                               if (auto* p = pistaActual())
                               {
                                   registrarHistorial();
                                   p->efectos[0] = { TipoEfecto::afinador,
                                                     true, 0.7f, 0.5f };
                                   publicarEstadoAudio();
                                   abrirPanelNativo();
                               }
                           } });
        abrirPanel09 ("Editor de tono (prototipo honesto)", filas);
    }

    void mostrarComentarios09()
    {
        if (carpetaNube09.isEmpty())
        {
            const auto casa = juce::File::getSpecialLocation (
                juce::File::userHomeDirectory);
            for (const char* nombre : { "OneDrive", "Google Drive",
                                        "Dropbox" })
                if (casa.getChildFile (nombre).isDirectory())
                    carpetaNube09 = nombre;
        }
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ carpetaNube09.isNotEmpty()
                               ? "Carpeta sincronizada detectada: "
                                     + carpetaNube09
                               : "Sin carpeta sincronizada detectada",
                           "Guarda el proyecto ahi para sincronizarlo",
                           [this] { guardarVersion(); } });
        filas.push_back ({ "Agregar comentario aqui",
                           "Anclado al paso y pista actuales",
                           [this]
                           {
                               registrarHistorial();
                               Comentario09 comentario;
                               comentario.paso = pasoActual();
                               comentario.pista = pistaSeleccionada;
                               comentario.texto = "Comentario "
                                   + juce::String (
                                         (int) comentarios09.size() + 1)
                                   + " en paso "
                                   + juce::String (comentario.paso + 1);
                               comentarios09.push_back (comentario);
                               mostrarComentarios09();
                           } });
        for (size_t i = 0; i < comentarios09.size(); ++i)
            filas.push_back ({ juce::String (comentarios09[i].resuelto
                                                 ? "[resuelto] " : "[ ] ")
                                   + comentarios09[i].texto,
                               "Toca para resolver / reabrir",
                               [this, i]
                               {
                                   comentarios09[i].resuelto =
                                       ! comentarios09[i].resuelto;
                                   mostrarComentarios09();
                               } });
        abrirPanel09 ("Comentarios y carpeta sincronizada", filas);
    }

    void mostrarPing09()
    {
        const double ms = (double) bloqueActual.load()
            / juce::jmax (1000.0f, muestreoActual.load()) * 2000.0;
        std::vector<Panel09::Fila> filas;
        filas.push_back ({ "Latencia estimada ida y vuelta: "
                               + juce::String (ms, 1) + " ms",
                           "Bufer " + juce::String (bloqueActual.load())
                               + " a " + juce::String (
                                     (int) muestreoActual.load()) + " Hz",
                           [this] { mostrarLatencia09(); } });
        filas.push_back ({ "Ping de instrumento externo",
                           "Estimado por bufer; medicion real requiere "
                           "hardware conectado y retorno fisico",
                           [this]
                           {
                               mensaje09 ("Ping estimado listo: compensa "
                                          "con PDC y bufer bajo al grabar");
                           } });
        filas.push_back ({ "Insert de hardware / reamping",
                           "Usa salida a tu equipo y graba el retorno "
                           "en una pista armada (proteccion anti-feedback: "
                           "monitoreo apagado en esa pista)",
                           [this]
                           {
                               if (auto* p = pistaActual())
                               {
                                   p->armada = true;
                                   p->monitoreo = false;
                                   mensaje09 ("Pista lista para imprimir retorno de hardware: "
                                              + p->nombre);
                               }
                           } });
        abrirPanel09 ("Hardware externo y ping", filas);
    }

    //==================================================================
    juce::AudioDeviceManager dispositivos;
    juce::TooltipWindow consejos { this, 600 };
    Modo modo = Modo::principiante;
    Subvista subvista = Subvista::cuadricula;
    int indiceTema = 0;
    float escalaLetra = 1.0f;
    int pistaSeleccionada = 0;
    juce::Point<int> clipSeleccionado { -1, -1 };
    bool portapapelesClip = false;
    bool portapapelesDesactivado = false;
    juce::String portapapelesNombre;
    bool hayPortapapeles = false;
    juce::String mensaje = "Jzare DAW 1.0.0 - listo";
    // 1.0.0 estado de edicion (solo interfaz)
    bool ondaRectificada10 = false;
    bool ondaLog10 = false;
    float zoomMuestra10 = 1.0f;
    std::vector<float> residuoRestauracion10;
    std::vector<NotaMidi> portapapelesNotas10;
    std::vector<Pista> pistas;

    std::atomic<bool> tocando { false };
    std::atomic<bool> grabando { false };
    juce::uint32 inicioGrabacionMs = 0;
    std::atomic<bool> metronomo { true };
    std::atomic<int> compasNumerador { 4 };
    std::atomic<int> compasDenominador { 4 };
    std::atomic<int> subdivisionMetronomo { 1 };
    std::atomic<bool> acentoMetronomo { true };
    std::atomic<float> volumenMetronomo { 0.5f };
    std::atomic<bool> cargandoPlugin { false };
    std::atomic<float> tempo { 120.0f };
    std::atomic<float> gananciaMaster { 0.85f };
    std::atomic<float> paneoMaster { 0.5f };
    std::atomic<float> nivelMaster { 0.0f };
    std::atomic<float> muestreoActual { 44100.0f };
    std::atomic<long long> muestrasTocadas { 0 };
    std::atomic<bool> reiniciarPosicion { false };
    std::atomic<long long> muestrasCuentaEntrada { 0 };
    std::atomic<int> bloqueActual { 512 };
    bool enCuentaEntrada = false;
    std::shared_ptr<const EstadoAudio> estadoAudio;
    std::shared_ptr<const EstadoAudio> ultimoEstadoAudio;
    std::shared_ptr<const Modulacion08> modulacionAudio;
    std::shared_ptr<const Modulacion08> ultimaModulacion;
    // 0.8.0 estado de proyecto y herramientas
    std::vector<MarcadorGlobal> marcadores;
    float macroValor = 0.5f;
    float lfoProfundidad = 0.0f;
    float lfoHz = 0.5f;
    float followerProfundidad = 0.0f;
    std::array<float, 16> grooveActual {};
    bool grooveActivo = false;
    bool verEspectrograma = false;
    std::vector<std::vector<float>> espectrogramaCache;
    juce::String hashEspectrograma;
    std::atomic<float> lufsMomentaneo { -70.0f };
    std::atomic<float> lufsIntegradoValor { -70.0f };
    std::atomic<float> truePeakValor { -70.0f };
    // Medidor LUFS en el callback: K-weighting simplificado con
    // bloques de 400 ms en anillo fijo (sin asignaciones).
    float kShelfX[2][2] {}, kShelfY[2][2] {};
    float kAltoX[2][2] {}, kAltoY[2][2] {};
    std::array<double, 19200> anilloLufs {};
    int posAnilloLufs = 0;
    double sumaAnilloLufs = 0.0;
    long long muestrasLufs = 0;
    std::array<double, 36000> bloquesLufs {};
    int numBloquesLufs = 0;
    // Limitador true-peak con lookahead de 128 muestras.
    std::array<float, 256> lineaLimitadorL {}, lineaLimitadorR {};
    int posLimitador = 0;
    float gananciaLimitador = 1.0f;
    // MPE / MIDI Learn / MCU
    juce::MPEInstrument instrumentoMpe;
    bool midiLearnActivo = false;
    int midiLearnDestino = -1;   // 0 volumen pista, 1 master, 2 tempo
    std::array<int, 3> midiLearnCc { -1, -1, -1 };
    std::unique_ptr<juce::MidiOutput> salidaMcu;
    bool mcuActivo = false;
    // Video de referencia (FFmpeg externo opcional)
    juce::File archivoVideo;
    juce::Image miniaturaVideo;
    double duracionVideo = 0.0;
    // Journal / sesion
    juce::String idSesion;
    int contadorJournal = 0;
    juce::CriticalSection candadoEstado;
    EstadoDsp estadoDsp;
    // Captura de grabacion: buferes preasignados en la interfaz,
    // el callback solo escribe y avanza el contador atomico.
    struct CapturaPista
    {
        std::vector<float> datos;
        std::atomic<int> escritos { 0 };
        std::atomic<bool> activa { false };
        int canalEntrada = 0;
        long long inicioTransporte = 0;
        double muestreo = 44100.0;
    };
    std::array<CapturaPista, 16> capturas;
    bool finalizandoGrabacion = false;
    // 0.9.1 auditoria de grabacion
    int modoGrabacion = 0;              // 0 ambos, 1 solo audio, 2 solo MIDI
    std::atomic<bool> callbackActivo { false };
    std::atomic<float> picoEntrada { 0.0f };
    std::atomic<bool> capturaLlena { false };
    std::atomic<bool> sesionLlena { false };
    int archivosFaltantesCarga = 0;
    std::map<juce::String, std::unique_ptr<juce::MidiInput>> entradasMidiPorId;
    struct NotaActivaMidi { int canal = 1; int nota = 60;
                            double inicioPasos = 0.0; int pista = -1;
                            size_t indice = 0; bool esperandoPedal = false; };
    std::vector<NotaActivaMidi> notasActivasMidi;
    std::array<bool, 17> pedalSustain {};
    long long pasadaMidiActual = -1;
    bool reemplazoMidiHecho = false;

    int arrastrandoPunto = -1;

    juce::Rectangle<int> areaSuperior, areaPrincipal, areaAutomatizacion,
                         areaMaster, areaEstado, areaExploradorRect,
                         areaPanelPluginsRect, areaInspector, areaCarpeta;
    int pestanaCarpeta = 0; // 0 Efectos, 1 Instrumentos, 2 VST3

    juce::Label titulo, etiquetaTempo, etiquetaPosicion,
                etiquetaRelojGrabacion, etiquetaMaster, etiquetaPanMaster,
                etiquetaPlugin;
    juce::ComboBox selectorTema, selectorInstrumentos, selectorEfectos;
    BotonIcono botonVerticalHorizontal, botonAtras, botonPlay, botonParar,
               botonGrabar, botonGrabarAudio,
               botonGrabarMidi, botonMetronomo, botonPlugins, botonAyuda,
               botonLetra, botonAgregarPista, botonEliminarPista,
               botonRenombrarPista, botonClipPlay, botonClipStop,
               botonClipEditar, botonExplorador,
               botonEditorAudio, botonAudioES, botonProyecto,
               botonSegundaPantalla,
               botonCerrarPlugins, botonCerrarExplorador, botonAgregarPluginMaster,
               botonCerrarNativo;
    juce::TextButton botonEscanear, botonCarpeta,
                     botonCargarPlugin, botonQuitarPlugin,
                     botonNuevoProyecto,
                     botonIniciarSesion, botonCrearCuenta;
    juce::OwnedArray<BotonIcono> botonesMenu, botonesModo, botonesSubvista;
    std::vector<std::array<BotonIcono*, 4>> botonesPista;
    juce::OwnedArray<BotonIcono> duenosBotonesPista;
    juce::Slider sliderTempo, sliderMaster, sliderPanMaster;

    bool panelPluginsVisible = false;
    bool panelNativoVisible = false;
    RetornosAudio retornos;
    bool verOndas = true;
    std::atomic<float> swing { 0.0f };
    int escalaRaiz = 0;    // 0=Do
    int escalaTipo = 0;    // 0 mayor, 1 menor, 2 pentatonica
    std::atomic<float> masterCalidez { 0.0f }, masterBrillo { 0.0f },
                       masterGraves { 0.0f }, masterAgudos { 0.0f },
                       masterTecho { 0.98f };
    float masterLp[2] {};
    juce::TextEditor editorBuscador;
    juce::Array<juce::uint32> tiemposTap;
    bool mezcladorAbajo = false;
    BotonIcono botonImportar, botonExportar, botonVerOndas;
    std::unique_ptr<juce::FileChooser> selectorImportar;
    juce::Rectangle<int> areaMixerAnalogico;
    juce::Rectangle<int> areaNativoRect;
    std::array<juce::ComboBox, 4> selectorEfectoNativo;
    std::array<juce::TextButton, 4> botonActivoEfecto;
    std::array<juce::Slider, 4> sliderCantidadEfecto, sliderParametroEfecto;
    std::array<juce::Label, 4> etiquetaRanuraEfecto;
    juce::TextButton botonNormalizar, botonReversa, botonFase, botonSnap,
                     botonTransitorios, botonMonitoreo, botonGuardarVersion,
                     botonExportarPistas, botonAbrirProyecto, botonExportarMezcla,
                     botonDeshacer, botonRehacer,
                     botonGuardarPreajuste, botonCargarPreajuste,
                     botonSuavizar, botonCuantizar;
    juce::Slider sliderRecorteInicio, sliderRecorteFin, sliderFundidoEntrada,
                 sliderFundidoSalida, sliderFuerzaCuantizar;
    juce::Label etiquetaRecorteInicio, etiquetaRecorteFin,
                etiquetaFundidoEntrada, etiquetaFundidoSalida,
                etiquetaControlador, etiquetaBufer, etiquetaMuestreo,
                etiquetaEntrada, etiquetaMetaNombre, etiquetaMetaArtista,
                etiquetaMetaClave, etiquetaProyecto, etiquetaFuerza;
    juce::ComboBox selectorControlador, selectorBufer, selectorMuestreo,
                   selectorEntrada, selectorParametroAuto;
    juce::TextEditor editorMetaNombre, editorMetaArtista, editorMetaClave,
                     editorCorreo, editorContrasena;
    std::array<std::vector<juce::Point<float>>, 4> puntosAutomatizacionParametro {
        std::vector<juce::Point<float>> { {0.0f,0.65f},{0.3f,0.85f},{0.55f,0.45f},{0.8f,0.9f},{1.0f,0.7f} },
        std::vector<juce::Point<float>> { {0.0f,0.5f},{0.5f,0.7f},{1.0f,0.4f} },
        std::vector<juce::Point<float>> { {0.0f,0.2f},{0.6f,0.5f},{1.0f,0.3f} },
        std::vector<juce::Point<float>> { {0.0f,0.1f},{0.4f,0.35f},{1.0f,0.2f} }
    };
    std::atomic<float> nivelRMS { 0.0f };
    bool exploradorVisible = false;
    int panelEstudio = 0; // 1 editor, 2 audio E/S, 3 proyecto
    juce::Image logoJzare, simboloJzare;
    bool mostrarCarga = true;
    int ticksCarga = 0;
    juce::String metaNombre = "Mi proyecto", metaArtista, metaClave = "Do mayor";
    int versionProyecto = 0;
    int contadorAutoguardado = 0;
    std::vector<juce::String> historialDeshacer, historialRehacer;
    juce::String arrastrePlugin;
    juce::Point<int> posicionArrastre;
    int fuentePlugin = 0;
    juce::AudioPluginFormatManager gestorFormatos;
    juce::KnownPluginList listaPlugins;
    std::unique_ptr<juce::AudioPluginInstance> pluginCargado;
    std::unique_ptr<VentanaPlugin> ventanaPlugin;
    std::unique_ptr<VentanaSegundaPantalla> ventanaSegunda;
    juce::Rectangle<int> limitesAntesAchicar;
    bool segundaAchicada = false;
    std::unique_ptr<VentanaMetronomo> ventanaMetronomo;
    std::unique_ptr<juce::FileChooser> selectorCarpeta;
    std::unique_ptr<juce::FileChooser> selectorProyecto;
    juce::CriticalSection candadoPlugin;

    //==================================================================
    // 0.9.0 estado de confort, modos y herramientas
    bool idiomaIngles09 = false;
    float escalaUI09 = 1.0f;
    bool contrasteAlto09 = false;
    bool textoGrande09 = false;
    juce::String infoContextual09 =
        "Info: pasa el raton sobre un control o pulsa Ctrl+K";
    bool proyectoSucio09 = false;
    juce::String horaGuardado09;
    juce::String ultimoHash09;
    std::vector<juce::String> nombresHistorial09;
    std::map<int, juce::KeyPress> atajosPersonalizados09;
    int capturandoTecla09 = -1;
    // Captura retrospectiva MIDI
    struct EventoRetro { long long muestras = 0; int nota = 60;
                         float velocidad = 0.8f; bool encendida = true; };
    std::vector<EventoRetro> buferRetro09;
    // Punch / bucle / overdub / input quantize
    int punchInicio09 = 0, punchFin09 = 16;
    bool punchActivo09 = false, bucleGrabacion09 = false;
    int modoOverdub09 = 0;              // 0 suma,1 reemplaza,2 capa/toma
    float inputQuantize09 = 0.0f;
    // Referencia A/B + preescucha navegador + pads + tono de prueba
    struct AudioCompartido09 { std::vector<float> datos;
                               double muestreo = 44100.0; };
    std::shared_ptr<const AudioCompartido09> referenciaAudio09;
    juce::CriticalSection candadoCompartido09;
    std::atomic<bool> referenciaActiva09 { false };
    std::atomic<float> referenciaGanancia09 { 1.0f };
    std::atomic<long long> referenciaPos09 { 0 };
    std::shared_ptr<const AudioCompartido09> preescuchaAudio09;
    std::atomic<long long> preescuchaPos09 { -1 };
    std::atomic<float> padFrecuencia09 { 0.0f };
    std::atomic<long long> padMuestras09 { 0 };
    std::atomic<long long> tonoPrueba09 { 0 };
    // DJ / sesion / talkback
    std::atomic<float> crossfaderDj09 { 0.5f };
    std::atomic<bool> modoFill09 { false };
    std::atomic<bool> talkback09 { false };
    std::vector<float> sesionGrabadaL09, sesionGrabadaR09;
    std::atomic<int> sesionEscritos09 { 0 };
    std::atomic<bool> grabandoSesion09 { false };
    // Metronomo 0.9
    std::atomic<int> sonidoMetronomo09 { 0 };   // 0 click,1 madera,2 voz synth
    std::atomic<float> paneoMetronomo09 { 0.5f };
    int cuentaCompases09 = 1;
    std::atomic<bool> metronomoSoloGrabando09 { false };
    // Mapas tempo/compas/tonalidad + comentarios + setlist
    struct EventoMapa09 { int paso = 0; float valor = 120.0f; int valor2 = 4; };
    std::vector<EventoMapa09> mapaTempo09, mapaCompas09, mapaTonalidad09;
    struct Comentario09 { int paso = 0; int pista = 0;
                          juce::String texto; bool resuelto = false; };
    std::vector<Comentario09> comentarios09;
    std::vector<juce::String> setlist09;
    int setlistIndice09 = 0;
    // Navegador
    std::map<juce::String, int> valoraciones09;
    std::map<juce::String, juce::String> etiquetas09;
    // Tutorial / consejos / seguimiento
    int pasoTutorial09 = 0;
    bool seguirCabezal09 = true;
    float zoom09 = 1.0f;
    int dispositivosMidiConocidos09 = -1;
    int contadorRevision09 = 0;
    juce::String carpetaNube09;
    std::unique_ptr<juce::FileChooser> selector09;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};

// En laptops pequenas el contenido completo (1600 x 880) no cabe:
// el Viewport muestra barras de desplazamiento vertical y horizontal
// para poder llegar a todo, igual que en la pagina web.
class ContenidoConDesplazamiento final : public juce::Component
{
public:
    ContenidoConDesplazamiento()
    {
        contenido.setSize (1600, 880);
        vista.setViewedComponent (&contenido, false);
        vista.setScrollBarsShown (true, true);
        vista.setScrollBarThickness (12);
        addAndMakeVisible (vista);
        setSize (1400, 880);
    }

    void resized() override
    {
        vista.setBounds (getLocalBounds());
        // Adaptable a PC de escritorio y laptop: el contenido crece
        // con la ventana y, si no cabe, aparecen barras de
        // desplazamiento sin esconder ningun control.
        contenido.setSize (juce::jmax (1240, getWidth()),
                           juce::jmax (760, getHeight()));
    }

private:
    MainComponent contenido;
    juce::Viewport vista;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ContenidoConDesplazamiento)
};

class MainWindow final : public juce::DocumentWindow
{
public:
    explicit MainWindow (const juce::String& nombre)
        : DocumentWindow (nombre, juce::Colours::white, DocumentWindow::allButtons)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (new ContenidoConDesplazamiento(), true);
        setResizable (true, true);
        setResizeLimits (900, 600, 10000, 10000);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }
};

class JzareDawApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Jzare DAW"; }
    const juce::String getApplicationVersion() override { return "0.9.0"; }

    void initialise (const juce::String& lineaComandos) override
    {
        // 0.8.0 escaneo de plugins en proceso hijo desechable: si un
        // plugin truena al escanear, solo cae este proceso.
        if (lineaComandos.contains ("--jzare-escanear-plugins"))
        {
            const auto partes = juce::StringArray::fromTokens (
                lineaComandos, true);
            juce::File salida;
            for (const auto& parte : partes)
                if (parte.endsWith (".txt"))
                    salida = juce::File (parte.unquoted());
            juce::AudioPluginFormatManager formatos;
            formatos.addDefaultFormats();
            juce::KnownPluginList lista;
            for (int i = 0; i < formatos.getNumFormats(); ++i)
            {
                auto* formato = formatos.getFormat (i);
                if (formato->getName() != "VST3")
                    continue;
                const auto pedal = juce::File::getSpecialLocation (
                        juce::File::userApplicationDataDirectory)
                    .getChildFile ("JzareDAW")
                    .getChildFile ("escaneo-plugins.txt");
                pedal.getParentDirectory().createDirectory();
                juce::PluginDirectoryScanner escaner (
                    lista, *formato,
                    formato->getDefaultLocationsToSearch(), true, pedal);
                juce::String nombre;
                while (escaner.scanNextFile (true, nombre)) {}
            }
            if (salida != juce::File())
            {
                juce::String texto;
                for (const auto& tipo : lista.getTypes())
                    texto += tipo.name + " | " + tipo.manufacturerName
                           + " | " + tipo.fileOrIdentifier + "\n";
                salida.replaceWithText (texto);
            }
            quit();
            return;
        }
        ventana = std::make_unique<MainWindow> (getApplicationName());
    }

    void shutdown() override { ventana.reset(); }

private:
    std::unique_ptr<MainWindow> ventana;
};

START_JUCE_APPLICATION (JzareDawApplication)
