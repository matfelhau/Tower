// LYD. Alle lyder lages her, uten lydfiler: toner som glir og dør ut, og støy gjennom et filter.
#include "TowerCore.h"
#include <algorithm>

namespace tower
{
void Audio::tone(double f, double d, Wave w, double v, double to, double delay)
{
	if (voices.size() < 48) voices.push_back({w, f, to, d, v, delay, 0, 0, 0, 0, 0, 0});
}

void Audio::noise(double d, double v, double f)
{
	if (voices.size() < 48) voices.push_back({Noise, f, f, d, v, 0, 0, 0, 0, 0, 0, 0});
}

void Audio::play(Sfx s)
{
	std::lock_guard<std::mutex> g(lock);
	if (muted) return;
	switch (s)
	{
	case Sfx::Swing: noise(.12, .3, 1400); break;
	case Sfx::Hit: noise(.1, .6, 500); tone(170, .1, Square, .08, 60); break;
	case Sfx::Shot: tone(700, .12, Triangle, .12, 240); break;
	case Sfx::Magic: tone(320, .22, Sine, .2, 760); break;
	case Sfx::Dash: noise(.18, .35, 700); break;
	case Sfx::Hurt: tone(130, .3, Saw, .18, 45); noise(.2, .5, 300); break;
	case Sfx::Bone: for (int i = 0; i < 4; i++) { const double f = 500 + rng.next() * 700; tone(f, .06, Triangle, .12, f, i * .045); } break;
	case Sfx::Soul: tone(620, .3, Sine, .1, 940); break;
	case Sfx::Bell: tone(98, 2.6, Sine, .25, 96); tone(198, 2.6, Sine, .12, 194); tone(270, 2.6, Sine, .09, 265); tone(529, 2.6, Sine, .03, 518); break;
	case Sfx::Fall: tone(420, .7, Sine, .1, 60); break;
	case Sfx::Boom: noise(.2, .4, 260); break;
	case Sfx::Click: tone(420, .05, Triangle, .08, 300); break;
	}
}

void Audio::render(float* out, int frames, int channels, int rate)
{
	std::lock_guard<std::mutex> g(lock);
	const double dt = 1. / rate;
	for (int i = 0; i < frames; i++)
	{
		double sum = 0;
		for (Voice& v : voices)
		{
			if (v.delay > 0) { v.delay -= dt; continue; }
			const double k = v.t / v.dur;
			if (k >= 1) continue;
			if (v.w == Noise)
			{
				// Båndpass, Q = 1
				const double w = Tau * v.f0 * dt, a = std::sin(w) / 2, x = rng.next() * 2 - 1, n = 1 + a;
				const double y = (a * x - a * v.in2 + 2 * std::cos(w) * v.z1 - (1 - a) * v.z2) / n;
				v.in2 = v.in1; v.in1 = x; v.z2 = v.z1; v.z1 = y;
				sum += y * v.vol * (1 - k);
			}
			else
			{
				v.phase += v.f0 * std::pow(v.f1 / v.f0, k) * dt;
				v.phase -= std::floor(v.phase);
				const double q = v.phase, s = v.w == Sine ? std::sin(q * Tau) : v.w == Square ? (q < .5 ? 1 : -1) : v.w == Saw ? q * 2 - 1 : 1 - 4 * std::fabs(q - .5);
				sum += s * v.vol * std::pow(.001 / v.vol, k);
			}
			v.t += dt;
		}
		const float o = static_cast<float>(std::tanh(sum));
		for (int c = 0; c < channels; c++) *out++ = o;
	}
	voices.erase(std::remove_if(voices.begin(), voices.end(), [](const Voice& v) { return v.t >= v.dur; }), voices.end());
}
}
