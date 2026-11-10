// Faust architecture file: wraps the code Faust generates from Sunsetter.dsp
// into a plain C++ class (SunsetterDSP). The JUCE side lives in PluginProcessor.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#ifndef FAUSTFLOAT
#define FAUSTFLOAT float
#endif

#include "faust/gui/UI.h"
#include "faust/gui/meta.h"
#include "faust/dsp/dsp.h"

<<includeIntrinsic>>
<<includeclass>>
