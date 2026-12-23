#pragma once
#include <vector>

// Lo que un preset no menciona vuelve a su valor inicial.
struct PresetValue { const char* id; float value; };
struct Preset { const char* name; std::vector<PresetValue> values; };

inline const std::vector<Preset>& getPresets()
{
    static const std::vector<Preset> presets {
        { "Voz natural", { { "mix", 22.f }, { "decay", 1.6f }, { "size", 40.f }, { "pre", 30.f }, { "lowcut", 200.f }, { "comp", 25.f }, { "duck", 25.f } } },
        { "Voz balada", { { "mix", 32.f }, { "decay", 3.4f }, { "size", 75.f }, { "pre", 55.f }, { "warmth", 55.f }, { "lowcut", 220.f }, { "mid", -2.f }, { "comp", 30.f }, { "duck", 45.f } } },
        { "Voz intima", { { "mix", 16.f }, { "decay", 0.8f }, { "size", 18.f }, { "pre", 12.f }, { "warmth", 65.f }, { "lowcut", 180.f }, { "width", 75.f }, { "comp", 30.f } } },
        { "Voz brillante pop", { { "mix", 26.f }, { "decay", 2.1f }, { "size", 45.f }, { "pre", 40.f }, { "warmth", 20.f }, { "lowcut", 300.f }, { "high", 3.f }, { "comp", 40.f }, { "duck", 40.f } } },
        { "Voz con delay", { { "mix", 20.f }, { "decay", 1.8f }, { "size", 45.f }, { "pre", 25.f }, { "lowcut", 220.f }, { "duck", 40.f }, { "sync", 3.f }, { "dfb", 30.f }, { "dtone", 40.f }, { "dlevel", 22.f } } },
        { "Voz rap", { { "mix", 14.f }, { "decay", 0.7f }, { "size", 15.f }, { "pre", 20.f }, { "lowcut", 300.f }, { "comp", 45.f }, { "duck", 35.f }, { "dtime", 110.f }, { "dfb", 10.f }, { "dlevel", 10.f } } },
        { "Voz saturada", { { "mix", 26.f }, { "decay", 1.7f }, { "size", 40.f }, { "pre", 30.f }, { "lowcut", 250.f }, { "duck", 40.f }, { "sdrive", 45.f }, { "stone", 45.f }, { "smix", 60.f }, { "sorder", 0.f } } },
        { "Bater\xc3\xad" "a a\xc3\xb1os 80", { { "mix", 42.f }, { "size", 60.f }, { "pre", 0.f }, { "warmth", 25.f }, { "eighties", 1.f }, { "gate", 280.f }, { "comp", 45.f }, { "sdrive", 25.f }, { "smix", 40.f } } },
        { "Bater\xc3\xad" "a sala", { { "mix", 22.f }, { "decay", 0.9f }, { "size", 25.f }, { "pre", 5.f }, { "lowcut", 150.f }, { "comp", 30.f } } },
        { "Voz angelical (shimmer)", { { "mix", 34.f }, { "decay", 4.5f }, { "size", 80.f }, { "pre", 45.f }, { "lowcut", 260.f }, { "duck", 35.f }, { "shimmer", 50.f }, { "shtone", 45.f } } },
        { "Voz ancha con chorus", { { "mix", 28.f }, { "decay", 2.f }, { "size", 45.f }, { "pre", 30.f }, { "lowcut", 220.f }, { "duck", 30.f }, { "crate", 0.5f }, { "cdepth", 45.f }, { "cmix", 55.f } } },
        { "Lo-fi con nostalgia", { { "mix", 32.f }, { "decay", 1.8f }, { "size", 40.f }, { "lowcut", 220.f }, { "lbits", 7.f }, { "lwobble", 55.f }, { "lmix", 85.f } } },
        { "Ambiente enorme", { { "mix", 50.f }, { "decay", 9.f }, { "size", 100.f }, { "pre", 40.f }, { "warmth", 60.f }, { "motion", 80.f } } },
    };
    return presets;
}
