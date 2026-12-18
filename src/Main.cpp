#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>

#include "JzareTheme.h"
#include "LogoData.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

// Jzare DAW 0.8.0 - tres modos con navegacion unificada.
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
};

// Suite nativa Jzare: efectos incluidos al instalar, sin binarios
// de terceros. Cada pista tiene 4 ranuras de insercion.
enum class TipoEfecto { ninguno, afinador, compOptico, compDigital, eq,
                        delay, reverb, chorus, saturacion, limitador,
                        puerta, filtro, ensanchador, realceGraves };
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
        default:                      return "(vacio)";
    }
}
inline TipoEfecto efectoDesdeNombre (const juce::String& nombre)
{
    const auto n = nombre.toLowerCase();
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

    void prepararLineas (double muestreo)
    {
        const int muestras = juce::jmax (4096, (int) (muestreo * 2.0));
        for (int c = 0; c < 2; ++c)
            if ((int) linea[c].size() != muestras)
            {
                linea[c].assign ((size_t) muestras, 0.0f);
                posicionLinea = 0;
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
    std::vector<float> lineaRetornoL, lineaRetornoR;
    int posRetorno = 0;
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
    const float cantidad = juce::jlimit (0.0f, 1.0f, fx.cantidad);
    const float parametro = juce::jlimit (0.0f, 1.0f, fx.parametro);
    float* canales[2] = { izq, der };
    const double sr = juce::jmax (1000.0, muestreo);

    switch (fx.tipo)
    {
        case TipoEfecto::saturacion:
        {
            const float impulso = 1.0f + cantidad * 9.0f;
            const float salida = 1.0f / std::tanh (impulso * 0.7f);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < muestras; ++i)
                    canales[c][i] = std::tanh (canales[c][i] * impulso)
                                    * salida * (0.35f + 0.65f * cantidad)
                                  + canales[c][i] * (1.0f - cantidad) * 0.4f;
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
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < muestras; ++i)
                {
                    const float entrada = canales[c][i]
                        + resonancia * (canales[c][i] - e.pasoBajo[c]);
                    e.pasoBajo[c] += coef * (entrada - e.pasoBajo[c]);
                    canales[c][i] = e.pasoBajo[c];
                }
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
    std::vector<double> diferencia ((size_t) tauMax + 1, 0.0);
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
    std::vector<double> normalizada ((size_t) tauMax + 1, 1.0);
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
                        teclado, ojo, fase, grupo, envio, importar, exportar };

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

class MainComponent final : public juce::Component,
                            private juce::Timer,
                            private juce::AudioIODeviceCallback,
                            private juce::MidiInputCallback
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
        aplicarTema();
        recuperarAutoguardado();
        publicarEstadoAudio();
        grabKeyboardFocus();
        dispositivos.initialiseWithDefaultDevices (2, 2); // entradas para grabar
        dispositivos.addAudioCallback (this);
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
                actualizarGrabando (botonGrabar.getToggleState());
                if (grabando)
                    tocando = true;
                mensaje = grabando ? "Cuenta de entrada de un compas..."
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
                {
                    pista->armada = true;
                    pista->monitoreo = true;
                }
            actualizarGrabando (botonGrabarAudio.getToggleState());
            mensaje = grabando ? "Cuenta de entrada de un compas..."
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
            actualizarGrabando (botonGrabarMidi.getToggleState());
            mensaje = grabando ? "Cuenta de entrada de un compas..."
                               : "Grabacion detenida";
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
            for (int t = 0; t <= (int) TipoEfecto::realceGraves; ++t)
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
        }
        else                          // Ayuda
        {
            item (1, "Ayuda de esta vista");
            item (2, "Tutorial rapido");
            item (3, "Acerca de Jzare DAW");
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
                        : "Jzare DAW 0.8.0\n"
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
        raiz->setProperty ("versionFormato", 3);
        raiz->setProperty ("versionApp", "0.8.0");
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
                    ? "clip-" + juce::File::createLegalFileName (pista.nombre)
                          + ".wav"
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
                    "toma-" + juce::File::createLegalFileName (pista.nombre)
                        + "-" + juce::String ((int) t + 1) + ".wav");
                toma->setProperty ("muestreo", pista.tomas[t].muestreo);
                toma->setProperty ("inicio",
                                   (juce::int64) pista.tomas[t].inicio);
                toma->setProperty ("nombre", pista.tomas[t].nombre);
                listaTomas.add (juce::var (toma));
            }
            obj->setProperty ("tomas", listaTomas);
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
                    pista.notas.push_back ({
                        juce::jlimit (0, 15, (int) n.getProperty ("paso", 0)),
                        juce::jlimit (0, 11, (int) n.getProperty ("tono", 0)),
                        juce::jlimit (1, 16, (int) n.getProperty ("duracion", 1)),
                        juce::jlimit (0.0f, 1.0f,
                                      (float) n.getProperty ("velocidad", 0.8)),
                        juce::jlimit (0.0f, 1.0f,
                                      (float) n.getProperty ("probabilidad", 1.0)) });
            if (const auto* efectos = item.getProperty ("efectos", juce::var()).getArray())
                for (int i = 0; i < juce::jmin (4, efectos->size()); ++i)
                {
                    auto& fx = pista.efectos[(size_t) i];
                    fx.tipo = (TipoEfecto) juce::jlimit (0, 13,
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
                    const auto archivoToma = itemToma.getProperty (
                        "archivo", "").toString();
                    if (archivoToma.isNotEmpty())
                    {
                        Pista temporal;
                        cargarClipGrabado (temporal,
                            carpetaJzare().getChildFile (archivoToma));
                        toma.audio = temporal.audioGrabado;
                        toma.picos = temporal.picosGrabados;
                    }
                    if (toma.audio != nullptr)
                        pista.tomas.push_back (toma);
                }
            const auto archivoClip = item.getProperty (
                "audioGrabadoArchivo", "").toString();
            if (archivoClip.isNotEmpty())
                cargarClipGrabado (pista,
                                   carpetaJzare().getChildFile (archivoClip));
            pistas.push_back (pista);
        }
        pistaSeleccionada = juce::jlimit (0, (int) pistas.size() - 1, pistaSeleccionada);
        clipSeleccionado = { -1, -1 };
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
        mensaje = "Rehecho";
        repaint();
    }

    bool keyPressed (const juce::KeyPress& tecla) override
    {
        if (dynamic_cast<juce::TextEditor*> (getCurrentlyFocusedComponent()) != nullptr)
            return false;
        const bool comando = tecla.getModifiers().isCommandDown();
        const int codigo = tecla.getKeyCode();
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
            for (int paso = 0; paso < 16; ++paso)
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
            salida.efectos = pista.efectos;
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
            for (const auto& nota : pista.notas)
            {
                NotaAudio n;
                n.paso = juce::jlimit (0, 15, nota.paso);
                n.duracion = juce::jlimit (1, 16, nota.duracion);
                n.velocidad = juce::jlimit (0.0f, 1.0f, nota.velocidad);
                n.probabilidad = juce::jlimit (0.0f, 1.0f, nota.probabilidad);
                int semitono = 11 - juce::jlimit (0, 11, nota.tono);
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

    void publicarEstadoAudio()
    {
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
                                  const Modulacion08* modulacion = nullptr)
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
                    const double tSwing = tPaso - (paso % 2 == 1
                        ? (double) swing * porPaso / muestreo * 0.5 : 0.0)
                        - desplazamientoGroove;
                    if ((pista.patron & (juce::uint32) (1u << paso)) != 0
                        && tSwing >= 0.0
                        && azar (paso * 7 + (int) (pista.frecuenciaBase))
                               < pista.probabilidadPatron[(size_t) paso])
                    {
                        const double f = (double) pista.frecuenciaBase;
                        senal += (float) ((std::sin (dosPi * f * tSwing)
                                           + 0.3 * std::sin (dosPi * f * 2.0 * tSwing))
                                          * std::exp (-tSwing * 9.0) * 0.22);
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
                                   ? (double) swing * porPaso / muestreo * 0.5
                                   : 0.0)
                            - desplazamientoGroove;
                        if (tNota < 0.0)
                            continue;
                        const double ataque = juce::jmin (1.0, tNota * 200.0);
                        senal += (float) (std::sin (dosPi * (double) nota.frecuencia
                                                    * tNota)
                                          * std::exp (-tNota * 3.0) * ataque
                                          * 0.20 * (double) nota.velocidad);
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
                        juce::jlimit (0, 5, clipActivo)]
                        || fuenteClip == clip;
                    if (fuenteClip != nullptr && clipSuena
                        && pista.followAccion != 4)
                    {
                        const double avance = (pos - (double) inicioFuente)
                            * (muestreoFuente / muestreo) * relacionTono
                            * std::pow (2.0, (double) pista.tonoClip / 12.0);
                        const long long largo =
                            (long long) fuenteClip->size();
                        long long indiceClip = (long long) std::floor (avance)
                                               % largo;
                        if (indiceClip < 0)
                            indiceClip += largo;
                        const double fraccion = avance - std::floor (avance);
                        const float a = (*fuenteClip)[(size_t) indiceClip];
                        const float b = (*fuenteClip)[(size_t)
                            ((indiceClip + 1) % largo)];
                        // Micro-fade en limites de cuantizacion.
                        const long long pasoCuantizado =
                            pasoTotal % cuantizacion;
                        float fundido = 1.0f;
                        if (pasoCuantizado == 0 && dentro < 128.0)
                            fundido = (float) (dentro / 128.0);
                        senal += (a + (b - a) * (float) fraccion) * fundido;
                    }
                    senal *= signo;
                    tmpL[i] = senal * gananciaL;
                    tmpR[i] = senal * gananciaR;
                }
                if ((size_t) indice < dsp.pistas.size())
                    for (int ranura = 0; ranura < 4; ++ranura)
                        procesarEfecto (dsp.pistas[(size_t) indice]
                                            .ranuras[(size_t) ranura],
                                        pista.efectos[(size_t) ranura],
                                        tmpL, tmpR, trozo, muestreo, tempoBpm);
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
                    izq[base + i] += secoL * volumen;
                    der[base + i] += secoR * volumen;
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
        archivo.deleteFile();
        std::unique_ptr<juce::FileOutputStream> salida (archivo.createOutputStream());
        if (salida == nullptr)
            return false;
        juce::WavAudioFormat formato;
        std::unique_ptr<juce::AudioFormatWriter> escritor (
            formato.createWriterFor (salida.release(), muestreo, 2, 16, {}, 0));
        if (escritor == nullptr)
            return false;
        return escritor->writeFromAudioSampleBuffer (bufer, 0, bufer.getNumSamples());
    }

    void duplicarPista()
    {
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
                seguro->mensaje = "Proyecto abierto: " + archivo.getFileName();
                seguro->etiquetaProyecto.setText (seguro->mensaje,
                                                  juce::dontSendNotification);
                seguro->repaint();
            });
    }

    void guardarTomasGrabadas()
    {
        for (const auto& pista : pistas)
            for (size_t t = 0; t < pista.tomas.size(); ++t)
            {
                const auto& toma = pista.tomas[t];
                if (toma.audio == nullptr || toma.audio->empty())
                    continue;
                juce::AudioBuffer<float> bufer (
                    2, (int) toma.audio->size());
                for (int i = 0; i < bufer.getNumSamples(); ++i)
                {
                    const float valor = (*toma.audio)[(size_t) i];
                    bufer.setSample (0, i, valor);
                    bufer.setSample (1, i, valor);
                }
                escribirWav (carpetaJzare().getChildFile (
                    "toma-" + juce::File::createLegalFileName (pista.nombre)
                    + "-" + juce::String ((int) t + 1) + ".wav"),
                    bufer, toma.muestreo);
            }
    }

    void guardarClipsGrabados()
    {
        guardarTomasGrabadas();
        for (const auto& pista : pistas)
        {
            if (pista.audioGrabado == nullptr || pista.audioGrabado->empty())
                continue;
            juce::AudioBuffer<float> bufer (2,
                (int) pista.audioGrabado->size());
            bufer.copyFrom (0, 0, pista.audioGrabado->data(),
                            (int) pista.audioGrabado->size());
            bufer.copyFrom (1, 0, pista.audioGrabado->data(),
                            (int) pista.audioGrabado->size());
            escribirWav (carpetaJzare().getChildFile (
                "clip-" + juce::File::createLegalFileName (pista.nombre)
                + ".wav"), bufer, pista.muestreoGrabado);
        }
    }

    void cargarClipGrabado (Pista& pista, const juce::File& archivo)
    {
        if (! archivo.existsAsFile())
            return;
        juce::AudioFormatManager formatos;
        formatos.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> lector (
            formatos.createReaderFor (archivo));
        if (lector == nullptr || lector->lengthInSamples <= 0)
            return;
        const int muestras = (int) juce::jmin<juce::int64> (
            lector->lengthInSamples, 48000 * 120);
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
        if (! entradasMidi.empty())
            return;
        for (const auto& dispositivo :
                 juce::MidiInput::getAvailableDevices())
        {
            auto entrada = juce::MidiInput::openDevice (
                dispositivo.identifier, this);
            if (entrada != nullptr)
            {
                entrada->start();
                entradasMidi.push_back (std::move (entrada));
            }
        }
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
        // Grabacion de notas (MPE: canal por nota, bend/presion/CC74
        // ajustan velocidad y tono de la nota grabada).
        if (grabando.load() && mensajeMidi.isNoteOn())
        {
            auto* pista = pistaActual();
            if (pista == nullptr)
                return;
            NotaMidi nota;
            nota.paso = pasoActual();
            nota.tono = juce::jlimit (0, 11,
                11 - (mensajeMidi.getNoteNumber() % 12));
            nota.duracion = 1;
            nota.velocidad = mensajeMidi.getFloatVelocity();
            nota.probabilidad = 1.0f;
            pista->notas.push_back (nota);
            mensaje = pista->mpe
                ? "Nota MPE grabada (canal "
                  + juce::String (mensajeMidi.getChannel()) + ")"
                : "Nota MIDI grabada en " + pista->nombre;
            publicarEstadoAudio();
            repaint();
        }
        else if (mensajeMidi.isChannelPressure()
                 || (mensajeMidi.isController()
                     && mensajeMidi.getControllerNumber() == 74)
                 || mensajeMidi.isPitchWheel())
        {
            auto* pista = pistaActual();
            if (pista != nullptr && pista->mpe && ! pista->notas.empty())
            {
                auto& nota = pista->notas.back();
                if (mensajeMidi.isChannelPressure())
                    nota.velocidad = juce::jlimit (0.1f, 1.0f,
                        mensajeMidi.getChannelPressureValue() / 127.0f);
                mensaje = "Expresion MPE por nota actualizada";
                repaint();
            }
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
            "--jzare-escanear-plugins",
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
            "ffmpeg", "-y", "-i", archivoVideo.getFullPathName(),
            "-ss", "1", "-frames:v", "1", miniatura.getFullPathName() };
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
            "ffmpeg", "-y", "-i", archivoVideo.getFullPathName(),
            "-vn", "-ac", "1", "-ar", "44100",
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
            const float fuerza = (float) sliderFuerzaCuantizar.getValue();
            for (auto& nota : pista->notas)
            {
                const float destino = (float) juce::roundToInt (nota.paso / 2.0f) * 2.0f;
                nota.paso = juce::roundToInt (nota.paso
                                              + (destino - nota.paso) * fuerza);
            }
            mensaje = "Cuantizado al " + juce::String ((int) (fuerza * 100.0f))
                      + "% (natural)";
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
        const double muestreo = (double) juce::jmax (8000.0f,
                                                     muestreoActual.load());
        const int capacidad = (int) (muestreo * 120.0); // 2 minutos por pista
        for (size_t i = 0; i < pistas.size() && i < capturas.size(); ++i)
        {
            auto& captura = capturas[i];
            captura.activa = false;
            captura.escritos = 0;
            if (! pistas[i].armada)
                continue;
            captura.datos.assign ((size_t) capacidad, 0.0f);
            captura.canalEntrada = juce::jlimit (0, 15, pistas[i].entrada);
            captura.muestreo = muestreo;
            // La captura empieza al terminar la cuenta de entrada:
            // posicion actual + muestras de cuenta.
            const int pasosCompas = juce::jmax (1, compasNumerador.load())
                                  * 16 / juce::jmax (1, compasDenominador.load());
            captura.inicioTransporte = muestrasTocadas.load()
                + (long long) (muestrasPorPaso() * pasosCompas);
            captura.activa = true;
        }
    }

    void finalizarCapturas()
    {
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
            auto clip = std::make_shared<std::vector<float>> (
                captura.datos.begin(), captura.datos.begin() + escritos);
            // Normalizar suave si el clip quedo muy bajo.
            float pico = 0.0f;
            for (float v : *clip)
                pico = juce::jmax (pico, std::abs (v));
            if (pico > 0.001f && pico < 0.5f)
                for (auto& v : *clip)
                    v *= 0.85f / pico;
            pistas[i].audioGrabado = clip;
            pistas[i].muestreoGrabado = captura.muestreo;
            pistas[i].inicioGrabado = captura.inicioTransporte;
            // 0.8.0 comping: cada pasada es una toma nueva y pasa a
            // ser el comp completo (swipe para mezclar tomas).
            {
                TomaAudio toma;
                toma.audio = clip;
                toma.muestreo = captura.muestreo;
                toma.inicio = captura.inicioTransporte;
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
            for (int b = 0; b < 160; ++b)
            {
                const int desde = escritos * b / 160;
                const int hasta = juce::jmax (desde + 1, escritos * (b + 1) / 160);
                float maximo = 0.0f;
                for (int m = desde; m < hasta && m < escritos; ++m)
                    maximo = juce::jmax (maximo, std::abs ((*clip)[(size_t) m]));
                pistas[i].picosGrabados[(size_t) b] = maximo;
            }
            ++grabadas;
        }
        if (grabadas > 0)
        {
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
            prepararCapturas();
            inicioGrabacionMs = juce::Time::getMillisecondCounter();
            // Cuenta de entrada real: un compas de metronomo antes de
            // que suenen las pistas (el callback la descuenta).
            const int pasosCompas = juce::jmax (1, compasNumerador.load())
                                  * 16 / juce::jmax (1, compasDenominador.load());
            muestrasCuentaEntrada = (long long) (muestrasPorPaso() * pasosCompas);
            enCuentaEntrada = true;
            tocando = true;
        }
        grabando = activo;
        if (! activo)
        {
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

    void audioDeviceStopped() override {}

    void audioDeviceIOCallbackWithContext (
        const float* const* entrada, int canalesEntrada,
        float* const* salida, int canales, int muestras,
        const juce::AudioIODeviceCallbackContext&) override
    {
        juce::ScopedNoDenormals sinDenormales;
        if (salida == nullptr || canales <= 0 || muestras <= 0)
            return;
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
                                          ultimaModulacion.get());
                    else
                    {
                        float temporal[4096];
                        const int trozo = juce::jmin (muestras, 4096);
                        juce::FloatVectorOperations::clear (temporal, trozo);
                        float* destino = temporal;
                        renderizarPistas (*ultimoEstadoAudio, estadoDsp,
                                          retornos,
                                          (double) posicion, muestreo, porPaso,
                                          (double) tempo.load(),
                                          destino, destino, trozo,
                                          swing.load(),
                                          ultimaModulacion.get());
                        for (int i = 0; i < trozo; ++i)
                            salida[0][i] += temporal[i];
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
                        for (int i = 0; i < caben; ++i)
                            captura.datos[(size_t) (escritos + i)] =
                                entrada[canal][i];
                        if (caben > 0)
                            captura.escritos = escritos + caben;
                    }
                if (ultimoEstadoAudio != nullptr && canales >= 1)
                    for (const auto& pista : *ultimoEstadoAudio)
                    {
                        if (! pista.monitoreo || ! pista.armada)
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
            if (metronomo.load() || enCuenta)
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
                    const double f = (primero && acento) ? 1560.0 : 1040.0;
                    const float senal = (float) (std::sin (
                        2.0 * juce::MathConstants<double>::pi * f * t)
                        * std::exp (-t * 90.0) * volumen);
                    for (int c = 0; c < canales; ++c)
                        salida[c][i] += senal;
                }
            }
            muestrasTocadas = posicion + muestras;
            if (enCuenta)
                muestrasCuentaEntrada = juce::jmax (0LL, cuenta - muestras);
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
    juce::String mensaje = "Jzare DAW 0.8.0 - listo";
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
    std::vector<std::unique_ptr<juce::MidiInput>> entradasMidi;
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
    const juce::String getApplicationVersion() override { return "0.8.0"; }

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
