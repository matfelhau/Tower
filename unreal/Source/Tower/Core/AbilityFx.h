// EVNENE I KAMP: hvordan de ni evnene ser ut. Bare tegning, ingen regler.
// under() tegnes rett etter skyggene, før figurene. over() tegnes etter figurene.
// s er sekunder siden evnen startet, og length() er hvor lenge den vises.
#pragma once
#include "TowerCore.h"

namespace tower
{
class AbilityFx
{
public:
	/** x, z er der helten sto, tx, tz er målet (bare Step og Rain). dir er retningen, og left er treff som er igjen i Bone Shield. */
	struct Cast { Ability a; double x, z, dir, tx = 0, tz = 0; int left = 2; };

	explicit AbilityFx(Renderer& r) : R(r) {}

	static double length(Ability a)
	{
		static const double L[] = {8, .75, .5, .8, .45, 1.5, .5, .55, 2.3};
		return L[static_cast<int>(a)];
	}

	void under(const Cast& c, double s)
	{
		switch (c.a)
		{
		case Ability::Shield: ring(c.x, c.z, 1.02, .07, hex("#7f6450"), 1); break;
		case Ability::Harvest: harvest(c, s); break;
		case Ability::Slam: cracks(c, s); break;
		case Ability::Lance: lanceFloor(c, s); break;
		case Ability::FrostNova: frost(c, s); break;
		case Ability::Step: mist(c.x, c.z, s); mist(c.tx, c.tz, s - .1); break;
		case Ability::Rain: target(c, s); break;
		default: break;
		}
	}

	void over(const Cast& c, double s)
	{
		switch (c.a)
		{
		case Ability::Shield: shield(c, s); break;
		case Ability::Harvest: pull(c, s); break;
		case Ability::Reap: sweep(c.x, c.z, c.dir, s / .5, 3.1, 1.75, "#fff3d2", "#cdb388", "#941f26"); break;
		case Ability::Slam: rubble(c, s); break;
		case Ability::Lance: lance(c, s); break;
		case Ability::FrostNova: spikes(c, s); break;
		case Ability::Step: step(c, s); break;
		case Ability::Fan: fan(c, s); break;
		case Ability::Rain: rain(c, s); break;
		}
	}

private:
	Renderer& R;
	static u32 hex(const char* h) { return hexColor(h); }
	static double sat(double v) { return clampd(v, 0, 1); }
	static double out(double v) { v = 1 - sat(v); return 1 - v * v * v; }
	/** Fast tilfeldig tall for nummer i, så et bilde alltid blir likt. */
	static double rnd1(int i, int k = 0) { const double v = std::sin(i * 127.1 + k * 311.7) * 43758.5453; return v - std::floor(v); }
	void dot(double x, double y, double z, u32 c, int w = 1, int h = 1)
	{
		int X, Y;
		R.project(x, y, z, X, Y);
		const double d = Renderer::depth(x, y, z) - .12;
		for (int b = 0; b < h; b++) for (int a = 0; a < w; a++) R.pxz(X + a, Y + b, c, d);
	}
	/** Strek i rommet, w piksler bred. Dybden følger streken. edge gir mørk kant på begge sider. */
	template <class Fn> void beam(double x0, double y0, double z0, double x1, double y1, double z1, int w, Fn color, bool edge = true)
	{
		int a, b, c, d;
		R.project(x0, y0, z0, a, b); R.project(x1, y1, z1, c, d);
		const double q0 = Renderer::depth(x0, y0, z0) - .2, q1 = Renderer::depth(x1, y1, z1) - .2;
		const bool flat = std::abs(c - a) > std::abs(d - b);
		const int n = std::max(std::max(std::abs(c - a), std::abs(d - b)), 1), e = edge ? 1 : 0;
		for (int j = 0; j <= n; j++)
		{
			const double k = static_cast<double>(j) / n;
			const int X = rnd(a + (c - a) * k), Y = rnd(b + (d - b) * k);
			for (int i = -e; i < w + e; i++) R.pxz(X + (flat ? 0 : i), Y + (flat ? i : 0), i < 0 || i == w ? R.Ink0 : color(k, i), lerp(q0, q1, k));
		}
	}
	void ring(double x, double z, double r, double w, u32 c, int mode)
	{
		R.ground(x, z, 0, r + .1, [&](double a, double b, int, int) { const double d = hyp(a, b); return Ink{c, d < r && d > r - w ? mode : 0}; });
	}

	// Bone Shield: tre bein for hvert treff som er igjen
	void shield(const Cast& c, double s)
	{
		const int n = c.left * 3;
		const double grow = out(s / .3);
		for (int i = 0; i < n; i++)
		{
			const double a = i * Tau / n + s * 3.2, r = 1.02 * grow, x = c.x + std::sin(a) * r, z = c.z + std::cos(a) * r, y = .75 + .1 * std::sin(s * 4 + i * 2);
			for (int k = 3; k < 16; k++) { const double b = a - k * .035; dot(c.x + std::sin(b) * r, y, c.z + std::cos(b) * r, hex(k < 7 ? "#a78a69" : k < 11 ? "#7f6450" : "#564039"), 1, k < 9 ? 2 : 1); }
			const double t = a + Tau / 4 + .5, h = .27;
			beam(x - std::sin(t) * h, y - .13, z - std::cos(t) * h, x + std::sin(t) * h, y + .13, z + std::cos(t) * h, 3, [&](double k, int e) { return hex(e == 2 ? "#a78a69" : k < .22 || k > .78 || e == 0 ? "#fbf3d6" : "#e8d7ac"); });
			for (const int e : {-1, 1}) { dot(x + std::sin(t) * h * e, y + .13 * e + .07, z + std::cos(t) * h * e, hex("#fbf3d6"), 4, 4); }
		}
	}

	// Soul Harvest: en virvel trekker mot helten
	void harvest(const Cast& c, double s)
	{
		const double k = s / .75, r = 2.5 * out(k * 2.2), fade = sat((1 - k) * 2.5);
		R.ground(c.x, c.z, 0, 2.6, [&](double a, double b, int X, int Y)
		{
			const double d = hyp(a, b);
			if (d > r || d < .3) return Ink{};
			const double arm = std::sin(std::atan2(a, b) * 4 + d * 3.4 + s * 15), v = arm * (.4 + .6 * d / 2.5) * fade;
			if (v > .80) return Ink{hex("#f07f4a"), 2};
			if (v > .52) return Ink{hex("#bb3029"), 2};
			return Ink{hex("#6e1622"), v > -.1 + R.dither(X, Y) * .5 ? 1 : d > r - .09 ? 2 : 0};
		});
	}
	void pull(const Cast& c, double s)
	{
		const double k = s / .75;
		for (int i = 0; i < 26; i++)
		{
			const double u = sat(k * 1.5 - rnd1(i) * .5);
			if (u <= 0 || u >= 1) continue;
			for (int e = 0; e < 5; e++)
			{
				const double w = std::max(0., u - e * .035), a = rnd1(i, 1) * Tau - w * 2.6, d = 2.5 * (1 - w * w);
				dot(c.x + std::sin(a) * d, .25 + 1.0 * w * w, c.z + std::cos(a) * d, hex(e == 0 ? "#fff3d2" : e < 3 ? "#db5033" : "#6e1622"), e < 2 ? 2 : 1, e < 2 ? 2 : 1);
			}
		}
		// Et hjerte stiger opp når evnen har gitt liv tilbake
		if (k > .45)
		{
			static const char* const H[] = {".##.##.", "#aa#aa#", "#abaaa#", "#aaaaa#", ".#aaa#.", "..#a#..", "...#..."};
			int X, Y;
			R.project(c.x, 2.05 + .5 * out((k - .45) / .55), c.z, X, Y);
			for (int b = 0; b < 7; b++) for (int a = 0; a < 7; a++) if (H[b][a] != '.') R.px(X - 3 + a, Y + b, H[b][a] == '#' ? R.Ink0 : hex(H[b][a] == 'b' ? "#ffc0a8" : "#e0483a"));
		}
	}

	/** Stort sveip: en lys egg foran og et mørkere drag bak. wide er halve vinkelen. */
	void sweep(double x, double z, double dir, double k, double r, double wide, const char* c0, const char* c1, const char* c2)
	{
		if (k <= 0 || k >= 1) return;
		const double head = -wide + 2 * wide * out(k * 1.5), tail = -wide + 2 * wide * sat(k * 1.5 - .5);
		R.ground(x, z, 0, r, [&](double a, double b, int X, int Y)
		{
			const double d = hyp(a, b), q = wrapAngle(std::atan2(a, b) - dir);
			if (d > r || q > head || q < tail) return Ink{};
			const double u = (q - tail) / std::max(head - tail, .01), in = r * (1 - .42 * std::sin(u * Tau / 2 * .62 + .12)), v = (d - in) / (r - in);
			if (v < 0) return Ink{};
			if (v > .86 && u > .15) return Ink{hex(c0), 2};
			if (u > .5 && v > .55) return Ink{hex(c1), 2};
			return Ink{hex(c2), u * .7 + v * .5 > .25 + R.dither(X, Y) * .55 ? (u > .35 ? 2 : 1) : 0};
		}, .75);
	}

	// Grave Slam: sprekker i gulvet, steiner i luften og en bølge av støv
	void cracks(const Cast& c, double s)
	{
		const double k = s / .8, r = 2.4 * out(k * 3), fade = sat((1 - k) * 3);
		R.ground(c.x, c.z, 0, 2.6, [&](double a, double b, int X, int Y)
		{
			const double d = hyp(a, b), an = std::atan2(a, b);
			if (d > r) return Ink{};
			const double w = d * 3.1, off = .16 * std::sin(w * 2.1) + .09 * std::sin(w * 5.3 + 1), n = 9, near = std::fabs(std::fmod(an + off + Tau * 2, Tau / n) - Tau / n / 2) * d, wide = .075 * (1 - d / 2.6);
			if (d < .34 || near < wide) return R.dither(X, Y) < fade ? Ink{k < .3 ? hex("#ffb63a") : R.Ink0, 2} : Ink{};
			if (near < wide + .05) return Ink{hex(k < .3 ? "#f0761e" : "#6e5a58"), fade > .5 ? 1 : 0};
			const double q = d - 2.5 * out(k * 1.6);
			return Ink{hex("#a98f78"), q < 0 && q > -.35 && R.dither(X, Y) < .75 * (1 - k * 1.2) ? 1 : 0};
		});
	}
	void rubble(const Cast& c, double s)
	{
		for (int i = 0; i < 22; i++)
		{
			const double a = rnd1(i) * Tau, v = 1.2 + rnd1(i, 1) * 2, up = 3.2 + rnd1(i, 2) * 2.6, y = up * s - 6.5 * s * s, d = .5 + v * s;
			if (y < 0) continue;
			const int n = rnd1(i, 3) > .6 ? 4 : 2;
			dot(c.x + std::sin(a) * d, y, c.z + std::cos(a) * d, hex("#c9b08e"), n, 1);
			dot(c.x + std::sin(a) * d, y - .035, c.z + std::cos(a) * d, hex("#6e5a58"), n, n - 1);
		}
		if (s < .09) R.glow(c.x, .3, c.z, 34, hex("#ffe88a"));
	}

	// Soul Lance: et spyd av lys, 8 ruter langt
	void lanceFloor(const Cast& c, double s)
	{
		const double L = 8 * sat(s / .12), w = .34 * (1 - sat((s - .1) / .35));
		const double sx = std::sin(c.dir), cz = std::cos(c.dir);
		R.ground(c.x + sx * 4, c.z + cz * 4, 0, 4.4, [&](double a, double b, int X, int Y)
		{
			const double f = a * sx + b * cz + 4, q = std::fabs(a * cz - b * sx);
			return Ink{hex("#1d8c8f"), f > .5 && f < L && q < w * 1.9 && q / (w * 1.9) < 1.1 - R.dither(X, Y) ? 1 : 0};
		});
	}
	void lance(const Cast& c, double s)
	{
		const double sx = std::sin(c.dir), cz = std::cos(c.dir), L = 8 * sat(s / .12), back = 8 * sat((s - .16) / .26), y = 1.05;
		const int w = s < .16 ? 7 : s < .26 ? 5 : s < .34 ? 3 : 1;
		if (L > back) beam(c.x + sx * std::max(.6, back), y, c.z + cz * std::max(.6, back), c.x + sx * L, y, c.z + cz * L, w, [&](double k, int i) { const int m = std::abs(i - w / 2); return hex(m < (w > 5 ? 2 : 1) ? "#ffffff" : m == 2 ? "#c4fbff" : k * 37 - std::floor(k * 37) > .4 ? "#6ae0ee" : "#28a0c8"); });
		// Spissen
		for (int i = 0; i < 16; i++) for (int e = -8; e <= 8; e++) if (std::abs(e) * 2 <= 15 - i && s < .2) dot(c.x + sx * (L + i * .07) + cz * e * .045, y, c.z + cz * (L + i * .07) - sx * e * .045, hex(std::abs(e) < 2 ? "#ffffff" : "#8df0cc"), 1, 2);
		for (int i = 0; i < 34; i++)
		{
			const double f = .8 + rnd1(i) * 7.2, a = rnd1(i, 1) * Tau + s * 9, r = .16 + s * (.7 + rnd1(i, 2));
			if (f < L && rnd1(i, 3) > s * 1.8) dot(c.x + sx * f + cz * std::cos(a) * r, y + std::sin(a) * r, c.z + cz * f - sx * std::cos(a) * r, hex(i % 3 ? "#6ae0ee" : "#e4fff0"), 1 + i % 2, 1 + i % 2);
		}
	}

	// Winter Grave: is brer seg over gulvet, og spisser skyter opp i en ring
	void frost(const Cast& c, double s)
	{
		const double r = 2.6 * out(s / .4), fade = sat((1.5 - s) / .5);
		R.ground(c.x, c.z, 0, 2.8, [&](double a, double b, int X, int Y)
		{
			const double d = hyp(a, b), an = std::atan2(a, b), edge = r - .22 * std::fabs(std::sin(an * 7 + 1)) - .1 * std::fabs(std::sin(an * 17));
			if (d > edge || R.dither(X, Y) > fade) return Ink{};
			if (d > edge - .07) return Ink{hex("#e6fbff"), 2};
			const double v = std::fabs(std::sin(an * 6 + .5 * std::sin(d * 6))) * d;
			return v < .06 && d > .4 ? Ink{hex("#90dcf4"), 2} : Ink{hex("#48b0dc"), R.dither(X, Y) < .8 - d * .12 ? 1 : 0};
		});
	}
	void spikes(const Cast& c, double s)
	{
		for (int i = 0; i < 18; i++)
		{
			const bool wide = i % 2 == 0;
			const double a = i * Tau / 18 + .1, d = wide ? 2.15 : 1.55, x = c.x + std::sin(a) * d, z = c.z + std::cos(a) * d;
			const double k = out((s - d * .1) / .16) * sat((1.5 - s) / .25), h = (wide ? .95 : .6) * (.75 + .5 * rnd1(i)) * k;
			if (h <= .02) continue;
			int X, Y, X1, Y1;
			R.project(x, 0, z, X, Y); R.project(x, h, z, X1, Y1);
			X1 += rnd(std::sin(a) * 4 - std::cos(a) * 4);
			const double q = Renderer::depth(x, .2, z) - .05;
			const int H = Y - Y1, W = wide ? 5 : 4;
			for (int j = 0; j <= H; j++)
			{
				const double u = static_cast<double>(j) / std::max(H, 1);
				const int w = rnd(W * u * (1 - .25 * u)), m = rnd(X1 + (X - X1) * u);
				for (int e = -w - 1; e <= w + 1; e++) R.pxz(m + e, Y1 + j, std::abs(e) > w || j == 0 ? R.Ink0 : hex(e == -w ? "#e6fbff" : e < 0 ? "#90dcf4" : e == 0 ? "#48b0dc" : "#2478a0"), q);
			}
		}
		for (int i = 0; i < 24; i++) { const double a = rnd1(i) * Tau, d = rnd1(i, 1) * 2.4; if (s < 1.3) dot(c.x + std::sin(a) * d, .2 + s * (.6 + rnd1(i, 2)), c.z + std::cos(a) * d, hex(i % 2 ? "#e6fbff" : "#90dcf4")); }
	}

	// Shadow Step: mørk røyk der helten forsvant, et drag bort til målet og et raskt hugg
	void mist(double x, double z, double s)
	{
		if (s < 0) return;
		const double r = .5 + 1.1 * out(s / .4), fade = sat(1 - s / .4);
		R.ground(x, z, 0, 1.7, [&](double a, double b, int X, int Y) { const double d = hyp(a, b); return d < r && R.dither(X, Y) < fade * (1.15 - d / r * .5) ? Ink{hex("#16281a"), d > r * .6 ? 3 : 2} : Ink{}; });
	}
	void step(const Cast& c, double s)
	{
		const double dx = c.tx - c.x, dz = c.tz - c.z, u0 = sat((s - .08) / .24), u1 = sat(s / .1);
		if (u1 > u0) for (int i = 0; i < 9; i++)
		{
			const double h = .15 + i * .19, bend = (rnd1(i) - .5) * .16;
			const double a = std::min(1., u0 + rnd1(i, 1) * .2), b = u1;
			if (b > a) beam(c.x + dx * a + dz * bend * .3, h, c.z + dz * a - dx * bend * .3, c.x + dx * b, h, c.z + dz * b, i % 3 ? 1 : 2, [&](double k, int) { return hex(k > .75 ? "#e6f4a8" : k > .4 ? "#6ea248" : "#28482a"); }, false);
		}
		for (int i = 0; i < 26; i++)
		{
			const double a = rnd1(i) * Tau, d = .15 + rnd1(i, 1) * .35 + s * .9, y = rnd1(i, 2) * 1.7 + s * .8;
			if (rnd1(i, 3) > s * 2.4) { dot(c.x + std::sin(a) * d, y, c.z + std::cos(a) * d, hex(i % 4 ? "#16281a" : "#6ea248"), 4, 3); }
		}
		sweep(c.tx, c.tz, c.dir, (s - .1) / .36, 1.7, 1.5, "#f6ffe0", "#a4cc64", "#28482a");
	}

	// Blade Fan: ni kniver i en vifte
	void fan(const Cast& c, double s)
	{
		for (int i = 0; i < 9; i++)
		{
			const double a = c.dir + (i - 4) * .20, d = .7 + 11 * s, y = 1.0, sx = std::sin(a), cz = std::cos(a), tail = std::max(.7, d - 1.5);
			beam(c.x + sx * tail, y, c.z + cz * tail, c.x + sx * (d - .3), y, c.z + cz * (d - .3), 1, [&](double k, int) { return hex(k > .6 ? "#a4cc64" : k > .3 ? "#6ea248" : "#28482a"); }, false);
			beam(c.x + sx * (d - .3), y, c.z + cz * (d - .3), c.x + sx * (d + .32), y, c.z + cz * (d + .32), 3, [&](double k, int e) { return hex(k < .28 ? "#70452d" : k < .38 ? "#e6b33e" : e == 2 ? "#8290a0" : e ? "#d6dcd8" : "#fbf7e6"); });
		}
		if (s < .08) R.glow(c.x + std::sin(c.dir) * .7, 1, c.z + std::cos(c.dir) * .7, 14, hex("#e6f4a8"));
	}

	// Rain of Arrows: et merke på gulvet, og piler som faller og blir stående
	static constexpr double Wide = 1.9; static constexpr int Arrows = 34;
	void target(const Cast& c, double s)
	{
		const double fade = sat((2.3 - s) / .3), in = out(s / .2);
		R.ground(c.tx, c.tz, 0, Wide + .1, [&](double a, double b, int X, int Y)
		{
			const double d = hyp(a, b), an = std::atan2(a, b) + s * .5, r = Wide * in;
			if (d > r || R.dither(X, Y) > fade) return Ink{};
			if (d > r - .07) return Ink{hex("#a4cc64"), std::fmod(an + Tau * 2, Tau / 16) < Tau / 24 ? 2 : 0};
			return Ink{R.Ink0, R.dither(X, Y) < .32 ? 3 : 0};
		});
	}
	void rain(const Cast& c, double s)
	{
		for (int i = 0; i < Arrows; i++)
		{
			const double t0 = .22 + 1.7 * i / Arrows, q = (s - t0) / .16, a = i * 2.399 + rnd1(i) * .7, d = Wide * .92 * std::sqrt((i * 7 % Arrows + .5) / Arrows), x = c.tx + std::sin(a) * d, z = c.tz + std::cos(a) * d;
			if (q < 0 || s > 2.3) continue;
			const double y = q < 1 ? 6 * (1 - q) : 0, lean = .16;
			if (q < 1) beam(x - lean * 4, y + 2.6, z, x - lean, y + .7, z, 1, [&](double k, int) { return hex(k > .6 ? "#e6f4a8" : k > .3 ? "#a4cc64" : "#42703a"); }, false);
			beam(x - lean, y + .72, z, x, y + .02, z, 2, [&](double k, int) { return hex(k < .25 ? "#db5033" : k > .85 ? "#fbf7e6" : "#c2955f"); });
			if (q < 1) continue;
			dot(x - lean, .76, z, hex("#f07f4a"), 2, 2);
			// Støv der pilen traff
			const double p = (s - t0 - .16) / .22;
			if (p < 1) for (int e = 0; e < 6; e++) { const double w = e * Tau / 6 + i; dot(x + std::sin(w) * .4 * p, .05 + .3 * p * (1 - p) * 3, z + std::cos(w) * .4 * p, hex("#c9b08e"), 2, 1); }
		}
	}
};
}
