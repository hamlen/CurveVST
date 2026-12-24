#pragma once

#include "public.sdk/source/vst/vstaudioeffect.h"
#include <cmath>

using namespace Steinberg;
using namespace Steinberg::Vst;
namespace Steinberg { class IBStreamer; }

constexpr ParamValue small_double = 0.00001;

ParamValue interpolate(int32 x0, ParamValue y0, int32 x1, ParamValue y1, int32 x);
ParamValue curve_y(int32 n, const ParamValue* curve, ParamValue x);
bool read_saved_state(IBStreamer& streamer, ParamValue* values);

static inline ParamValue constrain(ParamValue v, ParamValue fallback)
{
	if (std::isnan(v)) return fallback;
	return (v < 0.) ? 0. : (v > 1.) ? 1. : v;
}
