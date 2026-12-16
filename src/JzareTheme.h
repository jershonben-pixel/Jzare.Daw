#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Temas visuales de Jzare. El predeterminado es Negro arena (logo oficial),
// como los plugins Jzare Pack y Jzare VST Granular.
// La descripción detallada de cada tema está en docs/TEMAS.md.
namespace jzare
{

struct Tema
{
    const char* nombre;
    juce::Colour fondo;
    juce::Colour panel;
    juce::Colour acento;
    juce::Colour acentoSecundario;
    juce::Colour texto;
    juce::Colour textoSuave;
    juce::Colour tornillo;
};

inline const Tema& temaNegroArena()
{
    // Predeterminado: combina con el logo oficial negro sobre arena.
    static const Tema tema { "Negro arena",
                             juce::Colour (0xfff3ead9), juce::Colour (0xfffffaf0),
                             juce::Colour (0xff141414), juce::Colour (0xff8a6b46),
                             juce::Colour (0xff1a1712), juce::Colour (0xff7a6f5c),
                             juce::Colour (0xffc9b896) };
    return tema;
}

inline const Tema& temaBlancoTurquesaVST3()
{
    static const Tema tema { "Blanco turquesa VST3",
                             juce::Colour (0xfff2f7f7), juce::Colour (0xffffffff),
                             juce::Colour (0xff12b5a5), juce::Colour (0xff0e7c86),
                             juce::Colour (0xff173a3a), juce::Colour (0xff5d7a7a),
                             juce::Colour (0xffb9c9c9) };
    return tema;
}

inline const Tema& temaBosque()
{
    static const Tema tema { "Bosque",
                             juce::Colour (0xff10241a), juce::Colour (0xff1b3a2a),
                             juce::Colour (0xff7bc96f), juce::Colour (0xfff2c14e),
                             juce::Colour (0xffeaf5e6), juce::Colour (0xffa9c4a4),
                             juce::Colour (0xff8a6b46) };
    return tema;
}

inline const Tema& temaOceano()
{
    static const Tema tema { "Oceano",
                             juce::Colour (0xff06283d), juce::Colour (0xff0b3d5c),
                             juce::Colour (0xff22c3d6), juce::Colour (0xffff8a75),
                             juce::Colour (0xffeaf9ff), juce::Colour (0xff9fd3e8),
                             juce::Colour (0xffcfe8ef) };
    return tema;
}

inline const Tema& temaAtardecer()
{
    static const Tema tema { "Atardecer",
                             juce::Colour (0xff2b1836), juce::Colour (0xff40234d),
                             juce::Colour (0xffff9e57), juce::Colour (0xffff5d8f),
                             juce::Colour (0xfffff1e6), juce::Colour (0xffd9b8c9),
                             juce::Colour (0xffc98a5a) };
    return tema;
}

inline const Tema& temaNeon()
{
    static const Tema tema { "Neon",
                             juce::Colour (0xff070812), juce::Colour (0xff10101f),
                             juce::Colour (0xff00f0d4), juce::Colour (0xffff2fb3),
                             juce::Colour (0xffe8f6ff), juce::Colour (0xff8fa3c8),
                             juce::Colour (0xff3a3f66) };
    return tema;
}

inline const Tema& temaDorado()
{
    static const Tema tema { "Dorado",
                             juce::Colour (0xff171310), juce::Colour (0xff241d16),
                             juce::Colour (0xffd4af37), juce::Colour (0xffa87f24),
                             juce::Colour (0xfff7ecd2), juce::Colour (0xffc9b48a),
                             juce::Colour (0xffd4af37) };
    return tema;
}

inline const Tema& temaMinimalista()
{
    static const Tema tema { "Minimalista",
                             juce::Colour (0xfff7f7f5), juce::Colour (0xffffffff),
                             juce::Colour (0xff222222), juce::Colour (0xff888888),
                             juce::Colour (0xff1a1a1a), juce::Colour (0xff777777),
                             juce::Colour (0xffdddddd) };
    return tema;
}

inline const Tema& temaEstudioRealista()
{
    // Cuarto de estudio de fondo; consola de madera y metal con
    // tornillos de latón visibles en el mezclador.
    static const Tema tema { "Estudio realista",
                             juce::Colour (0xff2a2019), juce::Colour (0xff3b2d21),
                             juce::Colour (0xffc98f4e), juce::Colour (0xff12b5a5),
                             juce::Colour (0xfff3e9dc), juce::Colour (0xffcbb69c),
                             juce::Colour (0xffb08d57) };
    return tema;
}

} // namespace jzare
