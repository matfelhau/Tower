// THE HEARTH: tingene man kan bruke, omrisset rundt dem, skiltet over dem, spørsmålet før en dør og navnet på rommet.
#include "TowerCore.h"

namespace tower
{
namespace
{
const u32 Text = hexColor("#f3e6c8"), Dim = hexColor("#a4937f"), Gold = hexColor("#ffd36a"), Bright = hexColor("#fff3d2"), Line = hexColor("#0b0610");
const u32 Edge = hexColor("#c08a3c"), Rust = hexColor("#7c4c26"), Shut = hexColor("#d8503c"), Panel = hexColor("#150f18");
const char* const RoomName[] = {"The Hearth", "The Altar Room", "The Training Room", "The Vault", "The Forge"};
}

/** Alt som kan brukes i The Hearth, og spakene i The Endless Cells, med figuren som vises og hvor nær man må stå. */
std::vector<Game::Thing> Game::things() const
{
	std::vector<Thing> l;
	const Sheet& props = assets.sheets.at("props");
	for (size_t i = 0; i < F.bars.size(); i++)
	{
		if (latches[i].pulled) continue;
		const Bars& b = F.bars[i]; const Cell& c = F.cells[static_cast<size_t>(b.lever)];
		l.push_back({Thing::Lever, static_cast<int>(i), &props, props.names.at("spak"), static_cast<double>(c.i), c.h, static_cast<double>(c.j), b.lever, 1.6, b.kind == Bars::Port ? "Gate Lever" : b.kind == Bars::Iron ? "Iron Door Lever" : "Cell Lever", b.kind == Bars::Port ? "Raise the gate" : "Open the cell", ""});
	}
	if (!F.spec.hub) return l;
	for (size_t i = 0; i < F.doors.size(); i++)
	{
		const Doorway& w = F.doors[i]; const DoorDef& d = doorDefs()[i];
		Thing a{Thing::Door, static_cast<int>(i), &props, props.names.at(w.stair ? "porS" : w.fx ? "porX" : "porZ"), w.x(), 0, w.z(), w.front, 1.7, d.name, d.endless ? "Climb" : "Enter", ""};
		if (!unlocked(a.i)) for (const DoorDef& e : doorDefs()) if (std::string(e.id) == d.needs) a.lock = std::string("Locked. Finish ") + e.name + " first.";
		l.push_back(a);
	}
	for (size_t i = 0; i < F.posts.size(); i++)
	{
		const Cell& c = F.cells[static_cast<size_t>(F.posts[i])]; const Cell& fire = F.cells[static_cast<size_t>(F.lights[0])];
		const Cls k = static_cast<Cls>((static_cast<int>(p.cls) + 1 + static_cast<int>(i)) % 3);
		const Sheet& s = dressed(k);
		l.push_back({Thing::Hero, static_cast<int>(k), &s, R.frame(s, "rest", std::atan2(fire.i - c.i, fire.j - c.j), fl(t * 4 + static_cast<double>(i) * 2) % 6), static_cast<double>(c.i), c.h, static_cast<double>(c.j), F.posts[i], 1.6, classDef(k).name, std::string("Play as ") + classDef(k).name, ""});
	}
	for (const Fixture& f : F.fixtures)
	{
		if (f.cell != F.altar && f.cell != F.stone && f.cell != F.desk && f.cell != F.anvil && f.cell != F.runes) continue;
		if (std::string(f.prop) == "jernplate") continue; // platen under ambolten
		const Cell& c = F.cells[static_cast<size_t>(f.cell)]; const bool altar = f.cell == F.altar;
		if (f.cell == F.desk) { l.push_back({Thing::Vault, 0, &props, props.names.at(f.prop), c.i + f.x, c.h, c.j + f.z, f.cell, 2.1, "The Vault", "Dress your heroes", ""}); continue; }
		if (f.cell == F.anvil) { l.push_back({Thing::Forge, 0, &props, props.names.at(f.prop), c.i + f.x, c.h, c.j + f.z, f.cell, 2.1, "The Forge", "Sell and upgrade", ""}); continue; }
		if (f.cell == F.runes) { l.push_back({Thing::Runes, 0, &props, props.names.at(f.prop), c.i + f.x, c.h, c.j + f.z, f.cell, 1.9, "The Rune Table", save.gear.turn.id ? "Choose your enchantment" : "Enchant your gear", ""}); continue; }
		l.push_back({altar ? Thing::Altar : Thing::Stone, 0, &props, props.names.at(f.prop), c.i + f.x, c.h, c.j + f.z, f.cell, altar ? 2.1 : 1.9, altar ? "The Altar of Souls" : "The Stone of Deeds", altar ? "Open talents" : "Choose your build", ""});
	}
	return l;
}

void Game::reachFor(const std::vector<Thing>& l)
{
	close = -1; double best = 1e9;
	for (size_t i = 0; i < l.size(); i++)
	{
		const Cell& c = F.cells[static_cast<size_t>(l[i].cell)]; const double d = hyp(l[i].x - p.x, l[i].z - p.z); // steinen står mellom to dører, så det nærmeste er tingen selv, ikke ruten foran den
		if (hyp(c.i - p.x, c.j - p.z) < l[i].reach && d < best) { best = d; close = static_cast<int>(i); }
	}
}

/** Bruker det helten står ved når knappen trykkes, og sier fra når hen går inn i et nytt rom. */
void Game::hub()
{
	const std::vector<Thing> l = things();
	reachFor(l);
	// Musen virker også, men bare på det helten står ved
	if (close >= 0 && (in_.use || (in_.click && hover == close)))
	{
		const Thing& a = l[static_cast<size_t>(close)];
		in_.use = in_.click = in_.accept = false; focus = 0;
		if (!a.lock.empty()) audio.play(Sfx::Locked);
		else if (a.kind == Thing::Door) { if (unlockT <= 0 && chains[static_cast<size_t>(a.i)] <= 0) { asking = a.i; mode = Mode::Ask; audio.play(Sfx::Click); } }
		else if (a.kind == Thing::Hero)
		{
			save.cls = static_cast<Cls>(a.i); saveDirty = true;
			setHero(save.cls);
			audio.play(Sfx::Magic);
			burst(p.x, p.y + .8, p.z, classDef(save.cls).color, 26, 4);
		}
		else if (a.kind == Thing::Altar) openWindow(Mode::Skills);
		else if (a.kind == Thing::Vault) { openWindow(Mode::Character); vault = true; looked = save.cls; }
		else if (a.kind == Thing::Forge || a.kind == Thing::Runes) { openWindow(Mode::Forge); openForge(a.kind == Thing::Runes ? 2 : 0); }
		else openWindow(Mode::Builds);
	}
	const Cell* here = cellAt(p.x, p.z);
	const int room = here ? here->room : -1;
	training = room == 2;
	if (room < 0) return;
	const size_t r = static_cast<size_t>(room);
	if (room != lastRoom && lastRoom != -9 && t - roomT[r] > 10) { static const char* const Under[] = {"Safe", "Spend your souls", "Weapons drawn", "All your gear", "Sell, upgrade and enchant"}; say(RoomName[r], Under[r]); cardT = 1.6; }
	roomT[r] = t; lastRoom = room;
}

/** Omriss rundt det helten står ved, det musen peker på, og døren som er låst. */
void Game::outlines()
{
	hover = -1;
	if (mode != Mode::Play || leaving >= 0) return;
	const std::vector<Thing> l = things();
	if (hasMouse && mouseUsed) for (size_t i = 0; i < l.size(); i++) if (R.touches(*l[i].s, l[i].fi, l[i].x, l[i].y, l[i].z, pointerX, pointerY)) hover = static_cast<int>(i);
	for (const int i : {hover, close})
		if (i >= 0 && i < static_cast<int>(l.size())) { const Thing& a = l[static_cast<size_t>(i)]; R.outline(*a.s, a.fi, a.x, a.y, a.z, !a.lock.empty() ? Shut : i == close ? Gold : Bright); }
}

int Game::keycap(int x, int y, const std::string& s, bool show)
{
	const int w = U.textWidth(s) + 9;
	if (show) { U.rect(x - 1, y - 1, w + 2, 17, Line); U.rect(x, y, w, 15, hexColor("#5a4550")); U.rect(x, y, w, 12, hexColor("#3b2c36")); U.text(x + 5, y + 1, s, Bright); }
	return w;
}

/** Navnet på rommet, og linjen under. */
std::pair<std::string, std::string> Game::roomLabel() const
{
	if (lastRoom < 0) return {};
	const std::string under = lastRoom == 1 ? std::to_string(save.souls) + (save.souls == 1 ? " soul" : " souls") : lastRoom == 2 ? "Practice" : lastRoom == 3 ? std::to_string(save.gear.items.size()) + (save.gear.items.size() == 1 ? " piece" : " pieces") : lastRoom == 4 ? std::to_string(save.gold) + " gold" : "Safe";
	return {RoomName[lastRoom], under};
}

/** Skiltet rett over tingen: navnet, og hva knappen gjør når helten står nær nok. */
void Game::sign(const Thing& a, bool near_)
{
	const Frame& f = a.s->f[static_cast<size_t>(a.fi)];
	int X, Y; R.project(a.x, a.y, a.z, X, Y);
	auto ux = [&](double v) { return rnd((v - R.subX) * pixelScale / textScale); };
	auto uy = [&](double v) { return rnd((v - R.subY) * pixelScale / textScale); };
	const bool locked = !a.lock.empty(), two = near_ || locked;
	const std::string line = locked ? a.lock : a.verb;
	const int cap = near_ && !locked ? keycap(0, 0, useKey(), false) + 7 : 0, w2 = U.textWidth(line) + cap;
	const int w = std::max(U.textWidth(a.name), two ? w2 : 0) + 24, h = two ? 44 : 23;
	const int W = fl(viewW * pixelScale / textScale), H = fl(viewH * pixelScale / textScale); // bare det som er synlig
	const int over_ = uy(Y + f.oy) - h - 12, under = uy(Y + f.oy + f.h) + 14, tip = ux(X + f.ox + f.w / 2.);
	// Plassen til helten, litt romslig og uten å følge hvert skritt, så skiltet står i ro
	int px, py; R.project(p.x, p.y, p.z, px, py);
	const int hx0 = ux(px - 20) - 4, hx1 = ux(px + 20) + 4, hy0 = uy(py - 60), hy1 = uy(py + 4);
	const auto room = roomLabel(); const int corner = std::max(U.textWidth(room.first), U.textWidth(room.second)) + 46; // navnet på rommet oppe til høyre
	auto fits = [&](int a_, int b) { return !(F.spec.hub && a_ + w > W - corner && b < 66) && b >= (cardT > 0 ? 110 : 8) && b + h + 8 <= H && a_ >= 6 && a_ + w + 6 <= W && (a_ - 3 >= hx1 || a_ + w + 3 <= hx0 || b - 9 >= hy1 || b + h + 9 <= hy0); };
	const int mid = clampi(tip - w / 2, 6, W - w - 6);
	// Helst midt over tingen, ellers til siden for helten, og til slutt under eller over begge to
	int x = mid, y = over_;
	for (const auto& q : {std::pair<int, int>{mid, over_}, {std::max(std::min(mid, W - corner - w), tip - w + 12), over_}, {hx1 + 6, over_}, {hx0 - w - 6, over_}, {mid, under}, {hx1 + 6, under}, {hx0 - w - 6, under}, {mid, hy0 - h - 12}, {mid, hy1 + 12}, {hx1 + 6, hy0}, {hx0 - w - 6, hy0}})
		if (fits(q.first, q.second)) { x = q.first; y = q.second; break; }
	signBox = {x, y, w, h}; heroBox = {hx0, hy0, hx1 - hx0, hy1 - hy0};
	const bool below = y > over_ + h; const int cx = clampi(tip, x + 9, x + w - 9), mx = x + w / 2; const u32 e = locked ? hexColor("#8a3a34") : near_ ? Edge : Rust;
	U.rect(x - 2, y - 2, w + 4, h + 4, Line); U.rect(x - 1, y - 1, w + 2, h + 2, e); U.rect(x, y, w, h, Panel);
	for (int i = 0; i < 6; i++) { const int v = below ? y - 2 - i : y + h + 1 + i; U.rect(cx - 7 + i, v, 14 - 2 * i, 1, Line); U.rect(cx - 6 + i, v, 12 - 2 * i, 1, e); }
	U.text(mx - U.textWidth(a.name) / 2, y + 6, a.name, locked ? Dim : near_ ? Gold : Text);
	if (!two) return;
	const int q = mx - w2 / 2;
	if (cap) keycap(q, y + 23, useKey());
	U.text(q + cap, y + 25, line, locked ? hexColor("#f08a78") : Text);
}

/** Skilt, og romnavn i The Hearth. Musen vinner over det helten står ved, så det aldri er mer enn ett skilt. */
void Game::hearth()
{
	signBox = {};
	const std::vector<Thing> l = things();
	const int i = hover >= 0 ? hover : close;
	if (mode == Mode::Play && leaving < 0 && i >= 0 && i < static_cast<int>(l.size())) sign(l[static_cast<size_t>(i)], i == close);
	if (lastRoom < 0 || !F.spec.hub) return;
	const auto [name, under] = roomLabel();
	const int w = std::max(U.textWidth(name), U.textWidth(under)) + 22, right = fl(viewW * pixelScale / textScale) - 16;
	U.rect(right - w, 16, w, 40, hexColor("#0d0811")); U.rect(right - 2, 16, 2, 40, Edge);
	U.text(right - 12 - U.textWidth(name), 22, name, Gold);
	U.text(right - 12 - U.textWidth(under), 38, under, lastRoom == 1 ? hexColor("#6af0d0") : Dim);
}

/** Ramme midt på skjermen, over et mørkere spill. */
void Game::plate(int w, int h)
{
	const int x = (U.W - w) / 2, y = (U.H - h) / 2;
	R.dim(3);
	U.rect(x - 4, y - 4, w + 8, h + 8, Line); U.rect(x - 3, y - 3, w + 6, h + 6, Rust); U.rect(x - 2, y - 2, w + 4, h + 4, Line); U.rect(x - 1, y - 1, w + 2, h + 2, Edge); U.rect(x, y, w, h, Panel);
}

/** Spørsmålet før en dør, så ingen starter en runde ved et uhell. Knappene legges av layout(). */
void Game::ask()
{
	const DoorDef& d = doorDefs()[static_cast<size_t>(asking)];
	const int w = AskW, h = AskH, y = (U.H - h) / 2;
	plate(w, h);
	U.text((U.W - U.textWidth(d.name, 2)) / 2, y + 24, d.name, Gold, 2, true, true);
	U.text((U.W - U.textWidth(d.text)) / 2, y + 62, d.text, Text);
	for (size_t i = 0; i < buttons.size(); i++)
	{
		const Button& b = buttons[i]; const bool hot = static_cast<int>(i) == focus;
		U.rect(b.x - 2, b.y - 2, b.w + 4, b.h + 4, Line); U.rect(b.x - 1, b.y - 1, b.w + 2, b.h + 2, hot ? Gold : Edge); U.rect(b.x, b.y, b.w, b.h, hexColor(hot ? "#4a3022" : "#2e1f22"));
		keycap(b.x + 9, b.y + 6, i ? (padUsed ? "B" : "Esc") : useKey());
		U.text(b.x + (b.w - U.textWidth(b.label)) / 2 + 12, b.y + 8, b.label, hot ? Bright : Gold);
	}
}
}
