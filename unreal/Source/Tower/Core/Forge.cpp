// THE FORGE: selge gear for gull, oppgradere med gull og jern, og bytte en egenskap for sjeler.
// Følger skissene i skisser/vault-og-forge. Reglene og prisene ligger i Gear.cpp, her er vinduet og det som betales.
#include "Ui.h"

namespace tower
{
using namespace ink;
namespace
{
constexpr int Cells = 24, SoldRows = 9;
/** Runen til hver egenskap i Enchant. I samme rekkefølge som powerDefs(). */
constexpr const char* Sign[] = {"rune_hearts", "rune_mend", "rune_haste", "rune_speed", "rune_crit", "rune_armor", "rune_reach", "rune_dash", "rune_ready", "rune_greed", "rune_life", "rune_might"};
const u32 Good = hexColor("#a8e060"), Well2 = hexColor("#120c15"), Silver = hexColor("#c8ccd8");
u32 tint(const Item& i) { return rarityDef(i.rarity).color; }
const PowerDef& power(const std::pair<int, int>& q) { return powerDefs()[static_cast<size_t>(q.first)]; }
std::string count(int n, const char* one, const char* more) { return big(n) + " " + (n == 1 ? one : more); }
}

void Game::ingot(int x, int y, bool on)
{
	pic("iron", x, y, 1, on ? 0 : 1);
}

/** Bytter fane. Vinduet må være åpent. */
void Game::openForge(int tab)
{
	forgeTab = tab; forgePage = -1; forgeLine = 0; pick = 0; basket.clear(); buttons.clear(); buying = false;
	audio.play(Sfx::Click);
}

/** Det som vises i fanen: til salg er det ingen har på, ellers det helten har på først. Så det nyeste. */
std::vector<int> Game::pieces() const
{
	std::vector<int> l;
	for (const int part : {0, 1, 2})
		for (size_t i = save.gear.items.size(); i-- > 0;)
		{
			const Item& it = save.gear.items[i]; Cls c; GearSpot s; const bool on = save.gear.wearer(it.id, c, s);
			if (forgeTab == 0 && (on || save.gear.spared(it.id) || it.rarity == Rarity::Legendary || it.id == save.gear.turn.id)) continue;
			if ((!on ? 2 : c == save.cls ? 0 : 1) == part) l.push_back(it.id);
		}
	return l;
}

/** Det pilene kommer til. Lister følger med, resten venter på et trykk. */
void Game::forgePick(int id)
{
	const std::vector<int> l = pieces(); const size_t i = static_cast<size_t>(forgePage * (forgeTab ? pane.small ? 7 : 8 : Cells) + id - ForgeCell);
	if (forgeTab && id >= ForgeCell && id < ForgeCell + Cells && i < l.size()) { if (forgeId != l[i]) forgeLine = 0; forgeId = l[i]; }
	else if (id >= ForgeLine && id < ForgeLine + 4) forgeLine = id - ForgeLine;
}

void Game::forgePress(int id)
{
	Gear& G = save.gear; const int was = worth(save.cls, Stat::Hearts);
	auto no = [&] { audio.play(Sfx::Locked, .7); };
	auto pay = [](int& purse_, int n) { purse_ -= n; };
	if (!mayLearn()) { no(); return; }
	if (id >= ForgeCell && id < ForgeCell + Cells)
	{
		const std::vector<int> l = pieces(); const size_t i = static_cast<size_t>(forgePage * (forgeTab ? pane.small ? 7 : 8 : Cells) + id - ForgeCell);
		if (i >= l.size()) return;
		audio.play(Sfx::Click);
		if (!forgeTab) { if (!basket.erase(l[i])) basket.insert(l[i]); }
		else if (forgeId == l[i]) pick = ForgeDo; // en gang til går videre til knappen
		else forgePick(id);
	}
	else if (id >= ForgeSold && id < ForgeSold + SoldRows)
	{
		const size_t k = static_cast<size_t>(soldPage * soldRows + id - ForgeSold); if (k >= G.sold.size()) return;
		const size_t i = G.sold.size() - 1 - k; const int n = G.sold[i].price();
		if (save.gold < n || !G.rebuy(i)) { no(); return; }
		pay(save.gold, n); int& all = save.stats.count["gold"]; all = std::max(0, all - n); audio.play(Sfx::Take); saveDirty = true;
	}
	else if (id >= ForgeLine && id < ForgeLine + 4) { forgeLine = id - ForgeLine; audio.play(Sfx::Click); }
	else if ((id >= ForgeOffer && id < ForgeOffer + 3) || id == ForgeKeep)
	{
		if (!G.choose(id == ForgeKeep ? -1 : id - ForgeOffer)) return;
		refit(was); audio.play(id == ForgeKeep ? Sfx::Click : Sfx::Enchant); saveDirty = true; pick = 0; forgeLine = 0;
	}
	else if (id == ForgeBack || id == ForgeOn) { forgePage += id == ForgeOn ? 1 : -1; forgePage = std::max(0, forgePage); audio.play(Sfx::Click); }
	else if (id == ForgeNewer || id == ForgeOlder) { soldPage = std::max(0, soldPage + (id == ForgeOlder ? 1 : -1)); audio.play(Sfx::Click); }
	else if (id == ForgeSwap) { buying = !buying; soldPage = 0; pick = buying ? ForgeSold : ForgeCell; audio.play(Sfx::Click); }
	else if (id == ForgeAll)
	{
		// Alt vanlig, på alle sidene. Er alt merket, tas merkene bort
		std::set<int> all; for (const int i : pieces()) if (G.find(i)->rarity == Rarity::Common) all.insert(i);
		if (std::includes(basket.begin(), basket.end(), all.begin(), all.end())) for (const int i : all) basket.erase(i); else basket.insert(all.begin(), all.end());
		audio.play(Sfx::Click);
	}
	else if (id == ForgeDo && forgeTab == 0)
	{
		long long n = 0; for (const int i : basket) n += G.sell(i);
		basket.clear(); if (!n) { no(); return; }
		save.gold = bounded(save.gold + n); int& all = save.stats.count["gold"]; all = bounded(all + n);
		audio.play(Sfx::Sell); saveDirty = true; pick = 0;
	}
	else if (id == ForgeDo && forgeTab == 1)
	{
		const Item* it = G.find(forgeId); const int to = it ? it->nextLevel() : 0;
		if (!to || save.gold < it->goldTo(to) || save.iron < it->ironTo(to)) { no(); return; }
		pay(save.gold, it->goldTo(to)); pay(save.iron, it->ironTo(to)); G.raise(forgeId);
		refit(was); audio.play(Sfx::Upgrade); saveDirty = true;
	}
	else if (id == ForgeDo)
	{
		const Item* it = G.find(forgeId); const int n = it ? it->soulsToTurn() : 0;
		Rng r(static_cast<u32>(forgeId) * 7919u + static_cast<u32>(save.souls) * 104729u + static_cast<u32>(save.stats.runs) * 31u + static_cast<u32>(save.stats.time));
		if (!it || save.souls < n || !G.offer(forgeId, forgeLine, r)) { no(); return; }
		pay(save.souls, n); audio.play(Sfx::Learn); saveDirty = true; pick = ForgeOffer;
	}
}

/** Navnet, fanene, og det man har å betale med. */
void Game::forgeHead(int x, int y, int w, int h)
{
	const bool s = pane.small; int tx = x + (s ? 14 : 20);
	U.text(tx, y + (s ? 10 : 7), "The Forge", s ? Gold : Bright, s ? 1 : 2, true, !s); tx += U.textWidth("The Forge", s ? 1 : 2) + (s ? 14 : 24);
	const char* const Names[] = {"Sell", "Upgrade", "Enchant"};
	for (int i = 0; i < 3; i++)
	{
		const bool on = i == forgeTab; const int tw = U.textWidth(Names[i]) + (s ? 20 : 28); const bool hot = hit(FirstTab + i, tx, y, tw, h, Names[i]);
		if (on) { U.rect(tx, y, tw, h + 1, Ground); U.rect(tx, y, tw, 2, Gold); U.rect(tx - 1, y, 1, h, Rust); U.rect(tx + tw, y, 1, h, Rust); }
		U.text(tx + (s ? 10 : 14), y + (s ? 10 : 13), Names[i], on ? Bright : hot ? Gold : Dim, 1, true); tx += tw + 4;
	}
	int rx = x + w - h - 12; const int ty = y + (s ? 10 : 13);
	const std::pair<int, u32> have[] = {{save.iron, Silver}, {save.souls, Teal}, {save.gold, Gold}};
	for (int i = 0; i < 3; i++)
	{
		const std::string n = big(have[i].first); rx -= U.textWidth(n); U.text(rx, ty, n, have[i].second, 1, true); rx -= 18;
		if (!i) ingot(rx, ty - 2); else pic(i == 1 ? "soul" : "gold", rx, ty - 2);
		rx -= s ? 8 : 14;
	}
}

void Game::forge()
{
	const std::vector<int> l = pieces(); const int per = forgeTab ? pane.small ? 7 : 8 : Cells;
	// Rett etter at fanen er byttet: siden der den valgte tingen ligger
	if (forgePage < 0) { const auto q = std::find(l.begin(), l.end(), forgeId); forgePage = q == l.end() ? 0 : static_cast<int>(q - l.begin()) / per; }
	forgePage = clampi(forgePage, 0, std::max(0, (static_cast<int>(l.size()) - 1) / per));
	if (forgeTab == 0) { selling(); return; }
	if (forgeTab == 2 && save.gear.turn.id) { turnCards(); return; } // går foran alt annet i fanen
	if (l.empty()) { para(pane.X, pane.Y + 4, pane.W * 2 / 3, "You have no gear yet. Enemies and chests in the tower drop it, and a boss always does.", Dim, 18); return; }
	if (std::find(l.begin(), l.end(), forgeId) == l.end()) { forgeId = l[0]; forgeLine = 0; }
	shelf(pane.small ? 206 : 268);
	if (forgeTab == 1) raising(); else turning();
}

/** Pilene mellom sidene. Fra x og mot høyre. */
static std::string pageOf(int i, int n) { return std::to_string(i + 1) + "/" + std::to_string(n); }

/** Listen til venstre i Upgrade og Enchant. */
void Game::shelf(int w)
{
	const bool s = pane.small; const std::vector<int> l = pieces(); const int per = s ? 7 : 8, step = s ? 36 : 45, h = s ? 33 : 40, X = pane.X, pages = (static_cast<int>(l.size()) + per - 1) / per;
	for (int i = 0; i < per; i++)
	{
		const size_t k = static_cast<size_t>(forgePage * per + i); if (k >= l.size()) break;
		const Item& it = *save.gear.find(l[k]); const int y = pane.Y + i * step; const bool on = it.id == forgeId, hot = hit(ForgeCell + i, X, y, w, h, it.name());
		box(X, y, w, h, on ? Gold : hot ? Bright : Rule_, on ? hexColor("#2a1d26") : Well2);
		pic(it.icon(), X + 4, y + (h - 32) / 2);
		Cls c; GearSpot at_; const bool worn = save.gear.wearer(it.id, c, at_); const int room = w - 46 - (worn ? 18 : 6);
		std::string n = it.name(); if (U.textWidth(n) > room) if (const size_t q = n.find(" of "); q != std::string::npos) n = n.substr(0, q);
		U.text(X + 42, y + (s ? 5 : 8), n, tint(it), 1, true);
		const auto lines = it.lines(); std::string under = forgeTab == 1 ? std::string(rarityDef(it.rarity).name) + (it.level ? ", level " + std::to_string(it.level) : "") : lines.empty() ? "" : powerText(power(lines[0]), lines[0].second) + (lines.size() > 1 ? ", ..." : "");
		U.text(X + 42, y + (s ? 19 : 23), under, Dim, 1, true);
		if (worn) wornMark(X + w - 15, y + 5, c);
	}
	if (pages > 1)
	{
		const int y = pane.Y + pane.H - (s ? 18 : 24), bw = 74;
		for (const bool next_ : {false, true})
		{
			const int x = next_ ? X + w - bw : X; const bool may = next_ ? forgePage < pages - 1 : forgePage > 0, hot = may && hit(next_ ? ForgeOn : ForgeBack, x, y, bw, 18, next_ ? "Next" : "Before");
			middle(x + bw / 2, y + 4, next_ ? "Next" : "Before", !may ? Rule_ : hot ? Bright : Gold);
		}
		middle(X + w / 2, y + 4, pageOf(forgePage, pages), Dim);
	}
	U.rect(X + w + (s ? 10 : 16), pane.Y, 1, pane.H, Rule_);
}

/** Bildet, navnet og slaget øverst til høyre. Svarer med hvor resten kan begynne. */
int Game::titled(const Item& it, int x, int y, int w)
{
	const bool s = pane.small; const int q = s ? 40 : 56;
	box(x, y, q, q, blend(tint(it), Line, .35), blend(tint(it), Well2, .82)); pic(it.icon(), x + (q - 32) / 2, y + (q - 32) / 2);
	const int tx = x + q + 12, room = w - q - 12; const std::string n = it.name(); const int k = !s && U.textWidth(n, 2) <= room ? 2 : 1; int v = y + (k == 2 ? 4 : s ? 3 : 8);
	for (const std::string& l : U.wrap(n, room)) { U.text(tx, v, l, tint(it), k, true); v += k == 2 ? 26 : 15; if (k == 2) break; }
	U.text(tx, v, it.kind(), Dim, 1, true);
	return std::max(y + q, v + 14) + (s ? 6 : 12);
}

void Game::raising()
{
	const bool s = pane.small; const int x = pane.X + (s ? 230 : 304), w = pane.X + pane.W - x, step = s ? 17 : 22;
	const Item& it = *save.gear.find(forgeId); const int to = it.nextLevel(); int y = titled(it, x, pane.Y, w);
	for (int i = 0; i < Item::MostLevel; i++) { box(x + i * 34, y, 28, 9, i < it.level ? Gold : Rule_, i < it.level ? Gold : i < to ? hexColor("#7c4c26") : Well2); }
	U.text(x + 112, y - 1, "Level " + std::to_string(it.level) + " of " + std::to_string(Item::MostLevel), Dim, 1, true); y += s ? 16 : 24;
	U.rect(x, y, w, 1, Rule_); y += s ? 7 : 12;
	const int mid = x + w / 2 + 10;
	U.text(x, y, "Now", Dim, 1, true); if (to) U.text(mid, y, "After", Gold, 1, true); y += step;
	const auto now = it.lines(), then = it.at(std::max(to, it.level)).lines();
	for (size_t i = 0; i < now.size(); i++)
	{
		U.text(x, y, powerText(power(now[i]), now[i].second), Text, 1, true);
		if (to) { const bool up = then[i] != now[i]; if (up) arrow(mid - 16, y + 1, true); U.text(mid, y, powerText(power(then[i]), then[i].second), up ? Good : Dim, 1, true); }
		y += step;
	}
	Cls c; GearSpot at_;
	if (to && save.gear.wearer(it.id, c, at_))
	{
		// Har helten alt nådd taket fra andre ting, står det her og ikke etterpå
		bool gains_ = false; for (size_t i = 0; i < now.size(); i++) if (then[i] != now[i] && !save.gear.full(c, power(now[i]).stat, save.gear.stat(c, power(now[i]).stat))) gains_ = true;
		if (!gains_) para(x, y, w, std::string("The ") + classDef(c).name + " is at the limit already, and gains nothing yet.", hexColor("#ff9a6a"), 15);
	}
	const int foot = pane.Y + pane.H - 26;
	if (!to) { para(x, foot - 18, w, it.level == Item::MostLevel ? "This piece is fully upgraded." : "This piece can not get any better.", Dim, 16); return; }
	const int g = it.goldTo(to), n = it.ironTo(to), cy = foot - (s ? 44 : 62);
	U.rect(x, cy - (s ? 8 : 14), w, 1, Rule_);
	pic("gold", x, cy); U.text(x + 20, cy + 2, big(g) + " gold", save.gold < g ? Red : Gold, 1, true); U.text(x + 20, cy + 18, "You have " + big(save.gold), Dim, 1, true);
	ingot(mid - 18, cy); U.text(mid + 2, cy + 2, big(n) + " iron", save.iron < n ? Red : Silver, 1, true); U.text(mid + 2, cy + 18, "You have " + big(save.iron), Dim, 1, true);
	const std::string why = save.gold < g ? "You need " + big(g - save.gold) + " more gold" : save.iron < n ? "You need " + big(n - save.iron) + " more iron" : "";
	bigButton(ForgeDo, x, foot, w, why.empty() ? "Upgrade to level " + std::to_string(to) : why, why.empty());
}

void Game::turning()
{
	const bool s = pane.small; const int x = pane.X + (s ? 230 : 304), w = pane.X + pane.W - x;
	const Item& it = *save.gear.find(forgeId); int y = titled(it, x, pane.Y, w);
	const auto l = it.lines(); forgeLine = clampi(forgeLine, 0, std::max(0, static_cast<int>(l.size()) - 1));
	U.text(x, y, l.empty() ? "This piece has nothing to replace." : "Pick one property to replace", Dim, 1, true); y += s ? 17 : 22;
	for (size_t i = 0; i < l.size() && i < 4; i++)
	{
		const bool on = static_cast<int>(i) == forgeLine, hot = hit(ForgeLine + static_cast<int>(i), x, y, w, s ? 22 : 28, powerText(power(l[i]), l[i].second));
		box(x, y, w, s ? 22 : 28, on ? Teal : hot ? Bright : Rule_, on ? hexColor("#123038") : Well2);
		U.rect(x + 11, y + (s ? 7 : 10), 8, 8, on ? Teal : hexColor("#5a4550")); if (!on) U.rect(x + 13, y + (s ? 9 : 12), 4, 4, Well2);
		U.text(x + 30, y + (s ? 7 : 10), powerText(power(l[i]), l[i].second), on ? Bright : Text, 1, true); if (!s) pic(Sign[static_cast<size_t>(l[i].first)], x + w - 28, y + 2); y += s ? 26 : 34;
	}
	if (l.empty()) return;
	const int foot = pane.Y + pane.H - 26, n = it.soulsToTurn(), cy = foot - (s ? 44 : 62); const bool rich = save.souls >= n;
	U.rect(x, cy - (s ? 8 : 14), w, 1, Rule_);
	pic("soul", x, cy); U.text(x + 20, cy + 2, big(n) + " souls", rich ? Teal : Red, 1, true); U.text(x + 20, cy + 18, "You have " + big(save.souls), Dim, 1, true);
	para(x + w * 2 / 5 + 24, cy + 2, w * 3 / 5 - 24, "You choose between three new ones, or keep the old.", Dim, 16);
	bigButton(ForgeDo, x, foot, w, rich ? "Show me three" : "You need " + big(n - save.souls) + " more souls", rich);
}

/** De tre man velger mellom. De venter her til man har valgt, også om vinduet lukkes. */
void Game::turnCards()
{
	const bool s = pane.small; const Gear::Turn& T = save.gear.turn; const Item& it = *save.gear.find(T.id); const auto old = it.lines()[static_cast<size_t>(T.line)];
	const int n = static_cast<int>(T.to.size()), gap = s ? 10 : 18, w = (pane.W - gap * 2) / 3, h = s ? 150 : 216, mid = pane.X + pane.W / 2, x0 = mid - (n * w + (n - 1) * gap) / 2; int y = pane.Y;
	const std::string head = "Pick one for " + it.name(); const int k = !s && U.textWidth(head, 2) < pane.W ? 2 : 1;
	middle(mid, y, head, k == 2 ? Bright : Gold, k); y += k == 2 ? 28 : 18; middle(mid, y, "It replaces: " + powerText(power(old), old.second), Dim); y += s ? 24 : 34;
	Cls c = save.cls; GearSpot at_; const bool worn = save.gear.wearer(it.id, c, at_);
	for (int i = 0; i < n; i++)
	{
		Item then = it; then.powers[static_cast<size_t>(T.line)] = T.to[static_cast<size_t>(i)]; const auto q = then.lines()[static_cast<size_t>(T.line)]; const PowerDef& d = power(q);
		const int x = x0 + i * (w + gap), cx = x + w / 2; const bool hot = hit(ForgeOffer + i, x, y, w, h, d.before); const u32 col = rarityDef(d.least).color;
		U.rect(x - 2, y - 2, w + 4, h + 4, Line); box(x, y, w, h, hot ? Gold : Rust, blend(col, Well2, hot ? .8 : .9));
		middle(cx, y + (s ? 14 : 26), d.before, hot ? Bright : col, 2);
		pic(Sign[static_cast<size_t>(q.first)], cx - (s ? 12 : 24), y + (s ? 38 : 58), s ? 1 : 2); int v = y + (s ? 68 : 118); for (const std::string& l : U.wrap(powerText(d, q.second), w - 20)) { middle(cx, v, l, Text); v += 17; }
		// Hva det blir for den som har den på
		if (worn) { const int have = save.gear.stat(c, d.stat) - (d.stat == power(old).stat ? old.second : 0); if (save.gear.full(c, d.stat, have)) { middle(cx, v + 4, std::string("The ") + classDef(c).name, Dim); middle(cx, v + 20, "is at the limit", Dim); } }
		const std::string key = std::to_string(i + 1); if (!padUsed) keycap(cx - U.textWidth(key) / 2 - 4, y + h - 26, key);
	}
	y += h + (s ? 14 : 26); const int bw = s ? 220 : 300; bigButton(ForgeKeep, mid - bw / 2, y, bw, "Keep the old one", true);
	middle(mid, y + (s ? 32 : 36), "The souls are spent either way.", Dim);
}

void Game::selling()
{
	const bool s = pane.small; const Gear& G = save.gear; const std::vector<int> l = pieces(); const int X = pane.X, Y = pane.Y, side_ = s ? 36 : 48, sx = s ? 47 : 60, sy = s ? 57 : 76, lw = 5 * sx + side_, pages = std::max(1, (static_cast<int>(l.size()) + Cells - 1) / Cells);
	// Det som er merket, kan ha blitt tatt på av noen
	for (auto i = basket.begin(); i != basket.end();) i = std::find(l.begin(), l.end(), *i) == l.end() ? basket.erase(i) : std::next(i);
	const bool some = std::any_of(l.begin(), l.end(), [&](int i) { return G.find(i)->rarity == Rarity::Common; });
	U.text(X, Y + 3, "Pick what to sell", Bright, 1, true);
	if (some) { const std::string w = "Pick all common"; const int bw = U.textWidth(w) + 18, bx = X + lw - bw; const bool hot = hit(ForgeAll, bx, Y - 3, bw, 21, w); box(bx, Y - 3, bw, 21, hot ? Gold : Rule_, Well2); U.text(bx + 9, Y + 3, w, hot ? Bright : Dim, 1, true); }
	for (int i = 0; i < Cells; i++)
	{
		const size_t k = static_cast<size_t>(forgePage * Cells + i); const Item* it = k < l.size() ? G.find(l[k]) : nullptr; const int x = X + i % 6 * sx, y = Y + (s ? 25 : 30) + i / 6 * sy;
		const bool on = it && basket.count(it->id), hot = it && hit(ForgeCell + i, x, y, side_, side_, it->name());
		itemCell(x, y, side_, it, !it ? hexColor("#2a1f2c") : on ? Bright : hot ? Gold : blend(tint(*it), Line, .35), false);
		if (!it) continue;
		const std::string n = std::to_string(it->price()); const int w = U.textWidth(n) + 17; pic("gold", x + (side_ - w) / 2, y + side_ + 3); U.text(x + (side_ - w) / 2 + 17, y + side_ + 5, n, on ? Gold : Dim, 1, true);
		if (on) { U.rect(x + side_ - 14, y + 2, 12, 12, Line); U.rect(x + side_ - 13, y + 3, 10, 10, Gold); for (int q = 0; q < 6; q++) U.rect(x + side_ - 12 + q, y + (q < 3 ? 6 + q : 11 - q), 1, 3, Line); }
	}
	const int fy = Y + pane.H - (s ? 18 : 24);
	if (pages > 1)
	{
		for (const bool next_ : {false, true}) { const int x = next_ ? X + lw - 74 : X; const bool may = next_ ? forgePage < pages - 1 : forgePage > 0, hot = may && hit(next_ ? ForgeOn : ForgeBack, x, fy, 74, 18, next_ ? "Next" : "Before"); middle(x + 37, fy + 4, next_ ? "Next" : "Before", !may ? Rule_ : hot ? Bright : Gold); }
		middle(X + lw / 2, fy + 4, pageOf(forgePage, pages), Dim);
	}
	else U.text(X, fy + 4, "Worn gear is not shown here.", Dim, 1, true);
	U.rect(X + lw + (s ? 12 : 18), Y, 1, pane.H, Rule_);

	const int x = X + lw + (s ? 26 : 38), w = X + pane.W - x, foot = Y + pane.H - 26, step = s ? 34 : 38;
	const Item* eyed = nullptr; if (pick >= ForgeCell && pick < ForgeCell + Cells) if (const size_t k = static_cast<size_t>(forgePage * Cells + pick - ForgeCell); k < l.size()) eyed = G.find(l[k]);
	auto row = [&](const Item& it, int y, bool hot) { pic(it.icon(), x, y); std::string n = it.name(); if (U.textWidth(n) > w - 84) if (const size_t q = n.find(" of "); q != std::string::npos) n = n.substr(0, q); U.text(x + 40, y + 11, n, hot ? Bright : tint(it), 1, true); right(x + w, y + 11, std::to_string(it.price()), Gold); };
	int y = Y;
	if (!basket.empty() || G.sold.empty()) buying = false;
	if (basket.empty())
	{
		if (eyed && !buying)
		{
			// Det man peker på, så ingen selger noe uten å se hva det er
			y = titled(*eyed, x, y, w); for (const auto& q : eyed->lines()) { U.text(x, y, powerText(power(q), q.second), Text, 1, true); y += s ? 16 : 20; }
			bool wanted = false; std::string who; for (int c = 0; c < HeroCount; c++) if (G.better(static_cast<Cls>(c), *eyed)) { who += (wanted ? ", " : "") + std::string(classDef(static_cast<Cls>(c)).name); wanted = true; }
			if (wanted) { arrow(x, y + 5, true); para(x + 16, y + 4, w - 16, "Better than what is worn by: " + who, Good, 15); }
		}
		else if (buying)
		{
			U.text(x, y + (s ? 3 : -2), "Buy back", Bright, s ? 1 : 2, true, !s); y += s ? 22 : 30;
			const int all = static_cast<int>(G.sold.size()), room = foot - 12 - y; const bool turn_ = all > std::min(SoldRows, room / step);
			soldRows = std::min(SoldRows, (room - (turn_ ? 14 : 0)) / step); const int pages_ = (all + soldRows - 1) / soldRows; soldPage = clampi(soldPage, 0, pages_ - 1);
			if (turn_)
			{
				for (const bool next_ : {false, true}) { const int bx = next_ ? x + w - 74 : x; const bool may = next_ ? soldPage < pages_ - 1 : soldPage > 0, hot = may && hit(next_ ? ForgeOlder : ForgeNewer, bx, foot - 24, 74, 18, next_ ? "Older" : "Newer"); middle(bx + 37, foot - 20, next_ ? "Older" : "Newer", !may ? Rule_ : hot ? Bright : Gold); }
				middle(x + w / 2, foot - 20, pageOf(soldPage, pages_), Dim);
			}
			for (int i = 0; i < std::min(soldRows, all - soldPage * soldRows); i++) { const Item& it = G.sold[G.sold.size() - 1 - static_cast<size_t>(soldPage * soldRows + i)]; const bool hot = hit(ForgeSold + i, x - 4, y, w + 8, step - 2, it.name()); if (hot) U.rect(x - 4, y, w + 8, step - 2, hexColor("#2a1d26")); row(it, y, hot); y += step; }
			bigButton(ForgeSwap, x, foot, w, "Done", true);
			return;
		}
		else { U.text(x, y + (s ? 3 : -2), "Sell", Bright, s ? 1 : 2, true, !s); para(x, y + (s ? 22 : 32), w, l.empty() ? "You have nothing to sell. Gear nobody wears turns up here." : "Pick the pieces you do not need. You can buy them back until your next climb.", Dim, 17); }
		if (G.sold.empty()) bigButton(ForgeDo, x, foot, w, "Nothing picked", false);
		else bigButton(ForgeSwap, x, foot, w, "Buy back what you sold", true);
		return;
	}
	U.text(x, y + (s ? 3 : -2), "You sell", Bright, s ? 1 : 2, true, !s); y += s ? 20 : 30;
	const int rows = (foot - (s ? 40 : 76) - y) / step; int sum = 0, i = 0; const int many = static_cast<int>(basket.size());
	for (const int id : basket) { const Item& it = *G.find(id); sum += it.price(); if (i < rows - (many > rows)) { row(it, y, false); y += step; } i++; }
	if (many > rows) U.text(x + 40, y + 6, "and " + std::to_string(many - rows + 1) + " more", Dim, 1, true);
	y = foot - (s ? 34 : 62); U.text(x, y + (s ? 6 : 0), "You get", Dim, 1, true); pic("gold", x + 56, y + (s ? 4 : -2)); U.text(x + 74, y + (s ? 6 : 0), big(sum), Gold, 1, true); right(x + w, y + (s ? 6 : 0), big(save.gold) + " becomes " + big(bounded(static_cast<long long>(save.gold) + sum)), Dim);
	if (!s) U.text(x, y + 26, "You can buy these back until your next climb.", Dim, 1, true);
	bigButton(ForgeDo, x, foot, w, "Sell " + count(many, "piece", "pieces") + " for " + big(sum) + " gold", true);
}
}
