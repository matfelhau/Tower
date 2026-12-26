// CHARACTER: helten, det hen har på, sekken og sammenligningen før man bytter.
// Følger skissene i skisser/gear/bytte. Musen eller pilene velger noe i sekken. Et trykk til, eller knappen, tar det på.
#include "Ui.h"
#include "Look.h"

namespace tower
{
using namespace ink;
namespace
{
constexpr int PerPage = 21;
const u32 Good = hexColor("#a8e060"), Bad = hexColor("#ff7a60");
/** Plassene i panelet: seks til venstre, seks til høyre og seks nederst. */
constexpr GearSpot Order[SpotCount] = {GearSpot::Head, GearSpot::Neck, GearSpot::Shoulders, GearSpot::Cloak, GearSpot::Chest, GearSpot::Wrists, GearSpot::Hands, GearSpot::Belt, GearSpot::Legs, GearSpot::Feet, GearSpot::Trinket1, GearSpot::Trinket2, GearSpot::Weapon, GearSpot::Ring1, GearSpot::Ring2, GearSpot::Ring3, GearSpot::Ring4, GearSpot::Pet};
u32 tint(const Item& i) { return rarityDef(i.rarity).color; }
bool usable(const Item& i, Cls c) { return i.def().hero < 0 || i.def().hero == static_cast<int>(c); }
}

bool Game::loadLook(const u8* data, size_t size)
{
	lookData.assign(data, data + size);
	look_ = std::make_shared<GearLook>();
	if (!look_->load(lookData.data(), lookData.size())) look_.reset();
	outfits.fill(Outfit());
	return look_ != nullptr;
}

const Sheet& Game::dressed(Cls c) const
{
	const std::string hero = classDef(c).id; const Sheet& base = assets.sheets.at(hero);
	if (!look_) return base;
	std::vector<std::string> worn;
	for (const GearSpot g : {GearSpot::Weapon, GearSpot::Head, GearSpot::Chest, GearSpot::Feet}) if (const Item* i = save.gear.find(save.gear.on(c, g))) worn.push_back(i->icon());
	Outfit& o = outfits[static_cast<size_t>(c)];
	if (o.worn != worn) { o.worn = worn; o.fresh = true; o.plain = worn.empty() || !look_->dress(hero, base, worn, o.s) || !look_->portrait(hero, worn, o.big); }
	return o.plain ? base : o.s;
}

std::vector<int> Game::bag() const
{
	std::vector<int> l;
	for (const bool mine : {true, false})
		for (size_t i = save.gear.items.size(); i-- > 0;)
		{
			const Item& it = save.gear.items[i]; Cls c; GearSpot s;
			if (usable(it, shown()) == mine && !(save.gear.wearer(it.id, c, s) && c == shown())) l.push_back(it.id);
		}
	return l;
}

/** Pil med form, så forskjellen synes uten farge også. */
void Game::arrow(int x, int y, bool up)
{
	const u32 c = up ? Good : Bad;
	for (int i = 0; i < 5; i++) U.rect(x + 4 - i, y + (up ? i : 8 - i), i * 2 + 1, 1, c);
	U.rect(x + 3, y + (up ? 5 : 0), 3, 4, c);
}

/** Hode og skuldre i fargen til helten som har tingen på seg. */
void Game::wornMark(int x, int y, Cls c)
{
	const u32 k = classDef(c).color; const std::array<int, 4> rows[] = {{3, 0, 4, 1}, {2, 1, 6, 3}, {3, 4, 4, 1}, {1, 6, 8, 1}, {0, 7, 10, 3}};
	for (const auto& r : rows) U.rect(x + r[0] - 1, y + r[1] - 1, r[2] + 2, r[3] + 2, Line);
	for (const auto& r : rows) U.rect(x + r[0], y + r[1], r[2], r[3], k);
}

void Game::itemCell(int x, int y, int side_, const Item* it, u32 edge, bool grey)
{
	box(x, y, side_, side_, edge, it ? blend(tint(*it), hexColor("#120c15"), .82) : hexColor("#130d17"));
	if (it) { const auto e = assets.icons.find(it->icon()); const int w = e == assets.icons.end() ? 32 : e->second.side; pic(it->icon(), x + (side_ - w) / 2, y + (side_ - w) / 2, 1, !grey || usable(*it, shown()) ? 0 : 1); }
}

/** Velger det pilene står på. */
void Game::pickPiece(int id)
{
	const std::vector<int> l = bag(); const int i = bagPage * PerPage + id - FirstBag;
	if (id < FirstBag || id >= FirstBag + PerPage || i >= static_cast<int>(l.size())) return;
	gearId = l[static_cast<size_t>(i)];
	into = save.gear.best(shown(), *save.gear.find(gearId));
}

/** Tar på det som er valgt, eller av hvis helten har det på. */
void Game::equip()
{
	const Item* it = save.gear.find(gearId);
	if (!it) return;
	Cls c; GearSpot s;
	const int was = worth(save.cls, Stat::Hearts); const bool on = save.gear.wearer(gearId, c, s) && c == shown();
	if (on ? !save.gear.strip(shown(), s) : !save.gear.wear(shown(), into, gearId)) { audio.play(Sfx::Locked, .7); return; }
	refit(was);
	audio.play(Sfx::Equip); saveDirty = true; gearId = 0;
}

void Game::refit(int was)
{
	// Mer liv gir plass til et hjerte til, men fyller det ikke. En annen helt kan ha tatt noe fra den man spiller
	if (behind != Mode::Menu) { p.max += worth(save.cls, Stat::Hearts) - was; p.hp = clampi(p.hp, 1, p.max); }
}

void Game::gearPress(int id)
{
	const std::vector<int> l = bag();
	if (id == PutOn) { equip(); return; }
	audio.play(Sfx::Click);
	if (id == HeroBefore || id == HeroAfter) { looked = static_cast<Cls>((static_cast<int>(looked) + (id == HeroAfter ? 1 : HeroCount - 1)) % HeroCount); gearId = 0; bagPage = 0; return; }
	if (id == BagBack) { bagPage--; return; }
	if (id == BagOn) { bagPage++; return; }
	if (id >= FirstSpot)
	{
		const GearSpot s = Order[id - FirstSpot]; const int on = save.gear.on(shown(), s); const Item* it = save.gear.find(gearId);
		if (on && gearId == on) { equip(); return; }
		if (it && Gear::fits(*it, shown(), s) && into != s && std::find(l.begin(), l.end(), gearId) != l.end()) { into = s; return; } // velger hvilken ring som byttes
		gearId = on; into = s;
		return;
	}
	const int was = gearId; pickPiece(id);
	if (gearId && gearId == was) equip();
}

/** Alt helten har av tall, fra talenter og gear sammen. */
void Game::totals(int x, int y, int w, int step)
{
	const Cls c = shown();
	auto percent = [&](Stat s, int cap) { return "+" + std::to_string(std::min(cap, worth(c, s))) + "%"; };
	const std::pair<const char*, std::string> rows[] = {{"Move speed", percent(Stat::Speed, 999)}, {"Double damage", percent(Stat::Crit, 100)}, {"Hits ignored", percent(Stat::Armor, 60)}, {"Ability damage", "+" + std::to_string(worth(c, Stat::AbilityDmg))},
		{"Abilities sooner", percent(Stat::Cooldown, 60)}, {"Dash sooner", percent(Stat::DashCd, 60)}, {"Extra souls", percent(Stat::Greed, 100)}, {"Lifesteal", "+" + std::to_string(worth(c, Stat::Lifesteal))}};
	int i = 0;
	for (const auto& q : rows) { if (i++ % 2 == 0) U.rect(x, y - 3, w, step, Row); U.text(x + 6, y, q.first, Text, 1, true); right(x + w - 6, y, q.second, Bright); y += step; }
}

void Game::character()
{
	const Cls c = shown(); const ClassDef& C = classDef(c); const Gear& G = save.gear;
	const bool s = pane.small;
	const int X = pane.X, Y = pane.Y, q = s ? 34 : 44, lw = s ? 262 : 346, top_ = Y + (s ? 26 : 34), down = s ? 37 : 50;
	const std::vector<int> l = bag(); const int pages = std::max(1, (static_cast<int>(l.size()) + PerPage - 1) / PerPage);
	bagPage = clampi(bagPage, 0, pages - 1);

	// Det musen er over, vises uten å velges. Ellers vises det som er valgt
	if (gearId && !G.find(gearId)) gearId = 0;
	int eyed = gearId; GearSpot to = into;
	if (hasMouse && mouseUsed && pick >= FirstBag && pick < FirstBag + PerPage)
		if (const int i = bagPage * PerPage + pick - FirstBag; i < static_cast<int>(l.size()) && l[static_cast<size_t>(i)] != gearId) { eyed = l[static_cast<size_t>(i)]; to = G.best(c, *G.find(eyed)); }
	const Item* it = G.find(eyed); Cls who = c; GearSpot at_ = to;
	const bool held_ = it && G.wearer(eyed, who, at_), mine = held_ && who == c, fits = it && usable(*it, c);
	const Item* old = it && !mine && fits ? G.find(G.on(c, to)) : nullptr;
	const std::vector<std::pair<int, int>> change = it && !mine && fits ? G.compare(c, *it, old) : std::vector<std::pair<int, int>>();
	auto differs = [&](Stat k) { int n = 0; for (const auto& e : change) if (powerDefs()[static_cast<size_t>(e.first)].stat == k) n += e.second; return n; };

	// Navnet, og tallene slik de blir etter byttet
	auto chevron = [&](int id, int x, int y, bool on, bool back_, const char* label) { const bool hot = on && hit(id, x, y, 18, 18, label); for (int i = 0; i < 5; i++) U.rect(x + (back_ ? 5 : 11) + (back_ ? i : -i), y + 9 - i, 2, i * 2 + 1, !on ? Rule_ : hot ? Bright : Gold); };
	const int nx = X + (vault ? 18 : 0), ny = Y - (s ? 3 : 1);
	U.text(nx, Y - (s ? 0 : 4), C.name, Bright, s ? 1 : 2, true, !s);
	const std::tuple<const char*, int, int, const char*> facts[] = {{"mv", C.hp + worth(c, Stat::Hearts), differs(Stat::Hearts), ""}, {"mw", C.dmg, 0, ""}, {"", worth(c, Stat::Haste), differs(Stat::Haste), "%"}};
	const int at3[2][3] = {{154, 218, 278}, {100, 150, 196}}; int n = 0;
	for (const auto& f : facts)
	{
		const int x = X + at3[s][n++], d = std::get<2>(f), v = std::get<1>(f) + d; const bool rate = *std::get<3>(f);
		if (*std::get<0>(f)) pic(std::get<0>(f), x, Y - (s ? 6 : 3)); // farten er to vinkler
		else for (int k = 0; k < 2; k++) for (int i = 0; i < 9; i++) for (const int o : {1, 0}) U.rect(x + 6 + k * 7 + (i < 5 ? i : 8 - i), Y + (s ? 1 : 4) + i, 3 + o, 1 + o, o ? Line : hexColor(i < 5 ? "#94d850" : "#5a9a3c"));
	 const std::string w = (rate ? "+" : "") + std::to_string(rate ? std::min(50, v) : v) + std::get<3>(f);
		U.text(x + 25, Y + (s ? 0 : 3), w, !d ? Bright : d > 0 ? Good : Bad, 1, true);
		if (d) arrow(x + 28 + U.textWidth(w), Y + (s ? 1 : 4), d > 0);
	}

	// Helten og plassene
	const int mid = X + lw / 2, feet = top_ + down * 6 - (s ? 22 : 40);
	for (int b = -9; b <= 9; b++) { const int w = rnd((s ? 56 : 76) * std::sqrt(1 - b * b / 90.)); U.rect(mid - w, feet - 4 + b, w * 2, 1, hexColor("#251a28")); }
	const bool plain = &dressed(c) == &assets.sheets.at(classDef(c).id); Outfit& o = outfits[static_cast<size_t>(c)];
	if (o.fresh) { o.fresh = o.tall = false; R.forget(o.big); R.forget(o.huge); }
	// I det store vinduet er det plass til en større helt, som er tegnet for seg
	const bool large = !s && look_ && (o.tall || (o.tall = look_->portrait(classDef(c).id, o.worn, o.huge, true)));
	const Sheet& P = large ? o.huge : plain ? assets.sheets.at("portrett") : o.big;
	figure(P, (plain && !large ? static_cast<int>(c) * 6 : 0) + fl(uiT * 5) % 6, mid, feet, !large && assets.sheets.at("portrett").f[static_cast<size_t>(c) * 6].h * 2 <= down * 6 ? 2 : 1, false);
	for (int i = 0; i < SpotCount; i++)
	{
		const GearSpot g = Order[i]; const SpotDef& D = spotDef(g);
		const int x = i < 6 ? X : i < 12 ? X + lw - q : X + (i - 12) * (lw - q) / 5, y = i < 12 ? top_ + i % 6 * down : top_ + 6 * down + (s ? 3 : 12);
		const Item* on = G.find(G.on(c, g));
		const bool hot = D.open && hit(FirstSpot + i, x, y, q, q, D.name), target = it && fits && g == (mine ? at_ : to);
		if (target) U.rect(x - 3, y - 3, q + 6, q + 6, blend(Gold, Line, .35));
		itemCell(x, y, q, on, target ? Gold : hot ? Bright : on ? blend(tint(*on), Line, .35) : D.open ? Rule_ : hexColor("#221a26"));
		if (on || !D.open) continue;
		// Tom plass: en skygge av det som passer
		for (const BaseDef& b : baseDefs()) if (b.wear == D.wear && (b.hero < 0 || b.hero == static_cast<int>(c))) { pic(std::string(b.icon) + "_common", x + (q - 32) / 2, y + (q - 32) / 2, 1, 2); break; }
	}
	if (vault) { chevron(HeroBefore, X - 4, ny, true, true, "Hero before"); chevron(HeroAfter, nx + U.textWidth(C.name, s ? 1 : 2), ny, true, false, "Next hero"); }
	U.rect(X + lw + (s ? 12 : 20), Y, 1, pane.H, Rule_);

	// Sekken
	const int bx = X + (s ? 287 : 386), bw = X + pane.W - bx, cs = s ? 36 : 48;
	const char* const store = vault ? "The Vault" : "Bag"; U.text(bx, Y - (s ? 0 : 4), store, Bright, s ? 1 : 2, true, !s);
	const int bn = bx + U.textWidth(store, s ? 1 : 2) + 10; U.text(bn, Y + (s ? 0 : 4), std::to_string(l.size()), Dim, 1, true);
	if (pages > 1)
	{
		const int px = bn + 40, py = Y - (s ? 3 : 1); const std::string w = std::to_string(bagPage + 1) + "/" + std::to_string(pages);
		chevron(BagBack, px, py, bagPage > 0, true, "Before"); middle(px + 40, py + (s ? 3 : 5), w, Text); chevron(BagOn, px + 62, py, bagPage < pages - 1, false, "Next");
	}
	pic("soul", X + pane.W - 22 - U.textWidth(big(save.souls)), Y + (s ? -2 : 1)); right(X + pane.W, Y + (s ? 0 : 3), big(save.souls), Teal);
	for (int i = 0; i < PerPage; i++)
	{
		const int x = bx + (s ? i % 7 * 36 + i % 7 * (bw - 252) / 6 : i % 7 * 54), y = Y + (s ? 22 + i / 7 * 41 : 34 + i / 7 * 54), k = bagPage * PerPage + i;
		const Item* e = k < static_cast<int>(l.size()) ? G.find(l[static_cast<size_t>(k)]) : nullptr;
		const bool hot = e && hit(FirstBag + i, x, y, cs, cs, e->name());
		itemCell(x, y, cs, e, !e ? hexColor("#2a1f2c") : e->id == eyed ? Bright : hot ? Gold : blend(tint(*e), Line, usable(*e, c) ? .35 : .65));
		Cls of; GearSpot there;
		if (e && G.wearer(e->id, of, there)) wornMark(x + cs - 13, y + 3, of); // tas den, mister en annen helt den
		else if (e && G.better(c, *e)) arrow(x + cs - 12, y + 3, true);
	}

	// Kortene under: det man har på til venstre, og det man ser på til høyre
	const int yy = Y + (s ? 142 : 204), gap = s ? 6 : 10, kw = (bw - gap) / 2, kh = Y + pane.H - yy - (s ? 0 : 34), rx = bx + kw + gap, step = s ? 14 : 18;
	auto card = [&](const Item& e, int x, int y, int h, const std::string& head, u32 headC, u32 edge, bool fresh)
	{
		box(x, y, kw, h, edge, fresh ? blend(tint(e), hexColor("#120c15"), .9) : hexColor("#17101b"));
		if (!s) U.text(x + 8, y + 7, head, headC, 1, true);
		const int iy = y + (s ? 4 : 26), tx = x + (s ? 38 : 44); pic(e.icon(), x + (s ? 3 : 6), iy);
		const std::vector<std::string> w = U.wrap(e.name(), x + kw - 4 - tx); int v = iy + (w.size() > 1 ? 2 : s ? 10 : 2);
		for (const std::string& p_ : w) { U.text(tx, v, p_, tint(e), 1, true); v += 15; }
		if (s) return iy + 38;
		v = std::max(v, iy + 18); if (v + 14 <= y + h) U.text(tx, v, e.kind(), Dim, 1, true);
		return std::max(iy + 42, v + 22);
	};
	auto powers = [&](const Item& e, int x, int y, int most, u32 col = Text) { for (const auto& w : e.lines()) if (most-- > 0) { U.text(x + (s ? 6 : 9), y, powerText(powerDefs()[static_cast<size_t>(w.first)], w.second), col, 1, true); y += step; } return y; };
	auto button = [&](const std::string& label, bool on, const std::string& why)
	{
		const std::string key = padUsed ? "A" : "Enter"; const int bh = 26, w = s ? kw : 120, x = X + pane.W - w, y = Y + pane.H - bh;
		if (!s) { U.text(bx, y + 8, why, Dim, 1, true); bigButton(PutOn, x, y, w, label, on); if (on) keycap(x - U.textWidth(key) - 18, y + 6, key); return; }
		// På liten skjerm ligger knappen nederst i kortet
		const bool hot = on && hit(PutOn, x + 1, Y + pane.H - 19, w - 2, 18, label); const int kx = x + 6 + (on ? keycap(x + 6, Y + pane.H - 18, key) + 6 : 0);
		U.text(kx, Y + pane.H - 15, label, !on ? Faint : hot ? Bright : Gold, 1, true);
	};
	if (!it)
	{
		box(bx, yy, kw, kh, Rule_, hexColor("#17101b"));
		para(bx + 10, yy + 9, kw - 18, G.items.empty() ? "Enemies and chests in the tower drop gear. A boss always does." : vault ? "Choose a piece from the shelves to see what it changes." : "Choose a piece from the bag to see what it changes.", Dim, 16);
		totals(rx, yy + 4, kw, s ? 18 : 19);
		return;
	}
	if (mine)
	{
		const int y = card(*it, bx, yy, kh, "Wearing", Dim, Gold, false); powers(*it, bx, y, 9);
		totals(rx, yy + 4, kw, s ? 16 : 19);
		if (s) { const bool hot = hit(PutOn, bx + 1, Y + pane.H - 19, kw - 2, 18, "Take off"); const int kx = bx + 6 + keycap(bx + 6, Y + pane.H - 18, padUsed ? "A" : "Enter") + 6; U.text(kx, Y + pane.H - 15, "Take off", hot ? Bright : Gold, 1, true); }
		else button("Take off", true, vault ? "It goes back on the shelf" : "It goes back in the bag");
		return;
	}
	const bool both = fits && it->def().wear == Wear::Ring && G.on(c, GearSpot::Ring1) && G.on(c, GearSpot::Ring2);
	if (both) for (int i = 0; i < 2; i++)
	{
		const GearSpot g = i ? GearSpot::Ring2 : GearSpot::Ring1; const int h = (kh - gap) / 2, y0 = yy + i * (h + gap); const bool out = g == to;
		card(*G.find(G.on(c, g)), bx, y0, h, out ? "Replaces this" : "Wearing", out ? Gold : Dim, out ? Gold : Rule_, false);
	}
	else if (old) { const int y = card(*old, bx, yy, kh, "Wearing", Dim, Rule_, false); powers(*old, bx, y, 9); }
	else { box(bx, yy, kw, kh, Rule_, hexColor("#17101b")); para(bx + 10, yy + 9, kw - 18, fits ? std::string("Nothing worn here yet.") : std::string("Only the ") + classDef(static_cast<Cls>(it->def().hero)).name + " can use this.", Dim, 16); }
	int y = card(*it, rx, yy, kh, held_ ? std::string("Worn by the ") + classDef(who).name : "New", Bright, tint(*it), true);
	if (s && held_) { wornMark(rx + 6, y - 1, who); U.text(rx + 20, y, std::string("On the ") + classDef(who).name, Gold, 1, true); y += step; }
	if (!fits) powers(*it, rx, y, 9);
	else
	{
		for (const auto& e : change) { arrow(rx + (s ? 3 : 9), y + 1, e.second > 0); U.text(rx + (s ? 14 : 24), y, powerText(powerDefs()[static_cast<size_t>(e.first)], e.second), e.second > 0 ? Good : Bad, 1, true); y += step; }
		if (change.empty()) U.text(rx + (s ? 6 : 9), powers(*it, rx, y, 9, Faint), G.same(c, *it), Dim, 1, true);
	}
	button("Equip", fits, both ? "Click a ring to replace it" : held_ ? "The other hero loses it" : old ? vault ? "The old piece goes on the shelf" : "Your old piece goes in the bag" : "");
}
}
