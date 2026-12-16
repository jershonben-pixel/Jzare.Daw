#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "JzareTheme.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

// Jzare DAW - etapa 2: estudio con tres modos de interfaz.
//  - Principiante (estilo BandLab): botones grandes, barra del master
//    protagonista, automatizacion sencilla e idea rapida.
//  - Avanzado Ableton: boton vertical/horizontal (Semilla clips en
//    columnas / Rio arreglo a lo largo).
//  - Avanzado FL: channel rack, playlist y piano roll.
// Las funciones (transporte, automatizacion, barra del master, temas)
// estan en los tres modos, cada una al estilo de su modo.
// Interfaz predeterminada Blanco turquesa VST3, como los plugins.
namespace
{
enum class Modo { principiante, ableton, fl };

const std::array<const char*, 4> nombresPista { "Bateria", "Bajo", "Acordes", "Melodia" };
const std::array<juce::uint32, 4> coloresPista { 0xff12b5a5, 0xff0e7c86, 0xfff2a541, 0xffff5d8f };

const jzare::Tema& temaPorIndice (int i)
{
    switch (i)
    {
        case 1: return jzare::temaBosque();
        case 2: return jzare::temaOceano();
        case 3: return jzare::temaAtardecer();
        case 4: return jzare::temaNeon();
        case 5: return jzare::temaDorado();
        case 6: return jzare::temaMinimalista();
        case 7: return jzare::temaEstudioRealista();
        default: return jzare::temaBlancoTurquesaVST3();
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
        setSize (1360, 840);
        crearControles();
        aplicarTema();
        dispositivos.initialiseWithDefaultDevices (0, 2);
        dispositivos.addAudioCallback (this);
        startTimerHz (30);
    }

    ~MainComponent() override
    {
        quitarPlugin();
        dispositivos.removeAudioCallback (this);
        dispositivos.closeAudioDevice();
    }

    //==================================================================
    void paint (juce::Graphics& g) override
    {
        const auto& tema = temaActual();
        g.fillAll (tema.fondo);

        pintarBarraSuperior (g, tema);
        pintarAreaPrincipal (g, tema);
        if (panelPluginsVisible)
        {
            g.setColour (tema.panel);
            auto panel = areaPrincipal.reduced (24, 18);
            g.fillRoundedRectangle (panel.toFloat(), 14.0f);
            g.setColour (tema.acento);
            g.drawRoundedRectangle (panel.toFloat(), 14.0f, 2.0f);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
            g.drawText ("Plugins VST3 - instalar y cargar",
                        panel.withHeight (34).translated (14, 4),
                        juce::Justification::centredLeft, false);
        }
        pintarAutomatizacion (g, tema);
        pintarMaster (g, tema);

        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (13.0f));
        g.drawText (mensaje, areaEstado, juce::Justification::centredLeft, false);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        areaEstado = area.removeFromBottom (24).reduced (12, 0);
        areaMaster = area.removeFromRight (modo == Modo::principiante ? 150 : 116);
        areaSuperior = area.removeFromTop (118);
        areaAutomatizacion = area.removeFromBottom (110).reduced (10, 4);
        areaPrincipal = area.reduced (10, 4);

        // Controles de la barra superior.
        auto sup = areaSuperior.reduced (10, 6);
        auto filaMenu = sup.removeFromTop (30);
        titulo.setBounds (filaMenu.removeFromLeft (110));
        for (auto* b : botonesMenu)
            b->setBounds (filaMenu.removeFromLeft (86).reduced (2, 2));
        selectorTema.setBounds (filaMenu.removeFromRight (190).reduced (2, 2));

        auto filaModos = sup.removeFromTop (38);
        for (auto* b : botonesModo)
            b->setBounds (filaModos.removeFromLeft (190).reduced (3, 3));
        botonVerticalHorizontal.setBounds (filaModos.removeFromLeft (210).reduced (3, 3));
        for (auto* b : botonesFL)
            b->setBounds (filaModos.removeFromLeft (140).reduced (3, 3));

        auto filaTransporte = sup;
        botonPlay.setBounds (filaTransporte.removeFromLeft (110).reduced (3, 3));
        botonGrabar.setBounds (filaTransporte.removeFromLeft (110).reduced (3, 3));
        botonMetronomo.setBounds (filaTransporte.removeFromLeft (130).reduced (3, 3));
        etiquetaTempo.setBounds (filaTransporte.removeFromLeft (90));
        sliderTempo.setBounds (filaTransporte.removeFromLeft (220).reduced (3, 6));
        etiquetaPosicion.setBounds (filaTransporte.removeFromLeft (130));
        botonPlugins.setBounds (filaTransporte.removeFromLeft (150).reduced (3, 3));

        if (panelPluginsVisible)
        {
            auto panel = areaPrincipal.reduced (24, 18);
            panel.removeFromTop (34);
            botonEscanear.setBounds (panel.removeFromTop (44).removeFromLeft (260).reduced (3, 3));
            botonCarpeta.setBounds (panel.removeFromTop (44).removeFromLeft (260).reduced (3, 3));
            selectorPlugin.setBounds (panel.removeFromTop (44).removeFromLeft (520).reduced (3, 3));
            auto fila = panel.removeFromTop (48);
            botonCargarPlugin.setBounds (fila.removeFromLeft (200).reduced (3, 3));
            botonQuitarPlugin.setBounds (fila.removeFromLeft (200).reduced (3, 3));
            etiquetaPlugin.setBounds (panel.removeFromTop (60).reduced (4, 4));
        }

        // Barra del master.
        auto m = areaMaster.reduced (10, 8);
        etiquetaMaster.setBounds (m.removeFromTop (26));
        sliderMaster.setBounds (m.removeFromBottom (m.getHeight() / 2).reduced (18, 4));
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto p = e.getPosition();
        if (areaAutomatizacion.contains (p))
        {
            arrastrandoPunto = indicePuntoCercano (p);
            if (arrastrandoPunto < 0 && e.getNumberOfClicks() >= 2)
            {
                puntosAutomatizacion.push_back (normalizarEnAutomatizacion (p));
                arrastrandoPunto = (int) puntosAutomatizacion.size() - 1;
            }
            moverPunto (p);
            repaint();
            return;
        }
        if (! areaPrincipal.contains (p))
            return;

        if (modo == Modo::principiante)
        {
            const int pista = pistaEnPrincipiante (p);
            if (pista >= 0)
            {
                silencios[(size_t) pista] = ! silencios[(size_t) pista];
                mensaje = juce::String (nombresPista[(size_t) pista])
                        + (silencios[(size_t) pista] ? " en silencio" : " sonando");
            }
        }
        else if (modo == Modo::ableton && abletonVertical)
        {
            const auto celda = celdaSemilla (p);
            if (celda.x >= 0)
                clips[(size_t) celda.y][(size_t) celda.x] =
                    ! clips[(size_t) celda.y][(size_t) celda.x];
        }
        else if (modo == Modo::fl && vistaFL == 0)
        {
            const auto celda = celdaPatron (p);
            if (celda.x >= 0)
                patron[(size_t) celda.y][(size_t) celda.x] =
                    ! patron[(size_t) celda.y][(size_t) celda.x];
        }
        repaint();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (arrastrandoPunto >= 0)
        {
            moverPunto (e.getPosition());
            repaint();
        }
    }

    void mouseUp (const juce::MouseEvent&) override { arrastrandoPunto = -1; }

private:
    //==================================================================
    const jzare::Tema& temaActual() const { return temaPorIndice (indiceTema); }
    int pasoActual() const { return (int) (muestrasTocadas.load() / muestrasPorPaso()) % 16; }
    double muestrasPorPaso() const
    {
        return muestreoActual.load() * 60.0 / tempo.load() / 4.0;
    }

    void crearControles()
    {
        titulo.setText ("Jzare DAW", juce::dontSendNotification);
        titulo.setFont (juce::FontOptions (21.0f, juce::Font::bold));
        addAndMakeVisible (titulo);

        const char* menus[] = { "Archivo", "Editar", "Ver", "Insertar",
                                "Pista", "Opciones", "Acciones", "Ayuda" };
        for (auto* nombre : menus)
        {
            auto* b = new juce::TextButton (nombre);
            b->onClick = [this, nombre] { mensaje = nombre; repaint(); };
            addAndMakeVisible (b);
            botonesMenu.add (b);
        }

        const char* temas[] = { "Blanco turquesa VST3", "Bosque", "Oceano",
                                "Atardecer", "Neon", "Dorado", "Minimalista",
                                "Estudio realista" };
        for (int i = 0; i < 8; ++i)
            selectorTema.addItem (temas[i], i + 1);
        selectorTema.setSelectedId (1, juce::dontSendNotification);
        selectorTema.onChange = [this]
        {
            indiceTema = selectorTema.getSelectedId() - 1;
            aplicarTema();
            repaint();
        };
        addAndMakeVisible (selectorTema);

        const char* modos[] = { "Principiante", "Avanzado Ableton", "Avanzado FL" };
        for (int i = 0; i < 3; ++i)
        {
            auto* b = new juce::TextButton (modos[i]);
            b->setClickingTogglesState (true);
            b->setRadioGroupId (1001);
            b->onClick = [this, i]
            {
                modo = (Modo) i;
                actualizarVisibilidad();
                resized();
                repaint();
            };
            addAndMakeVisible (b);
            botonesModo.add (b);
        }
        botonesModo[0]->setToggleState (true, juce::dontSendNotification);

        botonVerticalHorizontal.setButtonText ("Vertical / Horizontal");
        botonVerticalHorizontal.onClick = [this]
        {
            abletonVertical = ! abletonVertical;
            mensaje = abletonVertical ? "Ableton vertical: Semilla (clips)"
                                      : "Ableton horizontal: Rio (arreglo)";
            repaint();
        };
        addAndMakeVisible (botonVerticalHorizontal);

        const char* vistasFL[] = { "Channel rack", "Playlist", "Piano roll" };
        for (int i = 0; i < 3; ++i)
        {
            auto* b = new juce::TextButton (vistasFL[i]);
            b->setClickingTogglesState (true);
            b->setRadioGroupId (1002);
            b->onClick = [this, i] { vistaFL = i; repaint(); };
            addAndMakeVisible (b);
            botonesFL.add (b);
        }
        botonesFL[0]->setToggleState (true, juce::dontSendNotification);

        botonPlay.setButtonText ("Reproducir");
        botonPlay.onClick = [this]
        {
            tocando = ! tocando;
            if (! tocando)
                muestrasTocadas = 0;
            botonPlay.setButtonText (tocando ? "Detener" : "Reproducir");
            repaint();
        };
        addAndMakeVisible (botonPlay);

        botonGrabar.setButtonText ("Grabar idea");
        botonGrabar.setClickingTogglesState (true);
        botonGrabar.onClick = [this]
        {
            grabando = botonGrabar.getToggleState();
            mensaje = grabando ? "Grabando idea con cuenta de entrada..."
                               : "Idea guardada en el proyecto";
            repaint();
        };
        addAndMakeVisible (botonGrabar);

        botonMetronomo.setButtonText ("Metronomo");
        botonMetronomo.setClickingTogglesState (true);
        botonMetronomo.setToggleState (true, juce::dontSendNotification);
        botonMetronomo.onClick = [this] { metronomo = botonMetronomo.getToggleState(); };
        addAndMakeVisible (botonMetronomo);

        etiquetaTempo.setText ("120 BPM", juce::dontSendNotification);
        etiquetaTempo.setFont (juce::FontOptions (17.0f, juce::Font::bold));
        etiquetaTempo.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (etiquetaTempo);

        sliderTempo.setRange (40.0, 240.0, 1.0);
        sliderTempo.setValue (120.0, juce::dontSendNotification);
        sliderTempo.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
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

        etiquetaMaster.setText ("MASTER", juce::dontSendNotification);
        etiquetaMaster.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        etiquetaMaster.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (etiquetaMaster);

        sliderMaster.setSliderStyle (juce::Slider::LinearVertical);
        sliderMaster.setRange (0.0, 1.0, 0.01);
        sliderMaster.setValue (0.85, juce::dontSendNotification);
        sliderMaster.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        sliderMaster.onValueChange = [this]
        {
            gananciaMaster = (float) sliderMaster.getValue();
        };
        addAndMakeVisible (sliderMaster);

        botonPlugins.setButtonText ("Plugins VST3");
        botonPlugins.setClickingTogglesState (true);
        botonPlugins.onClick = [this]
        {
            panelPluginsVisible = botonPlugins.getToggleState();
            actualizarVisibilidad();
            resized();
            repaint();
        };
        addAndMakeVisible (botonPlugins);

        botonEscanear.setButtonText ("Escanear plugins VST3");
        botonEscanear.onClick = [this] { escanearPlugins ({}); };
        addAndMakeVisible (botonEscanear);

        botonCarpeta.setButtonText ("Agregar carpeta...");
        botonCarpeta.onClick = [this]
        {
            selectorCarpeta = std::make_unique<juce::FileChooser> (
                "Carpeta de plugins VST3", juce::File(),
                "*", true);
            selectorCarpeta->launchAsync (
                juce::FileBrowserComponent::openMode
                    | juce::FileBrowserComponent::canSelectDirectories,
                [this] (const juce::FileChooser& fc)
                {
                    const auto carpeta = fc.getResult();
                    if (carpeta.isDirectory())
                        escanearPlugins (juce::FileSearchPath (carpeta.getFullPathName()));
                });
        };
        addAndMakeVisible (botonCarpeta);

        selectorPlugin.setTextWhenNothingSelected ("Sin plugins escaneados todavia");
        addAndMakeVisible (selectorPlugin);

        botonCargarPlugin.setButtonText ("Cargar plugin");
        botonCargarPlugin.onClick = [this] { cargarPluginSeleccionado(); };
        addAndMakeVisible (botonCargarPlugin);

        botonQuitarPlugin.setButtonText ("Quitar plugin");
        botonQuitarPlugin.onClick = [this] { quitarPlugin(); };
        addAndMakeVisible (botonQuitarPlugin);

        etiquetaPlugin.setText ("Instala plugins VST3 en tu PC y escanealos aqui. "
                                "Jzare Pack y Jzare VST Granular incluidos en la descarga.",
                                juce::dontSendNotification);
        etiquetaPlugin.setFont (juce::FontOptions (14.0f));
        addAndMakeVisible (etiquetaPlugin);

        gestorFormatos.addDefaultFormats();
        actualizarVisibilidad();
    }

    //==================================================================
    // Anfitrion VST3 real: escaneo con proteccion anti-cuelgues,
    // carga, ventana del plugin y audio procesado por el plugin.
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
        juce::PluginDirectoryScanner escaner (listaPlugins, *formatoVST3,
                                              rutas, true, pedal);
        juce::String nombre;
        int encontrados = 0;
        while (escaner.scanNextFile (true, nombre))
            ++encontrados;
        selectorPlugin.clear (juce::dontSendNotification);
        const auto tipos = listaPlugins.getTypes();
        for (int i = 0; i < tipos.size(); ++i)
            selectorPlugin.addItem (tipos[i].name + "  (" + tipos[i].manufacturerName + ")",
                                    i + 1);
        if (! tipos.isEmpty())
            selectorPlugin.setSelectedId (1, juce::dontSendNotification);
        etiquetaPlugin.setText (
            juce::String (tipos.size()) + " plugins VST3 encontrados. "
            "Elige uno y pulsa Cargar plugin.",
            juce::dontSendNotification);
        mensaje = "Escaneo de plugins terminado";
        repaint();
    }

    void cargarPluginSeleccionado()
    {
        const int indice = selectorPlugin.getSelectedId() - 1;
        const auto tipos = listaPlugins.getTypes();
        if (! juce::isPositiveAndBelow (indice, tipos.size()))
        {
            etiquetaPlugin.setText ("Primero escanea y elige un plugin.",
                                    juce::dontSendNotification);
            return;
        }
        const auto descripcion = tipos[indice];
        etiquetaPlugin.setText ("Cargando " + descripcion.name + "...",
                                juce::dontSendNotification);
        gestorFormatos.createPluginInstanceAsync (
            descripcion, muestreoActual.load(), 512,
            [this, descripcion] (std::unique_ptr<juce::AudioPluginInstance> instancia,
                                 const juce::String& error)
            {
                if (instancia == nullptr)
                {
                    etiquetaPlugin.setText ("No se pudo cargar " + descripcion.name
                                            + ": " + error,
                                            juce::dontSendNotification);
                    return;
                }
                quitarPlugin();
                instancia->setPlayConfigDetails (2, 2, muestreoActual.load(), 512);
                instancia->prepareToPlay (muestreoActual.load(), 512);
                {
                    const juce::ScopedLock bloqueo (candadoPlugin);
                    pluginCargado = std::move (instancia);
                }
                etiquetaPlugin.setText ("Plugin cargado: " + descripcion.name
                                        + ". El audio pasa por el plugin.",
                                        juce::dontSendNotification);
                if (auto* editor = pluginCargado->createEditorIfNeeded())
                {
                    ventanaPlugin = std::make_unique<VentanaPlugin> (descripcion.name);
                    ventanaPlugin->setContentOwned (editor, true);
                    ventanaPlugin->centreWithSize (editor->getWidth(),
                                                   editor->getHeight());
                    ventanaPlugin->setVisible (true);
                }
                repaint();
            });
    }

    void quitarPlugin()
    {
        ventanaPlugin.reset();
        const juce::ScopedLock bloqueo (candadoPlugin);
        if (pluginCargado != nullptr)
        {
            pluginCargado->releaseResources();
            pluginCargado.reset();
            etiquetaPlugin.setText ("Plugin retirado.",
                                    juce::dontSendNotification);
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

    void actualizarVisibilidad()
    {
        botonVerticalHorizontal.setVisible (modo == Modo::ableton);
        for (auto* b : botonesFL)
            b->setVisible (modo == Modo::fl);
        botonEscanear.setVisible (panelPluginsVisible);
        botonCarpeta.setVisible (panelPluginsVisible);
        selectorPlugin.setVisible (panelPluginsVisible);
        botonCargarPlugin.setVisible (panelPluginsVisible);
        botonQuitarPlugin.setVisible (panelPluginsVisible);
        etiquetaPlugin.setVisible (panelPluginsVisible);
    }

    void aplicarTema()
    {
        const auto& tema = temaActual();
        titulo.setColour (juce::Label::textColourId, tema.acento);
        etiquetaTempo.setColour (juce::Label::textColourId, tema.texto);
        etiquetaPosicion.setColour (juce::Label::textColourId, tema.texto);
        etiquetaMaster.setColour (juce::Label::textColourId, tema.texto);
        auto pintarBoton = [&tema] (juce::TextButton* b)
        {
            b->setColour (juce::TextButton::buttonColourId, tema.panel);
            b->setColour (juce::TextButton::buttonOnColourId, tema.acento);
            b->setColour (juce::TextButton::textColourOffId, tema.texto);
            b->setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        };
        for (auto* b : botonesMenu) pintarBoton (b);
        for (auto* b : botonesModo) pintarBoton (b);
        for (auto* b : botonesFL) pintarBoton (b);
        pintarBoton (&botonVerticalHorizontal);
        pintarBoton (&botonPlay);
        pintarBoton (&botonGrabar);
        pintarBoton (&botonMetronomo);
        pintarBoton (&botonPlugins);
        pintarBoton (&botonEscanear);
        pintarBoton (&botonCarpeta);
        pintarBoton (&botonCargarPlugin);
        pintarBoton (&botonQuitarPlugin);
        etiquetaPlugin.setColour (juce::Label::textColourId, tema.texto);
        sliderTempo.setColour (juce::Slider::thumbColourId, tema.acento);
        sliderTempo.setColour (juce::Slider::trackColourId, tema.acento);
        sliderMaster.setColour (juce::Slider::thumbColourId, tema.acento);
        sliderMaster.setColour (juce::Slider::trackColourId, tema.acento);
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

        if (modo == Modo::principiante)
            pintarPrincipiante (g, tema, area);
        else if (modo == Modo::ableton)
            abletonVertical ? pintarSemilla (g, tema, area)
                            : pintarRio (g, tema, area);
        else if (vistaFL == 0)
            pintarChannelRack (g, tema, area);
        else if (vistaFL == 1)
            pintarPlaylist (g, tema, area);
        else
            pintarPianoRoll (g, tema, area);
    }

    void tituloVista (juce::Graphics& g, const jzare::Tema& tema,
                      juce::Rectangle<int>& area, const char* texto)
    {
        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (15.0f));
        g.drawText (texto, area.removeFromTop (26),
                    juce::Justification::centredLeft, false);
    }

    // Principiante estilo BandLab: tarjetas grandes por pista.
    void pintarPrincipiante (juce::Graphics& g, const jzare::Tema& tema,
                             juce::Rectangle<int> area)
    {
        tituloVista (g, tema, area,
                     "Modo principiante: toca una pista para silenciarla o activarla");
        const int alto = area.getHeight() / 4;
        for (int i = 0; i < 4; ++i)
        {
            auto tarjeta = area.removeFromTop (alto).reduced (4, 6);
            const auto color = juce::Colour (coloresPista[(size_t) i]);
            g.setColour (silencios[(size_t) i] ? tema.fondo : color.withAlpha (0.16f));
            g.fillRoundedRectangle (tarjeta.toFloat(), 14.0f);
            g.setColour (color);
            g.drawRoundedRectangle (tarjeta.toFloat(), 14.0f, 2.0f);
            g.fillEllipse ((float) tarjeta.getX() + 18.0f,
                           (float) tarjeta.getCentreY() - 17.0f, 34.0f, 34.0f);
            g.setColour (juce::Colours::white);
            g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
            g.drawText (silencios[(size_t) i] ? "M" : ">",
                        tarjeta.withWidth (70), juce::Justification::centred, false);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (23.0f, juce::Font::bold));
            g.drawText (nombresPista[(size_t) i],
                        tarjeta.withTrimmedLeft (76).withWidth (220),
                        juce::Justification::centredLeft, false);
            // Onda decorativa de la pista.
            auto onda = tarjeta.withTrimmedLeft (310).reduced (10, 14);
            g.setColour (color.withAlpha (silencios[(size_t) i] ? 0.25f : 0.85f));
            const int barras = 56;
            for (int b = 0; b < barras; ++b)
            {
                const float x = onda.getX() + onda.getWidth() * (float) b / barras;
                const float h = onda.getHeight()
                    * (0.25f + 0.7f * std::abs (std::sin (b * 0.55f + i * 1.7f)));
                g.fillRect (x, onda.getCentreY() - h / 2.0f, 4.0f, h);
            }
            if (tocando && ! silencios[(size_t) i])
            {
                const float x = onda.getX()
                    + onda.getWidth() * (pasoActual() / 16.0f);
                g.setColour (tema.texto);
                g.fillRect (x, (float) onda.getY(), 2.5f, (float) onda.getHeight());
            }
        }
    }

    int pistaEnPrincipiante (juce::Point<int> p) const
    {
        auto area = areaPrincipal.reduced (16, 12);
        area.removeFromTop (26);
        const int alto = area.getHeight() / 4;
        for (int i = 0; i < 4; ++i)
            if (area.removeFromTop (alto).contains (p))
                return i;
        return -1;
    }

    // Ableton vertical: clips en columnas (Semilla).
    void pintarSemilla (juce::Graphics& g, const jzare::Tema& tema,
                        juce::Rectangle<int> area)
    {
        tituloVista (g, tema, area,
                     "Ableton vertical - Semilla: clips en vivo, toca para activar");
        const int anchoNombre = 110;
        const int altoFila = area.getHeight() / 4;
        const int anchoCelda = (area.getWidth() - anchoNombre) / 6;
        for (int f = 0; f < 4; ++f)
        {
            auto fila = area.removeFromTop (altoFila);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
            g.drawText (nombresPista[(size_t) f], fila.removeFromLeft (anchoNombre),
                        juce::Justification::centredLeft, false);
            for (int c = 0; c < 6; ++c)
            {
                auto celda = fila.removeFromLeft (anchoCelda).reduced (4, 6);
                const bool activo = clips[(size_t) f][(size_t) c];
                const auto color = juce::Colour (coloresPista[(size_t) f]);
                g.setColour (activo ? color : tema.fondo);
                g.fillRoundedRectangle (celda.toFloat(), 10.0f);
                g.setColour (c == pasoActual() % 6 ? tema.texto : tema.textoSuave);
                g.drawRoundedRectangle (celda.toFloat(), 10.0f,
                                        c == pasoActual() % 6 ? 2.6f : 1.2f);
                g.setColour (activo ? juce::Colours::white : tema.textoSuave);
                g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
                g.drawText (activo ? ">" : ".", celda,
                            juce::Justification::centred, false);
            }
        }
    }

    juce::Point<int> celdaSemilla (juce::Point<int> p) const
    {
        auto area = areaPrincipal.reduced (16, 12);
        area.removeFromTop (26);
        const int anchoNombre = 110;
        const int altoFila = area.getHeight() / 4;
        const int anchoCelda = (area.getWidth() - anchoNombre) / 6;
        for (int f = 0; f < 4; ++f)
        {
            auto fila = area.removeFromTop (altoFila);
            fila.removeFromLeft (anchoNombre);
            for (int c = 0; c < 6; ++c)
                if (fila.removeFromLeft (anchoCelda).contains (p))
                    return { c, f };
        }
        return { -1, -1 };
    }

    // Ableton horizontal / FL playlist: arreglo a lo largo (Rio).
    void pintarRio (juce::Graphics& g, const jzare::Tema& tema,
                    juce::Rectangle<int> area)
    {
        tituloVista (g, tema, area,
                     "Horizontal - Rio: arreglo por compases");
        pintarCarriles (g, tema, area);
    }

    void pintarPlaylist (juce::Graphics& g, const jzare::Tema& tema,
                         juce::Rectangle<int> area)
    {
        tituloVista (g, tema, area, "FL - Playlist: bloques del arreglo");
        pintarCarriles (g, tema, area);
    }

    void pintarCarriles (juce::Graphics& g, const jzare::Tema& tema,
                         juce::Rectangle<int> area)
    {
        const int anchoNombre = 110;
        const int altoFila = area.getHeight() / 4;
        for (int f = 0; f < 4; ++f)
        {
            auto fila = area.removeFromTop (altoFila);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
            g.drawText (nombresPista[(size_t) f], fila.removeFromLeft (anchoNombre),
                        juce::Justification::centredLeft, false);
            auto carril = fila.reduced (2, 6);
            g.setColour (tema.fondo);
            g.fillRoundedRectangle (carril.toFloat(), 8.0f);
            const auto color = juce::Colour (coloresPista[(size_t) f]);
            const int anchoBloque = carril.getWidth() / 4;
            for (int b = 0; b < 4; ++b)
            {
                auto bloque = carril.withX (carril.getX() + b * anchoBloque)
                                    .withWidth (anchoBloque).reduced (3, 5);
                g.setColour ((f + b) % 2 == 0 ? color : color.withAlpha (0.35f));
                g.fillRoundedRectangle (bloque.toFloat(), 6.0f);
            }
            if (tocando)
            {
                const float x = carril.getX()
                    + carril.getWidth() * (pasoActual() / 16.0f);
                g.setColour (tema.texto);
                g.fillRect (x, (float) carril.getY(), 2.5f, (float) carril.getHeight());
            }
        }
    }

    // FL channel rack: secuenciador por pasos.
    void pintarChannelRack (juce::Graphics& g, const jzare::Tema& tema,
                            juce::Rectangle<int> area)
    {
        tituloVista (g, tema, area,
                     "FL - Channel rack: toca los pasos para encenderlos");
        const int anchoNombre = 110;
        const int altoFila = area.getHeight() / 4;
        const int anchoCelda = (area.getWidth() - anchoNombre) / 16;
        for (int f = 0; f < 4; ++f)
        {
            auto fila = area.removeFromTop (altoFila);
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
            g.drawText (nombresPista[(size_t) f], fila.removeFromLeft (anchoNombre),
                        juce::Justification::centredLeft, false);
            for (int s = 0; s < 16; ++s)
            {
                auto celda = fila.removeFromLeft (anchoCelda).reduced (2, 8);
                const bool activo = patron[(size_t) f][(size_t) s];
                const bool actual = s == pasoActual();
                const auto color = juce::Colour (coloresPista[(size_t) f]);
                g.setColour (activo && actual ? tema.texto
                             : activo ? color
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
        const int anchoNombre = 110;
        const int altoFila = area.getHeight() / 4;
        const int anchoCelda = (area.getWidth() - anchoNombre) / 16;
        for (int f = 0; f < 4; ++f)
        {
            auto fila = area.removeFromTop (altoFila);
            fila.removeFromLeft (anchoNombre);
            for (int s = 0; s < 16; ++s)
                if (fila.removeFromLeft (anchoCelda).contains (p))
                    return { s, f };
        }
        return { -1, -1 };
    }

    void pintarPianoRoll (juce::Graphics& g, const jzare::Tema& tema,
                          juce::Rectangle<int> area)
    {
        tituloVista (g, tema, area, "FL - Piano roll: notas del patron");
        const int filas = 12;
        const int altoFila = area.getHeight() / filas;
        const int anchoCelda = area.getWidth() / 16;
        for (int n = 0; n < filas; ++n)
        {
            auto fila = area.removeFromTop (altoFila);
            const bool teclaNegra = (n % 12 == 1 || n % 12 == 3 || n % 12 == 6
                                     || n % 12 == 8 || n % 12 == 10);
            for (int s = 0; s < 16; ++s)
            {
                auto celda = fila.removeFromLeft (anchoCelda).reduced (1, 1);
                const bool hayNota = (s * 2 + n) % 7 == 0;
                g.setColour (hayNota ? tema.acento
                             : teclaNegra ? tema.fondo.darker (0.08f)
                                          : tema.fondo);
                g.fillRect (celda);
            }
        }
    }

    // Automatizacion en los tres modos: linea con puntos arrastrables.
    void pintarAutomatizacion (juce::Graphics& g, const jzare::Tema& tema)
    {
        g.setColour (tema.panel);
        g.fillRoundedRectangle (areaAutomatizacion.toFloat(), 10.0f);
        g.setColour (tema.acento);
        g.drawRoundedRectangle (areaAutomatizacion.toFloat(), 10.0f, 1.4f);
        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (13.0f));
        g.drawText ("Automatizacion - Volumen (arrastra los puntos, doble clic agrega)",
                    areaAutomatizacion.withHeight (20).translated (10, 2),
                    juce::Justification::centredLeft, false);

        auto lienzo = lienzoAutomatizacion();
        juce::Path linea;
        auto ordenados = puntosAutomatizacion;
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
        for (const auto& punto : puntosAutomatizacion)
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
        for (size_t i = 0; i < puntosAutomatizacion.size(); ++i)
            if (desnormalizarEnAutomatizacion (puntosAutomatizacion[i])
                    .getDistanceFrom (p.toFloat()) < 16.0f)
                return (int) i;
        return -1;
    }

    void moverPunto (juce::Point<int> p)
    {
        if (arrastrandoPunto >= 0
            && arrastrandoPunto < (int) puntosAutomatizacion.size())
            puntosAutomatizacion[(size_t) arrastrandoPunto] =
                normalizarEnAutomatizacion (p);
    }

    // Barra del master estilo BandLab: medidor + volumen, en todo modo.
    void pintarMaster (juce::Graphics& g, const jzare::Tema& tema)
    {
        g.setColour (tema.panel);
        g.fillRect (areaMaster);
        g.setColour (tema.acento);
        g.fillRect (areaMaster.withWidth (2));

        auto medidor = areaMaster.reduced (16, 8)
                           .withTrimmedTop (34)
                           .withHeight (areaMaster.getHeight() / 2 - 50);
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
        g.setFont (juce::FontOptions (12.0f));
        g.drawText ("0 dB", medidor.withHeight (16).translated (0, -18),
                    juce::Justification::centred, false);
    }

    //==================================================================
    void timerCallback() override
    {
        nivelMaster = nivelMaster.load() * 0.86f;
        const int paso = pasoActual();
        etiquetaPosicion.setText (juce::String (paso / 16 + 1) + "."
                                      + juce::String ((paso % 16) / 4 + 1),
                                  juce::dontSendNotification);
        repaint();
    }

    void audioDeviceAboutToStart (juce::AudioIODevice* dispositivo) override
    {
        muestreoActual = (float) dispositivo->getCurrentSampleRate();
    }

    void audioDeviceStopped() override {}

    void audioDeviceIOCallbackWithContext (
        const float* const*, int, float* const* salida, int canales,
        int muestras, const juce::AudioIODeviceCallbackContext&) override
    {
        for (int i = 0; i < muestras; ++i)
        {
            float senal = 0.0f;
            if (tocando)
            {
                const double porPaso = muestrasPorPaso();
                const double posicion = (double) muestrasTocadas.load();
                const double dentroDelPaso = std::fmod (posicion, porPaso);
                const int paso = (int) (posicion / porPaso);
                // Clic de metronomo suave al inicio de cada tiempo.
                if (metronomo && paso % 4 == 0 && dentroDelPaso < muestreoActual * 0.045)
                {
                    const double t = dentroDelPaso / muestreoActual.load();
                    const double f = (paso % 16 == 0) ? 1560.0 : 1040.0;
                    senal = (float) (std::sin (2.0 * juce::MathConstants<double>::pi * f * t)
                                     * std::exp (-t * 90.0) * 0.5);
                }
                // Pulso musical de referencia para el medidor del master.
                const double tPaso = dentroDelPaso / muestreoActual.load();
                senal += (float) (std::sin (2.0 * juce::MathConstants<double>::pi
                                            * 110.0 * tPaso)
                                  * std::exp (-tPaso * 6.0) * 0.16);
                muestrasTocadas++;
            }
            senal *= gananciaMaster.load();
            for (int c = 0; c < canales; ++c)
                salida[c][i] = senal;
        }
        // El plugin VST3 cargado procesa la mezcla, como en un DAW real.
        const juce::ScopedTryLock bloqueo (candadoPlugin);
        if (bloqueo.isLocked() && pluginCargado != nullptr)
        {
            juce::AudioBuffer<float> bufer (salida, canales, muestras);
            juce::MidiBuffer midi;
            pluginCargado->processBlock (bufer, midi);
        }
        float pico = 0.0f;
        for (int c = 0; c < canales; ++c)
            for (int i = 0; i < muestras; ++i)
                pico = juce::jmax (pico, std::abs (salida[c][i]));
        nivelMaster = juce::jmax (nivelMaster.load(), pico);
    }

    //==================================================================
    juce::AudioDeviceManager dispositivos;
    Modo modo = Modo::principiante;
    bool abletonVertical = true;
    int vistaFL = 0;
    int indiceTema = 0;
    juce::String mensaje = "Jzare DAW 0.3.0 - listo";

    std::atomic<bool> tocando { false };
    std::atomic<bool> grabando { false };
    std::atomic<bool> metronomo { true };
    std::atomic<float> tempo { 120.0f };
    std::atomic<float> gananciaMaster { 0.85f };
    std::atomic<float> nivelMaster { 0.0f };
    std::atomic<float> muestreoActual { 44100.0f };
    std::atomic<long long> muestrasTocadas { 0 };

    std::array<std::array<bool, 6>, 4> clips { {
        { true, false, true, false, true, false },
        { true, true, false, false, true, false },
        { false, true, false, true, false, true },
        { true, false, false, true, false, false }
    } };
    std::array<std::array<bool, 16>, 4> patron { {
        { true, false, false, false, true, false, false, false,
          true, false, false, false, true, false, false, false },
        { true, false, false, true, false, false, true, false,
          true, false, false, true, false, false, true, false },
        { true, false, false, false, false, false, false, false,
          true, false, false, false, false, false, false, false },
        { true, false, true, false, false, true, false, true,
          false, true, false, false, true, false, true, false }
    } };
    std::array<bool, 4> silencios { false, false, false, false };
    std::vector<juce::Point<float>> puntosAutomatizacion {
        { 0.0f, 0.65f }, { 0.3f, 0.85f }, { 0.55f, 0.45f },
        { 0.8f, 0.9f }, { 1.0f, 0.7f }
    };
    int arrastrandoPunto = -1;

    juce::Rectangle<int> areaSuperior, areaPrincipal, areaAutomatizacion,
                         areaMaster, areaEstado;

    juce::Label titulo, etiquetaTempo, etiquetaPosicion, etiquetaMaster,
                etiquetaPlugin;
    juce::ComboBox selectorTema, selectorPlugin;
    juce::TextButton botonVerticalHorizontal, botonPlay, botonGrabar, botonMetronomo,
                     botonPlugins, botonEscanear, botonCarpeta,
                     botonCargarPlugin, botonQuitarPlugin;
    bool panelPluginsVisible = false;
    juce::AudioPluginFormatManager gestorFormatos;
    juce::KnownPluginList listaPlugins;
    std::unique_ptr<juce::AudioPluginInstance> pluginCargado;
    std::unique_ptr<VentanaPlugin> ventanaPlugin;
    std::unique_ptr<juce::FileChooser> selectorCarpeta;
    juce::CriticalSection candadoPlugin;
    juce::Slider sliderTempo, sliderMaster;
    juce::OwnedArray<juce::TextButton> botonesMenu, botonesModo, botonesFL;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};

class MainWindow final : public juce::DocumentWindow
{
public:
    explicit MainWindow (const juce::String& nombre)
        : DocumentWindow (nombre, juce::Colours::white, DocumentWindow::allButtons)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (new MainComponent(), true);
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
    const juce::String getApplicationVersion() override { return "0.3.0"; }

    void initialise (const juce::String&) override
    {
        ventana = std::make_unique<MainWindow> (getApplicationName());
    }

    void shutdown() override { ventana.reset(); }

private:
    std::unique_ptr<MainWindow> ventana;
};

START_JUCE_APPLICATION (JzareDawApplication)
