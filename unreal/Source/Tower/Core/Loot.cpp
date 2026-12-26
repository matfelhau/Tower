// GEAR PÅ GULVET: det fiender og kister slipper, lyset over det, skiltet med navn og sammenligning, og å plukke det opp.
#include "Ui.h"

namespace tower
{
using namespace ink;
namespace
{
constexpr double Reach = 1.15;
/** Kjernen i lysstrålen. Fargen rundt er den til sjeldenheten. */
u32 core(Rarity r) { static const u32 C[] = {hexColor("#e8dcc8"), hexColor("#d8ecff"), hexColor("#f2dcff"), hexColor("#fff0c0")}; return C[static_cast<size_t>(r)]; }
u32 tint(const Item& i) { return rarityDef(i.rarity).color; }
}

/** Slipper en gjenstand. Den lander på en ledig rute ved siden av, så to aldri ligger oppå hverandre. */
void Game::drop(double x, double z, Rarity least)
{
	if (!counts()) return;
	Drop d{x, z, x, z, rollItem(luck, run.cls, tier(), least)};
	const Cell* from = cellAt(x, z);
	const double turn = luck.next() * Tau;
	double best = -1;
	for (int i = 0; i < 24; i++)
	{
		const double r = .75 + .45 * (i / 8), a = turn + i * Tau / 8, nx = x + std::cos(a) * r, nz = z + std::sin(a) * r;
		const Cell* c = cellAt(nx, nz);
		if (!c || !c->isFree() || caged(nx, nz) != caged(x, z) || (from && std::fabs(c->h - from->h) > .3)) continue;
		double room = 1.2;
		for (const Drop& o : drops) room = std::min(room, hyp(o.x - nx, o.z - nz));
		if (room > best) { best = room; d.x = nx; d.z = nz; if (room >= 1.2) break; }
	}
	drops.push_back(std::move(d));
}

/** Legger gjenstanden i sekken. Den er trygg først når runden er over. */
void Game::take(Item it)
{
	if (!counts()) return;
	it.loose = true;
	run.found++; tally("gear.found"); tally(std::string("gear.") + rarityDef(it.rarity).id);
	audio.play(it.rarity == Rarity::Common ? Sfx::Take : it.rarity == Rarity::Rare ? Sfx::Rare : it.rarity == Rarity::Epic ? Sfx::Epic : Sfx::Legend);
	burst(p.x, p.y + 1, p.z, tint(it), it.rarity == Rarity::Common ? 8 : 18, 3);
	gains.push_back({it}); if (gains.size() > 3) gains.erase(gains.begin());
	save.gear.add(std::move(it)); saveDirty = true;
}

/** Gull og jern er trygt med en gang, som sjeler. */
void Game::earn(int gold, int iron)
{
	if (!counts()) return;
	save.gold = bounded(static_cast<long long>(save.gold) + gold); save.iron = bounded(static_cast<long long>(save.iron) + iron); saveDirty = true;
	tally("gold", gold);
	if (purse.t > 2.4) purse = Purse();
	purse.gold += gold; purse.iron += iron; purse.t = 0;
}

/** Det helten nettopp fikk av gull og jern, nederst til høyre. */
void Game::purseSign(int y)
{
	if (purse.t > 3.2) return;
	const std::string g = "+" + std::to_string(purse.gold), i = "+" + std::to_string(purse.iron);
	const int w = 32 + U.textWidth(g) + (purse.iron ? 26 + U.textWidth(i) : 0) + 8, x = shownW() - (tight() ? 12 : 16) - w;
	U.rect(x - 2, y - 2, w + 4, 26, Line); U.rect(x - 1, y - 1, w + 2, 24, hexColor("#7c4c26")); U.rect(x, y, w, 22, Ground);
	pic("gold", x + 8, y + 4); U.text(x + 26, y + 6, g, Gold, 1, true);
	if (purse.iron) { ingot(x + 34 + U.textWidth(g), y + 4); U.text(x + 52 + U.textWidth(g), y + 6, i, Text, 1, true); }
}

void Game::loot(double dt)
{
	purse.t += dt;
	for (Gain& q : gains) q.t += dt;
	gains.erase(std::remove_if(gains.begin(), gains.end(), [](const Gain& q) { return q.t > 3.2; }), gains.end());
	atDrop = -1; double best = Reach;
	for (size_t i = 0; i < drops.size(); i++)
	{
		Drop& d = drops[i]; const double was = d.t; d.t += dt;
		if (was < Drop::Fly && d.t >= Drop::Fly && d.it.rarity > Rarity::Common) burst(d.x, groundH(d.x, d.z) + .1, d.z, tint(d.it), 6 + 6 * static_cast<int>(d.it.rarity), 2.5);
		if (d.t < Drop::Fly || barred(p.x, p.z, d.x, d.z)) continue;
		if (const double w = hyp(d.x - p.x, d.z - p.z); w < best) { best = w; atDrop = static_cast<int>(i); }
	}
	if (over > 0 || p.down || leaving >= 0) atDrop = -1;
	if (atDrop < 0 || close >= 0 || !in_.use) return; // en spak går foran
	in_.use = false;
	Item it = std::move(drops[static_cast<size_t>(atDrop)].it);
	drops.erase(drops.begin() + atDrop); atDrop = -1;
	take(std::move(it));
}

/** Skinnet på gulvet. */
void Game::drawDropFloor()
{
	for (const Drop& d : drops)
	{
		if (d.t < Drop::Fly || d.it.rarity == Rarity::Common) continue;
		const u32 c = tint(d.it); const double r = .40 + .03 * std::sin(t * 3), h = groundH(d.x, d.z);
		R.ground(d.x, d.z, h, .62, [&](double a, double b, int X, int Y) { const double w = hyp(a, b), k = R.dither(X, Y) + .5; return w > r + .15 ? Ink{} : w > r ? (k < .55 - (w - r) * 3 ? Ink{c, 1} : Ink{}) : k < .30 + .35 * w ? Ink{c, 1} : Ink{}; });
	}
}

void Game::drawDrops()
{
	for (const Drop& d : drops)
	{
		const double u = clampd(d.t / Drop::Fly, 0, 1), x = lerp(d.fx, d.x, u), z = lerp(d.fz, d.z, u), h = groundH(d.x, d.z), y = h + 4 * u * (1 - u) * 1.1 + (u >= 1 ? .08 + .05 * std::sin(t * 3 + d.x) : .1);
		const int grade = static_cast<int>(d.it.rarity); const double deep = Renderer::depth(x, y, z) - .15;
		if (u >= 1 && grade)
		{
			// Jo sjeldnere, jo høyere lys
			const int tall = (grade == 1 ? 34 : grade == 2 ? 62 : 118), w = grade + 1; int X, Y; R.project(d.x, h, d.z, X, Y);
			const double in = clampd((d.t - Drop::Fly) / .25, 0, 1);
			for (int j = 14; j < tall * in; j++) for (int i = -w; i <= w; i++)
			{
				const double k = (1 - std::abs(i) / (w + 1.)) * (1 - j / static_cast<double>(tall)) * (.92 + .12 * std::sin(t * 7 + j * .22));
				if (R.dither(X + i, Y - j) + .42 < k) R.pxz(X + i, Y - j, std::abs(i) < w * .4 ? core(d.it.rarity) : tint(d.it), deep + .3);
			}
		}
		const auto pic_ = assets.icons.find("g_" + d.it.icon());
		if (pic_ == assets.icons.end()) continue;
		const Icon& e = pic_->second; int X, Y; R.project(x, y, z, X, Y);
		for (int b = 0; b < e.side; b++) for (int a = 0; a < e.side; a++) if (const u32 c = e.px[static_cast<size_t>(b * e.side + a)]; c >> 24) R.pxz(X - e.side / 2 + a, Y - e.side + 2 + b, c, deep);
	}
}

/** Navnene over gear på gulvet, sammenligningen med det man har på, og det man nettopp fikk. */
void Game::dropSigns()
{
	const int W = shownW(), H = shownH(); const bool s = tight();
	auto ux = [&](double v) { return rnd((v - R.subX) * pixelScale / textScale); };
	auto uy = [&](double v) { return rnd((v - R.subY) * pixelScale / textScale); };
	auto frame = [&](int x, int y, int w, int h, u32 c) { U.rect(x - 2, y - 2, w + 4, h + 4, Line); U.rect(x - 1, y - 1, w + 2, h + 2, c); U.rect(x, y, w, h, Ground); };
	// Øverst til høyre står kartet og målet, og øverst til venstre etasjen og Echoes
	const int under = s ? (run.endless ? 160 : 132) : (run.endless ? 204 : 172);
	const bool crowded = spreeTier() || (horde.wave && horde.wave != Horde::Done); // rekken og bølgene står øverst i midten
	auto busy = [&](int x, int y, int w) { return (x + w > W - 200 && y < under) || (run.endless && x < 230 && y < 110) || (crowded && x < W / 2 + 130 && x + w > W / 2 - 130 && y < 130); };
	std::array<int, 4> panel{};
	if (mode == Mode::Play && atDrop >= 0 && close < 0)
	{
		const Drop& d = drops[static_cast<size_t>(atDrop)]; const Item& it = d.it;
		const BaseDef& B = it.def(); const bool mine = B.hero < 0 || B.hero == static_cast<int>(p.cls);
		const std::string kind = it.kind() + (mine ? "" : std::string(", for the ") + classDef(static_cast<Cls>(B.hero)).name);
		const Item* old = save.gear.find(save.gear.on(p.cls, save.gear.best(p.cls, it)));
		const std::vector<std::pair<int, int>> l = mine ? save.gear.compare(p.cls, it, old) : it.lines(); const char* none = l.empty() ? save.gear.same(p.cls, it) : ""; const auto& lines = l.empty() ? it.lines() : l;
		const std::string name = it.name(); const int big_ = s ? 1 : 2;
		int w = std::max(U.textWidth(name, big_), std::max(U.textWidth(kind), 16 + U.textWidth(none))); const int row = s ? 15 : 18;
		for (const auto& q : lines) w = std::max(w, 16 + U.textWidth(powerText(powerDefs()[static_cast<size_t>(q.first)], q.second)));
		w += 24; const int head = s ? 38 : 50, h = head + (static_cast<int>(lines.size()) + l.empty()) * row + 28;
		int X, Y, hx, hy; R.project(d.x, groundH(d.x, d.z), d.z, X, Y); R.project(p.x, p.y, p.z, hx, hy);
		const int half = std::max(18, ux(hx + 20) - ux(hx)); // til siden for både helten og gjenstanden
		const int left_ = std::min(ux(X), ux(hx)) - half - 8 - w, right_ = std::max(ux(X), ux(hx)) + half + 8;
		const int x = clampi(hx > X ? (left_ >= 6 ? left_ : right_) : (right_ + w + 6 <= W ? right_ : left_), 6, W - w - 6); int y = clampi(uy(Y) - h, 40, H - h - 70);
		if (busy(x, y, w)) y = std::max(y, x + w > W - 200 ? under : 134);
		panel = {x - 2, y - 2, w + 4, h + 4};
		frame(x, y, w, h, tint(it));
		U.text(x + 12, y + 7, name, tint(it), big_, true); U.text(x + 12, y + (s ? 21 : 31), kind, Dim, 1, true);
		int v = y + head;
		for (const auto& q : l) { arrow(x + 12, v + 1, q.second > 0); U.text(x + 28, v, powerText(powerDefs()[static_cast<size_t>(q.first)], q.second), hexColor(q.second > 0 ? "#a8e060" : "#ff7a60"), 1, true); v += row; }
		if (l.empty()) { for (const auto& q : it.lines()) { U.text(x + 28, v, powerText(powerDefs()[static_cast<size_t>(q.first)], q.second), Faint, 1, true); v += row; } U.text(x + 28, v, none, Dim, 1, true); v += row; }
		const int cap = keycap(x + 12, v + 3, useKey()); U.text(x + 12 + cap + 8, v + 5, "Pick up", Text, 1, true);
	}
	// Navnene. De som ligger tett, flytter seg oppover
	std::vector<std::array<int, 4>> used; if (panel[2]) used.push_back(panel);
	for (size_t i = 0; i < drops.size(); i++)
	{
		const Drop& d = drops[i];
		if (d.t < Drop::Fly || static_cast<int>(i) == atDrop) continue;
		if (const Cell* c = cellAt(d.x, d.z); !c || !seen[static_cast<size_t>(at(c->i, c->j))]) continue;
		int X, Y; R.project(d.x, groundH(d.x, d.z), d.z, X, Y);
		const std::string name = d.it.name(); const int w = U.textWidth(name) + 14, h = 20, x = ux(X) - w / 2; int y = uy(Y - 24) - h;
		if (x < 4 || x + w > W - 4 || y < 40 || y > H - 90 || busy(x, y, w)) continue;
		bool clash = false;
		for (int k = 0; k < 4; k++) { clash = false; for (const auto& q : used) if (x < q[0] + q[2] + 4 && q[0] < x + w + 4 && y < q[1] + q[3] + 4 && q[1] < y + h + 4) { clash = true; y = q[1] - h - 5; } if (!clash) break; }
		if (clash || y < 40 || busy(x, y, w)) continue;
		used.push_back({x, y, w, h}); frame(x, y, w, h, blend(tint(d.it), Line, .5)); U.text(x + 7, y + 5, name, tint(d.it), 1, true);
	}
	// Det helten nettopp fikk, nede til høyre
	int y = H - (s ? 86 : 124);
	if (purse.t <= 3.2) { purseSign(y + 18); y -= 32; }
	for (size_t i = gains.size(); i-- > 0;)
	{
		const Item& it = gains[i].it; const std::string name = it.name();
		const int w = std::max(U.textWidth(name), U.textWidth(it.kind())) + 60, x = W - (s ? 12 : 16) - w + rnd(40 * (1 - clampd(gains[i].t / .15, 0, 1)));
		if (panel[2] && x < panel[0] + panel[2] && panel[0] < x + w && y < panel[1] + panel[3] && panel[1] < y + 44) break; // sammenligningen går foran
		frame(x, y, w, 40, tint(it)); pic(it.icon(), x + 7, y + 4); U.text(x + 48, y + 6, name, tint(it), 1, true); U.text(x + 48, y + 22, it.kind(), Dim, 1, true);
		y -= 48;
	}
}
}
