#include <juce_gui_basics/juce_gui_basics.h>

#include "JzareTheme.h"

// Esqueleto inicial de Jzare DAW (etapa 1).
// La interfaz predeterminada es Blanco turquesa VST3, como los plugins
// Jzare Pack y Jzare VST Granular. Las funciones de producción se
// construyen por etapas sobre esta base.
class MainComponent final : public juce::Component
{
public:
    MainComponent()
    {
        setSize (1280, 800);
    }

    void paint (juce::Graphics& g) override
    {
        const auto& tema = jzare::temaBlancoTurquesaVST3();
        g.fillAll (tema.fondo);

        auto area = getLocalBounds().reduced (24);
        g.setColour (tema.panel);
        g.fillRoundedRectangle (area.toFloat(), 16.0f);
        g.setColour (tema.acento);
        g.drawRoundedRectangle (area.toFloat(), 16.0f, 2.0f);

        // Tornillos en las esquinas del panel, como en los VST3.
        const auto r = 7.0f;
        const juce::Point<float> esquinas[] = {
            { (float) area.getX() + 16.0f, (float) area.getY() + 16.0f },
            { (float) area.getRight() - 16.0f, (float) area.getY() + 16.0f },
            { (float) area.getX() + 16.0f, (float) area.getBottom() - 16.0f },
            { (float) area.getRight() - 16.0f, (float) area.getBottom() - 16.0f }
        };
        for (const auto& c : esquinas)
        {
            g.setColour (tema.tornillo);
            g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
            g.setColour (tema.textoSuave);
            g.drawLine (c.x - r + 2.0f, c.y, c.x + r - 2.0f, c.y, 1.6f);
        }

        g.setColour (tema.texto);
        g.setFont (juce::FontOptions (44.0f, juce::Font::bold));
        g.drawText ("Jzare DAW", area.removeFromTop (90),
                    juce::Justification::centred, false);

        g.setColour (tema.acentoSecundario);
        g.setFont (juce::FontOptions (20.0f));
        g.drawText ("Donde la improvisacion y la estructura conviven",
                    area.removeFromTop (40), juce::Justification::centred, false);

        g.setColour (tema.textoSuave);
        g.setFont (juce::FontOptions (16.0f));
        g.drawText ("Etapa 1: estructura del proyecto. Las funciones de "
                    "produccion se construyen por etapas.",
                    area, juce::Justification::centred, true);
    }

    void resized() override {}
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
    const juce::String getApplicationVersion() override { return "0.1.0"; }

    void initialise (const juce::String&) override
    {
        ventana = std::make_unique<MainWindow> (getApplicationName());
    }

    void shutdown() override { ventana.reset(); }

private:
    std::unique_ptr<MainWindow> ventana;
};

START_JUCE_APPLICATION (JzareDawApplication)
