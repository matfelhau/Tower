// PIKSELMOTOREN. Tegner alt i lav oppløsning i ett bilde, med dybde, og fargelegger fra faste fargeramper.
// Verden (gulv, vegger, pynt) lyssettes én gang per etasje. Figurer, effekter og vann tegnes hvert bilde.
// Arkene har materiale i r (+64 mørk kant, 250 kontur, 255 tomt), tone eller glød i g, og retning i b.
#include "TowerCore.h"
#include <algorithm>
#include <cstring>

namespace tower
{
namespace
{
constexpr int WallH = 84, Tile = 192;
constexpr float Far = 1e9f;

/** figure er styrken på lyset figurene får i tillegg til fakler og lys. Mørke gulv trenger lyse figurer, og det lyse galleriet trenger mørke. */
struct Look { const char* bg; double amb; double mul[3]; double add[3]; const char* flame; const char* stone; double figure; /** Temaet som har gulvet, veggene og den løse pynten. */ int skin; };
const Look Looks[] = {
	{"#09060f", .19, {1.16, 1, .80}, {10, 2, -4}, "fire", "stone", 1.4, 0},
	{"#041114", .22, {1.0, 1.10, .78}, {4, 8, -6}, "fg", "w_d", 1.5, 1},
	{"#06050f", .20, {1.26, 1.04, .66}, {14, 6, -8}, "fire", "w_c", 1.7, 2},
	{"#2a1022", .23, {.90, 1.08, 1.04}, {0, 6, 6}, "soul", "f_g", .7, 3},
	{"#0d0306", .20, {1.24, .88, .76}, {12, -2, -6}, "fr", "w_b", 1.2, 4},
	{"#07070f", .19, {1.12, 1, .84}, {8, 2, -2}, "fire", "stone", 1.4, 0},
	{"#06050f", .20, {1.26, 1.04, .66}, {14, 6, -8}, "fire", "w_c", 1.7, 2},
	{"#041114", .22, {1.0, 1.10, .78}, {4, 8, -6}, "fg", "w_d", 1.5, 1}};
const double SoulMul[3] = {.62, 1.10, 1.12}, SoulAdd[3] = {-6, 10, 10};

struct Reader
{
	const u8 *p, *end; bool ok = true;
	bool need(size_t n) { if (static_cast<size_t>(end - p) < n) ok = false; return ok; }
	template <class T> T get() { T v{}; if (need(sizeof(T))) { std::memcpy(&v, p, sizeof(T)); p += sizeof(T); } return v; }
	std::string name() { const size_t n = get<u8>(); std::string s; if (need(n)) { s.assign(reinterpret_cast<const char*>(p), n); p += n; } return s; }
	void plane(std::vector<u8>& o, size_t size)
	{
		const size_t n = get<u32>();
		if (!need(n)) return;
		const u8* e = p + n;
		o.reserve(size);
		while (p < e)
		{
			const int c = *p++;
			if (c < 128) { const size_t k = std::min(static_cast<size_t>(c) + 1, static_cast<size_t>(e - p)); o.insert(o.end(), p, p + k); p += k; }
			else if (p < e) o.insert(o.end(), static_cast<size_t>(c - 125), *p++);
		}
		if (o.size() != size) ok = false;
	}
};
int pmod(int a, int b) { return ((a % b) + b) % b; }
}

bool Assets::load(const u8* data, size_t size)
{
	Reader r{data, data + size};
	if (size < 4 || std::memcmp(data, "TWR1", 4) != 0) return false;
	r.p += 4;
	for (int n = r.get<u16>(); n > 0 && r.ok; n--)
	{
		matNames.push_back(r.name());
		std::vector<u32> v(r.get<u8>());
		for (u32& c : v) c = r.get<u32>();
		ramps.push_back(v);
	}
	for (int n = r.get<u16>(); n > 0 && r.ok; n--)
	{
		Sheet& s = sheets[r.name()];
		s.W = r.get<u16>(); s.H = r.get<u16>();
		s.f.resize(r.get<u16>());
		for (Frame& f : s.f) for (int* v : {&f.x, &f.y, &f.w, &f.h, &f.ox, &f.oy}) *v = r.get<std::int16_t>();
		const int nn = r.get<u16>();
		for (int i = 0; i < nn; i++) { const std::string k = r.name(); s.names[k] = i; }
		for (int i = r.get<u16>(); i > 0 && r.ok; i--) { const std::string k = r.name(); Anim a; a.first = r.get<u16>(); a.len = r.get<u16>(); a.dirs = r.get<u16>(); s.a[k] = a; }
		for (int i = r.get<u16>(); i > 0 && r.ok; i--)
		{
			auto& l = s.flames[r.name()];
			l.resize(r.get<u16>());
			for (auto& q : l) for (float& v : q) v = r.get<float>();
		}
		const size_t area = static_cast<size_t>(s.W) * static_cast<size_t>(s.H);
		r.plane(s.r, area); r.plane(s.g, area); r.plane(s.b, area);
	}
	for (int n = r.get<u16>(); n > 0 && r.ok; n--)
	{
		Glyph& g = font[r.get<u16>()];
		g.w = r.get<u8>(); g.adv = r.get<u8>(); g.left = r.get<std::int8_t>();
		for (u16& v : g.rows) v = r.get<u16>();
	}
	for (int n = r.get<u16>(); n > 0 && r.ok; n--)
	{
		Icon& e = icons[r.name()];
		e = Icon(); e.side = r.get<u8>();
		const size_t area = static_cast<size_t>(e.side * e.side);
		std::vector<u8> plane[4];
		for (std::vector<u8>& q : plane) r.plane(q, area);
		if (!r.ok) break;
		for (size_t i = 0; i < area; i++) e.px.push_back(plane[3][i] < 128 ? 0u : 0xff000000u | static_cast<u32>(plane[2][i]) << 16 | static_cast<u32>(plane[1][i]) << 8 | plane[0][i]);
	}
	for (int n = r.get<u16>(); n > 0 && r.ok; n--)
	{
		Picture& e = views[r.name()];
		e = Picture(); e.w = r.get<u16>(); e.h = r.get<u16>();
		const size_t area = static_cast<size_t>(e.w) * static_cast<size_t>(e.h);
		std::vector<u8> plane[3];
		for (std::vector<u8>& q : plane) r.plane(q, area);
		if (!r.ok) break;
		for (size_t i = 0; i < area; i++) e.px.push_back(0xff000000u | static_cast<u32>(plane[2][i]) << 16 | static_cast<u32>(plane[1][i]) << 8 | plane[0][i]);
	}
	return r.ok;
}

int Assets::mat(const char* n) const
{
	for (size_t i = 0; i < matNames.size(); i++) if (matNames[i] == n) return static_cast<int>(i);
	return 0;
}

void Renderer::init(const Assets& assets)
{
	A = &assets;
	tex = &assets.sheets.at("tex");
	propSheet = &assets.sheets.at("props");
	const int B[] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
	for (size_t i = 0; i < 16; i++) bayer[i] = B[i] / 16. - .47;
	for (const char* n : {"eye", "fire", "soul", "arc", "slime", "fr", "fg"}) EMI[static_cast<size_t>(assets.mat(n))] = 1;
	RL.assign(256, 1);
	for (size_t i = 0; i < assets.ramps.size(); i++) RL[i] = static_cast<int>(assets.ramps[i].size());
	Ink0 = hexColor("#0b0610"); White = hexColor("#fff6dc"); Red = hexColor("#ff2a1c");
	stoneMat = assets.mat("stone");
	for (int y = 0; y < 24; y++)
		for (int x = -24; x < 24; x++)
		{
			const double a = ((y + .5) / 12 + (x + .5) / 24) / 2, b = ((y + .5) / 12 - (x + .5) / 24) / 2;
			if (a >= 0 && a < 1 && b >= 0 && b < 1) dia.push_back({x, y, fl(a * 24), fl(b * 24), a, b});
		}
	for (size_t i = 0; i < 256; i++)
	{
		const double x = static_cast<double>(i >> 4) / 7.5 - 1, z = static_cast<double>(i & 15) / 7.5 - 1;
		NX[i] = x; NZ[i] = z; NY[i] = std::sqrt(std::max(0., 1 - x * x - z * z));
		sinT[i] = static_cast<int>(std::sin(static_cast<double>(i) / 128 * Tau / 2) * 100);
	}
}

void Renderer::size(int w, int h)
{
	VW = w; VH = h;
	const size_t n = static_cast<size_t>(w * h);
	FB.assign(n, Ink0); ZB.assign(n, Far);
}

void Renderer::theme(Theme t)
{
	themeI = static_cast<int>(t);
	const Look& L = Looks[themeI];
	BG = hexColor(L.bg); AMB = L.amb; REMAP = A->mat(L.stone); flameRamp = A->mat(L.flame);
	LUT.assign(A->ramps.size() * 256, 0);
	for (size_t m = 0; m < A->ramps.size(); m++)
		for (size_t i = 0; i < A->ramps[m].size(); i++)
			for (int w = 0; w < 4; w++)
				for (int s = 0; s < 4; s++)
				{
					u32 o = 0xff000000u;
					for (int q = 0; q < 3; q++)
					{
						double v = A->ramps[m][i] >> (q * 8) & 255;
						v = v * (1 + (L.mul[q] - 1) * w / 3) + L.add[q] * w / 3;
						v = v * (1 + (SoulMul[q] - 1) * s / 3) + SoulAdd[q] * s / 3;
						o |= static_cast<u32>(clampi(rnd(v), 0, 255)) << (q * 8);
					}
					LUT[(((m * 16 + i) * 4 + static_cast<size_t>(w)) * 4) + static_cast<size_t>(s)] = o;
				}
}

// ---------------------------------------------------------------- verden
void Renderer::pickLights(double x, double z, double r)
{
	close.clear();
	for (const Light& l : lights) if (hyp(l.x - x, l.z - z) < l.r + r) close.push_back(l);
}

void Renderer::put(int X, int Y, double z, int mt, int tn, double x, double y, double zz, double nx, double ny, double nz, double mul, double fade)
{
	if (X < c0 || X >= c1 || Y < r0 || Y >= r1) return;
	const size_t p = static_cast<size_t>(Y - WY) * static_cast<size_t>(WW) + static_cast<size_t>(X - WX);
	bool covered = false;
	if (fresh)
	{
		// Et nytt lys fargelegger bare flaten som alt er synlig, og bare så langt lyset når. Bak pynt endres bare styrken på lyset.
		if (static_cast<float>(z) != WB[p] || !reaches(x, y, zz)) return;
		covered = WB[p] != WZ[p];
	}
	else if (z >= WZ[p]) return;
	else WZ[p] = static_cast<float>(z);
	const double b = dither(X, Y);
	const int n = RL[static_cast<size_t>(mt)];
	if (EMI[static_cast<size_t>(mt)]) { if (!covered) WC[p] = LUT[static_cast<size_t>((mt * 16 + clampi(fl(tn / 255. * n), 0, n - 1)) * 16)]; WL[p] = 255; return; }
	double v = AMB + AMB * .5 * ny, warm = 0, cold = 0;
	for (const Light& l : close)
	{
		const double a = l.x - x, e = l.y - y, c = l.z - zz, d = std::sqrt(a * a + e * e + c * c);
		if (d >= l.r) continue;
		const double lm = (nx * a + ny * e + nz * c) / d * .85 + .15;
		if (lm <= 0) continue;
		const double f = l.i * std::pow(1 - d / l.r, 1.4) * lm;
		v += themeI == static_cast<int>(Theme::Galleri) ? f * .72 : f;
		(l.soul ? cold : warm) += f;
	}
	WL[p] = static_cast<u8>(clampd((warm + cold) * 430 * mul, 0, 255));
	if (covered) return;
	v *= mul;
	v += (tn / 110. - 1) * clampd(.35 + v, .3, 1.1);
	const int i = clampi(fl(clampd(v, 0, .999) * n + b * .42), 0, n - 1), w = clampi(fl(warm * 2.6 + b * .5), 0, 3), s = clampi(fl(cold * 2.8 + b * .5), 0, 3);
	WC[p] = fade > 0 && fade <= b + .5 ? BG : LUT[static_cast<size_t>(((mt * 16 + i) * 4 + w) * 4 + s)];
}

void Renderer::column(int X, int Y0, int Y1, double s, double x, double z, double nx, double nz, int u, int dc, bool mirror)
{
	const int row = 5 * Tile + Looks[themeI].skin * WallH;
	for (int Y = std::max(Y0, r0); Y < std::min(Y1, r1); Y++)
	{
		const double y = (s - Y - .5) / KY;
		int v = fl(y * KY);
		double mul = 1, fade = 0;
		if (v < 0)
		{
			fade = clampd(1 + y / 2.3, .001, 1);
			mul = std::min(1., fade * .9);
			v = WallH - 1 - ((-v) % WallH);
			if (fade > .75) fade = 0;
		}
		else v = std::min(v, WallH - 1);
		const int d = y >= 0 ? dc : -1, uu = mirror && dc >= 0 ? fl(u / 24.) * 24 + 23 - pmod(u, 24) : u;
		size_t q = static_cast<size_t>((row + v) * tex->W + pmod(uu, Tile));
		if (d >= 0) { const size_t e = static_cast<size_t>((row + v) * tex->W + Tile + d * 24 + pmod(uu, 24)); if (tex->r[e] != 255) q = e; }
		put(X, Y, depth(x, y, z), tex->r[q], tex->g[q], x, y, z, nx, 0, nz, mul, fade);
	}
}

void Renderer::faceX(double x1, double z0, double z1, double ya, double yb, int dc, int uo)
{
	const int n = rnd((z1 - z0) * 24), X0 = rnd((x1 - z1) * 24);
	for (int c = 0; c < n; c++)
	{
		const double z = z1 - (c + .5) / 24, s = (x1 + z) * 12;
		if (X0 + c >= c0 && X0 + c < c1) column(X0 + c, cei(s - yb * KY - .5), cei(s - ya * KY - .5), s, x1, z, 1, 0, fl(z * 24 - uo), dc, true);
	}
}

void Renderer::faceZ(double z1, double x0, double x1, double ya, double yb, int dc, int uo)
{
	const int n = rnd((x1 - x0) * 24), X0 = rnd((x0 - z1) * 24);
	for (int c = 0; c < n; c++)
	{
		const double x = x0 + (c + .5) / 24, s = (x + z1) * 12;
		if (X0 + c >= c0 && X0 + c < c1) column(X0 + c, cei(s - yb * KY - .5), cei(s - ya * KY - .5), s, x, z1, 0, 1, fl(x * 24 - uo), dc, false);
	}
}

void Renderer::boxTop(double x0, double x1, double z0, double z1, double y)
{
	const int X1 = cei((x1 - z0) * 24), Y1 = cei((x1 + z1) * 12 - y * KY), stone = A->mat(Looks[themeI].stone);
	for (int Y = fl((x0 + z0) * 12 - y * KY); Y < Y1; Y++)
		for (int X = fl((x0 - z1) * 24); X < X1; X++)
		{
			const double s = (Y + .5 + y * KY) / 12, d = (X + .5) / 24, x = (s + d) / 2, z = (s - d) / 2;
			if (x < x0 || x >= x1 || z < z0 || z >= z1) continue;
			const bool seam = pmod(fl(x * 24), 11) == 0 || pmod(fl(z * 24), 13) == 0;
			put(X, Y, depth(x, y, z), stone, seam ? 80 : 122, x, y, z, 0, 1, 0, 1, 0);
		}
}

void Renderer::tile(const Cell& c)
{
	if (fresh && hyp(c.i - fresh->x, c.j - fresh->z) > fresh->r + .8) return;
	const int i = c.i, j = c.j, X0 = (i - j) * 24, Y0 = (i + j - 1) * 12 - rnd(c.h * KY);
	if (X0 + 24 < c0 || X0 - 24 >= c1 || Y0 >= r1 || Y0 + 110 < r0) return;
	pickLights(i, j, 1.2);
	auto isWall = [&](int n) { return n >= 0 && wallSet[static_cast<size_t>(n)]; };
	const bool wa = isWall(at(i - 1, j)), wb = isWall(at(i, j - 1));
	for (const Dia& d : dia)
	{
		const int X = X0 + d.x, Y = Y0 + d.y;
		if (X < c0 || X >= c1 || Y < r0 || Y >= r1) continue;
		const size_t q = static_cast<size_t>((Looks[themeI].skin * Tile + (j % 8) * 24 + d.v) * tex->W + (i % 8) * 24 + d.u);
		const double x = i - .5 + d.a, z = j - .5 + d.b, e = dither(X, Y) * .2;
		put(X, Y, depth(x, c.h, z), c.room >= 3 && F->spec.hub && tex->r[q] == 44 ? 1 : tex->r[q], tex->g[q], x, c.h, z, 0, 1, 0, (wa && d.a + e < .28) || (wb && d.b + e < .28) ? .7 : 1, 0);
	}
	const Cell *a = F->cell(at(i + 1, j)), *b = F->cell(at(i, j + 1));
	if (!a || a->h < c.h) faceX(i + .5, j - .5, j + .5, a ? a->h : -2.4, c.h);
	if (!b || b->h < c.h) faceZ(j + .5, i - .5, i + .5, b ? b->h : -2.4, c.h);
}

void Renderer::wallBox(const Wall& w, double x0, double x1, double z0, double z1)
{
	boxTop(x0, x1, z0, z1, w.h);
	faceX(x1, z0, z1, -2.4, w.h, w.fx && z1 - z0 == 1 ? w.dc : -1, -12);
	faceZ(z1, x0, x1, -2.4, w.h, w.fz && x1 - x0 == 1 ? w.dc : -1, -12);
}

void Renderer::wall(const Wall& w)
{
	if (fresh && hyp(w.i - fresh->x, w.j - fresh->z) > fresh->r + .8) return;
	const int i = w.i, j = w.j, X = (i - j) * 24, Y = (i + j) * 12;
	if (X + 30 < c0 || X - 30 >= c1 || Y + 90 < r0 || Y - 100 >= r1) return;
	pickLights(i + .4, j + .4, 1.6);
	const double q = 2 / 24.;
	if (w.fx) wallBox(w, i + q, i + .5, j - .5, j + .5);
	if (w.fz) wallBox(w, i - .5, i + .5, j + q, j + .5);
	if (!w.fx && !w.fz) wallBox(w, i + q, i + .5, j + q, j + .5);
}

/** Lys for hver av de 256 retningene en piksel kan peke, sett fra ett punkt. */
void Renderer::table(double x, double y, double z, double fill)
{
	struct Ray { double x, y, z, f; bool soul; };
	std::vector<Ray> L;
	for (const Light& l : lights)
	{
		const double a = l.x - x, e = l.y - y, c = l.z - z, d = std::sqrt(a * a + e * e + c * c);
		if (d < l.r && d > 0) L.push_back({a / d, e / d, c / d, l.i * std::pow(1 - d / l.r, 1.4), l.soul});
	}
	for (size_t i = 0; i < 256; i++)
	{
		double v = AMB * (1 + .5 * NY[i]) + fill * (.07 + .20 * std::max(0., NX[i] * .45 + NY[i] * .5 + NZ[i] * .74)), w = 0, s = 0;
		const double r = -.55 * NX[i] + .6 * NY[i] + .1 * NZ[i];
		if (r > 0) v += .22 * r * r;
		for (const Ray& l : L)
		{
			const double m = (l.x * NX[i] + l.y * NY[i] + l.z * NZ[i]) * .85 + .15;
			if (m > 0) { v += m * l.f; (l.soul ? s : w) += m * l.f; }
		}
		TV[i] = v > .8 ? .8 + (v - .8) * .5 : v; // tett på en fakkel skal fargene fortsatt synes
		TW[i] = static_cast<u8>(std::min(3, fl(w * 2.6)) * 4 + std::min(3, fl(s * 2.8)));
	}
}

u32 Renderer::pcol(int m, int g, int b) const
{
	if (m == stoneMat && REMAP >= 0) m = REMAP;
	const int n = RL[static_cast<size_t>(m)];
	if (EMI[static_cast<size_t>(m)]) return LUT[static_cast<size_t>((m * 16 + std::min(n - 1, fl(g / 256. * n))) * 16)];
	double v = TV[static_cast<size_t>(b)];
	v += (g / 110. - 1) * clampd(.35 + v, .3, 1.1);
	return LUT[static_cast<size_t>((m * 16 + clampi(fl(clampd(v, 0, .999) * n), 0, n - 1)) * 16 + TW[static_cast<size_t>(b)])];
}

u32 Renderer::ecol(int m) const
{
	if (m == stoneMat && REMAP >= 0) m = REMAP;
	return LUT[static_cast<size_t>((m * 16 + (RL[static_cast<size_t>(m)] > 6 ? 1 : 0)) * 16)];
}

void Renderer::prop(const Prop& q)
{
	const Sheet& S = *propSheet;
	const Frame& f = S.f[static_cast<size_t>(q.frame)];
	const int X0 = rnd((q.x - q.z) * 24) + f.ox, Y0 = rnd((q.x + q.z) * 12 - q.y * KY) + f.oy;
	if (X0 + f.w < c0 || X0 >= c1 || Y0 + f.h < r0 || Y0 >= r1) return;
	if (fresh && !reaches(q.x + .15, q.y + .8, q.z + .15)) return;
	const double zf = depth(q.x, q.y, q.z);
	table(q.x + .15, q.y + .8, q.z + .15, .6);
	for (int b = std::max(0, r0 - Y0); b < f.h && Y0 + b < r1; b++)
		for (int a = std::max(0, c0 - X0); a < f.w && X0 + a < c1; a++)
		{
			const size_t p = static_cast<size_t>((f.y + b) * S.W + f.x + a);
			const int m = S.r[p];
			if (m == 255) continue;
			const double d = zf + S.g[p + static_cast<size_t>(S.W / 2)] / 55. - 2.2 - .02; // høyre halvdel av arket er dybde
			const size_t o = static_cast<size_t>(Y0 + b - WY) * static_cast<size_t>(WW) + static_cast<size_t>(X0 + a - WX);
			if (fresh ? static_cast<float>(d) != WZ[o] : d >= WZ[o]) continue;
			WZ[o] = static_cast<float>(d);
			WC[o] = m == 250 ? Ink0 : m >= 64 ? ecol(m - 64) : pcol(m, S.g[p], S.b[p]);
		}
}

void Renderer::bake(double x0, double y0, double x1, double y1)
{
	c0 = std::max(WX, fl(x0)); c1 = std::min(WX + WW, fl(x1)); r0 = std::max(WY, fl(y0)); r1 = std::min(WY + WHt, fl(y1));
	if (c0 >= c1 || r0 >= r1) return;
	for (int Y = r0; Y < r1 && !fresh; Y++)
	{
		const std::ptrdiff_t p = static_cast<std::ptrdiff_t>(Y - WY) * WW - WX;
		std::fill(WC.begin() + p + c0, WC.begin() + p + c1, BG);
		std::fill(WZ.begin() + p + c0, WZ.begin() + p + c1, Far);
		std::fill(WL.begin() + p + c0, WL.begin() + p + c1, u8(0));
	}
	for (const Cell& c : F->cells) if (c.used) tile(c);
	for (const Wall& w : F->walls) wall(w);
	for (int Y = r0; Y < r1 && !fresh; Y++) { const std::ptrdiff_t p = static_cast<std::ptrdiff_t>(Y - WY) * WW - WX; std::copy(WZ.begin() + p + c0, WZ.begin() + p + c1, WB.begin() + p + c0); }
	for (const Prop& q : props) prop(q);
}

void Renderer::addLight(const Light& l)
{
	lights.push_back(l);
	const int X = rnd((l.x - l.z) * 24), Y = rnd((l.x + l.z) * 12);
	fresh = &l;
	bake(X - l.r * 34 - 24, Y - l.r * 17 - 100, X + l.r * 34 + 24, Y + l.r * 17 + 90);
	fresh = nullptr;
}

void Renderer::addProp(const std::string& n, double x, double y, double z, int cell)
{
	const auto it = propSheet->names.find(n);
	if (it == propSheet->names.end()) return;
	props.push_back({it->second, x, y, z, cell});
	const auto fi = propSheet->flames.find(n);
	if (fi == propSheet->flames.end()) return;
	for (const auto& q : fi->second)
	{
		flames.push_back({x + q[0], y + q[1], z + q[2], q[3], cell});
		if (q[3] < 1 && std::none_of(lights.begin(), lights.end(), [&](const Light& l) { return hyp(l.x - x, l.z - z) < .8; })) lights.push_back({x + q[0], y + .7, z + q[2], .4, 2.4, false});
	}
}

void Renderer::build(Floor& floor)
{
	F = &floor;
	const Theme k = floor.spec.theme;
	theme(k);
	Rng r(floor.spec.seed + 5);
	const bool dim_ = floor.spec.has(Rule::Morke) || floor.spec.unlit;
	lights.clear(); props.clear(); flames.clear();
	wallSet.assign(floor.cells.size(), 0);
	if (dim_) AMB *= .85;
	int a = 1 << 30, b = 1 << 30, c = -(1 << 30), d = -(1 << 30);
	auto grow = [&](int i, int j) { const int X = (i - j) * 24, Y = (i + j) * 12; a = std::min(a, X); c = std::max(c, X); b = std::min(b, Y); d = std::max(d, Y); };
	for (const Cell& q : floor.cells) if (q.used) grow(q.i, q.j);
	for (const Wall& w : floor.walls) { grow(w.i, w.j); wallSet[static_cast<size_t>(at(w.i, w.j))] = 1; }
	WX = a - 40; WY = b - 120; WW = c - a + 80; WHt = d - b + 240;
	const size_t area = static_cast<size_t>(WW) * static_cast<size_t>(WHt);
	WC.assign(area, BG); WZ.assign(area, Far); WB.assign(area, Far); WL.assign(area, 0);

	const double H[] = {58, 66, 74, 84};
	int n = 0;
	// Veggen rundt en dør: 1 er selve døren og ruten ved siden av, 2 får en fakkel
	auto byDoor = [&](const Wall& w) { int o = 0; for (const Doorway& q : floor.doors) { const int e = q.fx ? std::abs(w.j - q.j) : std::abs(w.i - q.i); if ((q.fx ? w.i == q.i : w.j == q.j) && e < 3) o = e == 2 ? 2 : 1; } return o; };
	// Bak hyller og våpen er veggen hel, uten nisjer og fakler
	auto shelf = [&](const Wall& w)
	{
		for (const Fixture& q : floor.fixtures)
		{
			const std::string f = q.prop; const Cell& e = floor.cells[static_cast<size_t>(q.cell)];
			if ((f.compare(0, 5, "hvelv") == 0 || f.compare(0, 6, "vaapen") == 0 || f.compare(0, 4, "esse") == 0 || f.compare(0, 7, "verktoy") == 0) && (f.back() == 'X' ? w.fx && e.i == w.i + 1 && std::abs(e.j - w.j) < 2 : w.fz && e.j == w.j + 1 && std::abs(e.i - w.i) < 2)) return true;
		}
		return false;
	};
	for (Wall& w : floor.walls)
	{
		w.h = H[fl(r.next() * 4)] / KY;
		w.dc = -1;
		if (w.fx == w.fz) continue;
		if (floor.spec.hub && shelf(w)) { w.h = WallH / KY; continue; }
		n++;
		const double px_ = w.fx ? w.i + .5 : w.i, pz = w.fz ? w.j + .5 : w.j;
		const int beside = byDoor(w);
		if (beside == 1) { w.h = WallH / KY; continue; }
		if (n % 7 == 3 || beside == 2)
		{
			if (floor.spec.unlit) { w.h = WallH / KY; continue; }
			addProp(w.fx ? "brX" : "brZ", px_, 0, pz, -1);
			w.h = WallH / KY;
			lights.push_back({px_ + (w.fx ? .45 : 0), 1.9, pz + (w.fz ? .45 : 0), dim_ ? .55 : .95, dim_ ? 3.4 : 5, false});
		}
		else if (n % (k == Theme::Galleri ? 11 : k == Theme::Kapell || k == Theme::Koret ? 2 : 3) == 0)
		{
			w.dc = fl(r.next() * 3);
			w.h = WallH / KY;
			if ((k == Theme::Krypt || k == Theme::Celler) && w.dc != 1) addProp(w.fx ? "niX" : "niZ", px_, 0, pz, -1);
			if (k == Theme::Klokke && w.dc == 1) lights.push_back({px_ + (w.fx ? .4 : 0), 1, pz + (w.fz ? .4 : 0), .5, 3, false});
		}
	}
	const std::string id = themeDef(static_cast<Theme>(Looks[themeI].skin)).id;
	for (const Cell& q : floor.cells) if (q.used && q.solid && !q.bare) addProp(id + "_s" + std::to_string(fl(r.next() * 3)), q.i, q.h, q.j, -1);
	for (const Decor& q : floor.decor)
	{
		const Cell& e = floor.cells[static_cast<size_t>(q.cell)];
		const int kind = fl(q.v * 4);
		addProp(id + "_d" + std::to_string((k == Theme::Kapell || k == Theme::Koret || k == Theme::Druknet || k == Theme::Hoffet) && kind == 2 ? 0 : kind), e.i + q.x, e.h, e.j + q.z, q.cell);
	}
	for (const Doorway& q : floor.doors) addProp(q.stair ? "porS" : q.fx ? "porX" : "porZ", q.x(), 0, q.z(), -1);
	for (const Fixture& q : floor.fixtures) { const Cell& e = floor.cells[static_cast<size_t>(q.cell)]; addProp(q.prop, e.i + q.x, e.h, e.j + q.z, -1);
		if (floor.desk == q.cell) { lights.push_back({e.i + 0., 2.4, e.j + .6, .8, 6, false}); lights.push_back({e.i + 1., 2, e.j - 2.2, .75, 5, false}); }
		if (floor.anvil == q.cell) lights.push_back({e.i - 1., 1.2, e.j - 1.8, .85, 6, false});
		if (floor.runes == q.cell) lights.push_back({e.i + 0., 1.5, e.j + 0., .8, 3.4, true});
		if (std::string(q.prop) == "trofe1") lights.push_back({e.i + .3, 1.9, e.j + .3, .8, 3, false}); }
	for (const int q : floor.lights) { const Cell& e = floor.cells[static_cast<size_t>(q)]; addProp("lys", e.i, e.h, e.j, -1); }
	bake(-1e9, -1e9, 1e9, 1e9);
}

// ---------------------------------------------------------------- bildet
void Renderer::begin(double x, double y, double z, double ox, double oy)
{
	const double X_ = (x - z) * 24 - (VW - 1) / 2. + ox, Y_ = (x + z) * 12 - y * KY - (VH - 1) / 2. + oy;
	cxp = fl(X_); cyp = fl(Y_); subX = X_ - cxp; subY = Y_ - cyp;
	under.clear(); hero.w = hero.h = 0; lifting = false;
	glowing.clear(); lamps.clear(); shone = {};
	std::fill(FB.begin(), FB.end(), BG);
	std::fill(ZB.begin(), ZB.end(), Far);
	const int a = std::max(0, WX - cxp), b = std::min(VW, WX + WW - cxp);
	if (a >= b) return;
	for (int Y = std::max(0, WY - cyp); Y < std::min(VH, WY + WHt - cyp); Y++)
	{
		const size_t q = static_cast<size_t>(Y + cyp - WY) * static_cast<size_t>(WW) + static_cast<size_t>(cxp + a - WX), p = static_cast<size_t>(Y * VW + a), n = static_cast<size_t>(b - a);
		std::memcpy(&FB[p], &WC[q], n * 4);
		std::memcpy(&ZB[p], &WZ[q], n * 4);
	}
}

void Renderer::shadow(double x, double z, double h, double r)
{
	ground(x + .08, z + .08, h, r, [&](double a, double b, int X, int Y) { return Ink{0, hyp(a, b) < r - .06 + dither(X, Y) * .12 ? 3 : 0}; });
}

int Renderer::frame(const Sheet& s, const char* anim, double dir, int i) const
{
	const auto it = s.a.find(anim);
	if (it == s.a.end()) return 0;
	const Anim& a = it->second;
	return a.first + pmod(rnd(dir / (Tau / a.dirs)), a.dirs) * a.len + clampi(i, 0, a.len - 1);
}

/** Dybden til en linje i figuren, målt fra føttene. Det som er nedenfor føttene, ligger på gulvet nærmere kamera, og følger det. */
static double lineDepth(int below) { return below > 0 ? Renderer::DX / 12 * below : .5 * below / Renderer::KY; }

/** Hvor stor del av figuren som er skjult av det som alt er tegnet, fra 0 til 1. */
double Renderer::covered(const Sheet& S, int fi, double x, double y, double z) const
{
	const Frame& f = S.f[static_cast<size_t>(fi)];
	int fx, fy, all = 0, gone = 0;
	project(x, y, z, fx, fy);
	const double zf = depth(x, y, z) - .36;
	for (int b = 0; b < f.h; b++) for (int a = 0; a < f.w; a++)
	{
		const int X = fx + f.ox + a, Y = fy + f.oy + b;
		if (X < 0 || Y < 0 || X >= VW || Y >= VH || S.r[static_cast<size_t>((f.y + b) * S.W + f.x + a)] == 255) continue;
		all++; gone += zf + lineDepth(Y - fy) > 1e-3 + ZB[static_cast<size_t>(Y * VW + X)];
	}
	return all ? static_cast<double>(gone) / all : 0;
}

void Renderer::actor(const Sheet& S, int fi, double x, double y, double z, const ActorStyle& o)
{
	const Frame& f = S.f[static_cast<size_t>(fi)];
	int fx, fy;
	project(x, y, z, fx, fy);
	const bool big = o.size > 1;
	const int w = big ? rnd(f.w * o.size) : f.w, h = big ? rnd(f.h * o.size) : f.h;
	const int X0 = fx + (big ? rnd(f.ox * o.size) : f.ox), Y0 = fy + (big ? rnd(f.oy * o.size) : f.oy);
	if (X0 + w < 0 || X0 >= VW || Y0 + h < 0 || Y0 >= VH) return;
	const double zf = depth(x, y, z) - .36;
	const int keepRemap = REMAP;
	REMAP = -1;
	table(x, y + 1, z, o.fade ? std::max(1.6, Looks[themeI].figure) : Looks[themeI].figure); // gjenferdet er gjennomsiktig og må alltid lyse
	for (double& v : TV) if (v > .5) v = .5 + .26 * (1 - std::exp((.5 - v) / .26)); // sterkt lys skal ikke bleke figurene hvite
	const std::vector<u32>& pale = A->ramp("ghost");
	// Er mye av helten skjult, for eksempel bak en søyle, lyser omrisset i heltens farge. Det synes også i mørket.
	const bool lost = o.xray && covered(S, fi, x, y, z) > .35;
	for (int b = std::max(0, -Y0); b < h && Y0 + b < VH; b++)
	{
		const int Y = Y0 + b;
		const double zz = zf + lineDepth(Y - fy);
		const int side = o.lean != 0 ? rnd(o.lean * clampd((fy - Y) / 48., 0, 1.3)) : 0;
		for (int a = std::max(0, -X0 - side); a < w && X0 + side + a < VW; a++)
		{
			const size_t q = static_cast<size_t>((f.y + (big ? b * f.h / h : b)) * S.W + f.x + (big ? a * f.w / w : a));
			const int m = S.r[q];
			if (m == 255) continue;
			const int X = X0 + side + a, p = Y * VW + X;
			const size_t P = static_cast<size_t>(p);
			if (o.dissolve > 0 && dither(X >> 1, Y >> 1) + .5 < o.dissolve + (static_cast<double>(b) / h - .5) * .3) continue;
			const bool odd = (X + Y) & 1, em = m < 64 && EMI[static_cast<size_t>(m)];
			if (o.fade && b > h * .62 && odd) continue;
			if (zz > ZB[P])
			{
				const bool edge = lost && m == 250;
				if (!o.xray || (!odd && !edge)) continue;
				if (lifting) under.push_back({P, FB[P]});
				FB[P] = edge ? o.xray : m == 250 ? Ink0 : mix(o.xray, FB[P]);
				if (edge) glowing.push_back({p, FB[P]});
				continue;
			}
			u32 c = m == 250 ? (o.rim ? o.rim : Ink0) : m >= 64 ? ecol(m - 64) : pcol(m, S.g[q], S.b[q]);
			if (o.flash && m < 64) c = mix(mix(c, o.flash), o.flash);
			if (o.dark) c = m == 250 ? hexColor("#4a4258") : mix(mix(c, Ink0), Ink0);
			if (o.ghost && m != 250 && !em) c = mix(c, pale[S.g[q] > 110 ? 5 : 4]);
			if (lifting) under.push_back({P, FB[P]});
			if (o.half) { if (odd) continue; c = mix(c, o.half); }
			else ZB[P] = static_cast<float>(zz);
			FB[P] = c;
			if (em && !o.flash && !o.dark) glowing.push_back({p, c});
		}
	}
	REMAP = keepRemap;
}

void Renderer::moving(const char* name, double x, double y, double z)
{
	const Sheet& S = *propSheet;
	const Frame& f = S.f[static_cast<size_t>(S.names.at(name))];
	int X0, Y0;
	project(x, y, z, X0, Y0);
	X0 += f.ox; Y0 += f.oy;
	if (X0 + f.w <= 0 || X0 >= VW || Y0 + f.h <= 0 || Y0 >= VH) return;
	table(x + .15, y + .8, z + .15, .6);
	const double zf = depth(x, y, z);
	for (int b = std::max(0, -Y0); b < f.h && Y0 + b < VH; b++)
		for (int a = std::max(0, -X0); a < f.w && X0 + a < VW; a++)
		{
			const size_t q = static_cast<size_t>((f.y + b) * S.W + f.x + a), p = static_cast<size_t>((Y0 + b) * VW + X0 + a);
			const int m = S.r[q];
			if (m == 255) continue;
			const float d = static_cast<float>(zf + S.g[q + static_cast<size_t>(S.W / 2)] / 55. - 2.22);
			if (d >= ZB[p]) continue;
			ZB[p] = d;
			FB[p] = m == 250 ? Ink0 : m >= 64 ? ecol(m - 64) : pcol(m, S.g[q], S.b[q]);
		}
}

void Renderer::outline(const Sheet& S, int fi, double x, double y, double z, u32 c)
{
	const Frame& f = S.f[static_cast<size_t>(fi)];
	int fx, fy;
	project(x, y, z, fx, fy);
	const int X0 = fx + f.ox - 3, Y0 = fy + f.oy - 3, w = f.w + 6, h = f.h + 6;
	if (X0 + w < 0 || X0 >= VW || Y0 + h < 0 || Y0 >= VH) return;
	// Utsiden fylles fra hjørnet: 0 er figuren og hullene i den, 1 er utsiden, 2 er den lyse kanten
	std::vector<u8> m(static_cast<size_t>(w * h), 0); std::vector<int> todo{0};
	auto solid = [&](int a, int b) { return a >= 3 && b >= 3 && a < w - 3 && b < h - 3 && S.r[static_cast<size_t>((f.y + b - 3) * S.W + f.x + a - 3)] != 255; };
	m[0] = 1;
	auto each = [&](int n, auto fn) { const int a = n % w; if (a > 0) fn(n - 1); if (a < w - 1) fn(n + 1); if (n >= w) fn(n - w); if (n < w * (h - 1)) fn(n + w); };
	while (!todo.empty()) { const int n = todo.back(); todo.pop_back(); each(n, [&](int q) { if (!m[static_cast<size_t>(q)] && !solid(q % w, q / w)) { m[static_cast<size_t>(q)] = 1; todo.push_back(q); } }); }
	const double zf = depth(x, y, z) - .36;
	for (const int want : {0, 2})
		for (int n = 0; n < w * h; n++)
		{
			if (m[static_cast<size_t>(n)] != 1) continue;
			bool by = false;
			each(n, [&](int q) { by |= m[static_cast<size_t>(q)] == want; });
			if (!by) continue;
			m[static_cast<size_t>(n)] = want ? 3 : 2;
			const int X = X0 + n % w, Y = Y0 + n / w;
			if (X >= 0 && Y >= 0 && X < VW && Y < VH && zf - .5 * std::max(0, fy - Y) / KY - 1.6 < ZB[static_cast<size_t>(Y * VW + X)]) FB[static_cast<size_t>(Y * VW + X)] = want ? Ink0 : c;
		}
}

bool Renderer::touches(const Sheet& S, int fi, double x, double y, double z, double X, double Y) const
{
	const Frame& f = S.f[static_cast<size_t>(fi)];
	int fx, fy;
	project(x, y, z, fx, fy);
	const int a = fl(X) - fx - f.ox, b = fl(Y) - fy - f.oy;
	if (a < 0 || b < 0 || a >= f.w || b >= f.h) return false;
	auto solid = [&](int q) { return S.r[static_cast<size_t>((f.y + b) * S.W + f.x + q)] != 255; };
	bool left = false, right = false;
	for (int q = 0; q <= a; q++) left |= solid(q);
	for (int q = a; q < f.w; q++) right |= solid(q);
	return left && right;
}

void Renderer::flame(double x, double y, double z, double s, double t, double i, const char* rn)
{
	int fx, fy;
	project(x, y, z, fx, fy);
	if (fx < -9 || fy < -30 || fx > VW + 9 || fy > VH + 30) return;
	const int m = rn ? A->mat(rn) : flameRamp, skip = m == A->mat("soul") ? 1 : 0;
	const std::vector<u32>& C = A->ramps[static_cast<size_t>(m)];
	const double zz = depth(x, y, z) - .15, H = s >= 1 ? 13 * s : 5, w = s >= 1 ? 4.2 * s : 1.6, ph = t * 4;
	const bool big = s >= 1;
	for (int b = -2; b < H + 3; b++)
	{
		const double h = b / H, up = std::max(h, 0.);
		const double sway = (1.3 * std::sin(ph * 2 + i * 1.7 + b * .55) + .6 * std::sin(ph * 4 + i + b * .9)) * up * (big ? 1 : .45);
		const double wide = w * std::pow(std::max(.03, 1 - h), .75) * (h > .12 ? 1.15 : .75), top = h / (1 + .13 * std::sin(ph * 3 + i * 2.1));
		for (int a = -8; a < 9; a++)
		{
			const double q = 1 - std::max(std::fabs(a - sway) / wide, top);
			const int X = fx + a, Y = fy - b;
			if (q <= 0 || X < 0 || Y < 0 || X >= VW || Y >= VH) continue;
			const int p = Y * VW + X;
			if (zz >= ZB[static_cast<size_t>(p)]) continue;
			const size_t n = std::min(C.size() - 1, static_cast<size_t>(std::min(5, fl(1.2 + q * (big ? 5.6 : 6.5) * (1 - .45 * up))) + skip));
			FB[static_cast<size_t>(p)] = C[n];
			glowing.push_back({p, C[n]});
		}
	}
}

/** Avstanden fra den avrundede plassen til den ekte. */
void Renderer::heroEnd(double x, double y, double z)
{
	lifting = false;
	const double X = (x - z) * 24, Y = (x + z) * 12 - y * KY;
	hero.dx = X - rnd(X); hero.dy = Y - rnd(Y);
}

/** Flytter helten ut av bildet og over i sitt eget lag. Kalles til slutt, så vann, mørke og effekter følger med. */
void Renderer::lift()
{
	if (under.empty()) return;
	int x0 = VW, y0 = VH, x1 = 0, y1 = 0;
	for (const auto& q : under) { const int X = static_cast<int>(q.first) % VW, Y = static_cast<int>(q.first) / VW; x0 = std::min(x0, X); y0 = std::min(y0, Y); x1 = std::max(x1, X + 1); y1 = std::max(y1, Y + 1); }
	hero.x = x0; hero.y = y0; hero.w = x1 - x0; hero.h = y1 - y0;
	hero.px.assign(static_cast<size_t>(hero.w * hero.h), 0);
	for (const auto& q : under)
	{
		const int X = static_cast<int>(q.first) % VW, Y = static_cast<int>(q.first) / VW;
		hero.px[static_cast<size_t>((Y - y0) * hero.w + X - x0)] = FB[q.first] | 0xff000000u;
		FB[q.first] = q.second;
	}
	under.clear();
}

/** Trappen i The Endless Stair: trinn som svinger oppover innenfor buen, med blekt lys ovenfra. Hver piksel følges innover til den treffer et trinn eller veggen. */
void Renderer::stair(const Doorway& d, double t)
{
	constexpr double W = .57, Spring = 1.38, Run = .20, Rise = .19;
	const double wx = d.x(), wz = d.z();
	const std::vector<u32> &St = A->ramp("w_c"), &L = A->ramp("arc");
	const int X0 = rnd((wx - wz) * 24) - cxp;
	for (int X = std::max(0, X0 - 15); X < std::min(VW, X0 + 15); X++)
	{
		const double u = (X + .5 + cxp) / 24 + wz - wx;
		if (std::fabs(u) > W) continue;
		const double x = wx + u, h = Spring + std::sqrt(std::max(0., W * W - u * u));
		for (int Y = std::max(0, cei((x + wz) * 12 - h * KY - cyp)); Y < std::min(VH, cei((x + wz) * 12 - cyp)); Y++)
		{
			const double y = ((x + wz) * 12 - Y - .5 - cyp) / KY, zz = depth(x, y, wz);
			const size_t P = static_cast<size_t>(Y * VW + X);
			if (ZB[P] < zz - .07) continue;
			ZB[P] = static_cast<float>(zz + 2.4);
			double v = 0; bool lip = false, wall = true;
			for (double in = .01; in < 1.4; in += .01)
			{
				// Trinnene er vifteformet: de er dypere ved ytterveggen enn ved søylen
				const double uu = u - in, yy = y - in * 24 / KY, fan = in + (uu + W) * .30 - .30;
				const double step = std::floor(fan / Run), top_ = fan < 0 ? 0 : (step + 1) * Rise;
				if (yy <= top_) { const bool tread = top_ - yy < .024 || fan < 0; const double f = fan / Run - step; lip = tread && fan > 0 && f < .22; v = (tread ? .44 : .16) + top_ * .22; wall = false; break; }
				if (uu < -W) { const double row = std::fmod(yy * 4.2 + 8, 1.), col = std::fmod(in * 3 + std::floor(yy * 4.2) * .5 + 8, 1.); v = .13 + yy * .19 - (row < .14 || col < .08 ? .09 : 0); break; }
			}
			const double shaft = clampd((y - .55) * .62, 0, 1) * (.92 + .08 * std::sin(t * 1.3 + u * 3)), dz = dither(X + cxp, Y + cyp) * .10;
			const double edge = std::min(W - std::fabs(u), h - y);
			v += dz + (lip ? .20 : 0) - (edge < .05 ? .15 : 0);
			const double glow_ = shaft + (lip ? .16 : 0) + (wall ? 0 : .08) + dz - (edge < .07 ? .4 : 0);
			u32 c = St[static_cast<size_t>(clampi(fl(v * 9), 0, 8))];
			if (glow_ > .34) c = L[static_cast<size_t>(clampi(fl((glow_ - .34) * 7 + (lip ? 1 : 0) + (v > .4)), 0, 5))];
			FB[P] = c;
			if (glow_ > .5) glowing.push_back({static_cast<int>(P), c});
		}
	}
}

void Renderer::door(const Doorway& d, double t, double open, double chains)
{
	constexpr double W = .57, Spring = 1.38;
	const double wx = d.x(), wz = d.z(), side = d.fx ? wz : wx;
	const std::vector<u32> &S = A->ramp(d.road == Road::Gear ? "fire" : "soul"), &Wood = A->ramp("wood"), &Iron = A->ramp("iron"), &Steel = A->ramp("steel"), &Gold = A->ramp("gold");
	auto top = [&](double u) { return Spring + std::sqrt(std::max(0., W * W - u * u)); };
	const int X0 = rnd((wx - wz) * 24) - cxp;
	if (X0 < -60 || X0 > VW + 60) return;
	// Åpningen: gangen innover, sett gjennom veggen
	std::vector<std::pair<int, u32>> lights_;
	for (int X = std::max(0, X0 - 15); X < std::min(VW, X0 + 15); X++)
	{
		const double q = (X + .5 + cxp) / 24, u = d.fx ? wx - q - side : q + wz - side;
		if (std::fabs(u) > W) continue;
		const double x = d.fx ? wx : side + u, z = d.fx ? side + u : wz, h = top(u);
		for (int Y = std::max(0, cei((x + z) * 12 - h * KY - cyp)); Y < std::min(VH, cei((x + z) * 12 - cyp)); Y++)
		{
			const double y = ((x + z) * 12 - Y - .5 - cyp) / KY, zz = depth(x, y, z);
			const size_t P = static_cast<size_t>(Y * VW + X);
			if (ZB[P] < zz - .07) continue;
			ZB[P] = static_cast<float>(zz + 2.4);
			const double a = y / .5, b = (u + W) / .612, k = std::min(a, b), in = k * .612;
			const bool floor_ = a < b;
			const double line = floor_ ? std::fabs(std::fmod(in * 3.2, 1.) - .5) : std::fabs(std::fmod((y - k * .5) * 4 + 8, 1.) - .5);
			const double v = .10 + in * .62 + (floor_ ? .10 : 0) + .09 * std::sin(in * 9 - t * 2.4 + u * 5) + .05 * std::sin(y * 11 + t * 1.7) - (line > .42 ? .12 : 0) + dither(X + cxp, Y + cyp) * .10;
			// Mørkt nærmest karmen, der fløyene står åpne. Lyset ligger som en egen flate innerst.
			const double side_ = std::min(u + W, W - u), edge = std::min(side_ - .17, h - y - .16);
			const double lit_ = (edge < 0 ? .04 : edge < .045 ? .62 : v) * (.25 + .75 * open);
			FB[P] = lit_ < .1 ? Ink0 : S[static_cast<size_t>(clampi(fl(lit_ * 6.4), 0, 5))];
			if (lit_ > .5) lights_.push_back({static_cast<int>(P), FB[P]});
		}
	}
	// Fløyene svinger innover
	const double c = std::cos(open * 1.5), s = std::sin(open * 1.5);
	auto dot = [&](double u, double in, double y, u32 col, double pull = 0)
	{
		const double x = d.fx ? wx - in : side + u, z = d.fx ? side + u : wz - in;
		const int X = fl((x - z) * 24) - cxp, Y = fl((x + z) * 12 - y * KY) - cyp;
		if (X < 0 || Y < 0 || X >= VW || Y >= VH) return;
		const size_t P = static_cast<size_t>(Y * VW + X);
		const double zz = depth(x, y, z) - pull;
		if (zz < ZB[P]) { ZB[P] = static_cast<float>(zz); FB[P] = col; }
	};
	const int dark_ = chains > 0 ? 1 : 0;
	for (const int sd : {-1, 1})
		for (double r = .008; r < W; r += .017)
		{
			const double u0 = W - r, h = top(u0);
			for (double y = .01; y < h; y += .024)
			{
				const bool band = std::fabs(y - .32) < .065 || std::fabs(y - 1.2) < .065, stud = band && std::fabs(std::fmod(r, .19) - .095) < .022;
				const double plank = std::fmod(r, .19);
				int n = 3 + (std::sin(r * 91) > .4) - (plank < .02) * 2 - dark_ - (h - y < .05);
				if (std::sin(y * 23 + std::floor(r / .19) * 7) > .82) n--;
				u32 col = Wood[static_cast<size_t>(clampi(n, 0, static_cast<int>(Wood.size()) - 1))];
				if (band) col = stud ? Iron[6] : Iron[static_cast<size_t>(3 - dark_ + (std::fmod(y + .015, .13) > .11))];
				if (std::fabs(hyp(r - W + .11, y - .80) - .055) < .017) col = Gold[4];
				// Kanten av en åpen fløy er lys, med en mørk strek utenfor, så den skiller seg fra lyset bak
				if (s > .3 && r > W - .05) col = r > W - .02 ? Ink0 : Wood[5];
				dot(sd * (W - r * c), .05 + r * s, y, col);
			}
		}
	// Bare det av lyset som ikke er dekket av fløyene, skal gløde. Ellers skinner det gjennom døren.
	for (const auto& q : lights_) if (FB[static_cast<size_t>(q.first)] == q.second) glowing.push_back(q);
	if (chains <= 0) return;
	// To lenker i kryss og en hengelås. Når de løsner, faller de ned.
	const double drop = (1 - chains) * (1 - chains) * 2.2;
	for (const int sd : {-1, 1})
		for (double k = 0; k <= 1; k += .008)
		{
			const double u = sd * lerp(-.60, .60, k), y = lerp(1.62, .34, k) - .10 * std::sin(k * Tau / 2) - drop;
			if (y < .03) continue;
			const int link = fl(k * 17);
			const double wide = link % 2 ? .012 : .034;
			for (const double e : {-wide, 0., wide}) dot(u + e * .5, -.07, y + e, (link % 2 == 0 && e == 0) ? Ink0 : Steel[static_cast<size_t>(e > 0 ? 6 : link % 2 ? 5 : 4)], .10);
			dot(u, -.06, y - wide - .035, Ink0, .09);
		}
	static const char* Lock[] = {"...#####...", "..#bbbbb#..", ".#bb###bb#.", ".#b#...#b#.", ".#b#...#b#.", "###########", "#cddddddea#", "#cdd###dea#", "#cd#####ea#", "#cdd###dea#", "#cddd#ddea#", "#cddd#ddea#", "#caaaaaaaa#", "###########"};
	int X, Y;
	project(d.fx ? wx + .1 : side, .98 - drop, d.fx ? side : wz + .1, X, Y);
	const double zz = depth(d.fx ? wx + .1 : side, .9, d.fx ? side : wz + .1) - .3;
	if (.98 - drop > .2)
		for (int b = 0; b < 14; b++)
			for (int a = 0; a < 11; a++)
			{
				const char k = Lock[b][a];
				if (k != '.') pxz(X - 5 + a, Y - 7 + b, k == '#' ? Ink0 : k == 'b' ? Steel[5] : Gold[k == 'a' ? 2 : k == 'c' ? 6 : k == 'd' ? 4 : 3], zz);
			}
}

const std::vector<u32>& Renderer::picture(const Sheet& S, int fi, bool dark_)
{
	std::vector<u32>& out = pictures[{&S, fi * 2 + dark_}];
	if (!out.empty()) return out;
	const Frame& f = S.f[static_cast<size_t>(fi)];
	out.assign(static_cast<size_t>(std::max(1, f.w * f.h)), 0u);
	const int keepRemap = REMAP;
	const double keepAmb = AMB;
	std::vector<Light> L = {{1.5, 2.4, 1.2, .62, 7, false}};
	REMAP = -1; AMB = .2;
	std::swap(L, lights);
	table(0, 1, 0, 1);
	std::swap(L, lights);
	AMB = keepAmb;
	for (int b = 0; b < f.h; b++)
		for (int a = 0; a < f.w; a++)
		{
			const size_t q = static_cast<size_t>((f.y + b) * S.W + f.x + a);
			const int m = S.r[q];
			if (m != 255) out[static_cast<size_t>(b * f.w + a)] = m == 250 ? Ink0 : dark_ ? 0xff30202bu : m >= 64 ? ecol(m - 64) : pcol(m, S.g[q], S.b[q]);
		}
	REMAP = keepRemap;
	return out;
}

void Renderer::glow(double x, double y, double z, int r, u32 c)
{
	int fx, fy;
	project(x, y, z, fx, fy);
	for (int b = -r; b <= r; b++)
		for (int a = -r; a <= r; a++)
		{
			const double d = hyp(a, b) / r;
			const int X = fx + a, Y = fy + b;
			if (d > 1 || X < 0 || Y < 0 || X >= VW || Y >= VH || dither(X + cxp, Y + cyp) + .47 > (1 - d) * .8) continue;
			const int p = Y * VW + X;
			FB[static_cast<size_t>(p)] = mix(FB[static_cast<size_t>(p)], c);
			glowing.push_back({p, FB[static_cast<size_t>(p)]});
		}
}

void Renderer::orb(double x, double y, double z, int r, const char* rn)
{
	int fx, fy;
	project(x, y, z, fx, fy);
	const std::vector<u32>& S = A->ramp(rn);
	const size_t from = std::string(rn) == "ghost" ? 2 : 0;
	const double zz = depth(x, y, z) - .4;
	for (int b = -r; b <= r; b++)
		for (int a = -r; a <= r; a++)
		{
			const double d = hyp(a, b) / (r + .4);
			const int X = fx + a, Y = fy + b;
			if (d > 1 || X < 0 || Y < 0 || X >= VW || Y >= VH) continue;
			const int p = Y * VW + X;
			if (zz > ZB[static_cast<size_t>(p)]) continue;
			FB[static_cast<size_t>(p)] = S[std::min(S.size() - 1, from + static_cast<size_t>(clampi(5 - fl(d * d * 4.6), 0, 5)))];
			glowing.push_back({p, FB[static_cast<size_t>(p)]});
		}
}

void Renderer::water(double wy, double t)
{
	static const u32 C[4] = {hexColor("#0a4a52"), hexColor("#062c36"), hexColor("#2f9a92"), hexColor("#9fe8c8")};
	const int t1 = fl(t * 22), t2 = fl(t * 31);
	auto wave = [&](int i) { return sinT[static_cast<size_t>(i & 255)]; };
	for (int Y = 0; Y < VH; Y++)
	{
		const double s = (Y + .5 + cyp + wy * KY) / 12, zw = DX * s + DY * wy;
		for (int X = 0; X < VW; X++)
		{
			const size_t p = static_cast<size_t>(Y * VW + X);
			const double df = ZB[p] - zw;
			if (df <= 0) continue;
			const double d = (X + cxp) / 24.;
			const int a = static_cast<int>((s + d) * 30), b = static_cast<int>((s - d) * 30), v = wave(a + t1) + wave(b * 2 - t2) + wave(a * 3 + b * 2 + t1);
			// Glansen kommer i flak: noen steder store flekker, andre steder nesten ingen
			const int bar = v > 205 ? 250 + (wave((a * 5 - b * 3) / 16 + t1 / 6) + wave((a * 2 + b * 7) / 16 - t2 / 7)) * 2 / 5 : 999;
			if (df < .05) FB[p] = (X + Y + t1) & 3 ? C[3] : C[2];
			else if (v > bar) FB[p] = v > bar + 55 ? C[3] : C[2];
			else if (df < .5) FB[p] = mix(FB[p], C[0]);
			else if (df < 1.1) FB[p] = mix(mix(FB[p], C[1]), C[0]);
			else FB[p] = ((X + Y) & 1) && v < -120 ? C[1] : mix(C[0], C[1]);
		}
	}
}

/** Hvor mørk en piksel skal bli, i åttedeler. Lyskildene i etasjen beholder styrken, så tente lys synes godt. */
int Renderer::gloom(int X, int Y) const
{
	const int K[] = {5, 6, 6, 7};
	const int wx = X + cxp - WX, wy = Y + cyp - WY;
	const double L = wy >= 0 && wy < WHt && wx >= 0 && wx < WW ? WL[static_cast<size_t>(wy) * static_cast<size_t>(WW) + static_cast<size_t>(wx)] / 255. : 0;
	const int f = fl(L * 7 + dither(X + cxp, Y + cyp) * .9 + .45);
	return f < 4 ? std::min(8, K[std::max(0, f)] + relief(X, Y)) : 8;
}

void Renderer::dark()
{
	for (auto& q : under) q.second = scaled(q.second, gloom(static_cast<int>(q.first) % VW, static_cast<int>(q.first) / VW));
	for (int Y = 0; Y < VH; Y++) for (int X = 0; X < VW; X++) if (const int k = gloom(X, Y); k < 8) scaleAt(static_cast<size_t>(Y * VW + X), k);
}

void Renderer::dim(int k)
{
	for (auto& q : under) q.second = scaled(q.second, k);
	for (size_t p = 0; p < FB.size(); p++) scaleAt(p, k);
}

void Renderer::eyes()
{
	for (const auto& q : glowing) FB[static_cast<size_t>(q.first)] = q.second;
	glowing.clear();
}

void Renderer::portrait(int cls, int i, int X, int Y, double t)
{
	const Sheet& S = A->sheets.at("portrett");
	const Frame& f = S.f[static_cast<size_t>(cls * 6 + i)];
	const int keepRemap = REMAP;
	const double keepAmb = AMB;
	std::vector<Light> L = {{1.5, 2.4, 1.2, .56, 7, false}, {-2, 1.6, .2, .75 + .05 * std::sin(t * 3), 4.6, true}};
	REMAP = -1; AMB = .17;
	std::swap(L, lights);
	table(0, 1, 0, 1);
	std::swap(L, lights);
	AMB = keepAmb;
	for (int b = 0; b < f.h; b++)
		for (int a = 0; a < f.w; a++)
		{
			const size_t q = static_cast<size_t>((f.y + b) * S.W + f.x + a);
			const int m = S.r[q];
			if (m != 255) px(X + f.ox + a, Y + f.oy + b, m == 250 ? Ink0 : m >= 64 ? ecol(m - 64) : pcol(m, S.g[q], S.b[q]));
		}
	REMAP = keepRemap;
}

// ---------------------------------------------------------------- flater og skrift
void Canvas::rect(int x, int y, int w, int h, u32 c)
{
	if (drawn) drawn->push_back({x, y, w, h, ""});
	for (int b = std::max(box[1], y); b < std::min(box[3], y + h); b++)
		for (int a = std::max(box[0], x); a < std::min(box[2], x + w); a++) px[static_cast<size_t>(b * W + a)] = c;
}

void Canvas::image(int x, int y, const std::vector<u32>& a, int w, int h, int scale)
{
	for (int Y = std::max(box[1], y); Y < std::min(box[3], y + h * scale); Y++)
		for (int X = std::max(box[0], x); X < std::min(box[2], x + w * scale); X++)
			if (const u32 c = a[static_cast<size_t>((Y - y) / scale * w + (X - x) / scale)]) px[static_cast<size_t>(Y * W + X)] = c;
}

void Canvas::shade(int x, int y, int w, int h)
{
	for (int b = std::max(box[1], y); b < std::min(box[3], y + h); b++)
		for (int a = std::max(box[0], x); a < std::min(box[2], x + w); a++) { u32& c = px[static_cast<size_t>(b * W + a)]; c = 0xff000000u | (c >> 2 & 0x3f3f3f); }
}

namespace
{
int nextCode(const std::string& s, size_t& i)
{
	const int c = static_cast<u8>(s[i++]);
	if (c < 0x80) return c;
	const int more = c >= 0xE0 ? 2 : 1;
	int v = c & (more == 2 ? 15 : 31);
	for (int k = 0; k < more && i < s.size(); k++) v = v << 6 | (static_cast<u8>(s[i++]) & 63);
	return v;
}
}

int Canvas::textWidth(const std::string& s, int scale) const
{
	int w = 0;
	for (size_t i = 0; i < s.size();) { const auto it = A->font.find(nextCode(s, i)); if (it != A->font.end()) w += it->second.adv; }
	return w * scale;
}

/** Store bokstaver er 10 piksler høye og begynner i y. Linjehøyden er 14. Begge ganges med scale. */
void Canvas::text(int x, int y, const std::string& s, u32 c, int scale, bool outline, bool title)
{
	if (drawn) drawn->push_back({x, y, textWidth(s, scale), 10 * scale, s});
	std::vector<Drawn>* const told = drawn; drawn = nullptr; // bokstavene er flater, men de teller ikke
	if (notes)
	{
		const int l = std::max(x, box[0]), t = std::max(y, box[1]), r = std::min(x + textWidth(s, scale), box[2]), b = std::min(y + 10 * scale, box[3]);
		if (r > l && b > t) notes->push_back({l, t, r - l, b - t});
	}
	static const u32 T[4] = {hexColor("#fff6dc"), hexColor("#e8cf9a"), hexColor("#c08a5a"), hexColor("#7c4438")};
	for (int pass = outline ? 0 : 1; pass < 2; pass++)
	{
		int X = x;
		for (size_t i = 0; i < s.size();)
		{
			const auto it = A->font.find(nextCode(s, i));
			if (it == A->font.end()) continue;
			const Glyph& g = it->second;
			for (int b = 0; b < 20; b++)
				for (int a = 0; a < g.w; a++)
				{
					if (!(g.rows[static_cast<size_t>(b)] >> a & 1)) continue;
					const int gx = X + (g.left + a) * scale, gy = y + (b - 4) * scale;
					if (pass == 0) rect(gx - 1, gy - 1, scale + 2, scale + (title ? 4 : 2), hexColor("#0b0610"));
					else rect(gx, gy, scale, scale, title ? T[b < 8 ? 0 : b < 10 ? 1 : b < 12 ? 2 : 3] : c);
				}
			X += g.adv * scale;
		}
	}
	drawn = told;
}

std::vector<std::string> Canvas::wrap(const std::string& s, int width) const
{
	std::vector<std::string> l;
	std::string row;
	for (size_t i = 0; i <= s.size();)
	{
		const size_t e = std::min(s.find(' ', i), s.size());
		const std::string word = s.substr(i, e - i), q = row.empty() ? word : row + " " + word;
		if (!row.empty() && textWidth(q) > width) { l.push_back(row); row = word; }
		else row = q;
		i = e + 1;
	}
	if (!row.empty()) l.push_back(row);
	return l;
}
}
