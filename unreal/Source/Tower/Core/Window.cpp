// VINDUET: én ramme med faner for helten, talentene, journalen, kartet, rekordene og innstillingene.
// Hver fane tegner innholdet sitt og melder fra om knappene med hit() i samme slengen. steer() leser dem i neste bilde.
// Målene følger skissen Mathias godkjente: 832 x 464 der det er plass, ellers tettere ned til 616 x 344.
#include "Ui.h"
#include <sstream>

namespace tower
{
using namespace ink;
namespace
{
const u32 Track = hexColor("#3b2c36"), Picked = hexColor("#2a1d26"), Warm = hexColor("#2e1f22"), Hot = hexColor("#4a3022");
constexpr double StepX = 100, StepY = 70;

std::string percent(int n) { return "+" + std::to_string(n) + "%"; }
/** 21450 blir 21 450. */
std::string hours(double t) { const int m = static_cast<int>(t) / 60; return m < 60 ? std::to_string(m) + "m" : std::to_string(m / 60) + "h " + std::to_string(m % 60) + "m"; }

/** En linje i Stats::log. */
struct Climb { int hero = -1, door = -1, floor = 0, kills = 0; double time = 0; bool won = false; std::string end; };
Climb readClimb(const std::string& l)
{
	Climb c; std::istringstream in(l); std::string w, x;
	in >> w;
	for (int i = 0; i < 3; i++) if (w == classDef(static_cast<Cls>(i)).id) c.hero = i;
	while (in >> w)
	{
		if (w == "door") in >> c.door;
		else if (w == "floor") in >> c.floor;
		else if (w == "kills") in >> c.kills;
		else if (w == "seed" || w == "loop" || w == "damage") in >> x;
		else if (w == "souls") { in >> x; std::getline(in >> std::ws, c.end); }
		else if (const size_t k = w.find(':'); k != std::string::npos) c.time = std::atoi(w.c_str()) * 60 + std::atoi(w.c_str() + k + 1);
	}
	c.won = c.end == "victory";
	return c;
}

/** Fiendene i Bestiary, i rekkefølgen de vanligvis dukker opp. */
struct Page { Foe foe; const char* text; };
const Page Pages[] = {
	{Foe::Skjelett, "In the Bone Crypt it rises again, unless you smash the bones."}, {Foe::Bueskytter, "Shoots from afar. Close in between the arrows."},
	{Foe::Gast, "Fast. Do not let a pack surround you."}, {Foe::Skalle, "Flies straight at you. One hit puts it out."},
	{Foe::Vakt, "The shield stops blows from the front. Strike from behind."}, {Foe::Druknet, "Slow and tough. Keep to dry floor."},
	{Foe::Gjenferd, "Weaker near lit candles."}, {Foe::Kaller, "Calls up the dead. Slay it first."},
	{Foe::Falsk, "Looks like a prisoner until you open the cell."},
	{Foe::Vokter, "Guards the way out of the First Steps."}, {Foe::Klokkeren, "Rings the great bell. Dash through the waves."}};
constexpr int PageCount = 11;
}

// ---------------------------------------------------------------- byggeklosser
void Game::box(int x, int y, int w, int h, u32 edge, u32 fill) { U.rect(x - 1, y - 1, w + 2, h + 2, Line); U.rect(x, y, w, h, edge); U.rect(x + 1, y + 1, w - 2, h - 2, fill); }
void Game::right(int x, int y, const std::string& s, u32 c, int scale) { U.text(x - U.textWidth(s, scale), y, s, c, scale, true); }
void Game::middle(int x, int y, const std::string& s, u32 c, int scale) { U.text(x - U.textWidth(s, scale) / 2, y, s, c, scale, true); }
int Game::para(int x, int y, int w, const std::string& s, u32 c, int step) { for (const std::string& l : U.wrap(s, w)) { U.text(x, y, l, c, 1, true); y += step; } return y; }

/** Ikon fra arket. tone 1 er dempet, 2 er låst. Talenter uten egen tegning låner en. */
void Game::pic(const std::string& name, int x, int y, int scale, int tone)
{
	static const std::map<std::string, std::string> Loan = {{"boneshield", "bshield"}, {"slam", "leap"}, {"ricochet", "rico"}, {"frostnova", "tomb"}};
	const auto l = Loan.find(name);
	const auto it = assets.icons.find(l == Loan.end() ? name : l->second);
	if (it == assets.icons.end()) return;
	const Icon& e = it->second;
	if (!tone) { U.image(x, y, e.px, e.side, e.side, scale); return; }
	static std::vector<u32> grey;
	grey = e.px;
	const double k[2][3] = {{.62, .56, .58}, {.34, .29, .34}};
	for (u32& c : grey)
	{
		if (!c) continue;
		const double v = (c & 255) * .3 + (c >> 8 & 255) * .55 + (c >> 16 & 255) * .15;
		const double* m = k[tone - 1];
		c = 0xff000000u | static_cast<u32>(rnd(12 + v * m[2])) << 16 | static_cast<u32>(rnd(7 + v * m[1])) << 8 | static_cast<u32>(rnd(10 + v * m[0]));
	}
	U.image(x, y, grey, e.side, e.side, scale);
}

/** Figur med føttene i (x, feet). */
void Game::figure(const Sheet& s, int fi, int x, int feet, int scale, bool dark)
{
	const Frame& f = s.f[static_cast<size_t>(fi)];
	U.image(x + f.ox * scale, feet + f.oy * scale, R.picture(s, fi, dark), f.w, f.h, scale);
}

/** Melder fra om en knapp, og svarer om den er valgt. */
bool Game::hit(int id, int x, int y, int w, int h, const std::string& label, double value)
{
	buttons.push_back({id, x, y, w, h, label, 1, value});
	return pick == id;
}

void Game::bigButton(int id, int x, int y, int w, const std::string& label, bool on)
{
	const bool hot = on && hit(id, x, y, w, 26, label);
	box(x, y, w, 26, !on ? Rule_ : hot ? Gold : Edge, !on ? hexColor("#1a131c") : hot ? Hot : Warm);
	middle(x + w / 2, y + 8, label, !on ? Faint : hot ? Bright : Gold);
}

/** Underfanene til venstre. Svarer med den som er åpen. */
int Game::side(std::initializer_list<const char*> names)
{
	int& at_ = page[static_cast<size_t>(static_cast<int>(mode) - static_cast<int>(Mode::Character))];
	at_ = clampi(at_, 0, static_cast<int>(names.size()) - 1);
	const int w = pane.small ? 94 : 120, h = pane.small ? 22 : 24, step = pane.small ? 25 : 28;
	int i = 0;
	for (const char* n : names)
	{
		const int y = pane.Y + i * step;
		const bool on = i == at_, hot = hit(FirstSide + i, pane.X - 6, y, w, h, n);
		if (on || hot) U.rect(pane.X - 6, y, w, h, on ? Picked : hexColor("#1d1520"));
		if (on) U.rect(pane.X - 6, y, 2, h, Gold);
		U.text(pane.X + (pane.small ? 4 : 6), y + (pane.small ? 6 : 7), n, on ? Bright : hot ? Gold : Dim, 1, true);
		i++;
	}
	U.rect(pane.X + (pane.small ? 94 : 124), pane.Y, 1, pane.H, Rule_);
	return at_;
}

// ---------------------------------------------------------------- åpne, lukke og styre
void Game::openWindow(Mode m)
{
	if (!windowed()) behind = mode;
	if (!tabFits(m)) return;
	in_.back = in_.pause = in_.tabLeft = in_.tabRight = in_.zoom = in_.accept = false; in_.open = {}; // samme trykk skal ikke gjøre noe mer i vinduet
	mode = m; pick = 0; nodeOver = -1; grab = false; drag = 0; panT = 0; buttons.clear();
	if (behind == Mode::Play) saveDirty = true;
	audio.play(Sfx::Click);
}

void Game::shutWindow() { mode = behind; focus = 0; pick = 0; drag = 0; buttons.clear(); }

/** Mus, taster og kontroller i vinduet. Fanene byttes med Q og E eller skulderknappene. */
void Game::steer()
{
	if (in_.back || in_.pause) { audio.play(Sfx::Click); shutWindow(); return; }
	for (size_t i = 0; i < in_.open.size(); i++)
		if (in_.open[i]) { const Mode m = tabs()[i].mode; if (m == mode) shutWindow(); else openWindow(m); return; }
	if (in_.tabLeft != in_.tabRight)
	{
		int i = static_cast<int>(mode) - static_cast<int>(Mode::Character);
		do i = (i + (in_.tabRight ? 1 : TabCount - 1)) % TabCount; while (!tabFits(tabs()[static_cast<size_t>(i)].mode));
		openWindow(tabs()[static_cast<size_t>(i)].mode);
		return;
	}
	if (in_.zoom && mode == Mode::Skills) { press(Zoom); return; }
	const int mx = mouseAtX(), my = mouseAtY();
	if (!in_.attackByMouse) { drag = 0; grab = false; }
	for (const Button& b : buttons) if (drag == b.id && b.value >= 0) { const double v = static_cast<double>(mx - b.x) / b.w; if (std::fabs(v - b.value) > .004) slide(b.id, v); return; }
	if (grab) { goalX = panX += (mx - grabX) / (whole ? .35 : 1); goalY = panY += (my - grabY) / (whole ? .35 : 1); grabX = mx; grabY = my; }
	const Button* over_ = nullptr;
	for (const Button& b : buttons) if (hasMouse && mx >= b.x && my >= b.y && mx < b.x + b.w && my < b.y + b.h) over_ = &b;
	nodeOver = over_ && over_->id >= FirstSkill && (in_.mouseMoved || nodeOver >= 0) ? over_->id - FirstSkill : -1;
	if (over_ && over_->id < FirstSkill && (in_.mouseMoved || in_.click)) pick = over_->id;
	if (in_.click)
	{
		if (!over_) { grab = mode == Mode::Skills && mx < pane.X + pane.W - (pane.small ? 178 : 232) && my > pane.Y - 8; grabX = mx; grabY = my; return; }
		if (over_->value >= 0) { drag = over_->id; slide(drag, static_cast<double>(mx - over_->x) / over_->w); return; }
		if (over_->id >= FirstSkill) { pick = over_->id; node = pick - FirstSkill; grab = true; grabX = mx; grabY = my; audio.play(Sfx::Click); return; }
		press(over_->id);
		return;
	}
	const int dx = in_.right - in_.left, dy = in_.down - in_.up;
	if (pick >= FirstSkill && (dx || dy))
	{
		// Treet er større enn vinduet, så talentene måles i treet og ikke etter hva som vises
		const std::vector<TalentDef>& D = talentDefs(save.cls); const TalentDef& from = D[static_cast<size_t>(node)];
		int to = -1; double least = 1e9;
		for (int i = 0; i < TalentCount; i++)
		{
			const double x = (D[static_cast<size_t>(i)].x - from.x) * StepX, y = (D[static_cast<size_t>(i)].y - from.y) * StepY, a = x * dx + y * dy, d = a + 2.5 * (std::fabs(x * dy) + std::fabs(y * dx));
			if (a > 4 && d < least) { least = d; to = i; }
		}
		if (to >= 0) { node = to; pick = FirstSkill + to; audio.play(Sfx::Click); return; }
	}
	const Button* now = nullptr;
	for (const Button& b : buttons) if (b.id == pick) now = &b;
	if (!now) return;
	if (now->value >= 0 && dx) { slide(now->id, std::round(now->value * 10 + dx) / 10); audio.play(Sfx::Click); return; }
	if (dx || dy)
	{
		// Nærmeste valg i den retningen
		const Button* best = nullptr; double bd = 1e9;
		for (const Button& b : buttons)
		{
			if (b.id >= FirstTab && b.id < FirstSide) continue;
			if (b.id == Shut) continue;
			const double x = b.x + b.w / 2. - now->x - now->w / 2., y = b.y + b.h / 2. - now->y - now->h / 2., a = x * dx + y * dy, c = std::fabs(x * dy) + std::fabs(y * dx);
			const double d = a + c * 1.2;
			if (a > 4 && d < bd) { bd = d; best = &b; }
		}
		if (best) { pick = best->id; if (pick >= FirstSkill) node = pick - FirstSkill; audio.play(Sfx::Click); }
		return;
	}
	if (in_.accept) press(pick);
}

// ---------------------------------------------------------------- rammen
void Game::window()
{
	const bool small = tight();
	const int W = shownW(), H = shownH(), w = small ? clampi(W - 24, 600, 832) : 832, h = small ? clampi(H - 16, 340, 464) : 464;
	const int x = (W - w) / 2, y = (H - h) / 2, top_ = small ? 28 : 34;
	pane = small ? Pane{x, y, w, h, x + 14, y + 40, w - 28, h - 52, true} : Pane{x, y, w, h, x + 20, y + 52, w - 40, h - 70, false};
	if (behind != Mode::Menu) R.dim(2);
	const int was = pick; buttons.clear();
	U.rect(x - 3, y - 3, w + 6, h + 6, Line); U.rect(x - 2, y - 2, w + 4, h + 4, Rust); U.rect(x - 1, y - 1, w + 2, h + 2, Line); U.rect(x, y, w, h, Ground);
	U.rect(x, y, w, top_, Well); U.rect(x, y + top_, w, 1, Rust);
	for (const int a : {x - 4, x + w - 3}) for (const int b : {y - 4, y + h - 3}) { U.rect(a - 1, b - 1, 9, 9, Line); U.rect(a, b, 7, 7, Edge); U.rect(a + 2, b + 2, 3, 3, Line); }
	int tx = x + (small ? 8 : 10);
	for (int i = 0; i < TabCount; i++)
	{
		const Tab& t_ = tabs()[static_cast<size_t>(i)];
		if (!tabFits(t_.mode)) continue;
		const bool on = mode == t_.mode; const int tw = small && !on ? 34 : U.textWidth(t_.name) + (small ? 40 : 42);
		const bool hot = hit(FirstTab + i, tx, y, tw, top_, t_.name);
		if (on) { U.rect(tx, y, tw, top_ + 1, Ground); U.rect(tx, y, tw, 2, Gold); U.rect(tx - 1, y, 1, top_, Rust); U.rect(tx + tw, y, 1, top_, Rust); }
		pic(t_.icon, tx + (small ? 7 : 9), y + (small ? 5 : 8), 1, on || hot ? 0 : 1);
		if (on || !small) U.text(tx + (small ? 32 : 34), y + (small ? 10 : 13), t_.name, on ? Bright : hot ? Gold : Dim, 1, true);
		tx += tw + 4;
	}
	const bool out = hit(Shut, x + w - top_, y, top_, top_, "Close");
	for (int i = 0; i < 9; i++) for (const int q : {i, 8 - i}) U.rect(x + w - top_ / 2 - 5 + i, y + top_ / 2 - 4 + q, 2, 1, out ? Gold : Dim);
	if (padUsed) { right(x + w - top_ - 10, y + (small ? 10 : 13), "LB  RB", Faint); }
	const size_t first = buttons.size();
	switch (mode)
	{
	case Mode::Character: character(); break;
	case Mode::Skills: talents(); break;
	case Mode::Journal: journal(); break;
	case Mode::Map: mapTab(); break;
	case Mode::Records: records(); break;
	default: settings(); break;
	}
	U.clip();
	// Er det som var valgt borte, velges talentet eller det første i fanen
	bool still = false;
	for (const Button& b : buttons) still |= b.id == was;
	if (!still) { pick = mode == Mode::Skills ? FirstSkill + node : first < buttons.size() ? buttons[first].id : 0; if (mode == Mode::Settings) for (const Button& b : buttons) if (b.value >= 0) { pick = b.id; break; } }
}

// ---------------------------------------------------------------- helten
void Game::character()
{
	const ClassDef& C = classDef(save.cls);
	const Talents& T = save.tree(save.cls);
	const bool s = pane.small;
	const int X = pane.X, Y = pane.Y, lw = s ? 214 : 300;
	U.text(X, Y - (s ? 0 : 4), C.name, Bright, s ? 1 : 2, true, !s);
	const int mid = X + lw / 2, feet = Y + pane.H - (s ? 62 : 70), k = 2;
	for (int b = -9; b <= 9; b++) { const int w = rnd(66 * std::sqrt(1 - b * b / 90.)); U.rect(mid - w, feet - 4 + b, w * 2, 1, hexColor("#251a28")); }
	const Sheet& P = assets.sheets.at("portrett");
	const int fi = static_cast<int>(save.cls) * 6 + fl(uiT * 5) % 6; const Frame& f = P.f[static_cast<size_t>(fi)];
	const int k2 = f.h * k <= pane.H - (s ? 60 : 80) ? k : 1;
	figure(P, fi, mid, feet, k2, false);
	const int n = [&] { int q = 0; for (int i = 0; i < TalentCount; i++) q += T.has(i); return q; }();
	const int max = behind == Mode::Menu ? C.hp + T.stat(Stat::Hearts) : p.max, hp = behind == Mode::Menu ? max : p.hp;
	pic("mv", X, Y + pane.H - 40); U.text(X + 28, Y + pane.H - 33, std::to_string(hp) + "/" + std::to_string(max), Bright, 1, true);
	pic("mw", X + 84, Y + pane.H - 40); U.text(X + 112, Y + pane.H - 33, std::to_string(C.dmg), Bright, 1, true);
	pic("soul", X + 148, Y + pane.H - 35); U.text(X + 166, Y + pane.H - 33, std::to_string(save.souls + (behind == Mode::Menu ? 0 : run.souls)), Teal, 1, true);
	U.rect(X + lw + 10, Y, 1, pane.H, Rule_);

	const int rx = X + lw + 26, rw = X + pane.W - rx;
	int y = Y;
	U.text(rx, y, "Abilities", s ? Bright : Bright, s ? 1 : 2, true); y += s ? 20 : 34;
	for (int i = 0; i < SlotCount; i++)
	{
		const int id = T.slots[static_cast<size_t>(i)], c = s ? 34 : 40;
		box(rx, y, c, c, id < 0 ? Rule_ : Edge, hexColor("#1a121c"));
		const std::string key = padUsed ? CastPad[i] : CastKeys[i];
		if (id < 0) { U.text(rx + c + 12, y + (c - 10) / 2, key + ": learn an ability from the talents.", Faint, 1, true); y += c + (s ? 6 : 12); continue; }
		const Ability a = static_cast<Ability>(id); const TalentDef& d = talentDefs(save.cls)[static_cast<size_t>(talentIndex(save.cls, abilityDef(a).talent))];
		pic(d.id, rx + (c - 24) / 2, y + (c - 24) / 2);
		U.text(rx + c + 12, y + (s ? 4 : 5), d.name, Gold, 1, true);
		right(rx + rw, y + (s ? 4 : 5), key, Gold);
		U.text(rx + c + 12, y + (s ? 20 : 23), "Ready again after " + std::to_string(rnd(coolOf(p, a))) + " seconds", Dim, 1, true);
		y += c + (s ? 6 : 12);
	}
	y += s ? 4 : 8;
	U.rect(rx, y, rw, 1, Rule_); y += s ? 10 : 16;
	const std::pair<const char*, std::string> rows[] = {
		{"Talents learned", std::to_string(n) + "/" + std::to_string(TalentCount)}, {"Attack speed", percent(T.stat(Stat::Haste))}, {"Movement speed", percent(T.stat(Stat::Speed))},
		{"Double damage", std::to_string(T.stat(Stat::Crit)) + "%"}, {"Hits ignored", std::to_string(T.stat(Stat::Armor)) + "%"}, {"Extra ability damage", "+" + std::to_string(T.stat(Stat::AbilityDmg))}};
	const int step = s ? 22 : 26, cols = s ? 1 : 1;
	for (int i = 0; i < 6 * cols; i++)
	{
		if (i % 2 == 0) U.rect(rx - 6, y - 6, rw + 12, step, Row);
		U.text(rx, y, rows[i].first, Text, 1, true); right(rx + rw, y, rows[i].second, Bright); y += step;
		if (y + 10 > Y + pane.H) break;
	}
}

// ---------------------------------------------------------------- talentene
void Game::talents()
{
	const bool s = pane.small;
	const double z = whole ? (s ? std::min((pane.W - 178) / 1580., pane.H / 1110.) : .35) : 1;
	const int vx = pane.X - 10, vy = pane.Y - 8, vw = pane.W - (s ? 178 : 232), vh = pane.H + 16, lx = vx + vw + 22, lw = pane.X + pane.W - lx;
	const std::vector<TalentDef>& D = talentDefs(save.cls);
	const Talents& T = save.tree(save.cls);
	node = clampi(node, 0, TalentCount - 1);
	// Treet glir så talentet som er valgt, blir synlig
	const double dt = clampd(uiT - panT, 0, .1); panT = uiT;
	if (whole) panX = panY = goalX = goalY = 0;
	else if (!grab && pick >= FirstSkill)
	{
		const TalentDef& d = D[static_cast<size_t>(node)];
		const double a = d.x * StepX, b = d.y * StepY, mw = vw / 2. - 70, mh = vh / 2. - 62;
		goalX = clampd(goalX, -a - mw, -a + mw); goalY = clampd(goalY, -b - mh, -b + mh);
	}
	goalX = clampd(goalX, -740, 740); goalY = clampd(goalY, -520, 520);
	const double k = grab ? 1 : 1 - std::exp(-dt * 12);
	panX = lerp(panX, goalX, k); panY = lerp(panY, goalY, k);

	U.rect(vx, vy, vw, vh, Deep);
	U.clip(vx, vy, vw, vh);
	auto wrapped = [](double v, int m) { const double q = std::fmod(v, m); return rnd(q < 0 ? q + m : q); };
	for (int i = 0; i < 150; i++) { const int q = i * 7919 % 9973, w = 1 + (i % 9 == 0); U.rect(vx + wrapped(q * 13 + panX * .4, vw), vy + wrapped(q * 29 + panY * .4, vh), w, w, hexColor(i % 3 ? "#2a1e33" : "#4b3a58")); }
	const int cx = vx + vw / 2 + rnd(panX * z), cy = vy + vh / 2 + rnd(panY * z);
	auto X = [&](int i) { return i < 0 ? cx : cx + rnd(D[static_cast<size_t>(i)].x * StepX * z); };
	auto Y = [&](int i) { return i < 0 ? cy : cy + rnd(D[static_cast<size_t>(i)].y * StepY * z); };
	auto rope = [&](int x0, int y0, int x1, int y1, int w, u32 c) { const int n = std::max({1, std::abs(x1 - x0), std::abs(y1 - y0)}); for (int q = 0; q <= n; q++) U.rect(x0 + (x1 - x0) * q / n - w / 2, y0 + (y1 - y0) * q / n - w / 2, w, w, c); };
	for (int pass = 0; pass < 2; pass++)
		for (int i = 0; i < TalentCount; i++)
		{
			const TalentDef& d = D[static_cast<size_t>(i)];
			for (int n = 0; n < 2; n++)
			{
				const int from = d.need[static_cast<size_t>(n)];
				if (from < 0 && (n > 0 || d.need[1] >= 0)) continue;
				const bool o = from < 0 || T.has(from);
				rope(X(from), Y(from), X(i), Y(i), (whole ? 1 : 3) + (pass ? 0 : 2), !pass ? Line : o && T.has(i) ? branchDef(d.branch).color : o ? hexColor("#8a6a48") : hexColor("#2f2335"));
			}
		}
	// 0 og 1 er firkanter, evner er runde, og nøkler har avkuttede hjørner
	auto shape = [&](int kind, int x, int y, int r, u32 c) { for (int b = -r; b <= r; b++) { const int w = kind == 2 ? rnd(std::sqrt(r * r - b * b + r * .8)) : kind == 3 ? std::min(r, rnd(r * 1.5 - std::abs(b))) : r; U.rect(x - w, y + b, w * 2 + 1, 1, c); } };
	const double pulse = .25 + .5 * (.5 + .5 * std::sin(uiT * 2.6));
	const bool may = mayLearn();
	for (int i = 0; i < TalentCount; i++)
	{
		const TalentDef& d = D[static_cast<size_t>(i)];
		const int x = X(i), y = Y(i), r = (whole ? std::array<int, 4>{6, 7, 8, 9} : std::array<int, 4>{17, 19, 23, 24})[static_cast<size_t>(d.kind)] - (whole && s ? 2 : 0);
		if (x < vx - 40 || y < vy - 50 || x > vx + vw + 40 || y > vy + vh + 40) continue;
		const bool own = T.has(i), ready = T.ready(save.cls, i), buy = ready && save.souls >= d.cost && may, chosen = node == i;
		const u32 col = branchDef(d.branch).color;
		if (x - r >= vx && y - r >= vy && x + r < vx + vw && y + r < vy + vh) hit(FirstSkill + i, x - r, y - r, r * 2, r * 2, d.name);
		const int ring = r + (whole ? 3 : 5);
		if (chosen || nodeOver == i) shape(d.kind, x, y, ring, chosen ? Bright : Dim); else if (buy) shape(d.kind, x, y, ring, blend(Deep, Gold, pulse));
		shape(d.kind, x, y, r + (whole ? 1 : 2), Line); shape(d.kind, x, y, r, own ? col : buy ? Gold : hexColor(ready ? "#8a6a48" : "#3a2c40"));
		if (whole) { shape(d.kind, x, y, r - 2, own ? col : hexColor("#130d17")); continue; }
		shape(d.kind, x, y, r - 2, Line); shape(d.kind, x, y, r - 3, own ? blend(col, hexColor("#120c15"), .72) : hexColor(ready ? "#241923" : "#130d17"));
		pic(d.id, x - 12, y - 12, 1, own || buy ? 0 : ready ? 1 : 2);
		if (ready) { const std::string c = std::to_string(d.cost); const int w = U.textWidth(c) + 15; U.rect(x - w / 2 - 2, y + r - 3, w + 5, 15, Line); pic("soul", x - w / 2 - 1, y + r - 3); U.text(x - w / 2 + 14, y + r, c, save.souls >= d.cost ? Teal : Red); }
		if (!own && !ready) pic("lock", x + r - 9, y - r - 2);
		if (own && d.stat == Stat::Ability) for (int q = 0; q < SlotCount; q++) if (T.slots[static_cast<size_t>(q)] == d.amount) middle(x + r - 1, y + r - 8, padUsed ? CastPad[q] : CastKeys[q], Gold);
	}
	const int a = whole ? 12 : 30;
	shape(2, cx, cy, a, Line); shape(2, cx, cy, a - 2, Edge); shape(2, cx, cy, a - 4, Line); shape(2, cx, cy, a - 5, hexColor("#123038"));
	if (whole) pic("soul", cx - 7, cy - 7); else pic("soul", cx - 14, cy - 14, 2);
	const double at_[4][2] = {{-1.72, -.42}, {.42, -1.8}, {1.72, -.42}, {.42, 1.62}}, far_[4][2] = {{-6.4, -3.9}, {3.7, -6.6}, {6.4, 3.9}, {-3.7, 6.6}};
	for (int i = 0; i < 4; i++) { const double* q = whole ? far_[i] : at_[i]; middle(cx + rnd(q[0] * StepX * z), cy + rnd(q[1] * StepY * z) - 5, branchDef(i).name, branchDef(i).color); }
	U.clip();
	for (const std::array<int, 4>& e : {std::array<int, 4>{vx, vy, vw, 1}, {vx, vy + vh - 1, vw, 1}, {vx, vy, 1, vh}, {vx + vw - 1, vy, 1, vh}}) U.rect(e[0], e[1], e[2], e[3], Rust);

	// Forklaringen til høyre gjelder det musen er over, ellers det som er valgt
	const int i = nodeOver >= 0 ? nodeOver : node;
	const TalentDef& d = D[static_cast<size_t>(i)];
	const BranchDef& B = branchDef(d.branch);
	const bool own = T.has(i), ready = T.ready(save.cls, i), rich = save.souls >= d.cost;
	static const char* const Kind[] = {"passive", "passive", "ability", "keystone"};
	pic("soul", lx, pane.Y - 4); U.text(lx + 18, pane.Y - 2, big(save.souls) + " souls", Teal, 1, true);
	int y = pane.Y + (s ? 20 : 26);
	pic(d.id, lx, y, s ? 1 : 2, own || (ready && rich) ? 0 : 1);
	if (s) { int q = y + 1; for (const std::string& l : U.wrap(d.name, lw - 32)) { U.text(lx + 32, q, l, Gold, 1, true); q += LineH; } y += 34; }
	else { y += 56; for (const std::string& l : U.wrap(d.name, lw / 2)) { U.text(lx, y, l, Bright, 2, true); y += 24; } y += 2; }
	U.text(lx, y, std::string(B.name) + ", " + Kind[d.kind], B.color, 1, true); y += s ? 18 : 24;
	const std::string text = d.stat == Stat::Ability && std::string(d.text).rfind("Ability. ", 0) == 0 ? d.text + 9 : d.text;
	y = para(lx, y, lw, text, Text, s ? 15 : 17) + (s ? 6 : 10);
	std::string label = "Learn"; bool can = false;
	if (own)
	{
		label = "Learned"; U.text(lx, y, "Learned", Teal, 1, true); y += 17;
		if (d.stat == Stat::Ability) for (int q = 0; q < SlotCount; q++) if (T.slots[static_cast<size_t>(q)] == d.amount)
		{
			const char* const* Keys = padUsed ? CastPad : CastKeys;
			U.text(lx, y, std::string("On ") + Keys[q], Gold, 1, true);
			label = std::string("Move to ") + Keys[(q + 1) % SlotCount]; can = may;
		}
	}
	else
	{
		pic("soul", lx, y - 2); U.text(lx + 18, y, big(d.cost) + " souls", rich ? Teal : Red, 1, true); y += s ? 18 : 22;
		std::string why;
		if (!ready)
		{
			// Bare det første av to krav nevnes ved navn når begge fører hit
			const int a_ = d.need[0], b_ = d.need[1];
			why = "Learn " + std::string(D[static_cast<size_t>(std::max(a_, 0))].name) + (b_ >= 0 && a_ >= 0 ? std::string(" or ") + D[static_cast<size_t>(b_)].name : "") + " first.";
		}
		else if (!rich) why = "You need " + big(d.cost - save.souls) + " more souls.";
		else if (!may) why = "You can learn this in The Hearth.";
		if (!why.empty()) para(lx, y, lw, why, Dim, s ? 15 : 17);
		can = ready && rich && may;
		if (!can) label = "Locked";
	}
	const int foot = pane.Y + pane.H - 20;
	bigButton(LearnIt, lx, foot - 34, lw, label, can && nodeOver < 0);
	const bool spent = may && T.spent() > 0; const int half = (lw - 6) / 2;
	bigButton(Zoom, lx, foot, spent ? half : lw, whole ? "Zoom in" : spent ? "Overview" : "Show whole tree", true);
	if (spent) bigButton(Forget, lx + half + 6, foot, lw - half - 6, "Forget all", true);
}

// ---------------------------------------------------------------- journalen
void Game::journal()
{
	side({"Bestiary"});
	const bool s = pane.small;
	const int X = pane.X + (s ? 108 : 138), info = s ? 150 : 160, gp = 4, cw = (pane.X + pane.W - X - info - 16 - gp * 5) / 6, ch = (pane.H - gp) / 2;
	const std::map<std::string, int>& kills = save.stats.kills;
	auto slain = [&](int i) { const auto it = kills.find(foeDef(Pages[i].foe).id); return it == kills.end() ? 0 : it->second; };
	int met = 0;
	foePick = clampi(foePick, 0, PageCount - 1);
	for (int i = 0; i < PageCount; i++)
	{
		const int x = X + i % 6 * (cw + gp), y = pane.Y + i / 6 * (ch + gp), n = slain(i);
		const bool on = foePick == i, hot = hit(FirstFoe + i, x, y, cw, ch, foeDef(Pages[i].foe).name);
		met += n > 0;
		box(x, y, cw, ch, on ? Gold : hot ? Edge : Rule_, hexColor(on ? "#241923" : "#120c15"));
		const Sheet& S = assets.sheets.at(foeDef(Pages[i].foe).id);
		const int fi = R.frame(S, n && hot ? "walk" : "idle", .785, n ? fl(uiT * (hot ? 9 : 3.2) + i) : 0); const Frame& f = S.f[static_cast<size_t>(fi)];
		U.clip(x + 2, y + 2, cw - 4, ch - 4);
		const int feet = y + ch - 28;
		const int k_ = !s && f.h * 2 < ch - 40 && f.w * 2 < cw + 10 ? 2 : 1, wide = f.w * k_ > cw - 4 ? (f.ox * 2 + f.w) * k_ / 2 : 0; // de brede midtstilles, så ingen mister bare den ene siden
		figure(S, fi, x + cw / 2 - wide, feet, k_, n == 0);
		U.clip();
		if (n) middle(x + cw / 2, y + ch - 18, big(n), on ? Bright : Dim);
	}
	const int rx = pane.X + pane.W - info, i = foePick, n = slain(i);
	U.rect(rx - 9, pane.Y, 1, pane.H, Rule_);
	const FoeDef& d = foeDef(Pages[i].foe); const Sheet& S = assets.sheets.at(d.id);
	const int fi = R.frame(S, n ? "walk" : "idle", .785, n ? fl(uiT * 9) % 8 : 0), feet = pane.Y + (s ? 124 : 186); const Frame& f = S.f[static_cast<size_t>(R.frame(S, "idle", .785, 0))];
	int k = s ? 2 : 3; while (k > 1 && (f.h * k > feet - pane.Y + 10 || f.w * k > info + 8)) k--;
	U.clip(rx - 6, pane.Y - 6, info + 12, pane.H); figure(S, fi, rx + info / 2, feet, k, n == 0); U.clip();
	int y = feet + (s ? 18 : 28);
	for (const std::string& l : U.wrap(n ? d.name : "Not met yet", s ? info : info / 2)) { U.text(rx, y, l, s ? Gold : Bright, s ? 1 : 2, true); y += s ? 16 : 24; }
	if (n) { U.text(rx, y, "Slain " + big(n), s ? Dim : Gold, 1, true); para(rx, y + (s ? 22 : 24), info, Pages[i].text, Text, s ? 15 : 17); }
	U.text(rx, pane.Y + pane.H - 12, std::to_string(met) + " of " + std::to_string(PageCount) + " met", Dim, 1, true);
}

// ---------------------------------------------------------------- kartet
const Game::Chart& Game::chart(size_t which, int s)
{
	Chart& c = charts[which];
	const Cell* here = cellAt(p.x, p.z);
	const int room = here ? here->room : -1;
	u32 key = static_cast<u32>(floorNo * 1000003 + (room + 1) * 7919 + s);
	for (const char q : seen) key = key * 31 + static_cast<u32>(q);
	if (c.key == key && !c.px.empty()) return c;
	int a0 = 999, a1 = -999, b0 = 999, b1 = -999;
	for (size_t n = 0; n < F.cells.size(); n++) if (const Cell& q = F.cells[n]; q.used && seen[n]) { a0 = std::min(a0, q.i - q.j); a1 = std::max(a1, q.i - q.j); b0 = std::min(b0, q.i + q.j); b1 = std::max(b1, q.i + q.j); }
	if (a1 < a0) a0 = a1 = b0 = b1 = 0;
	c.key = key; c.s = s; c.a = a0; c.b = b0; c.w = (a1 - a0 + 4) * 2 * s; c.h = (b1 - b0 + 4) * s + 2 * s + 4;
	std::vector<u8> m(static_cast<size_t>(c.w * c.h), 0); // 1 kant under, 2 rom, 3 gang, 4 rommet helten er i
	const int deep = std::max(3, s * 2);
	auto dia = [&](const Cell& q, u8 v, int dy)
	{
		const int x = (q.i - q.j - a0 + 2) * 2 * s, y = (q.i + q.j - b0 + 2) * s + dy;
		for (int e = -s; e <= s; e++) { const int w = (s - std::abs(e)) * 2 + 1; for (int g = -w; g < w; g++) if (y + e >= 0 && y + e < c.h && x + g >= 0 && x + g < c.w) m[static_cast<size_t>((y + e) * c.w + x + g)] = v; }
	};
	for (int pass = 0; pass < 2; pass++)
		for (size_t n = 0; n < F.cells.size(); n++)
			if (const Cell& q = F.cells[n]; q.used && seen[n]) { if (!pass) for (int d = 1; d <= deep; d++) dia(q, 1, d); else dia(q, q.room < 0 ? 3 : q.room == room ? 4 : 2, 0); }
	const u32 Ink_[] = {0, hexColor("#2a1e33"), hexColor("#75618a"), hexColor("#5a4866"), hexColor("#a98cb0")}, Rim = hexColor("#e8cf9a");
	auto at_ = [&](int x, int y) { return x < 0 || y < 0 || x >= c.w || y >= c.h ? 0 : m[static_cast<size_t>(y * c.w + x)]; };
	c.px.assign(m.size(), 0u);
	for (int y = 0; y < c.h; y++)
		for (int x = 0; x < c.w; x++)
		{
			const int v = at_(x, y), l = at_(x - 1, y), r = at_(x + 1, y), u = at_(x, y - 1), d = at_(x, y + 1);
			c.px[static_cast<size_t>(y * c.w + x)] = v > 1 ? (std::min({l, r, u, d}) < 2 ? Rim : Ink_[v]) : v ? Ink_[1] : l || r || u || d ? Line : 0u;
		}
	return c;
}

void Game::pin(int x, int y, int r, u32 c)
{
	for (int pass = 0; pass < 2; pass++) for (int b = -r; b <= r; b++) { const int w = r - std::abs(b), g = pass ? 0 : 2; U.rect(x - w - g, y + b - g, w * 2 + 1 + g * 2, 1 + g * 2, pass ? c : Line); }
}

/** Kartet i en ramme. follow holder helten i midten, ellers vises alt helten har sett. */
void Game::plan(int x, int y, int w, int h, int s, bool follow)
{
	const Chart& c = chart(follow ? 0 : 1, s);
	auto X = [&](double i, double j) { return rnd((i - j - c.a + 2) * 2 * s); };
	auto Y = [&](double i, double j) { return rnd((i + j - c.b + 2) * s); };
	const int ox = follow ? x + w / 2 - X(p.x, p.z) : x + (w - c.w) / 2, oy = follow ? y + h / 2 - Y(p.x, p.z) : y + (h - c.h) / 2;
	U.clip(x, y, w, h);
	U.image(ox, oy, c.px, c.w, c.h);
	auto mark = [&](double i, double j, u32 col, int r, bool edge)
	{
		int a = ox + X(i, j), b = oy + Y(i, j);
		if (edge) { a = clampi(a, x + r + 2, x + w - r - 3); b = clampi(b, y + r + 2, y + h - r - 3); }
		pin(a, b, r, col);
	};
	auto known = [&](double a, double b) { const int n = at(rnd(a), rnd(b)); return n >= 0 && seen[static_cast<size_t>(n)]; };
	const int k = s > 2 ? 1 : 0;
	for (const Actor& f : foes) if (f.alive() && f.type != Foe::Dukke && known(f.x, f.z)) mark(f.x, f.z, Red, 2 + k, false);
	if (F.spec.hub) for (size_t i = 0; i < F.doors.size(); i++) { const Cell& q = F.cells[static_cast<size_t>(F.doors[i].front)]; mark(q.i, q.j, unlocked(static_cast<int>(i)) ? Teal : Dim, 3 + k, false); }
	if (!F.theme().boss && !F.spec.hub && known(F.gate_().i, F.gate_().j)) mark(F.gate_().i, F.gate_().j, open ? Teal : Dim, 3 + k, false);
	for (const Candle& l : candles) if (!l.on && known(l.x, l.z)) mark(l.x, l.z, Gold, 3, false);
	double gx, gz;
	if (!F.spec.hub && target(gx, gz)) mark(gx, gz, open ? Teal : Gold, 3 + k * 2, true);
	mark(p.x, p.z, 0xffffffffu, 3 + k, false);
	U.clip();
}

void Game::mapTab()
{
	const bool s = pane.small;
	const int lw = s ? 142 : 184, w = pane.W - lw - (s ? 12 : 16), x = pane.X - 6, y0 = pane.Y - 6, h = pane.H + 12, rx = x + w + 18;
	box(x, y0, w, h, Rust, Deep);
	for (int i = 8; i < w - 4; i += 24) for (int j = 10; j < h - 4; j += 24) U.rect(x + i, y0 + j, 1, 1, hexColor("#2a1e33"));
	int k = s ? 3 : 4;
	while (k > 1 && (chart(1, k).w > w - 12 || charts[1].h > h - 12)) k--;
	plan(x + 2, y0 + 2, w - 4, h - 4, k, false);
	const bool hub_ = F.spec.hub;
	int y = pane.Y;
	for (const std::string& l : U.wrap(hub_ ? "The Hearth" : F.name(), s ? lw : lw / 2)) { U.text(rx, y, l, s ? Gold : Bright, s ? 1 : 2, true); y += s ? 16 : 24; }
	U.text(rx, y, hub_ ? "Safe" : run.lab ? "Practice" : "Floor " + std::to_string(run.i + 1) + (run.endless ? std::string() : " of " + std::to_string(run.plan.size())), Dim, 1, true); y += s ? 20 : 26;
	if (!hub_)
	{
		for (const std::string& l : U.wrap(goalLine(), lw)) { U.text(rx, y, l, open ? Teal : Gold, 1, true); y += 16; }
		y += 8;
		if (!F.spec.rules.empty()) y = para(rx, y, lw, ruleDef(F.spec.rules[0]).text, Dim, s ? 15 : 17) + 6;
	}
	U.rect(rx, y, lw, 1, Rule_); y += s ? 9 : 16;
	const std::pair<const char*, u32> Floors_[] = {{"You", 0xffffffffu}, {"Goal", Gold}, {"Enemy", Red}, {open ? "Way up" : "Way up, locked", open ? Teal : Dim}}, Home[] = {{"You", 0xffffffffu}, {"Open door", Teal}, {"Locked door", Dim}};
	for (int i = 0; i < (hub_ ? 3 : 4); i++) { const auto& q = hub_ ? Home[i] : Floors_[i]; pin(rx + 6, y + 5, s ? 3 : 4, q.second); U.text(rx + 22, y, q.first, Text, 1, true); y += s ? 17 : 22; }
	if (hub_ || run.lab) return;
	// Tårnet, nederste etasje først
	const int low = run.endless ? run.i / 5 * 5 : 0, n = run.endless ? 5 : static_cast<int>(run.plan.size()), bh = s ? 15 : 24, cx = rx + lw / 2, by = pane.Y + pane.H - bh;
	const int step = std::min(bh + 3, std::max(6, (by - y) / std::max(1, n)));
	for (int i = n - 1; i >= 0; i--)
	{
		const bool now = low + i == run.i, done = low + i < run.i; const int bw = std::max(20, (s ? 54 : 66) - i * 7), yy = by - i * step;
		box(cx - bw / 2, yy, bw, bh, now ? Gold : hexColor(done ? "#8a7396" : "#3a2f45"), hexColor(now ? "#7c4c26" : done ? "#5a4866" : "#1d1522"));
		if (now) middle(cx, yy + (bh - 10) / 2, std::to_string(low + i + 1), Bright); else U.rect(cx - 2, yy + bh / 3, 5, bh * 2 / 5, done ? hexColor("#ffb14d") : Line);
	}
}

// ---------------------------------------------------------------- rekordene
void Game::records()
{
	const int c = side({"Overview", "Heroes", "Last climbs"});
	const bool s = pane.small;
	const Stats& S = save.stats;
	const int x = pane.X + (s ? 108 : 148), w = pane.X + pane.W - x, Y = pane.Y;
	auto n = [&](const std::string& k) { const auto it = S.count.find(k); return it == S.count.end() ? 0 : it->second; };
	std::vector<Climb> climbs; for (const std::string& l : S.log) climbs.push_back(readClimb(l));
	if (c == 0)
	{
		const std::tuple<const char*, std::string, const char*> head[] = {{"q_skull", big(total(S.kills)), "Enemies slain"}, {"q_door", big(S.runs), "Climbs"}, {"q_crown", big(S.wins), "Victories"}, {"q_clock", hours(S.time), "In the tower"}};
		for (int i = 0; i < 4; i++) { const int a = x + i * w / 4; pic(std::get<0>(head[i]), a, Y + (s ? 0 : 5)); U.text(a + 22, Y + (s ? 2 : 2), std::get<1>(head[i]), Gold, s ? 1 : 2, true); U.text(a + 22, Y + (s ? 17 : 28), std::get<2>(head[i]), Dim, 1, true); }
		U.rect(x, Y + (s ? 36 : 56), w, 1, Rule_);
		const std::pair<const char*, int> list[2][6] = {
			{{"Damage dealt", n("damage")}, {"Sword swings", n("swings")}, {"Arrows shot", n("arrows")}, {"Bolts cast", n("bolts")}, {"Abilities used", n("abilities")}, {"Hits taken", n("hits taken")}},
			{{"Souls gathered", n("souls")}, {"Candles lit", n("candles")}, {"Things broken", n("broken")}, {"Dashes", n("dashes")}, {"Steps taken", n("steps")}, {"Best killing spree", n("best spree")}}};
		const int y0 = Y + (s ? 46 : 70), row0 = y0 + (s ? 22 : 36), step = s ? 21 : 27;
		for (int k = 0; k < 2; k++)
		{
			const int a = x + k * (w / 2 + 4), cw = w / 2 - 14;
			U.text(a, y0, k ? "Journey" : "Combat", Bright, s ? 1 : 2, true);
			for (int i = 0; i < 6; i++) { const int y = row0 + i * step; if (i % 2 == 0) U.rect(a - 5, y - (step - 10) / 2, cw + 10, step, Row); U.text(a, y, list[k][i].first, Text, 1, true); right(a + cw, y, big(list[k][i].second), Bright); }
		}
		const Climb *high = nullptr, *fast = nullptr;
		for (const Climb& q : climbs) { if (q.door >= 0 && q.door < static_cast<int>(doorDefs().size()) && doorDefs()[static_cast<size_t>(q.door)].endless) continue; if (!high || q.floor > high->floor || (q.floor == high->floor && q.kills > high->kills)) high = &q; if (q.won && q.time > 0 && (!fast || q.time < fast->time)) fast = &q; }
		const std::string worst = top(S.deaths);
		std::vector<std::pair<const char*, std::string>> foot = {{"Best climb", high ? "Floor " + std::to_string(high->floor) + ", " + big(high->kills) + " slain" : "-"}, {"Fastest victory", fast ? mmss(fast->time) + (fast->hero < 0 ? std::string() : std::string(" as ") + classDef(static_cast<Cls>(fast->hero)).name) : "-"}, {"Slain most often by", worst.empty() ? "-" : worst}};
		const int feet_ = 3 + (n("top.door.stair") > 0);
		if (feet_ > 3) foot.push_back({"The Endless Stair", "Floor " + std::to_string(n("top.door.stair"))});
		int y = row0 + 6 * step + (s ? 0 : 10); U.rect(x, y - (s ? 4 : 0), w, 1, Rule_); y += s ? 5 : 16;
		for (int i = 0; i < feet_; i++)
		{
			const auto& q = foot[static_cast<size_t>(i)]; const u32 col = i == 2 && !worst.empty() ? Red : i == 3 ? Gold : Text;
			if (s) { U.text(x, y + i * 17, q.first, Dim, 1, true); right(x + w, y + i * 17, q.second, col); }
			else { U.text(x + i * w / feet_, y, q.first, Dim, 1, true); U.text(x + i * w / feet_, y + 18, q.second, col, 1, true); }
		}
	}
	else if (c == 1)
		for (int i = 0; i < 3; i++)
		{
			const ClassDef& C = classDef(static_cast<Cls>(i));
			const int cw = w / 3, a = x + i * cw, m = a + cw / 2 - 5, feet = Y + pane.H - (s ? 116 : 150), step = s ? 22 : 25;
			const Sheet& P = assets.sheets.at("portrett");
			U.clip(a, Y - 8, cw - 8, pane.H + 16); figure(P, i * 6 + fl(uiT * 5) % 6, m, feet, 1, false); U.clip();
			middle(m, feet + (s ? 12 : 16), C.name, s ? Gold : Bright, s ? 1 : 2);
			int won_ = 0; for (const Climb& q : climbs) won_ += q.won && q.hero == i;
			const auto it = S.byClass.find(C.id); const std::string id = C.id;
			const std::pair<const char*, std::string> rows[] = {{"Climbs", big(it == S.byClass.end() ? 0 : it->second)}, {"Victories", big(std::max(won_, n("wins.hero." + id)))}, {"In the tower", hours(n("time.hero." + id))}};
			for (int k = 0; k < 3; k++) { const int y = feet + (s ? 40 : 58) + k * step; if (k % 2 == 0) U.rect(a + 4, y - (step - 10) / 2, cw - 18, step, Row); U.text(a + 10, y, rows[k].first, Dim, 1, true); right(a + cw - 20, y, rows[k].second, Bright); }
			if (i) U.rect(a - 3, Y, 1, pane.H, Rule_);
		}
	else
	{
		static const char* const Head[] = {"Hero", "Door", "Floor", "Time", "Slain", "Ended by"};
		const double at_[2][6] = {{0, .16, .42, .52, .63, .74}, {0, .13, .43, .53, .63, .72}};
		auto cx = [&](int i) { return x + (s ? 2 : 6) + rnd(at_[s][i] * w); };
		for (int i = 0; i < 6; i++) U.text(cx(i), Y, Head[i], Dim, 1, true);
		const int step = s ? 26 : 32, most = (pane.H - 20) / step;
		if (climbs.empty()) U.text(x + 6, Y + 30, "Your climbs will be written here.", Dim, 1, true);
		for (int i = 0; i < std::min(most, static_cast<int>(climbs.size())); i++)
		{
			const Climb& q = climbs[static_cast<size_t>(i)]; const int y = Y + 20 + i * step, ty = y + step / 2 - 5;
			if (i % 2 == 0) U.rect(x, y, w, step, Row);
			const bool door = q.door >= 0 && q.door < static_cast<int>(doorDefs().size());
			const std::string cells[] = {q.hero < 0 ? "-" : classDef(static_cast<Cls>(q.hero)).name, door ? doorDefs()[static_cast<size_t>(q.door)].name : "-", std::to_string(q.floor), mmss(q.time), std::to_string(q.kills), q.won ? "Victory" : q.end};
			for (int k = 0; k < 6; k++) U.text(cx(k), ty, cells[k], k == 5 ? (q.won ? Teal : Red) : k ? Text : Bright, 1, true);
		}
	}
}

// ---------------------------------------------------------------- innstillingene
void Game::settings()
{
	const int c = side({"Sound", "Screen", "Controls", "Game"});
	const bool s = pane.small;
	const int x = pane.X + (s ? 108 : 148), w = pane.X + pane.W - x, step = s ? 36 : 42;
	int y = pane.Y;
	if (!s) { static const char* const Name[] = {"Sound", "Screen", "Controls", "Game"}; U.text(x, y - 2, Name[c], Bright, 2, true, true); y += 38; }
	const int first = y, sx = x + w - (s ? 210 : 296), sw = s ? 170 : 240;
	auto row = [&](const char* name) { if (y > first) U.rect(x, y - 1, w, 1, Rule_); U.text(x, y + step / 2 - 6, name, Text, 1, true); };
	auto slider = [&](int id, const char* name, double v)
	{
		row(name);
		const bool hot = hit(id, sx, y + 6, sw, step - 12, name, v);
		const int cy = y + step / 2 - 1, k = sx + rnd(sw * v);
		U.rect(sx - 1, cy - 3, sw + 2, 6, Line); U.rect(sx, cy - 2, sw, 4, Track); U.rect(sx, cy - 2, k - sx, 4, hot ? Gold : Edge);
		box(k - 4, cy - 8, 9, 16, hot ? Bright : Gold, hot ? Gold : Bright);
		right(x + w, cy - 5, std::to_string(rnd(v * 100)), hot ? Bright : Dim);
		y += step;
	};
	auto toggle = [&](int id, const char* name, bool on)
	{
		row(name);
		const bool hot = hit(id, sx, y + 4, 90, step - 8, name);
		const int ty = y + step / 2 - 10;
		box(sx, ty, 38, 20, hot ? Gold : on ? Edge : Rule_, on ? Hot : hexColor("#120c15"));
		U.rect(sx + (on ? 21 : 4), ty + 4, 13, 12, on ? Gold : Faint);
		U.text(sx + 50, ty + 5, on ? "On" : "Off", hot || on ? Bright : Dim, 1, true);
		y += step;
	};
	if (c == 0) { slider(VolAll, "Master volume", save.volume); slider(VolMusic, "Music", save.music); slider(VolFx, "Effects", save.effects); slider(VolAmb, "Ambience", save.ambience); }
	else if (c == 1)
	{
		toggle(FullScreen, "Full screen", full);
		if (roomForLarge) toggle(LargeText, "Large text", save.large);
		slider(ShakeBy, "Screen shake", save.shake);
		toggle(Flashes, "Flashing effects", save.flash);
	}
	else if (c == 3) { toggle(FadeBar, "Fade the small bar in combat", save.fadeBar); toggle(Numbers, "Damage numbers", save.numbers); toggle(SpreeCount, "Killing spree counter", save.spree); }
	else
	{
		const int kx = x + (s ? 110 : 190), px_ = x + (s ? 320 : 430), rh = s ? 24 : 27;
		U.text(kx, y, "Keyboard and mouse", Dim, 1, true); U.text(px_, y, "Controller", Dim, 1, true); y += s ? 16 : 20;
		const std::tuple<const char*, std::vector<const char*>, const char*> rows[] = {{"Move", {"W", "A", "S", "D"}, "Left stick"}, {"Attack", {"Left mouse", "Space"}, "X"}, {"Dash", {"Right mouse", "Shift"}, "A or RB"}, {"Abilities", {"Q", "R", "F"}, "LB, LT, RT"}, {"Use", {"E"}, "Y"}, {"Character", {"C"}, "Back"}, {"Talents", {"T"}, ""}, {"Journal", {"J"}, ""}, {"Map", {"M", "Tab"}, ""}, {"Records", {"L"}, ""}, {"Change tab", {"Q", "E"}, "LB, RB"}, {"Pause", {"Esc"}, "Start"}};
		int i = 0;
		for (const auto& q : rows)
		{
			if (i++ % 2 == 0) U.rect(x - 6, y, w + 6, rh, Row);
			U.text(x, y + rh / 2 - 5, std::get<0>(q), Text, 1, true); U.text(px_, y + rh / 2 - 5, std::get<2>(q), Text, 1, true);
			int k = kx; for (const char* e : std::get<1>(q)) k += keycap(k, y + rh / 2 - 7, e) + 5;
			y += rh;
		}
		return;
	}
	bigButton(Reset, x, pane.Y + pane.H - 26, 150, "Reset to default", true);
}

// ---------------------------------------------------------------- de små knappene under spill
/** Plassen til knapp i: x, y og side. Rekordene ligger bare i vinduet. */
std::array<int, 3> Game::barAt(int i) const
{
	const bool s = tight(); const int side_ = s ? 32 : 38, M = s ? 12 : 16, n = i > 4 ? i - 1 : i;
	return {shownW() - M - (TabCount - 1 - n) * (side_ + 3) + 3, shownH() - M - side_, side_};
}

/** Knappen musen er over. I kamp er de ute av bruk, så et slag mot hjørnet aldri åpner et vindu. */
int Game::barOver() const
{
	if (!hasMouse || !mouseUsed || danger || mode != Mode::Play || leaving >= 0 || over > 0) return -1;
	for (int i = 0; i < TabCount; i++) if (const std::array<int, 3> b = barAt(i); i != 4 && mouseAtX() >= b[0] && mouseAtX() < b[0] + b[2] && mouseAtY() >= b[1] && mouseAtY() < b[1] + b[2]) return i;
	return -1;
}

void Game::microbar()
{
	if (danger && save.fadeBar) return;
	const Talents& T = save.tree(p.cls);
	bool news = false;
	if (F.spec.hub) for (int i = 0; i < TalentCount; i++) news |= T.ready(p.cls, i) && save.souls >= talentDefs(p.cls)[static_cast<size_t>(i)].cost;
	const int over_ = barOver();
	for (int i = 0; i < TabCount; i++)
	{
		if (i == 4) continue;
		const Tab& t_ = tabs()[static_cast<size_t>(i)]; const std::array<int, 3> b = barAt(i); const bool hot = over_ == i;
		box(b[0], b[1], b[2], b[2], hot ? Gold : Rust, hexColor("#1a121c"));
		pic(t_.icon, b[0] + (b[2] - 20) / 2 - 2, b[1] + (b[2] - 20) / 2 - 3, 1, danger ? 1 : 0);
		if (!padUsed) right(b[0] + b[2] - 3, b[1] + b[2] - 12, t_.key, hot ? Gold : Text);
		if (i == 1 && news) { U.rect(b[0] + b[2] - 7, b[1] - 3, 9, 9, Line); U.rect(b[0] + b[2] - 6, b[1] - 2, 7, 7, Teal); }
		if (hot) { const int w = U.textWidth(t_.name); U.text(std::min(b[0] + (b[2] - w) / 2, shownW() - w - 6), b[1] - 18, t_.name, Bright, 1, true); }
	}
}
}
