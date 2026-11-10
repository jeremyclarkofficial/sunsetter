// Walks the Faust UI description of Sunsetter.dsp and records every control
// (label, group, range, default, unit, menu items) so the JUCE plugin can
// create matching host parameters automatically.
#pragma once

#include <cctype>
#include <map>
#include <string>
#include <vector>

struct FaustParam
{
    std::string id;       // e.g. "L_PreDelay", "HarmonicDrive"  (matches Layout.h)
    std::string name;     // e.g. "L Pre-Delay", "Harmonic Drive" (shown in the DAW)
    FAUSTFLOAT* zone = nullptr;
    float init = 0, min = 0, max = 1, step = 0;
    std::string unit;
    std::vector<std::string> menu;   // non-empty for [style:menu{...}] controls
};

class ParamCollector : public UI
{
public:
    std::vector<FaustParam> params;

    void openTabBox (const char* l) override        { groups.push_back (l); }
    void openHorizontalBox (const char* l) override { groups.push_back (l); }
    void openVerticalBox (const char* l) override   { groups.push_back (l); }
    void closeBox() override                        { if (! groups.empty()) groups.pop_back(); }

    void addButton (const char*, FAUSTFLOAT*) override {}
    void addCheckButton (const char*, FAUSTFLOAT*) override {}
    void addVerticalSlider (const char* l, FAUSTFLOAT* z, FAUSTFLOAT i, FAUSTFLOAT lo, FAUSTFLOAT hi, FAUSTFLOAT s) override   { add (l, z, i, lo, hi, s); }
    void addHorizontalSlider (const char* l, FAUSTFLOAT* z, FAUSTFLOAT i, FAUSTFLOAT lo, FAUSTFLOAT hi, FAUSTFLOAT s) override { add (l, z, i, lo, hi, s); }
    void addNumEntry (const char* l, FAUSTFLOAT* z, FAUSTFLOAT i, FAUSTFLOAT lo, FAUSTFLOAT hi, FAUSTFLOAT s) override         { add (l, z, i, lo, hi, s); }
    void addHorizontalBargraph (const char*, FAUSTFLOAT*, FAUSTFLOAT, FAUSTFLOAT) override {}
    void addVerticalBargraph (const char*, FAUSTFLOAT*, FAUSTFLOAT, FAUSTFLOAT) override {}
    void addSoundfile (const char*, const char*, Soundfile**) override {}

    void declare (FAUSTFLOAT* zone, const char* key, const char* val) override
    {
        if (zone != nullptr) meta[zone][key] = val;
    }

private:
    std::vector<std::string> groups;
    std::map<FAUSTFLOAT*, std::map<std::string, std::string>> meta;

    static std::string alnum (const std::string& s)
    {
        std::string out;
        for (char c : s) if (std::isalnum ((unsigned char) c)) out += c;
        return out;
    }

    static bool isBand (const std::string& g) { return g == "L" || g == "LM" || g == "HM" || g == "H"; }

    // "menu{'Room':0;'Plate':1;...}" -> {"Room", "Plate", ...}
    static std::vector<std::string> parseMenu (const std::string& style)
    {
        std::vector<std::string> items;
        if (style.rfind ("menu", 0) != 0) return items;
        size_t p = 0;
        while ((p = style.find ('\'', p)) != std::string::npos)
        {
            auto q = style.find ('\'', p + 1);
            if (q == std::string::npos) break;
            items.push_back (style.substr (p + 1, q - p - 1));
            p = style.find (';', q);
            if (p == std::string::npos) break;
        }
        return items;
    }

    void add (const char* label, FAUSTFLOAT* zone, float init, float lo, float hi, float step)
    {
        FaustParam p;
        const std::string l = label;
        const std::string group = groups.empty() ? "" : groups.back();
        p.id   = isBand (group) ? group + "_" + alnum (l) : alnum (l);
        p.name = isBand (group) ? group + " " + l : l;
        p.zone = zone; p.init = init; p.min = lo; p.max = hi; p.step = step;
        auto& m = meta[zone];
        if (m.count ("unit"))  p.unit = m["unit"];
        if (m.count ("style")) p.menu = parseMenu (m["style"]);
        params.push_back (p);
    }
};
