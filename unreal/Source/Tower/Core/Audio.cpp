// LYD. Blander effekter, musikk og bakgrunn fra sound.bin, som lages av tools/sound/build.py.
// Regelen her er at mye som skjer på en gang, ikke skal bli mye høyere: gjentatte lyder dempes, tett kamp trykkes ned,
// og en begrenser som ser litt fremover, tar toppene uten å forvrenge dem.
#include "TowerCore.h"
#include <atomic>
#include <cstring>
#include <thread>

namespace tower
{
namespace
{
constexpr const char* TrackNames[] = {"music_hub", "music_floor", "music_boss", "music_stair1", "music_cells", "music_queen", "music_choir", "music_tension", "music_stair2", "music_stair3", "music_stair4", "music_spree", "music_queen2", "music_choir1", "music_choir2", "music_choir3", "music_choir4", "music_choir5"};
// De første er låter, resten er lag som går i takt med en av dem
constexpr size_t Tension = 7, Climb = 8, Spree = 11, Water = 12, Singers = 13;
constexpr float Ceiling = .84f, Gain = 1.5f;
/** Hvor mye av lyden som sendes ut i rommet, og kortest tid mellom to av samme slag. */
struct Manner { double room = .22, gap = .05; };
Manner manner(Sfx s)
{
	switch (s)
	{
	case Sfx::Click: return {0, .03};
	case Sfx::Draw: case Sfx::Swing: case Sfx::Dash: case Sfx::Lunge: return {.14, .06};
	case Sfx::Magic: case Sfx::Hex: case Sfx::Soul: case Sfx::Freeze: case Sfx::Vanish: case Sfx::Lance: case Sfx::Harvest: case Sfx::Flame: case Sfx::Bones: case Sfx::Souls: return {.4, .06};
	case Sfx::Groan: case Sfx::Rattle: case Sfx::Whisper: case Sfx::Fade: case Sfx::Hush: return {.5, .35};
	case Sfx::Bell: case Sfx::Gate: case Sfx::Unlock: case Sfx::Learn: case Sfx::Death: case Sfx::Roar: case Sfx::FlameAll: case Sfx::BonesAll: case Sfx::SoulsAll: case Sfx::Curse: case Sfx::Bars: case Sfx::Cage: case Sfx::Friend: case Sfx::Fiend: case Sfx::Alarm: case Sfx::Seal: case Sfx::Ringer: case Sfx::Warden: case Sfx::Herald: case Sfx::Fallen: case Sfx::Spree: case Sfx::Blaze: case Sfx::Rampage: case Sfx::Cooled: case Sfx::Wave: case Sfx::Cleared: case Sfx::Queen: case Sfx::Rise: case Sfx::Maestro: case Sfx::Upgrade: case Sfx::Enchant: case Sfx::Legend: case Sfx::Named: case Sfx::Unnamed: case Sfx::Portal: return {.45, .3};
	default: return {};
	}
}
/** Lyder med tone holder tonen, så de passer til musikken. */
bool steady(Sfx s) { return s == Sfx::Bell || s == Sfx::Death || s == Sfx::Gate || s == Sfx::Unlock || s == Sfx::Learn || s == Sfx::Magic || s == Sfx::Hex || s == Sfx::Soul || s == Sfx::Freeze || s == Sfx::Candle || s == Sfx::Lance || s == Sfx::Harvest || (s >= Sfx::Flame && s <= Sfx::Curse) || s == Sfx::Friend || s == Sfx::Fiend || (s >= Sfx::Alarm && s <= Sfx::Rise) || (s >= Sfx::Maestro && s <= Sfx::Hush) || (s >= Sfx::Upgrade && s <= Sfx::Unnamed) || s == Sfx::Portal; }
/** Leser mellom prøvene langs en myk kurve. Rette streker ville lagt til en skarp sus. */
double sample(const Clip& c, double at, int ch, bool loop)
{
	const std::ptrdiff_t n = static_cast<std::ptrdiff_t>(c.frames()), i = static_cast<std::ptrdiff_t>(at);
	const double f = at - static_cast<double>(i);
	auto v = [&](std::ptrdiff_t k) -> double
	{
		if (loop) k = (k + n) % n; else if (k < 0 || k >= n) return 0;
		return c.a[static_cast<size_t>(k * c.channels + std::min(ch, c.channels - 1))] / 32768.;
	};
	const double a = v(i - 1), b = v(i), d = v(i + 1), e = v(i + 2);
	return b + .5 * f * (d - a + f * (2 * a - 5 * b + 4 * d - e + f * (3 * (b - d) + e - a)));
}
/** Pakker ut et klipp fra tools/sound/build.py: hver prøve er en gjetning ut fra de 16 foran, pluss bommen. Gir nøyaktig de samme prøvene tilbake. */
bool unpack(Clip& c, const u8* p, size_t size)
{
	constexpr size_t Order = 16, Block = 4096, Head = 1 + Order * 4;
	const size_t ch = static_cast<size_t>(c.channels), n = c.frames(), blocks = (n + Block - 1) / Block;
	if (size < blocks * ch * Head) return false;
	const u8* bits = p + blocks * ch * Head; const size_t end = (size - blocks * ch * Head) * 8; size_t at = 0;
	auto bit = [&] { const unsigned v = bits[at / 8] >> (7 - at % 8) & 1u; at++; return v; };
	std::array<std::array<std::int32_t, Order + Block>, 2> past{};
	for (size_t b = 0; b < blocks; b++) for (size_t q = 0; q < ch; q++, p += Head)
	{
		const unsigned k = p[0];
		std::array<std::int32_t, Order> w; std::memcpy(w.data(), p + 1, Order * 4);
		std::reverse(w.begin(), w.end()); // eldste prøve først, så regnestykket går rett frem i minnet
		if (k > 19) return false;
		std::int32_t* x = past[q].data();
		std::copy(x + Block, x + Block + Order, x);
		for (size_t i = 0; i < Block; i++)
		{
			std::int64_t u = 0, guess = 1 << 13;
			while (at < end && !bit()) u++;
			if (at + k > end) return false;
			for (unsigned j = 0; j < k; j++) u = u * 2 + bit();
			for (size_t j = 0; j < Order; j++) guess += static_cast<std::int64_t>(w[j]) * x[i + j];
			const std::int64_t v = (guess >> 14) + (u % 2 ? -(u + 1) / 2 : u / 2);
			if (v < -32768 || v > 32767) return false;
			x[Order + i] = static_cast<std::int32_t>(v);
			if (b * Block + i < n) c.a[(b * Block + i) * ch + q] = static_cast<std::int16_t>(v);
		}
	}
	return true;
}
void side(double pan, double& l, double& r) { const double a = (clampd(pan, -1, 1) + 1) * Tau / 16 * 2; l = std::cos(a) * 1.41421356; r = std::sin(a) * 1.41421356; }
}

void Hall::size(int rate)
{
	const double ms[] = {31.7, 38.3, 43.9, 50.3, 57.1, 65.3, 73.9, 83.1};
	for (size_t i = 0; i < 8; i++)
	{
		line[i].assign(static_cast<size_t>(ms[i] * rate / 1000), 0.f);
		pos[i] = 0; damp[i] = 0;
		keep[i] = static_cast<float>(std::pow(10., -3 * ms[i] / 1000 / 1.7)); // borte etter 1,7 sekunder
	}
}

void Hall::step(float in, float& l, float& r)
{
	std::array<float, 8> v;
	float sum = 0;
	for (size_t i = 0; i < 8; i++)
	{
		damp[i] += (line[i][pos[i]] - damp[i]) * .34f; // steinen tar de lyse tonene først
		v[i] = damp[i] * keep[i]; sum += v[i];
	}
	l = r = 0;
	for (size_t i = 0; i < 8; i++)
	{
		(i % 2 ? r : l) += v[i] * (i % 4 < 2 ? .5f : -.5f);
		line[i][pos[i]] = in + v[i] - sum * .25f;
		if (++pos[i] == line[i].size()) pos[i] = 0;
	}
}

const std::vector<double>& Choir::hits(int voice)
{
	static const std::array<std::vector<double>, Voices> All = []
	{
		// Slagene i fire takter. Runden er tre slike
		const std::array<std::vector<double>, Voices> phrase = {{{3, 11}, {0, 8}, {5, 6, 7}, {13}, {0, 1, 2, 3.5, 5, 6, 7, 8, 9, 10, 11.5, 13, 14, 15}}};
		std::array<std::vector<double>, Voices> a;
		for (size_t v = 0; v < a.size(); v++) for (int i = 0; i < Round; i += 16) for (double h : phrase[v]) a[v].push_back(i + h);
		return a;
	}();
	return All[static_cast<size_t>(voice)];
}

double Choir::next(int voice, double t)
{
	const double beat = std::fmod(t / Beat, Round);
	double best = Round;
	for (double h : hits(voice)) { double d = h - beat; if (d < -1e-9) d += Round; best = std::min(best, std::max(0., d)); }
	return best * Beat;
}

bool Audio::load(const u8* data, size_t size)
{
	std::lock_guard<std::mutex> g(lock);
	bank.clear(); voices.clear(); phrases.clear(); fars.clear(); clips = {}; music = {}; amb = {}; door = {};
	const u8 *p = data, *e = data + size;
	auto get = [&](auto& v) { if (static_cast<size_t>(e - p) < sizeof(v)) return false; std::memcpy(&v, p, sizeof(v)); p += sizeof(v); return true; };
	u16 n = 0;
	// TWS1 er uten pakking
	if (size < 6 || std::memcmp(p, "TWS", 3) != 0 || (p[3] != '1' && p[3] != '2')) return false;
	const bool packed = p[3] == '2';
	p += 4; get(n);
	struct Packed { std::string name; size_t at; const u8* p; size_t size; };
	std::vector<Packed> jobs;
	for (; n > 0; n--)
	{
		u8 len = 0, ch = 0; u32 frames = 0;
		if (!get(len) || static_cast<size_t>(e - p) < len) return false;
		const std::string name(reinterpret_cast<const char*>(p), len);
		p += len;
		if (!get(ch) || !get(frames) || ch < 1 || ch > 2 || frames < 2) return false;
		u32 bytes = 0; const std::uint64_t raw = static_cast<std::uint64_t>(frames) * ch * 2;
		if (packed ? !get(bytes) || raw > static_cast<std::uint64_t>(bytes) * 128 : raw > static_cast<size_t>(e - p)) return false;
		const size_t used = packed ? bytes : static_cast<size_t>(raw);
		if (used > static_cast<size_t>(e - p)) return false;
		Clip c; c.channels = ch; c.a.resize(static_cast<size_t>(frames) * ch);
		if (!packed) std::memcpy(c.a.data(), p, used); else jobs.push_back({name, bank[name].size(), p, used});
		p += used;
		bank[name].push_back(std::move(c));
	}
	// Klippene pakkes ut hver for seg på fire tråder, så spillet starter uten å vente på lyden
	std::atomic<size_t> next{0}; std::atomic<bool> good{true};
	auto work = [&] { for (size_t i = next++; i < jobs.size() && good; i = next++) if (!unpack(bank.at(jobs[i].name)[jobs[i].at], jobs[i].p, jobs[i].size)) good = false; };
	if (!jobs.empty()) { std::vector<std::thread> pool; for (int i = 0; i < 3; i++) pool.emplace_back(work); work(); for (std::thread& t : pool) t.join(); }
	if (!good) { bank.clear(); return false; }
	for (size_t i = 0; i < SfxCount; i++) if (const auto f = bank.find(SfxNames[i]); f != bank.end()) clips[i] = &f->second;
	for (size_t i = 0; i < music.size(); i++) if (const auto f = bank.find(TrackNames[i]); f != bank.end()) music[i].c = &f->second[0];
	if (const auto f = bank.find("ambience"); f != bank.end()) for (size_t i = 0; i < amb.size() && i < f->second.size(); i++) amb[i].c = &f->second[i];
	if (const auto f = bank.find("door"); f != bank.end()) door.c = &f->second[0];
	since.fill(9);
	return true;
}

/** En annen variant enn sist. */
const Clip* Audio::pick(const std::string& name)
{
	const auto f = bank.find(name);
	if (f == bank.end()) return nullptr;
	const int n = static_cast<int>(f->second.size()); size_t& prev = lastOf[name];
	prev = n < 2 ? 0 : (prev + static_cast<size_t>(rng.range(1, n - 1))) % static_cast<size_t>(n);
	return &f->second[prev];
}

void Audio::play(Sfx s, Spot at)
{
	std::lock_guard<std::mutex> g(lock);
	const size_t k = static_cast<size_t>(s);
	const Manner m = manner(s);
	if (at.volume < .03 || !clips[k] || since[k] < m.gap || voices.size() >= 24) return;
	const int n = static_cast<int>(clips[k]->size());
	last[k] = n < 2 ? 0 : (last[k] + static_cast<size_t>(rng.range(1, n - 1))) % static_cast<size_t>(n);
	// Øret blir lei av det samme om igjen, så en lyd som brukes mye, trekker seg litt tilbake
	const double v = at.volume * (.88 + rng.next() * .12) / (1 + .16 * heat[k]);
	heat[k] = std::min(8., heat[k] + 1); since[k] = 0;
	Voice q{&(*clips[k])[last[k]], 0, steady(s) ? 1 : .94 + rng.next() * .12, 0, 0, m.room * (.5 + .5 * v), .25 + .75 * at.volume * at.volume};
	side(at.pan, q.l, q.r); q.l *= v; q.r *= v;
	voices.push_back(q);
}

/** Fraser i musikken og fjerne lyder i tårnet kommer til tilfeldige tider. */
void Audio::distant(double dt)
{
	const bool tower = want >= Floors;
	auto add = [&](std::vector<Voice>& to, const char* name, double v, double pan, double room)
	{
		const Clip* c = pick(name);
		if (!c) return;
		Voice q{c, 0, 1, 1, 1, room, 1}; side(pan, q.l, q.r); q.l *= v; q.r *= v;
		to.push_back(q);
	};
	if ((want == Floors || want == Cells) && tension < .2 && phrases.empty() && (nextPhrase -= dt) < 0) { add(phrases, "music_phrase", 1, 0, 0); nextPhrase = 6 + rng.next() * 14; }
	if (tower && (nextFar -= dt) < 0) { add(fars, want == Cells ? "far_cells" : "far", .5 + rng.next() * .5, rng.next() * 1.6 - .8, .9); nextFar = 11 + rng.next() * 18; }
	if (tower && (nextDrip -= dt) < 0) { add(fars, "drip", .3 + rng.next() * .7, rng.next() * 1.8 - .9, .8); nextDrip = 2 + rng.next() * 8; }
}

void Audio::render(float* out, int frames, int channels, int rate)
{
	std::lock_guard<std::mutex> g(lock);
	if (hallRate != rate) { hallRate = rate; hall.size(rate); ahead.assign(static_cast<size_t>(rate * 4 / 1000 + 1), {0.f, 0.f}); aheadAt = 0; }
	const double step = static_cast<double>(Rate) / rate, dt = 1. / rate, block = static_cast<double>(frames) * dt;
	for (double& h : heat) h *= std::exp(-block / 2.2);
	for (double& q : since) q += block;
	distant(block);
	const bool floors = want == Floors || want == Cells;
	const double quick = 1 - std::exp(-dt * 30), drift = 1 - std::exp(-dt / .35), in = 1 - std::exp(-dt / .9), slow = 1 - std::exp(-dt / 1.6), denseUp = 1 - std::exp(-dt / .012), denseDown = 1 - std::exp(-dt / .22), release = std::exp(-dt / .12);
	// Det tar litt tid fra spillet sier hvor det er til lyden høres, så små avvik er ikke utakt
	Loop* song = want >= 0 && place >= 0 && music[static_cast<size_t>(want)].c ? &music[static_cast<size_t>(want)] : nullptr;
	const double length = song ? static_cast<double>(song->c->frames()) : 1;
	auto astray = [&] { const double d = std::fabs(std::fmod(place * Rate, length) - song->at); return std::min(d, length - d) > .08 * Rate; };
	bool jump = song && astray();
	const double squeeze = 1 - std::exp(-dt / .0011);
	auto voice = [&](Voice& v, double& l, double& r, double& send)
	{
		if (v.at >= static_cast<double>(v.c->frames())) return;
		const double a = sample(*v.c, v.at, 0, false), b = v.c->channels > 1 ? sample(*v.c, v.at, 1, false) : a;
		// Det som er langt unna, mister de lyse tonene
		const double k = v.soft >= .98 ? 1 : v.soft;
		v.lowL += (a - v.lowL) * k; v.lowR += (b - v.lowR) * k;
		l += v.lowL * v.l; r += v.lowR * v.r; send += (v.lowL * v.l + v.lowR * v.r) * .5 * v.send;
		v.at += step * v.pitch;
	};
	// Kamplaget følger den av etasjelåtene som høres best
	const size_t beat = music[Cells].gain > music[Floors].gain ? Cells : Floors, drums = music[Stair].gain > music[beat].gain ? static_cast<size_t>(Stair) : beat;
	auto leads = [&](size_t k) { return k == Tension ? beat : k < Spree ? static_cast<size_t>(Stair) : k == Spree ? drums : k == Water ? static_cast<size_t>(Drowned) : static_cast<size_t>(Chapel); };
	auto wanted = [&](size_t k) -> double
	{
		if (k < Tension) return want == static_cast<int>(k) ? 1 : 0;
		if (k == Tension) return floors ? tension : 0;
		// Lagene i trappen puster: de trekker seg halvveis tilbake når ingen fiender er våkne, så det ikke blir slitsomt
		if (k < Spree) return want == Stair ? clampd(climb * 3 - static_cast<double>(k - Climb), 0, 1) * (.5 + .5 * tension) : 0;
		if (k == Spree) return floors || want == Stair ? spree : 0;
		if (k == Water) return want == Drowned ? water : 0;
		return want == Chapel && (singing >> (k - Singers) & 1u) ? 1 : 0;
	};
	double doorToL, doorToR; side(doorAt.pan * .8, doorToL, doorToR); doorToL *= doorAt.volume; doorToR *= doorAt.volume;
	for (int i = 0; i < frames; i++)
	{
		musicNow += (musicGain - musicNow) * quick; fxNow += (fxGain - fxNow) * quick; ambNow += (ambGain - ambNow) * quick;
		double fl_ = 0, fr = 0, fs = 0, ml = 0, mr = 0, ms = 0, al = 0, ar = 0, as = 0;
		if (place >= 0) place += dt;
		if (jump && dip < .02) { song->at = std::fmod(place * Rate, length); jump = false; }
		dip += ((jump ? 0 : 1) - dip) * quick * 4;
		for (Voice& v : voices) voice(v, fl_, fr, fs);
		for (Voice& v : phrases) voice(v, ml, mr, ms);
		for (Voice& v : fars) voice(v, al, ar, as);
		for (size_t k = 0; k < music.size(); k++)
		{
			Loop& q = music[k];
			const bool layer = k >= Tension;
			const double goal = wanted(k);
			// En sanger tier med en gang den faller, og den som tar over, begynner med en gang
			const double rise = k >= Singers ? drift : in, sink = k >= Singers ? drift : slow;
			q.gain += (goal - q.gain) * (goal > q.gain ? rise : sink);
			if (!q.c || (q.gain < .001 && goal <= 0)) { if (!layer) q.at = 0; continue; }
			const double len = static_cast<double>(q.c->frames());
			if (layer) q.at = std::fmod(music[leads(k)].at, len); // lagene går i takt med låten
			ml += sample(*q.c, q.at, 0, true) * q.gain * dip; mr += sample(*q.c, q.at, 1, true) * q.gain * dip;
			if (!layer && (q.at += step) >= len) q.at -= len;
		}
		for (size_t k = 0; k < amb.size(); k++)
		{
			Loop& q = amb[k];
			q.gain += (((k == 0) == (want == Hearth) ? 1 : 0) - q.gain) * slow;
			if (!q.c || q.gain < .001) continue;
			al += sample(*q.c, q.at, 0, true) * q.gain; ar += sample(*q.c, q.at, 1, true) * q.gain;
			if ((q.at += step) >= static_cast<double>(q.c->frames())) q.at -= static_cast<double>(q.c->frames());
		}
		doorL += (doorToL - doorL) * drift; doorR += (doorToR - doorR) * drift;
		if (door.c && doorL + doorR > .001)
		{
			const double v = sample(*door.c, door.at, 0, true);
			al += v * doorL; ar += v * doorR; as += v * (doorL + doorR) * .15;
			if ((door.at += step) >= static_cast<double>(door.c->frames())) door.at -= static_cast<double>(door.c->frames());
		}
		// Tett kamp trykkes ned, og musikken gir litt plass
		const double e = fl_ * fl_ + fr * fr;
		dense += (e - dense) * (e > dense ? denseUp : denseDown);
		const double lv = std::sqrt(dense * .5), press = lv > .1 ? std::pow(lv / .1, -.45) : 1, duck = 1 - .3 * std::min(1., lv / .12);
		const double f = press * fxNow, m = duck * musicNow;
		float hl, hr;
		hall.step(static_cast<float>(fs * f + as * ambNow), hl, hr);
		const std::array<float, 2> now = {Gain * (static_cast<float>(fl_ * f + ml * m + al * ambNow) + hl), Gain * (static_cast<float>(fr * f + mr * m + ar * ambNow) + hr)};
		// Begrenseren ser 4 ms fremover, så den rekker å senke før toppen kommer
		const double peak = std::max(std::fabs(now[0]), std::fabs(now[1])), cut = peak > Ceiling ? 1 - Ceiling / peak : 0;
		if (cut > holdCut) { holdCut = cut; holdFor = static_cast<int>(ahead.size()); } else if (holdFor > 0) holdFor--; else holdCut = std::max(cut, holdCut * release);
		held += (holdCut - held) * (holdCut > held ? squeeze : 1);
		std::array<float, 2> o = ahead[aheadAt]; ahead[aheadAt] = now; aheadAt = (aheadAt + 1) % ahead.size();
		for (float& x : o) x = std::max(-.98f, std::min(.98f, x * static_cast<float>(1 - held)));
		if (channels == 1) *out++ = (o[0] + o[1]) * .5f;
		else for (int c = 0; c < channels; c++) *out++ = c < 2 ? o[static_cast<size_t>(c)] : 0.f;
	}
	for (std::vector<Voice>* l : {&voices, &phrases, &fars}) l->erase(std::remove_if(l->begin(), l->end(), [](const Voice& v) { return v.at >= static_cast<double>(v.c->frames()); }), l->end());
}
}
