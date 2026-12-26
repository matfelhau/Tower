// TO UTGANGER: en trygg vei til en kiste med sjeler, eller en farlig til en med gear. Merkene over dørene og skiltet med det som venter.
// Hvor dørene og kisten står, bestemmes i Gen.cpp. Tegnet av designteamet (skisser/two-exits).
#include "Ui.h"

namespace tower
{
using namespace ink;
namespace
{
/** Symbolet i et felt fra -8 til 8. 0 er tomt, 1 hovedfarge, 2 lys. */
int symbol(Road r, double x, double y)
{
	if (r == Road::Souls) // en sjel: dråpe med flammetunge
	{
		const double top = clampd((y + 8) / 9, 0, 1), w = y < 2 ? 5.6 * std::pow(top, 1.3) : std::sqrt(std::max(0., 33 - (y - 2) * (y - 2))), c = y < 2 ? 1.8 * std::sin((2 - y) * .42) : 0;
		if (y < -8 || std::fabs(x - c) > w) return 0;
		return hyp(x, (y - 3.2) * .8) < 3.2 ? 2 : 1;
	}
	const double u = (x - y) * .7071, v = (x + y) * .7071; // et sverd: u langs klingen, opp mot høyre
	if (std::fabs(v) < 1.35 && u > -3 && u < 10.5 - std::fabs(v)) return v < 0 ? 2 : 1;
	if (std::fabs(u + 3.6) < .9 && std::fabs(v) < 4.4) return 2;
	if (std::fabs(v) < .9 && u < -4 && u > -8) return 1;
	return hyp(u + 8.6, v) < 1.5 ? 2 : 0;
}
}

int roadSouls(int depth) { return 12 + 2 * std::min(depth, 9); }

void Renderer::medal(const Doorway& d, double t, bool near_)
{
	const std::vector<u32> &C = A->ramp(d.road == Road::Gear ? "fire" : "soul"), &Rim = A->ramp("gold"), &Bone = A->ramp("bone"), &Iron = A->ramp("iron"), &Eye = A->ramp("fr");
	const double wx = d.x() + (d.fx ? .16 : 0), wz = d.z() + (d.fx ? 0 : .16), zz = depth(wx, 2.2, wz) - .5, puls = std::sin(t * 2.6);
	int X, Y;
	project(wx, 2.36, wz, X, Y);
	if (X < -20 || Y < -20 || X > VW + 20 || Y > VH + 20) return;
	for (int b = -14; b <= 14; b++) for (int a = -14; a <= 14; a++)
	{
		const double r = hyp(a, b);
		if (r > 14.2) continue;
		const int k = r < 10 ? symbol(d.road, a, b) : 0;
		u32 c = Iron[b > 6 ? 1 : 0];
		if (r > 13.2 || (r > 10 && r <= 10.8)) c = Ink0;
		else if (r > 10.8) c = Rim[static_cast<size_t>(clampi(4 - fl((a + b) / 8.) + (near_ ? 1 : 0), 2, 7))];
		else if (k) c = C[std::min(C.size() - 1, static_cast<size_t>(k == 2 ? 4 + (puls > .4) : 2 + (puls > -.4)))];
		else if (r > 8.6) c = mix(Ink0, C[1]);
		pxz(X + a, Y + b, c, zz);
	}
	if (d.road != Road::Gear) return;
	// To hodeskaller nederst på kanten, med glødende øyne. Faren sees altså på formen, ikke bare på fargen
	static const char* const Skull[] = {"..bbbb..", ".bbbbbb.", ".bbbbbb.", ".beebee.", ".bbaabb.", "..bbbb..", "..b.b..."};
	auto dot = [&](int q, int w) { return q < 0 || w < 0 || q > 7 || w > 6 ? '.' : Skull[w][q]; };
	for (const double v : {-.41, .41})
	{
		const int cx = rnd(std::sin(v) * 13), cy = rnd(std::cos(v) * 13);
		for (int b = -1; b < 8; b++) for (int a = 0; a < 8; a++)
		{
			const char k = dot(a, b);
			const bool line = k == '.' && (dot(a - 1, b) != '.' || dot(a + 1, b) != '.' || dot(a, b - 1) != '.' || dot(a, b + 1) != '.');
			if (k != '.' || line) pxz(X + cx + a - 4, Y + cy + b - 3, line ? Ink0 : k == 'b' ? Bone[a < 5 && b < 4 ? 7 : 5] : k == 'e' ? Eye[puls > 0 ? 3 : 2] : Bone[1], zz - .02);
		}
	}
}

/** Neste etasje blir slik skiltet over døren sa. */
void Game::takeRoad(Road r)
{
	const size_t next = static_cast<size_t>(run.i) + 1;
	if (r == Road::None || run.lab) return;
	while (run.endless && run.plan.size() <= next) run.plan.push_back(stairFloor(run.seed, static_cast<int>(run.plan.size())));
	if (next >= run.plan.size()) return;
	run.plan[next].road = r; tally(r == Road::Gear ? "roads.gear" : "roads.souls");
}

/** Den av to dører helten står nær nok til å lese skiltet på, eller -1. */
int Game::nearWay() const
{
	int n = -1; double best = 3.4;
	for (size_t i = 0; i < F.doors.size(); i++) if (F.doors[i].road != Road::None) if (const double d = hyp(p.x - F.doors[i].x(), p.z - F.doors[i].z()); d < best) { best = d; n = static_cast<int>(i); }
	return n;
}

std::array<int, 4> Game::mapBox()
{
	const bool s = tight(); const int M = s ? 12 : 16, W = shownW(); int w = std::max({s ? 124 : 176, U.textWidth(F.name()), U.textWidth(goalLine())}), h = (s ? 78 + 22 : 108 + 27) + 14;
	if (run.endless) { int n = 0; const std::string a = ahead(n); w = std::max({w, U.textWidth(a), n ? U.textWidth("Boss on the next floor") : 0}); h = (s ? 78 + 40 + 15 : 108 + 52 + 17) + 14; }
	return {W - M - w - 6, 0, W, M + h};
}

/** Skiltet: hva som venter, og hva det koster. Det vises også før dørene åpner seg. */
void Game::waySign()
{
	if (F.bars.empty()) signBox = {}; // ellers har hearth() satt den
	const int i = signBox[2] ? -1 : nearWay(); // en spak går foran
	if (i < 0 || mode != Mode::Play || leaving >= 0 || over > 0) return;
	const Doorway& d = F.doors[static_cast<size_t>(i)]; const bool gear = d.road == Road::Gear;
	const std::string name = gear ? "The Dangerous Way" : "The Quiet Way", a = gear ? "A chest with rare gear or better" : "A chest with " + std::to_string(roadSouls(run.i + 1)) + " souls", b = gear ? "More enemies, and stronger ones" : "Fewer enemies";
	auto ux = [&](double v) { return rnd((v - R.subX) * pixelScale / textScale); };
	auto uy = [&](double v) { return rnd((v - R.subY) * pixelScale / textScale); };
	int X, Y; R.project(d.x(), 2.36, d.z(), X, Y);
	const int W = shownW(), H = shownH(), w = std::max({U.textWidth(name), U.textWidth(a), U.textWidth(b)}) + 24, h = 60, tip = ux(X);
	int px, py; R.project(p.x, p.y, p.z, px, py);
	const int hx0 = ux(px - 20) - 4, hx1 = ux(px + 20) + 4, hy0 = uy(py - 60), hy1 = uy(py + 4), over_ = uy(Y - 16) - h - 10, mid = clampi(tip - w / 2, 6, W - w - 6), top = cardT > 0 ? 110 : horde.wave && horde.wave != Horde::Done ? 72 : 8;
	const auto map_ = mapBox();
	auto fits = [&](int q, int v) { return (q + w + 3 <= map_[0] || v >= map_[3] + 3) && v >= top && v + h + 6 <= H && q >= 6 && q + w + 6 <= W && (q - 3 >= hx1 || q + w + 3 <= hx0 || v - 9 >= hy1 || v + h + 9 <= hy0); };
	int x = mid, y = std::max(top, over_); bool above = y == over_;
	if (!fits(mid, over_)) for (const auto& q : {std::pair<int, int>{hx1 + 6, over_}, {hx0 - w - 6, over_}, {hx1 + 6, hy0}, {hx0 - w - 6, hy0}, {std::min(hx1 + 6, W - w - 6), std::max(hy0, map_[3] + 3)}, {mid, hy1 + 12}, {std::min(mid, map_[0] - w - 4), hy1 + 12}, {hx0 - w - 6, map_[3] + 3}}) if (fits(q.first, q.second)) { x = q.first; y = q.second; above = y == over_; break; }
	signBox = {x, y, w, h}; heroBox = {hx0, hy0, hx1 - hx0, hy1 - hy0};
	U.rect(x - 2, y - 2, w + 4, h + 4, Line); U.rect(x - 1, y - 1, w + 2, h + 2, Edge); U.rect(x, y, w, h, Ground);
	if (above) { const int cx = clampi(tip, x + 9, x + w - 9); for (int k = 0; k < 6; k++) { U.rect(cx - 7 + k, y + h + 1 + k, 14 - 2 * k, 1, Line); U.rect(cx - 6 + k, y + h + 1 + k, 12 - 2 * k, 1, Edge); } }
	middle(x + w / 2, y + 7, name, Gold); middle(x + w / 2, y + 24, a, Text); middle(x + w / 2, y + 41, b, gear ? Red : Dim);
}
}
