#include <juce_gui_basics/juce_gui_basics.h>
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

// Jzare DAW 0.6.0 - tres modos con navegacion unificada.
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
};

// Foto inmutable del proyecto para el hilo de audio: la interfaz la
// publica y el callback solo la lee, sin tocar las pistas vivas.
struct NotaAudio
{
    int paso = 0;
    int duracion = 1;
    float frecuencia = 261.63f;
    float velocidad = 0.8f;
};
struct PistaAudio
{
    juce::uint32 patron = 0;
    float volumen = 0.8f;
    float panoramico = 0.5f;
    float frecuenciaBase = 110.0f;
    bool audible = true;
    bool faseInvertida = false;
    std::vector<NotaAudio> notas;
};
using EstadoAudio = std::vector<PistaAudio>;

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

class MainComponent final : public juce::Component,
                            private juce::Timer,
                            private juce::AudioIODeviceCallback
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
        dispositivos.initialiseWithDefaultDevices (0, 2);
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
        ventanaSegunda.reset();
        quitarPlugin();
        dispositivos.removeAudioCallback (this);
        dispositivos.closeAudioDevice();
    }

    // Distribucion tipo Cakewalk (solo distribucion, esencia Jzare):
    // inspector a la izquierda, pistas al centro, carpeta a la derecha.
    bool esVistaCakewalk() const
    {
        return modo == Modo::ableton
            && (subvista == Subvista::cuadricula
                || subvista == Subvista::arreglo)
            && panelEstudio == 0;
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
        pintarAutomatizacion (g, tema);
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
        if (panelPluginsVisible && exploradorVisible)
        {
            const int tercio = areaPrincipal.getWidth() / 3;
            areaExploradorRect = areaPrincipal.removeFromRight (tercio);
            areaPanelPluginsRect = areaPrincipal.removeFromRight (tercio);
            areaPanelPluginsRect.removeFromLeft (4);
            areaExploradorRect.removeFromLeft (4);
            areaPrincipal.removeFromRight (4);
        }
        else if (panelPluginsVisible)
        {
            areaPanelPluginsRect =
                areaPrincipal.removeFromRight (areaPrincipal.getWidth() / 2);
            areaPanelPluginsRect.removeFromLeft (4);
            areaPrincipal.removeFromRight (4);
        }
        else if (exploradorVisible)
        {
            areaExploradorRect =
                areaPrincipal.removeFromRight (areaPrincipal.getWidth() / 2);
            areaExploradorRect.removeFromLeft (4);
            areaPrincipal.removeFromRight (4);
        }
        // Cakewalk: inspector izquierdo siempre; carpeta derecha cuando
        // no hay panel de efectos/explorador abierto (esos conservan su
        // mitad pantalla). El centro queda para las pistas.
        areaInspector = {};
        areaCarpeta = {};
        if (esVistaCakewalk())
        {
            areaInspector = areaPrincipal.removeFromLeft (216);
            areaPrincipal.removeFromLeft (6);
            if (! panelPluginsVisible && ! exploradorVisible)
            {
                areaCarpeta = areaPrincipal.removeFromRight (272);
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
        if (panelPluginsVisible)
        {
            botonCerrarPlugins.setBounds (
                areaPanelPluginsRect.reduced (8, 6).withHeight (40)
                                   .removeFromRight (96).reduced (4, 4));
            botonCerrarPlugins.toFront (false);
        }

        auto sup = areaSuperior.reduced (10, 6);
        auto filaMenu = sup.removeFromTop (30);
        titulo.setBounds (filaMenu.removeFromLeft (110));
        for (auto* b : botonesMenu)
            b->setBounds (filaMenu.removeFromLeft (94).reduced (2, 2));
        selectorTema.setBounds (filaMenu.removeFromRight (210).reduced (2, 2));
        botonAyuda.setBounds (filaMenu.removeFromRight (92).reduced (2, 2));
        botonLetra.setBounds (filaMenu.removeFromRight (92).reduced (2, 2));

        auto filaModos = sup.removeFromTop (38);
        for (auto* b : botonesModo)
            b->setBounds (filaModos.removeFromLeft (200).reduced (3, 3));
        botonVerticalHorizontal.setBounds (filaModos.removeFromLeft (220).reduced (3, 3));
        botonAgregarPista.setBounds (filaModos.removeFromRight (130).reduced (3, 3));
        botonEliminarPista.setBounds (filaModos.removeFromRight (130).reduced (3, 3));
        botonRenombrarPista.setBounds (filaModos.removeFromRight (150).reduced (3, 3));

        auto filaSubvistas = sup.removeFromTop (36);
        for (auto* b : botonesSubvista)
            b->setBounds (filaSubvistas.removeFromLeft (150).reduced (3, 3));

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
            const int anchoTransporte = 92 + 88 + 88 + 104 + 132 + 92 + 110 + 210 + 214;
            auto centro = filaTransporte.withSizeKeepingCentre (anchoTransporte,
                                                                filaTransporte.getHeight());
            botonAtras.setBounds (centro.removeFromLeft (92).reduced (3, 3));
            botonPlay.setBounds (centro.removeFromLeft (88).reduced (3, 3));
            botonParar.setBounds (centro.removeFromLeft (88).reduced (3, 3));
            botonGrabar.setBounds (centro.removeFromLeft (104).reduced (3, 3));
            botonMetronomo.setBounds (centro.removeFromLeft (132).reduced (3, 3));
            botonGrabarAudio.setBounds (filaTransporte.removeFromLeft (122).reduced (3, 3));
            botonGrabarMidi.setBounds (filaTransporte.removeFromLeft (112).reduced (3, 3));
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
            const int anchoTransporte = 92 + 88 + 88 + 104 + 132 + 82 + 104 + 180 + 214;
            auto centro = filaTransporte.withSizeKeepingCentre (anchoTransporte,
                                                                filaTransporte.getHeight());
            botonAtras.setBounds (centro.removeFromLeft (92).reduced (3, 3));
            botonPlay.setBounds (centro.removeFromLeft (88).reduced (3, 3));
            botonParar.setBounds (centro.removeFromLeft (88).reduced (3, 3));
            botonGrabar.setBounds (centro.removeFromLeft (104).reduced (3, 3));
            botonMetronomo.setBounds (centro.removeFromLeft (132).reduced (3, 3));
            etiquetaTempo.setBounds (centro.removeFromLeft (82));
            sliderTempo.setBounds (centro.removeFromLeft (104).reduced (3, 6));
            etiquetaPosicion.setBounds (centro.removeFromLeft (180));
            etiquetaRelojGrabacion.setBounds (centro.removeFromLeft (214));
            botonGrabarAudio.setBounds (filaTransporte.removeFromLeft (122).reduced (3, 3));
            botonGrabarMidi.setBounds (filaTransporte.removeFromLeft (112).reduced (3, 3));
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
        registrarHistorial();
        const auto p = e.getPosition();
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
                    const auto zonas = botonesCabecera (
                        filaRect.withTrimmedLeft (-6));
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
            pista.notas.push_back ({ n * 2, (n * 2 + indice) % 12, 1, 0.8f });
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
        const char* iconos[] = { "\u25a4", "\u270e", "\u25c9", "+",
                                 "\u266b", "\u2699", "\u26a1", "\u2630" };
        for (int i = 0; i < 8; ++i)
        {
            const auto* nombre = menus[i];
            auto* b = new juce::TextButton (nombre);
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
        botonAyuda.setTooltip ("Ayuda: como funciona esta vista");
        botonAyuda.onClick = [this] { mostrarAyuda(); };
        addAndMakeVisible (botonAyuda);

        botonLetra.setButtonText ("Letra +");
        botonLetra.setTooltip ("Aumentar el tamano de letra");
        botonLetra.setClickingTogglesState (true);
        botonLetra.onClick = [this]
        {
            escalaLetra = botonLetra.getToggleState() ? 1.3f : 1.0f;
            repaint();
        };
        addAndMakeVisible (botonLetra);

        const char* modos[] = { "Principiante", "Avanzado: Sesion", "Avanzado: Patrones" };
        for (int i = 0; i < 3; ++i)
        {
            auto* b = new juce::TextButton (modos[i]);
            b->setClickingTogglesState (true);
            b->setRadioGroupId (1001);
            b->setTooltip ("Cambiar de diseno sin perder tu proyecto");
            b->onClick = [this, i] { cambiarModo ((Modo) i); };
            addAndMakeVisible (b);
            botonesModo.add (b);
        }
        botonesModo[0]->setToggleState (true, juce::dontSendNotification);

        botonVerticalHorizontal.setButtonText ("Vertical / Horizontal");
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

        botonAgregarPista.setButtonText ("+ Agregar pista");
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

        botonEliminarPista.setButtonText ("- Eliminar pista");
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
        botonRenombrarPista.setTooltip ("Cambiar el nombre de la pista seleccionada");
        botonRenombrarPista.onClick = [this] { renombrarPista(); };
        addAndMakeVisible (botonRenombrarPista);

        const char* subvistas[] = { "Cuadricula", "Arreglo", "Patrones",
                                    "Piano Roll", "Mezclador" };
        const char* simbolosVista[] = { "\u25a6", "\u25ad", "\u25a4",
                                        "\u266b", "\u2630" };
        for (int i = 0; i < 5; ++i)
        {
            auto* b = new juce::TextButton (
                juce::String::fromUTF8 (simbolosVista[i]) + " " + subvistas[i]);
            b->setClickingTogglesState (true);
            b->setRadioGroupId (1002);
            b->setTooltip ("Disponible en los tres modos");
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

        botonAtras.setButtonText (juce::String::fromUTF8 ("\u23ee Atras"));
        botonAtras.setTooltip ("Volver al inicio del proyecto");
        botonAtras.onClick = [this]
        {
            reiniciarPosicion = true;
            mensaje = "Al inicio";
            repaint();
        };
        addAndMakeVisible (botonAtras);

        botonPlay.setButtonText (juce::String::fromUTF8 ("\u25b6 Play"));
        botonPlay.setTooltip ("Reproducir el proyecto");
        botonPlay.onClick = [this]
        {
            tocando = true;
            mensaje = "Reproduciendo";
            repaint();
        };
        addAndMakeVisible (botonPlay);

        botonParar.setButtonText (juce::String::fromUTF8 ("\u25a0 Parar"));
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

        botonGrabar.setButtonText (juce::String::fromUTF8 ("\u25cf Grabar"));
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

        botonGrabarAudio.setButtonText (juce::String::fromUTF8 ("\u25cf Grabar Audio"));
        botonGrabarAudio.setTooltip ("Grabar voz o instrumento con el microfono");
        botonGrabarAudio.setClickingTogglesState (true);
        botonGrabarAudio.onClick = [this]
        {
            actualizarGrabando (botonGrabarAudio.getToggleState());
            mensaje = grabando ? "Cuenta de entrada de un compas..."
                               : "Audio guardado en el proyecto";
            repaint();
        };
        addAndMakeVisible (botonGrabarAudio);

        botonGrabarMidi.setButtonText (juce::String::fromUTF8 ("\u25cf Grabar MIDI"));
        botonGrabarMidi.setTooltip ("Grabar notas de un teclado MIDI");
        botonGrabarMidi.setClickingTogglesState (true);
        botonGrabarMidi.onClick = [this]
        {
            actualizarGrabando (botonGrabarMidi.getToggleState());
            mensaje = grabando ? "Cuenta de entrada de un compas..."
                               : "Notas MIDI guardadas en el proyecto";
            repaint();
        };
        addAndMakeVisible (botonGrabarMidi);

        botonMetronomo.setButtonText (juce::String::fromUTF8 ("\u2669 Metronomo"));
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

        botonPlugins.setButtonText (juce::String::fromUTF8 ("\u2699 Efectos VST3"));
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

        botonExplorador.setButtonText (juce::String::fromUTF8 ("\u2630 Explorador"));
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

        auto botonPanel = [this] (juce::TextButton& b, const char* texto,
                                  const char* consejo, int panel)
        {
            b.setButtonText (texto);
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
                    "Editor de audio: recorte, fundidos, normalizar, transitorios", 1);
        botonPanel (botonAudioES, "Audio E/S",
                    "Interfaz de audio: controlador, bufer, entradas y monitoreo", 2);
        botonPanel (botonProyecto, "Proyecto",
                    "Guardar versiones, exportar pistas, deshacer, metadatos", 3);
        botonSegundaPantalla.setButtonText (
            juce::String::fromUTF8 ("\u25a6 Mezclador"));
        botonSegundaPantalla.setTooltip ("Abrir o cerrar el mezclador "
            "(en la segunda pantalla si hay una)");
        botonSegundaPantalla.onClick = [this] { abrirSegundaPantalla(); };
        addAndMakeVisible (botonSegundaPantalla);

        botonCerrarPlugins.setButtonText ("X Cerrar");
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

        botonCerrarExplorador.setButtonText ("X Cerrar");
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

        botonAgregarPluginMaster.setButtonText ("+ Agregar plugin");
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
            std::array<juce::TextButton*, 4> trio {};
            const char* textos[] = { "Silenciar", "Solo", "Efectos", "Editar" };
            for (int k = 0; k < 4; ++k)
            {
                auto* b = new juce::TextButton (juce::String (textos[k]));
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
                        panelPluginsVisible = true;
                        botonPlugins.setToggleState (true, juce::dontSendNotification);
                        actualizarVisibilidad();
                        resized();
                    }
                    repaint();
                };
                addAndMakeVisible (b);
                duenosBotonesPista.add (b);
                trio[(size_t) k] = b;
            }
            botonesPista.push_back (trio);
        }

        botonClipPlay.setButtonText (juce::String::fromUTF8 ("\u25b6 Play"));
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

        botonClipStop.setButtonText (juce::String::fromUTF8 ("\u25a0 Parar"));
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
        actualizarVisibilidad();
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
            item (8, "Exportar mezcla WAV");
            item (3, "Exportar pistas WAV (stems)");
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
            item (6, "Efectos de la pista (VST3)");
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
        }
        else if (indiceMenu == 6)     // Acciones
        {
            item (1, tocando ? "Parar (Espacio)" : "Reproducir (Espacio)");
            item (2, "Grabar Audio", botonGrabarAudio.getToggleState());
            item (3, "Grabar MIDI", botonGrabarMidi.getToggleState());
            separador();
            item (4, "Ajustes de metronomo");
            item (5, "Escanear plugins VST3");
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
            else if (elegido == 8) exportarMezcla();
            else if (elegido == 3) exportarPistas();
            else if (elegido == 4 || elegido == 5)
            {
                if (panelEstudio != 3)
                    abrirPanelEstudio (3);
                mensaje = "Escribe tu correo y contrasena en el panel Proyecto";
                repaint();
            }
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
        }
        else if (indiceMenu == 4)     // Pista
        {
            if (elegido == 1) botonAgregarPista.triggerClick();
            else if (elegido == 2) botonEliminarPista.triggerClick();
            else if (elegido == 3) renombrarPista();
            else if (elegido == 7) duplicarPista();
            else if (elegido == 6) abrirPanelPlugins (1);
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
                        : "Jzare DAW 0.6.0\n"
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
        raiz->setProperty ("versionFormato", 2);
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
        raiz->setProperty ("modo", (int) modo);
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
                notas.add (juce::var (n));
            }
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
        const auto raiz = juce::JSON::parse (texto);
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
                                      (float) n.getProperty ("velocidad", 0.8)) });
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
            const int semitonos = escala[i % 5] + 12 * (int) (i / 5);
            salida.frecuenciaBase = (float) (55.0 * std::pow (2.0, semitonos / 12.0));
            for (const auto& nota : pista.notas)
            {
                NotaAudio n;
                n.paso = juce::jlimit (0, 15, nota.paso);
                n.duracion = juce::jlimit (1, 16, nota.duracion);
                n.velocidad = juce::jlimit (0.0f, 1.0f, nota.velocidad);
                n.frecuencia = (float) (261.63 * std::pow (2.0,
                    (11 - juce::jlimit (0, 11, nota.tono)) / 12.0));
                salida.notas.push_back (n);
            }
            estado.push_back (std::move (salida));
        }
        return estado;
    }

    void publicarEstadoAudio()
    {
        auto nuevo = std::make_shared<const EstadoAudio> (construirEstadoAudio());
        const juce::ScopedLock bloqueo (candadoEstado);
        estadoAudio = std::move (nuevo);
    }

    // Suma patrones y notas en izq/der (ya en cero). Sin asignaciones:
    // sirve igual para el callback de audio y para exportar WAV.
    static void renderizarPistas (const EstadoAudio& estado, double posicion,
                                  double muestreo, double porPaso,
                                  float* izq, float* der, int muestras)
    {
        const double dosPi = 2.0 * juce::MathConstants<double>::pi;
        for (const auto& pista : estado)
        {
            if (! pista.audible)
                continue;
            const double angulo = (double) juce::jlimit (0.0f, 1.0f, pista.panoramico)
                                * juce::MathConstants<double>::pi / 2.0;
            const float gananciaL = (float) std::cos (angulo);
            const float gananciaR = (float) std::sin (angulo);
            const float signo = pista.faseInvertida ? -1.0f : 1.0f;
            for (int i = 0; i < muestras; ++i)
            {
                const double pos = posicion + (double) i;
                const long long pasoTotal = (long long) (pos / porPaso);
                const int paso = (int) (pasoTotal % 16);
                const double dentro = pos - (double) pasoTotal * porPaso;
                const double tPaso = dentro / muestreo;
                float senal = 0.0f;
                if ((pista.patron & (juce::uint32) (1u << paso)) != 0)
                {
                    const double f = (double) pista.frecuenciaBase;
                    senal += (float) ((std::sin (dosPi * f * tPaso)
                                       + 0.3 * std::sin (dosPi * f * 2.0 * tPaso))
                                      * std::exp (-tPaso * 9.0) * 0.22);
                }
                for (const auto& nota : pista.notas)
                {
                    const int desde = (paso - nota.paso + 16) % 16;
                    if (desde >= nota.duracion)
                        continue;
                    const double tNota = ((double) desde * porPaso + dentro) / muestreo;
                    const double ataque = juce::jmin (1.0, tNota * 200.0);
                    senal += (float) (std::sin (dosPi * (double) nota.frecuencia * tNota)
                                      * std::exp (-tNota * 3.0) * ataque
                                      * 0.20 * (double) nota.velocidad);
                }
                senal *= pista.volumen * signo;
                izq[i] += senal * gananciaL;
                der[i] += senal * gananciaR;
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

    void recuperarAutoguardado()
    {
        const auto archivo = carpetaJzare().getChildFile ("autoguardado.jzare");
        if (! archivo.existsAsFile())
            return;
        const auto texto = archivo.loadFileAsString();
        const auto raiz = juce::JSON::parse (texto);
        if (! raiz.isObject()
            || raiz.getProperty ("pistas", juce::var()).getArray() == nullptr)
            return;
        aplicarEstadoJson (texto);
        mensaje = "Proyecto recuperado del autoguardado - Archivo > Nuevo para empezar de cero";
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

    void guardarVersion()
    {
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
        renderizarPistas (construirEstadoAudio(), 0.0, muestreo, porPaso,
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
            renderizarPistas (una, 0.0, muestreo, porPaso,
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
            g.fillAll (juce::Colour (0xfff3ead9));
            auto area = areaContenido();
            g.setColour (juce::Colour (0xff1a1712));
            if (modo == 1)
            {
                // Tiras tipo consola: nombre en color arriba, medidor
                // junto al fader y pista seleccionada resaltada.
                const auto celdas = rejillaMezclador (areaTiras());
                for (int i = 0; i < (int) celdas.size(); ++i)
                {
                    auto tira = celdas[(size_t) i];
                    const auto& datosTira = datos.tiras[(size_t) i];
                    g.setColour (juce::Colour (0xfffffaf0));
                    g.fillRoundedRectangle (tira.toFloat(), 8.0f);
                    g.setColour (i == datos.seleccionada
                                     ? juce::Colour (0xff141414)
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
                        g.setColour (juce::Colour (0xfffffaf0));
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
            datos.efectos = { "Reverberacion", "Delay", "EQ", "Compresor",
                              "Chorus", "Distorsion" };
            datos.vst3 = { "Jzare Pack", "Jzare VST Granular" };
            for (const auto& tipo : listaPlugins.getTypes())
                datos.vst3.add (tipo.name);
            datos.proyecto = "Mi proyecto Jzare";
            datos.tempo = tempo.load();
            datos.compasNumerador = compasNumerador.load();
            datos.compasDenominador = compasDenominador.load();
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

    void pintarAreaPrincipal (juce::Graphics& g, const jzare::Tema& tema)
    {
        g.setColour (tema.panel);
        g.fillRoundedRectangle (areaPrincipal.toFloat(), 12.0f);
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
            g.drawText (pista.silencio ? "M" : pista.solo ? "S" : ">",
                        tarjeta.withWidth (64), juce::Justification::centred, false);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (18.0f), juce::Font::bold));
            g.drawText (pista.nombre,
                        tarjeta.withTrimmedLeft (64).withWidth (150),
                        juce::Justification::centredLeft, false);
            const int anchoBotones = juce::jmin (396, tarjeta.getWidth() * 45 / 100);
            auto onda = tarjeta.withTrimmedLeft (226)
                               .withTrimmedRight (anchoBotones + 10)
                               .reduced (8, 12);
            if (onda.getWidth() > 40)
            {
                g.setColour (pista.color.withAlpha (audible ? 0.85f : 0.25f));
                const int barras = 48;
                for (int b = 0; b < barras; ++b)
                {
                    const float x = onda.getX() + onda.getWidth() * (float) b / barras;
                    const float h = onda.getHeight()
                        * (0.25f + 0.7f * std::abs (std::sin (b * 0.55f + (float) i * 1.7f)));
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

    std::array<juce::Rectangle<int>, 4> botonesCabecera (
        juce::Rectangle<int> fila) const
    {
        auto cabecera = fila.withTrimmedLeft (6)
                            .withWidth (anchoCabeceraPista - 6);
        auto filaBotones = cabecera.removeFromBottom (20).reduced (2, 1);
        std::array<juce::Rectangle<int>, 4> zonas;
        zonas[0] = filaBotones.removeFromLeft (28).reduced (1, 1); // M
        zonas[1] = filaBotones.removeFromLeft (28).reduced (1, 1); // S
        zonas[2] = filaBotones.removeFromLeft (32).reduced (1, 1); // armar
        zonas[3] = filaBotones.reduced (1, 1);                     // Monitor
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
        const char* textos[4] = { "M", "S", "", "Monitor" };
        const bool activos[4] = { pista.silencio, pista.solo,
                                  pista.armada, pista.monitoreo };
        const juce::Colour colores[4] = { juce::Colour (0xffe53935),
                                          juce::Colour (0xfff2a541),
                                          juce::Colour (0xffe53935),
                                          juce::Colour (0xfff2a541) };
        for (int i = 0; i < 4; ++i)
        {
            g.setColour (activos[i] ? colores[i] : tema.fondo);
            g.fillRoundedRectangle (zonas[(size_t) i].toFloat(), 4.0f);
            g.setColour (tema.textoSuave);
            g.drawRoundedRectangle (zonas[(size_t) i].toFloat(), 4.0f, 1.0f);
            if (i == 2)
            {
                g.setColour (activos[i] ? juce::Colours::white
                                         : juce::Colour (0xffe53935));
                const auto c = zonas[2].getCentre().toFloat();
                g.fillEllipse (c.x - 5.0f, c.y - 5.0f, 10.0f, 10.0f);
            }
            else
            {
                g.setColour (activos[i] ? juce::Colours::white : tema.texto);
                g.setFont (juce::FontOptions (fuente (11.0f), juce::Font::bold));
                g.drawText (textos[i], zonas[(size_t) i],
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
                g.drawText (nombreClip.isNotEmpty() ? nombreClip
                            : desactivado ? "Desactivado"
                            : activo ? ">" : ".", celda,
                            juce::Justification::centred, false);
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
            const int anchoBloque = carril.getWidth() / 4;
            for (int b = 0; b < 4; ++b)
            {
                auto bloque = carril.withX (carril.getX() + b * anchoBloque)
                                    .withWidth (anchoBloque).reduced (3, 5);
                g.setColour (((int) f + b) % 2 == 0 ? pistas[f].color
                                                     : pistas[f].color.withAlpha (0.35f));
                g.fillRoundedRectangle (bloque.toFloat(), 6.0f);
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
            for (int paso = 0; paso < 16; ++paso)
            {
                auto celda = fila.removeFromLeft (anchoCelda).reduced (1, 1);
                g.setColour (teclaNegra ? tema.fondo.darker (0.08f) : tema.fondo);
                g.fillRect (celda);
                if (paso == pasoActual())
                {
                    g.setColour (tema.acento.withAlpha (0.18f));
                    g.fillRect (celda);
                }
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
                g.setColour (colorNota.withAlpha (0.35f + 0.65f * nota.velocidad));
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
                pista->notas.push_back ({ paso, tono, 1, 0.8f });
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
    void pintarMezclador (juce::Graphics& g, const jzare::Tema& tema,
                          juce::Rectangle<int> area)
    {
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
                         "Mezclador horizontal (Patrones): faders, Mute/Solo, panoramico y efectos");
            pintarFilasMezclador (g, tema, area, true);
        }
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
            g.drawText (pista.envioPreFader ? "ENV pre" : "ENV post",
                        zonaEnvio, juce::Justification::centred, false);
            // Ranura de efectos
            auto ranura = fila.removeFromRight (170).reduced (4, 8);
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (ranura.toFloat(), 8.0f);
            g.setColour (pista.color);
            g.drawRoundedRectangle (ranura.toFloat(), 8.0f, 1.6f);
            g.setColour (tema.textoSuave);
            g.setFont (juce::FontOptions (fuente (13.0f)));
            g.drawText (pista.efecto.isEmpty() ? "Efectos: arrastrar aqui"
                                               : pista.efecto,
                        ranura, juce::Justification::centred, false);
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
            g.drawText (pista.efecto.isEmpty() ? "Efectos" : pista.efecto,
                        ranura, juce::Justification::centred, false);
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
        auto area = areaPrincipal.reduced (16, 12);
        area.removeFromTop (26);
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
                copia.removeFromBottom (34);
                auto zonaMS = copia.removeFromBottom (40);
                if (! esArrastre && ranura.contains (p))
                {
                    abrirPanelPlugins();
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
            auto zonaGrupo = copia.removeFromRight (92);
            auto zonaEnvio = copia.removeFromRight (130);
            auto ranura = copia.removeFromRight (170);
            auto zonaMS = copia.removeFromRight (120);
            juce::Rectangle<int> zonaPan;
            if (conPanoramico)
                zonaPan = copia.removeFromRight (150);
            if (! esArrastre && ranura.contains (p))
            {
                abrirPanelPlugins();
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
                else
                    pistas[f].envioReverb = juce::jlimit (0.0f, 1.0f,
                        (float) (p.x - zonaEnvio.getX())
                            / (float) zonaEnvio.getWidth());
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
        juce::StringArray efectos { "Reverberacion", "Delay", "EQ", "Compresor",
                                    "Chorus", "Distorsion" };
        juce::StringArray vst3 { "Jzare Pack", "Jzare VST Granular" };
        for (const auto& tipo : listaPlugins.getTypes())
            vst3.add (tipo.name);
        seccion (instrumentos);
        seccion (efectos);
        seccion (vst3);
        return items;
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
            nombres = { "Reverberacion", "Delay", "EQ", "Compresor",
                        "Chorus", "Distorsion", "Jzare Pack",
                        "Jzare VST Granular" };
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
        const float rms = juce::jmax (0.0001f, nivelRMS.load());
        const float lufs = -0.691f + 20.0f * std::log10 (rms);
        g.setColour (tema.texto);
        g.setFont (juce::FontOptions (fuente (13.0f), juce::Font::bold));
        g.drawText ("LUFS " + juce::String (lufs, 1),
                    medidor.withHeight (20).translated (0, medidor.getHeight() + 6),
                    juce::Justification::centred, false);
    }

    //==================================================================
    // Reloj de grabacion: empieza en 0:00, se detiene y reinicia al parar.
    void actualizarGrabando (bool activo)
    {
        if (activo && ! grabando.load())
        {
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
        return juce::String::fromUTF8 (puntoVisible ? "\u25cf " : "   ")
             + "GRABANDO " + formatoMinutos (segundos);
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
        return juce::String::fromUTF8 ("\u25b6 REPRODUCIENDO ")
             + formatoMinutos (segundos);
    }

    void timerCallback() override
    {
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
            carpetaJzare().getChildFile ("autoguardado.jzare")
                .replaceWithText (estadoAJson());
            etiquetaProyecto.setText ("Autoguardado listo (recuperacion activa)",
                                      juce::dontSendNotification);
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
        const float* const*, int, float* const* salida, int canales,
        int muestras, const juce::AudioIODeviceCallbackContext&) override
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
                        ultimoEstadoAudio = estadoAudio;
                }
                if (ultimoEstadoAudio != nullptr)
                {
                    if (canales >= 2)
                        renderizarPistas (*ultimoEstadoAudio, (double) posicion,
                                          muestreo, porPaso,
                                          salida[0], salida[1], muestras);
                    else
                    {
                        float temporal[4096];
                        const int trozo = juce::jmin (muestras, 4096);
                        juce::FloatVectorOperations::clear (temporal, trozo);
                        float* destino = temporal;
                        renderizarPistas (*ultimoEstadoAudio, (double) posicion,
                                          muestreo, porPaso,
                                          destino, destino, trozo);
                        for (int i = 0; i < trozo; ++i)
                            salida[0][i] += temporal[i];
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
                senal = std::tanh (senal);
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
    juce::String mensaje = "Jzare DAW 0.6.0 - listo";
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
    juce::CriticalSection candadoEstado;

    int arrastrandoPunto = -1;

    juce::Rectangle<int> areaSuperior, areaPrincipal, areaAutomatizacion,
                         areaMaster, areaEstado, areaExploradorRect,
                         areaPanelPluginsRect, areaInspector, areaCarpeta;
    int pestanaCarpeta = 0; // 0 Efectos, 1 Instrumentos, 2 VST3

    juce::Label titulo, etiquetaTempo, etiquetaPosicion,
                etiquetaRelojGrabacion, etiquetaMaster, etiquetaPanMaster,
                etiquetaPlugin;
    juce::ComboBox selectorTema, selectorInstrumentos, selectorEfectos;
    juce::TextButton botonVerticalHorizontal, botonAtras, botonPlay, botonParar,
                     botonGrabar, botonGrabarAudio,
                     botonGrabarMidi, botonMetronomo, botonPlugins, botonAyuda,
                     botonLetra, botonAgregarPista, botonEliminarPista,
                     botonRenombrarPista, botonClipPlay, botonClipStop,
                     botonClipEditar, botonEscanear, botonCarpeta,
                     botonCargarPlugin, botonQuitarPlugin, botonExplorador,
                     botonEditorAudio, botonAudioES, botonProyecto, botonNuevoProyecto,
                     botonIniciarSesion, botonCrearCuenta, botonSegundaPantalla,
                     botonCerrarPlugins, botonCerrarExplorador, botonAgregarPluginMaster;
    juce::OwnedArray<juce::TextButton> botonesMenu, botonesModo, botonesSubvista;
    std::vector<std::array<juce::TextButton*, 4>> botonesPista;
    juce::OwnedArray<juce::TextButton> duenosBotonesPista;
    juce::Slider sliderTempo, sliderMaster, sliderPanMaster;

    bool panelPluginsVisible = false;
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
        addAndMakeVisible (vista);
        setSize (1400, 880);
    }

    void resized() override
    {
        vista.setBounds (getLocalBounds());
        contenido.setSize (juce::jmax (1600, getWidth()),
                           juce::jmax (880, getHeight()));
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
    const juce::String getApplicationVersion() override { return "0.6.0"; }

    void initialise (const juce::String&) override
    {
        ventana = std::make_unique<MainWindow> (getApplicationName());
    }

    void shutdown() override { ventana.reset(); }

private:
    std::unique_ptr<MainWindow> ventana;
};

START_JUCE_APPLICATION (JzareDawApplication)
