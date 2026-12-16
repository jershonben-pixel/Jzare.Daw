#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "JzareTheme.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

// Jzare DAW 0.3.1 - tres modos con navegacion unificada.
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

struct Pista
{
    juce::String nombre;
    juce::Colour color;
    std::array<bool, 6> clips {};
    std::array<bool, 16> patron {};
    bool silencio = false;
    bool solo = false;
    float volumen = 0.8f;
    float panoramico = 0.5f;
    juce::String efecto;
};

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
        for (int i = 0; i < 4; ++i)
            pistas.push_back (crearPista (i));
        setSize (1400, 880);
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
            pintarPanelPlugins (g, tema);
        if (exploradorVisible)
            pintarExplorador (g, tema);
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
    }

    void resized() override
    {
        auto area = getLocalBounds();
        areaEstado = area.removeFromBottom (24).reduced (12, 0);
        areaMaster = area.removeFromRight (modo == Modo::principiante ? 150 : 116);
        areaSuperior = area.removeFromTop (156);
        areaAutomatizacion = area.removeFromBottom (104).reduced (10, 4);
        areaPrincipal = area.reduced (10, 4);

        auto sup = areaSuperior.reduced (10, 6);
        auto filaMenu = sup.removeFromTop (30);
        titulo.setBounds (filaMenu.removeFromLeft (110));
        for (auto* b : botonesMenu)
            b->setBounds (filaMenu.removeFromLeft (46).reduced (2, 2));
        selectorTema.setBounds (filaMenu.removeFromRight (210).reduced (2, 2));
        botonAyuda.setBounds (filaMenu.removeFromRight (52).reduced (2, 2));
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
        botonPlay.setBounds (filaTransporte.removeFromLeft (56).reduced (3, 3));
        botonGrabarAudio.setBounds (filaTransporte.removeFromLeft (150).reduced (3, 3));
        botonGrabarMidi.setBounds (filaTransporte.removeFromLeft (140).reduced (3, 3));
        botonMetronomo.setBounds (filaTransporte.removeFromLeft (130).reduced (3, 3));
        etiquetaTempo.setBounds (filaTransporte.removeFromLeft (90));
        sliderTempo.setBounds (filaTransporte.removeFromLeft (200).reduced (3, 6));
        etiquetaPosicion.setBounds (filaTransporte.removeFromLeft (80));
        botonPlugins.setBounds (filaTransporte.removeFromLeft (230).reduced (3, 3));
        botonExplorador.setBounds (filaTransporte.removeFromLeft (130).reduced (3, 3));

        auto m = areaMaster.reduced (10, 8);
        etiquetaMaster.setBounds (m.removeFromTop (26));
        sliderMaster.setBounds (m.removeFromBottom (m.getHeight() / 2).reduced (18, 4));

        // Botones M / Solo / Efectos de cada tarjeta (principiante).
        const bool verTarjetas = modo == Modo::principiante
                              && subvista == Subvista::cuadricula
                              && ! panelPluginsVisible;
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
                auto zona = tarjeta.removeFromRight (352).reduced (6, 10);
                trio[0]->setBounds (zona.removeFromLeft (96).reduced (3, 3));
                trio[1]->setBounds (zona.removeFromLeft (96).reduced (3, 3));
                trio[2]->setBounds (zona.removeFromLeft (108).reduced (3, 3));
                trio[3]->setBounds (zona.removeFromLeft (52).reduced (3, 3));
            }
        }

        // Acciones del clip seleccionado (Sesion / Cuadricula).
        const bool verClip = subvista == Subvista::cuadricula
                          && modo != Modo::principiante
                          && clipSeleccionado.x >= 0 && ! panelPluginsVisible;
        botonClipPlay.setVisible (verClip);
        botonClipStop.setVisible (verClip);
        botonClipEditar.setVisible (verClip);
        if (verClip)
        {
            auto area = areaPrincipal.reduced (16, 12);
            area.removeFromTop (26);
            const int altoFila = area.getHeight() / juce::jmax (1, (int) pistas.size());
            const int anchoCelda = (area.getWidth() - 130) / 6;
            auto celda = juce::Rectangle<int> (
                area.getX() + 130 + clipSeleccionado.x * anchoCelda,
                area.getY() + clipSeleccionado.y * altoFila,
                anchoCelda, altoFila).reduced (4, 6);
            auto zona = celda.removeFromBottom (34).reduced (2, 2);
            botonClipPlay.setBounds (zona.removeFromLeft (zona.getWidth() / 3).reduced (2, 2));
            botonClipStop.setBounds (zona.removeFromLeft (zona.getWidth() / 2).reduced (2, 2));
            botonClipEditar.setBounds (zona.reduced (2, 2));
        }

        if (panelPluginsVisible)
        {
            auto panel = areaPrincipal.reduced (24, 18);
            panel.removeFromTop (40);
            botonEscanear.setBounds (panel.removeFromTop (44).removeFromLeft (280).reduced (3, 3));
            botonCarpeta.setBounds (panel.removeFromTop (44).removeFromLeft (280).reduced (3, 3));
            selectorInstrumentos.setBounds (panel.removeFromTop (44).removeFromLeft (560).reduced (3, 3));
            selectorEfectos.setBounds (panel.removeFromTop (44).removeFromLeft (560).reduced (3, 3));
            auto fila = panel.removeFromTop (48);
            botonCargarPlugin.setBounds (fila.removeFromLeft (200).reduced (3, 3));
            botonQuitarPlugin.setBounds (fila.removeFromLeft (200).reduced (3, 3));
            etiquetaPlugin.setBounds (panel.removeFromTop (64).reduced (4, 4));
        }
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
        if (! areaPrincipal.contains (p) || panelPluginsVisible)
            return;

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
                 && areaPrincipal.contains (e.getPosition())
                 && ! panelPluginsVisible)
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
    int pasoActual() const { return (int) (muestrasTocadas.load() / muestrasPorPaso()) % 16; }
    double muestrasPorPaso() const
    {
        return muestreoActual.load() * 60.0 / tempo.load() / 4.0;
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
                                 "\u266b", "\u2699", "\u26a1", "?" };
        for (int i = 0; i < 8; ++i)
        {
            const auto* nombre = menus[i];
            auto* b = new juce::TextButton (juce::String::fromUTF8 (iconos[i]));
            b->setTooltip (juce::String ("Menu ") + nombre);
            b->onClick = [this, nombre] { mensaje = nombre; repaint(); };
            addAndMakeVisible (b);
            botonesMenu.add (b);
        }

        const char* temas[] = { "Tema: Turquesa", "Tema: Bosque", "Tema: Oceano",
                                "Tema: Atardecer", "Tema: Neon", "Tema: Dorado",
                                "Tema: Minimalista", "Tema: Estudio realista" };
        for (int i = 0; i < 8; ++i)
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

        botonAyuda.setButtonText ("?");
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
        for (int i = 0; i < 5; ++i)
        {
            auto* b = new juce::TextButton (subvistas[i]);
            b->setClickingTogglesState (true);
            b->setRadioGroupId (1002);
            b->setTooltip ("Disponible en los tres modos");
            b->onClick = [this, i]
            {
                subvista = (Subvista) i;
                resized();
                repaint();
            };
            addAndMakeVisible (b);
            botonesSubvista.add (b);
        }
        botonesSubvista[0]->setToggleState (true, juce::dontSendNotification);

        botonPlay.setButtonText (juce::String::fromUTF8 ("\u25b6"));
        botonPlay.setTooltip ("Reproducir o detener el proyecto");
        botonPlay.onClick = [this]
        {
            tocando = ! tocando;
            if (! tocando)
                muestrasTocadas = 0;
            botonPlay.setButtonText (juce::String::fromUTF8 (tocando ? "\u25a0" : "\u25b6"));
            repaint();
        };
        addAndMakeVisible (botonPlay);

        botonGrabarAudio.setButtonText ("Grabar Audio");
        botonGrabarAudio.setTooltip ("Grabar voz o instrumento con el microfono");
        botonGrabarAudio.setClickingTogglesState (true);
        botonGrabarAudio.onClick = [this]
        {
            grabando = botonGrabarAudio.getToggleState();
            mensaje = grabando ? "Grabando audio con cuenta de entrada..."
                               : "Audio guardado en el proyecto";
            repaint();
        };
        addAndMakeVisible (botonGrabarAudio);

        botonGrabarMidi.setButtonText ("Grabar MIDI");
        botonGrabarMidi.setTooltip ("Grabar notas de un teclado MIDI");
        botonGrabarMidi.setClickingTogglesState (true);
        botonGrabarMidi.onClick = [this]
        {
            grabando = botonGrabarMidi.getToggleState();
            mensaje = grabando ? "Grabando MIDI, toca tu teclado..."
                               : "Notas MIDI guardadas en el proyecto";
            repaint();
        };
        addAndMakeVisible (botonGrabarMidi);

        botonMetronomo.setButtonText ("Metronomo");
        botonMetronomo.setTooltip ("Clic de guia al tempo");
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

        botonPlugins.setButtonText ("Instrumentos / Efectos VST3");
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
        botonExplorador.setTooltip ("Panel lateral de instrumentos, efectos y VST3: "
                                    "arrastra hacia las pistas o el mezclador");
        botonExplorador.setClickingTogglesState (true);
        botonExplorador.onClick = [this]
        {
            exploradorVisible = botonExplorador.getToggleState();
            repaint();
        };
        addAndMakeVisible (botonExplorador);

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

        // Botones por pista: Silenciar / Solo / Efectos.
        for (int i = 0; i < 16; ++i)
        {
            std::array<juce::TextButton*, 4> trio {};
            const char* textos[] = { "Silenciar", "Solo", "Efectos", "\u270e" };
            for (int k = 0; k < 4; ++k)
            {
                auto* b = new juce::TextButton (k == 3
                    ? juce::String::fromUTF8 (textos[k]) : juce::String (textos[k]));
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

        botonClipPlay.setButtonText (juce::String::fromUTF8 ("\u25b6"));
        botonClipPlay.setTooltip ("Reproducir clip");
        botonClipPlay.onClick = [this]
        {
            if (clipSeleccionado.x >= 0)
            {
                pistas[(size_t) clipSeleccionado.y].clips[(size_t) clipSeleccionado.x] = true;
                if (! tocando)
                    botonPlay.triggerClick();
            }
            repaint();
        };
        addAndMakeVisible (botonClipPlay);

        botonClipStop.setButtonText (juce::String::fromUTF8 ("\u25a0"));
        botonClipStop.setTooltip ("Detener clip");
        botonClipStop.onClick = [this]
        {
            if (clipSeleccionado.x >= 0)
                pistas[(size_t) clipSeleccionado.y].clips[(size_t) clipSeleccionado.x] = false;
            repaint();
        };
        addAndMakeVisible (botonClipStop);

        botonClipEditar.setButtonText (juce::String::fromUTF8 ("\u270e"));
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
        ventana->enterModalState (true,
            juce::ModalCallbackFunction::create ([this, ventana] (int resultado)
            {
                if (resultado == 1)
                {
                    const auto nuevo = ventana->getTextEditorContents ("nombre").trim();
                    if (nuevo.isNotEmpty()
                        && juce::isPositiveAndBelow (pistaSeleccionada, (int) pistas.size()))
                    {
                        pistas[(size_t) pistaSeleccionada].nombre = nuevo;
                        mensaje = "Pista renombrada: " + nuevo;
                    }
                }
                delete ventana;
                repaint();
            }), false);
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

    void actualizarVisibilidad()
    {
        botonEscanear.setVisible (panelPluginsVisible);
        botonCarpeta.setVisible (panelPluginsVisible);
        selectorInstrumentos.setVisible (panelPluginsVisible);
        selectorEfectos.setVisible (panelPluginsVisible);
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
        pintarBoton (&botonPlay);
        pintarBoton (&botonGrabarAudio);
        pintarBoton (&botonGrabarMidi);
        pintarBoton (&botonMetronomo);
        pintarBoton (&botonPlugins);
        pintarBoton (&botonExplorador);
        pintarBoton (&botonAyuda);
        pintarBoton (&botonLetra);
        pintarBoton (&botonClipPlay);
        pintarBoton (&botonClipStop);
        pintarBoton (&botonClipEditar);
        pintarBoton (&botonEscanear);
        pintarBoton (&botonCarpeta);
        pintarBoton (&botonCargarPlugin);
        pintarBoton (&botonQuitarPlugin);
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
            g.setFont (juce::FontOptions (fuente (22.0f), juce::Font::bold));
            g.drawText (pista.nombre,
                        tarjeta.withTrimmedLeft (72).withWidth (210),
                        juce::Justification::centredLeft, false);
            auto onda = tarjeta.withTrimmedLeft (300).withTrimmedRight (362)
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

    void pintarCuadricula (juce::Graphics& g, const jzare::Tema& tema,
                           juce::Rectangle<int> area)
    {
        tituloVista (g, tema, area,
                     "Clip en vivo (Semilla): toca un clip y usa Reproducir / Detener / Editar");
        const int anchoNombre = 130;
        const int altoFila = area.getHeight() / juce::jmax (1, (int) pistas.size());
        const int anchoCelda = (area.getWidth() - anchoNombre) / 6;
        for (size_t f = 0; f < pistas.size(); ++f)
        {
            auto fila = area.removeFromTop (altoFila);
            g.setColour (pistas[f].color);
            g.fillRect (fila.removeFromLeft (6).reduced (0, 8));
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (16.0f), juce::Font::bold));
            g.drawText (pistas[f].nombre, fila.removeFromLeft (anchoNombre - 6),
                        juce::Justification::centredLeft, false);
            for (int c = 0; c < 6; ++c)
            {
                auto celda = fila.removeFromLeft (anchoCelda).reduced (4, 6);
                const bool activo = pistas[f].clips[(size_t) c];
                const bool elegido = clipSeleccionado == juce::Point<int> (c, (int) f);
                g.setColour (activo ? pistas[f].color : tema.fondo);
                g.fillRoundedRectangle (celda.toFloat(), 10.0f);
                g.setColour (elegido ? tema.texto
                             : c == pasoActual() % 6 ? tema.acento : tema.textoSuave);
                g.drawRoundedRectangle (celda.toFloat(), 10.0f, elegido ? 3.0f : 1.4f);
                g.setColour (activo ? juce::Colours::white : tema.textoSuave);
                g.setFont (juce::FontOptions (fuente (17.0f), juce::Font::bold));
                g.drawText (activo ? ">" : ".", celda,
                            juce::Justification::centred, false);
            }
        }
    }

    juce::Point<int> celdaCuadricula (juce::Point<int> p) const
    {
        auto area = areaPrincipal.reduced (16, 12);
        area.removeFromTop (26);
        const int anchoNombre = 130;
        const int altoFila = area.getHeight() / juce::jmax (1, (int) pistas.size());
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
        tituloVista (g, tema, area, titulo);
        const int anchoNombre = 130;
        const int altoFila = area.getHeight() / juce::jmax (1, (int) pistas.size());
        for (size_t f = 0; f < pistas.size(); ++f)
        {
            auto fila = area.removeFromTop (altoFila);
            g.setColour (pistas[f].color);
            g.fillRect (fila.removeFromLeft (6).reduced (0, 8));
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (16.0f), juce::Font::bold));
            g.drawText (pistas[f].nombre, fila.removeFromLeft (anchoNombre - 6),
                        juce::Justification::centredLeft, false);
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
        const int anchoNombre = 130;
        const int altoFila = area.getHeight() / juce::jmax (1, (int) pistas.size());
        const int anchoCelda = (area.getWidth() - anchoNombre) / 16;
        for (size_t f = 0; f < pistas.size(); ++f)
        {
            auto fila = area.removeFromTop (altoFila);
            g.setColour (pistas[f].color);
            g.fillRect (fila.removeFromLeft (6).reduced (0, 8));
            g.setColour (tema.texto);
            g.setFont (juce::FontOptions (fuente (16.0f), juce::Font::bold));
            g.drawText (pistas[f].nombre, fila.removeFromLeft (anchoNombre - 6),
                        juce::Justification::centredLeft, false);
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
        const int anchoNombre = 130;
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
        tituloVista (g, tema, area, "Piano Roll: notas del patron");
        const int filas = 12;
        const int altoFila = area.getHeight() / filas;
        const int anchoCelda = area.getWidth() / 16;
        const auto colorNota = juce::isPositiveAndBelow (pistaSeleccionada, (int) pistas.size())
                                   ? pistas[(size_t) pistaSeleccionada].color
                                   : tema.acento;
        for (int n = 0; n < filas; ++n)
        {
            auto fila = area.removeFromTop (altoFila);
            const bool teclaNegra = (n % 12 == 1 || n % 12 == 3 || n % 12 == 6
                                     || n % 12 == 8 || n % 12 == 10);
            for (int s = 0; s < 16; ++s)
            {
                auto celda = fila.removeFromLeft (anchoCelda).reduced (1, 1);
                const bool hayNota = (s * 2 + n) % 7 == 0;
                g.setColour (hayNota ? colorNota
                             : teclaNegra ? tema.fondo.darker (0.08f) : tema.fondo);
                g.fillRect (celda);
            }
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
            // Ranura de efectos
            auto ranura = fila.removeFromRight (190).reduced (4, 8);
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
            auto ranura = copia.removeFromRight (190);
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
        return areaPrincipal.withLeft (areaPrincipal.getRight() - 310);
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

    void pintarPanelPlugins (juce::Graphics& g, const jzare::Tema& tema)
    {
        auto panel = areaPrincipal.reduced (24, 18);
        g.setColour (tema.panel);
        g.fillRoundedRectangle (panel.toFloat(), 14.0f);
        g.setColour (tema.acento);
        g.drawRoundedRectangle (panel.toFloat(), 14.0f, 2.0f);
        g.setColour (tema.texto);
        g.setFont (juce::FontOptions (fuente (20.0f), juce::Font::bold));
        g.drawText ("Instrumentos / Efectos VST3 - instalar y cargar",
                    panel.withHeight (40).translated (14, 4),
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
        g.setFont (juce::FontOptions (fuente (12.0f)));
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
                if (metronomo && paso % 4 == 0 && dentroDelPaso < muestreoActual * 0.045)
                {
                    const double t = dentroDelPaso / muestreoActual.load();
                    const double f = (paso % 16 == 0) ? 1560.0 : 1040.0;
                    senal = (float) (std::sin (2.0 * juce::MathConstants<double>::pi * f * t)
                                     * std::exp (-t * 90.0) * 0.5);
                }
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
    juce::TooltipWindow consejos { this, 600 };
    Modo modo = Modo::principiante;
    Subvista subvista = Subvista::cuadricula;
    int indiceTema = 0;
    float escalaLetra = 1.0f;
    int pistaSeleccionada = 0;
    juce::Point<int> clipSeleccionado { -1, -1 };
    juce::String mensaje = "Jzare DAW 0.3.2 - listo";
    std::vector<Pista> pistas;

    std::atomic<bool> tocando { false };
    std::atomic<bool> grabando { false };
    std::atomic<bool> metronomo { true };
    std::atomic<float> tempo { 120.0f };
    std::atomic<float> gananciaMaster { 0.85f };
    std::atomic<float> nivelMaster { 0.0f };
    std::atomic<float> muestreoActual { 44100.0f };
    std::atomic<long long> muestrasTocadas { 0 };

    std::vector<juce::Point<float>> puntosAutomatizacion {
        { 0.0f, 0.65f }, { 0.3f, 0.85f }, { 0.55f, 0.45f },
        { 0.8f, 0.9f }, { 1.0f, 0.7f }
    };
    int arrastrandoPunto = -1;

    juce::Rectangle<int> areaSuperior, areaPrincipal, areaAutomatizacion,
                         areaMaster, areaEstado;

    juce::Label titulo, etiquetaTempo, etiquetaPosicion, etiquetaMaster,
                etiquetaPlugin;
    juce::ComboBox selectorTema, selectorInstrumentos, selectorEfectos;
    juce::TextButton botonVerticalHorizontal, botonPlay, botonGrabarAudio,
                     botonGrabarMidi, botonMetronomo, botonPlugins, botonAyuda,
                     botonLetra, botonAgregarPista, botonEliminarPista,
                     botonRenombrarPista, botonClipPlay, botonClipStop,
                     botonClipEditar, botonEscanear, botonCarpeta,
                     botonCargarPlugin, botonQuitarPlugin, botonExplorador;
    juce::OwnedArray<juce::TextButton> botonesMenu, botonesModo, botonesSubvista;
    std::vector<std::array<juce::TextButton*, 4>> botonesPista;
    juce::OwnedArray<juce::TextButton> duenosBotonesPista;
    juce::Slider sliderTempo, sliderMaster;

    bool panelPluginsVisible = false;
    bool exploradorVisible = false;
    juce::String arrastrePlugin;
    juce::Point<int> posicionArrastre;
    int fuentePlugin = 0;
    juce::AudioPluginFormatManager gestorFormatos;
    juce::KnownPluginList listaPlugins;
    std::unique_ptr<juce::AudioPluginInstance> pluginCargado;
    std::unique_ptr<VentanaPlugin> ventanaPlugin;
    std::unique_ptr<juce::FileChooser> selectorCarpeta;
    juce::CriticalSection candadoPlugin;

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
    const juce::String getApplicationVersion() override { return "0.3.2"; }

    void initialise (const juce::String&) override
    {
        ventana = std::make_unique<MainWindow> (getApplicationName());
    }

    void shutdown() override { ventana.reset(); }

private:
    std::unique_ptr<MainWindow> ventana;
};

START_JUCE_APPLICATION (JzareDawApplication)
