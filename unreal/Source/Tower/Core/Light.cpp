// LIVING LIGHT: magi, ild og eksplosjoner lyser opp gulv, vegger og figurer rundt seg.
// Lyset fra addLight() bakes inn i etasjen og er for tregt i kamp. Her regnes hver piksel tilbake til plassen sin i rommet ut fra dybden, så et lys i bevegelse koster nesten ingenting.
// Alt her er bare tegning. Kampen vet ikke om lysene.
#include "AbilityFx.h"
#include <emmintrin.h>

namespace tower
{
namespace
{
using u64 = std::uint64_t;
/** Styrken 256 er et lys med styrke 1. Den deles i trinn på 32, så overgangene blir prikkete som resten av bildet, og sterkere enn Top blir det aldri. */
constexpr int Shift = 5, Top = 10;
/** Under denne delen av styrken synes lyset ikke lenger, og resten av radien hoppes over. */
constexpr float Rim = .1f;
/** Dybden der det ikke er noe rom. */
constexpr float Nowhere = 1e9f;

/** Gjør to piksler lysere. Fargene ligger med 16 biter per kanal, l er lyset og d er prikkene. Mørke farger løftes mest, så figurer nær lyset beholder tegningen. */
__m128i lit(__m128i c, __m128i l, __m128i d)
{
	const __m128i n = _mm_min_epi16(_mm_srli_epi16(_mm_add_epi16(l, d), Shift), _mm_set1_epi16(Top));
	const __m128i more = _mm_srli_epi16(_mm_mullo_epi16(_mm_mullo_epi16(c, n), _mm_set1_epi16(10)), 6);
	const __m128i up = _mm_mulhi_epu16(_mm_slli_epi16(more, 6), _mm_slli_epi16(_mm_sub_epi16(_mm_set1_epi16(255), c), 2));
	return _mm_max_epi16(c, _mm_min_epi16(_mm_add_epi16(_mm_add_epi16(c, up), _mm_add_epi16(n, _mm_srli_epi16(n, 1))), _mm_set1_epi16(236)));
}
}

void Renderer::lamp(double x, double y, double z, double r, u32 c, double k)
{
	if (!living || k <= 0 || lamps.size() >= MostLamps) return;
	int X, Y; project(x, y, z, X, Y);
	const double w = r * 34, h = r * 34;
	if (X + w < 0 || X - w > VW || Y + h < 0 || Y - h > VH) return;
	lamps.push_back({x, y, z, r, c, k});
}

/** Regner ut lyset i hver piksel og legger det på det som er tegnet så langt. */
void Renderer::shine()
{
	if (lamps.empty()) return;
	// Hver rad går opp i fire, så fire piksler alltid kan regnes om gangen
	stride = (VW + 3) & ~3;
	field.resize(static_cast<size_t>(stride * VH)); across.resize(static_cast<size_t>(stride));
	int top = VH, end = 0, left = VW, right = 0;
	struct Box { int x0, y0, x1, y1, X, Y; double r; };
	std::array<Box, MostLamps> box{};
	for (size_t i = 0; i < lamps.size(); i++)
	{
		// En kule er en sirkel på skjermen, med 24 * √2 piksler per rute både til siden og opp og ned
		const Lamp& l = lamps[i];
		int X, Y; project(l.x, l.y, l.z, X, Y);
		const double q = l.r * 34 * std::sqrt(1 - Rim);
		box[i] = {std::max(0, fl(X - q)) & ~3, std::max(0, fl(Y - q)), std::min(stride, (cei(X + q) + 4) & ~3), std::min(VH, cei(Y + q) + 1), X, Y, q};
		top = std::min(top, box[i].y0); end = std::max(end, box[i].y1); left = std::min(left, box[i].x0); right = std::max(right, box[i].x1);
	}
	if (left >= right) { lamps.clear(); return; }
	for (int Y = top; Y < end; Y++) std::fill(&field[static_cast<size_t>(Y * stride + left)], &field[static_cast<size_t>(Y * stride + right - 1)] + 1, u64{0});
	// Dybden er DX * s + DY * y, og raden er 12 * s - KY * y. Da følger høyden og s av de to. Fire piksler regnes om gangen
	constexpr float Up = static_cast<float>(1 / (DX * KY / 12 + DY)), Slope = static_cast<float>(KY / 12);
	const __m128i none = _mm_setzero_si128();
	for (size_t i = 0; i < lamps.size(); i++)
	{
		const Lamp& l = lamps[i];
		const auto part = [&](int shift) { return static_cast<short>((l.c >> shift & 255) * 257); };
		const __m128i color = _mm_set_epi16(0, part(16), part(8), part(0), 0, part(16), part(8), part(0));
		const float inv = static_cast<float>(1 / (l.r * l.r)), full = static_cast<float>(l.k * 256);
		// Avstanden sidelengs er den samme i hele kolonnen
		for (int X = box[i].x0; X < box[i].x1; X++) { const float d = static_cast<float>((X + cxp + .5) / 24 - l.x + l.z); across[static_cast<size_t>(X)] = d * d * .5f * inv; }
		for (int Y = box[i].y0; Y < box[i].y1; Y++)
		{
			const double row = (Y + cyp + .5) / 12, off = std::fabs(Y - box[i].Y) - 1, half = off > 0 ? std::sqrt(std::max(0., box[i].r * box[i].r - off * off)) + 1 : box[i].r + 1;
			const __m128 base = _mm_set1_ps(static_cast<float>(DX * row)), far_ = _mm_set1_ps(static_cast<float>(row - l.x - l.z)), low = _mm_set1_ps(static_cast<float>(l.y));
			const size_t line = static_cast<size_t>(Y * VW), to = static_cast<size_t>(Y * stride);
			for (int X = std::max(box[i].x0, fl(box[i].X - half) & ~3), last = std::min(box[i].x1, cei(box[i].X + half) + 1); X < last; X += 4)
			{
				const size_t x = static_cast<size_t>(X);
				std::array<float, 4> edge{Nowhere, Nowhere, Nowhere, Nowhere};
				if (X + 4 > VW) std::copy(&ZB[line + x], &ZB[line] + VW, edge.begin());
				const float* const z = X + 4 > VW ? edge.data() : &ZB[line + x];
				const __m128 y = _mm_mul_ps(_mm_sub_ps(_mm_loadu_ps(z), base), _mm_set1_ps(Up)), s = _mm_add_ps(_mm_mul_ps(y, _mm_set1_ps(Slope)), far_), h = _mm_sub_ps(y, low);
				const __m128 q = _mm_add_ps(_mm_loadu_ps(&across[x]), _mm_mul_ps(_mm_add_ps(_mm_mul_ps(_mm_mul_ps(s, s), _mm_set1_ps(.5f)), _mm_mul_ps(h, h)), _mm_set1_ps(inv)));
				const __m128 left_ = _mm_sub_ps(_mm_set1_ps(1), q), in = _mm_cmpgt_ps(left_, _mm_set1_ps(Rim));
				if (!_mm_movemask_ps(in)) continue;
				const __m128i f = _mm_cvtps_epi32(_mm_and_ps(in, _mm_mul_ps(_mm_mul_ps(left_, left_), _mm_set1_ps(full)))), f2 = _mm_or_si128(f, _mm_slli_epi32(f, 16));
				__m128i* const out = reinterpret_cast<__m128i*>(&field[to + x]);
				_mm_storeu_si128(out, _mm_adds_epu16(_mm_loadu_si128(out), _mm_mulhi_epu16(_mm_unpacklo_epi32(f2, f2), color)));
				_mm_storeu_si128(out + 1, _mm_adds_epu16(_mm_loadu_si128(out + 1), _mm_mulhi_epu16(_mm_unpackhi_epi32(f2, f2), color)));
			}
		}
	}
	std::array<std::uint16_t, 16> dots{};
	for (size_t i = 0; i < 16; i++) dots[i] = static_cast<std::uint16_t>(rnd((bayer[i] + .47) * (1 << Shift)));
	const auto dot = [&](int X, int Y) { return static_cast<short>(dots[static_cast<size_t>(((Y + cyp) & 3) * 4 + ((X + cxp) & 3))]); };
	const auto one = [&](u32& c, int X, int Y)
	{
		const __m128i v = lit(_mm_unpacklo_epi8(_mm_cvtsi32_si128(static_cast<int>(c)), none), _mm_loadl_epi64(reinterpret_cast<const __m128i*>(&field[static_cast<size_t>(Y * stride + X)])), _mm_set1_epi16(dot(X, Y)));
		c = static_cast<u32>(_mm_cvtsi128_si32(_mm_packus_epi16(v, v))) | 0xff000000u;
	};
	for (auto& q : under) if (const int X = static_cast<int>(q.first) % VW, Y = static_cast<int>(q.first) / VW; X >= left && X < right && Y >= top && Y < end) one(q.second, X, Y);
	for (int Y = top; Y < end; Y++)
	{
		const auto two = [&](int X) { const short a = dot(X, Y), b = dot(X + 1, Y); return _mm_set_epi16(b, b, b, b, a, a, a, a); };
		const __m128i d0 = two(left), d1 = two(left + 2);
		for (int X = left; X < right; X += 4)
		{
			const size_t p = static_cast<size_t>(Y * VW + X), l = static_cast<size_t>(Y * stride + X);
			if (X + 4 > VW) { for (int x = X; x < VW; x++) one(FB[p + static_cast<size_t>(x - X)], x, Y); continue; }
			const __m128i a = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&field[l])), b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&field[l + 2]));
			if (_mm_movemask_epi8(_mm_cmpeq_epi8(_mm_or_si128(a, b), none)) == 0xffff) continue;
			__m128i* const out = reinterpret_cast<__m128i*>(&FB[p]); const __m128i c = _mm_loadu_si128(out);
			_mm_storeu_si128(out, _mm_packus_epi16(lit(_mm_unpacklo_epi8(c, none), a, d0), lit(_mm_unpackhi_epi8(c, none), b, d1)));
		}
	}
	shone = {left, top, right, end};
	lamps.clear();
}

/** Hvor mange åttedeler mørket viker for lysene i denne pikselen. */
int Renderer::relief(int X, int Y) const
{
	if (X < shone[0] || X >= shone[2] || Y < shone[1] || Y >= shone[3]) return 0;
	const u64 l = field[static_cast<size_t>(Y * stride + X)];
	return static_cast<int>(std::max(std::max(l & 0xffff, l >> 16 & 0xffff), l >> 32 & 0xffff)) >> (Shift + 1);
}

/** Alt som lyser akkurat nå. Det viktigste først, for det er plass til tjue. */
void Game::lightUp()
{
	const u32 ice = hexColor("#7fd0ff"), soul = hexColor("#5af0b8"), fire = hexColor("#ff9a48"), gold = hexColor("#ffd890"), blood = hexColor("#ff5a48"), hex = hexColor("#b89aff");
	const double calm = save.flash ? 1 : .5; // med Flashes av er smellene dempet
	for (const Effect& e : fx) if (e.boom) { const double q = clampd(1 - e.t / .28, 0, 1); R.lamp(e.x, e.y + .6, e.z, 3.4, ice, 1.5 * q * calm); }
	for (const Spell& s : spells)
	{
		const double k = clampd(1 - s.t / AbilityFx::length(s.a), 0, 1), x = std::sin(s.dir), z = std::cos(s.dir);
		switch (s.a)
		{
		case Ability::FrostNova: R.lamp(s.x, .5, s.z, 4.2, ice, 1.3 * std::sqrt(k) * calm); break;
		case Ability::Lance: for (const double at_ : {1.2, 3.8, 6.4}) R.lamp(s.x + x * at_, .9, s.z + z * at_, 2.7, hexColor("#6ae0ee"), 1.2 * k * calm); break;
		case Ability::Harvest: R.lamp(s.x, .8, s.z, 4, fire, 1.0 * k); break;
		case Ability::Slam: R.lamp(s.x, .4, s.z, 3.4, gold, 1.2 * k * calm); break;
		case Ability::Reap: R.lamp(s.x, .9, s.z, 3, gold, .6 * k); break;
		case Ability::Step: R.lamp(s.x, .6, s.z, 2, hex, .8 * k); R.lamp(s.tx, .6, s.tz, 2, hex, .8 * k); break;
		default: break;
		}
	}
	for (size_t i = 0; i < roster.trail.size(); i += 5) R.lamp(roster.trail[i].x, .4, roster.trail[i].z, 2.4, fire, .8 * clampd(3.4 - roster.trail[i].t, 0, 1));
	for (const Shot& s : shots)
	{
		if (s.kind == 5) R.lamp(s.x, s.y, s.z, 2.4, soul, .9);
		else if (s.kind == 1) R.lamp(s.x, s.y, s.z, s.mine ? 3 : 2.2, s.mine ? ice : hex, s.mine ? 1.1 : .7);
		else if (!s.mine) R.lamp(s.x, s.y, s.z, 1.5, blood, .5);
		else if (s.kind == 2) R.lamp(s.x, s.y, s.z, 1.7, gold, .4);
	}
	if (const int k = spreeTier(); k > 1 && over <= 0) R.lamp(p.x, p.y + .6, p.z, 1.6 + .6 * k, fire, (.45 + .06 * std::sin(t * 13) + .04 * std::sin(t * 31)) * (k - 1) * .8);
	for (const Actor& f : foes) if (f.burn > 0 && f.alive()) R.lamp(f.x, f.y + .7, f.z, 1.9, fire, .7 + .1 * std::sin(t * 17 + f.ph));
}
}
