// LYD. Blander lydeffektene fra tower.bin. De lages av tools/sound/build.py.
#include "TowerCore.h"
#include <algorithm>

namespace tower
{
void Audio::load(const std::vector<std::vector<std::vector<float>>>& b)
{
	std::lock_guard<std::mutex> g(lock);
	bank = b;
	voices.clear();
}

/** Velger en annen variant enn sist og endrer tonehøyden litt, så gjentatte lyder ikke blir like. */
void Audio::play(Sfx s, double volume)
{
	std::lock_guard<std::mutex> g(lock);
	const size_t k = static_cast<size_t>(s);
	if (fxGain <= 0 || volume < .02 || k >= bank.size() || bank[k].empty()) return;
	if (std::count_if(voices.begin(), voices.end(), [&](const Voice& v) { return v.sfx == k && v.at < 1200; }) > 1 || voices.size() >= 32) return;
	int& prev = last[k];
	const int n = static_cast<int>(bank[k].size());
	prev = n < 2 ? 0 : (prev + rng.range(1, n - 1)) % n;
	const bool steady = s == Sfx::Bell || s == Sfx::Death || s == Sfx::Gate || s == Sfx::Unlock || s == Sfx::Learn;
	voices.push_back({k, static_cast<size_t>(prev), 0, steady ? 1 : .94 + rng.next() * .12, volume * (.88 + rng.next() * .12)});
}

void Audio::render(float* out, int frames, int channels, int rate)
{
	std::lock_guard<std::mutex> g(lock);
	const double step = static_cast<double>(Rate) / rate;
	auto sample = [](const std::vector<float>& a, double at) { const size_t i = static_cast<size_t>(at); const double f = at - static_cast<double>(i); return a[i] * (1 - f) + a[i + 1] * f; };
	const size_t loop = static_cast<size_t>(Sfx::Ambience);
	const std::vector<float>* amb = bank.size() > loop && !bank[loop].empty() && bank[loop][0].size() > 1 ? &bank[loop][0] : nullptr;
	for (int i = 0; i < frames; i++)
	{
		ambNow += (ambGain - ambNow) * .0004;
		double sum = 0;
		for (Voice& v : voices)
		{
			const std::vector<float>& a = bank[v.sfx][v.clip];
			if (v.at + 1 >= static_cast<double>(a.size())) continue;
			sum += sample(a, v.at) * v.volume;
			v.at += step * v.pitch;
		}
		sum *= fxGain;
		if (amb) { sum += sample(*amb, ambAt) * ambNow; ambAt += step; if (ambAt + 1 >= static_cast<double>(amb->size())) ambAt = 0; }
		const float o = static_cast<float>(std::tanh(sum * 1.8));
		for (int c = 0; c < channels; c++) *out++ = o;
	}
	voices.erase(std::remove_if(voices.begin(), voices.end(), [&](const Voice& v) { return v.at + 1 >= static_cast<double>(bank[v.sfx][v.clip].size()); }), voices.end());
}
}
