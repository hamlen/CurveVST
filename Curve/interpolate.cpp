#include "interpolate.h"
#include "pluginterfaces/base/ibstream.h"
#include "base/source/fstreamer.h"
#include "Curve.h"
#include <cmath>
#include <algorithm>

ParamValue interpolate(int32 x0, ParamValue y0, int32 x1, ParamValue y1, int32 x)
{
	if (x0 == x1)
	{
		return (x >= x1) ? y1 : y0;
	}
	else
	{
		const ParamValue y = y0 + (y1 - y0) * (((ParamValue)x - (ParamValue)x0) / ((ParamValue)x1 - (ParamValue)x0));
		return constrain(y, y0);
	}
}

ParamValue curve_y(int32 n, const ParamValue* curve, ParamValue x)
{
	if (!(x > 0.)) x = 0.; else if (x > 1.) x = 1.; // maps NaN to 0
	ParamValue cp = x * (ParamValue)(n - 1);
	int32 cp1 = (int32)(cp + 0.5); // round to nearest int
	ParamValue y;
	if (std::fabs(cp - (ParamValue)cp1) <= small_double)
	{
		y = curve[cp1];
	}
	else
	{
		cp1 = (int32)cp;
		int32 cp2 = cp1 + 1;
		if (cp2 >= n) cp2 = n - 1;
		y = curve[cp1] + (curve[cp2] - curve[cp1]) * (cp - (ParamValue)cp1);
	}
	return constrain(y, 0.);
}

bool read_saved_state(IBStreamer& streamer, ParamValue* values)
{
	int32 n_in;
	if (!streamer.readInt32(n_in) || (n_in < 2))
		return false;

	ParamValue next[num_params];
	std::copy(values, values + num_params, next);

	if ((ParamID)n_in == num_curve_points)
	{
		if (!streamer.readDoubleArray(next, num_curve_points))
			return false;
	}
	else
	{
		// Resample the saved curve (n_in points spanning [0,1]) down/up to num_curve_points points, streaming
		// through the saved values once and keeping a two-value window.
		ParamValue a = 0., b = 0.;
		int32 ai = 0;          // index of the value held in a
		bool have_b = false;   // whether b holds the value at index ai+1
		if (!streamer.readDouble(a))
			return false;
		for (ParamID i = 0; i < num_curve_points; ++i)
		{
			const double p = (double)i * (double)(n_in - 1) / (double)num_intervals;
			int32 lo = (p >= (double)(n_in - 1)) ? n_in - 1 : (int32)p;
			for (; ai < lo; ++ai)
			{
				if (have_b) a = b;
				else if (!streamer.readDouble(a)) return false;
				have_b = false;
			}
			const double frac = p - (double)lo;
			ParamValue y = a;
			if ((frac > 0.) && (ai < n_in - 1))
			{
				if (!have_b)
				{
					if (!streamer.readDouble(b)) return false;
					have_b = true;
				}
				y = a + (b - a) * frac;
			}
			next[i] = y;
		}

		// Skip the unread remainder of the saved curve.
		const int64 read_so_far = (int64)ai + 1 + (have_b ? 1 : 0);
		for (int64 remaining = ((int64)n_in - read_so_far) * (int64)sizeof(double); remaining > 0; )
		{
			const uint32 chunk = (uint32)std::min<int64>(remaining, 1LL << 20);
			if (!streamer.skip(chunk))
				return false;
			remaining -= chunk;
		}
	}

	// Curved-parameter (in,out) pairs.  A state that stops early (e.g., saved by an older version) is accepted.
	for (ParamID i = 0; i < num_curved_params; ++i)
	{
		if (!streamer.readDoubleArray(&next[num_curve_points + 2 * i], 2))
			break;
	}

	for (ParamID i = 0; i < num_params; ++i)
		values[i] = constrain(next[i], values[i]);

	return true;
}
