// GRENSESNITTET: menyer, HUD, kart, musepeker, lagring og statistikk. Alt tegnes som piksler over spillbildet.
#include "TowerCore.h"
#include <cstdio>
#include <sstream>

namespace tower
{
namespace
{
const u32 Text = hexColor("#f3e6c8"), Dim = hexColor("#a4937f"), Gold = hexColor("#ffd36a"), Bright = hexColor("#fff3d2"), Line = hexColor("#0b0610");
const u32 Teal = hexColor("#6af0d0"), Foe_ = hexColor("#f0503a");
const u32 Back0 = hexColor("#17101a"), Back1 = hexColor("#221822"), Back2 = hexColor("#30222c"), Rule_ = hexColor("#5a4550");
enum Id { Start = 1, OpenRecords, OpenSettings, Quit, Prev, Next, VolAll, VolMusic, VolFx, VolAmb, Shakes, Full, Back, Resume, ToMenu, Again, Forget, Learn, Page0 = 40, Tab0 = 60 };
constexpr int LineH = 14, RowH = 30, TabH = 30, SideW = 118;
const char* const KeyName[] = {"Q", "R", "F"};
/** Fanene i vinduet, i samme rekkefølge som Mode. */
struct TabDef { Mode mode; const char* name; const char* key; const char* icon; };
const TabDef Tabs[] = {
	{Mode::Talents, "Talents", "T", ".....b.......bab...b...b...b.bab..a..bab.b...a...b...a..a..a....aaaaa.......a.........a........aaa......aaaaa....."},
	{Mode::Records, "Records", "J", ".aaaaaaaaa.abbbbbbbbbaabaaaaaabaabbbbbbbbbaabaaaabbbbaabbbbbbbbbaabaaaaaabaabbbbbbbbbaabaaabbbbbaabbbbbbbbba.aaaaaaaaa."},
	{Mode::Map, "Map", "M", "...........aaa...aaa..abbaaabbaa.abbabbabba.abbabbabba.abbabbabba.abbabbabba.abbabbabba.aabbaaabbaa..aaa...aaa..........."},
	{Mode::Settings, "Settings", "O", "....aaa......a.aba.a...aabbbbbaa..abbaaabba.aabba.abbaaabba...abbaaabba.abbaa.abbaaabba..aabbbbbaa...a.aba.a......aaa...."}};


std::string mmss(double t)
{
	char b[32];
	std::snprintf(b, sizeof(b), "%d:%02d", static_cast<int>(t) / 60, static_cast<int>(t) % 60);
	return b;
}
int total(const std::map<std::string, int>& m) { int n = 0; for (const auto& q : m) n += q.second; return n; }
std::string top(const std::map<std::string, int>& m)
{
	std::string k; int n = 0;
	for (const auto& q : m) if (q.second > n) { n = q.second; k = q.first; }
	return k;
}
}

// ---------------------------------------------------------------- lagring: én linje per verdi
std::string Save::write() const
{
	std::ostringstream o;
	o << "class=" << static_cast<int>(cls) << "\ntree=2\nshakes=" << rnd(shakes * 100) << "\nfull=" << full << "\nslots=" << slots[0] + 1 << " " << slots[1] + 1 << " " << slots[2] + 1 << "\nmusic=" << rnd(music * 100) << "\nvolume=" << rnd(volume * 100) << "\neffects=" << rnd(effects * 100) << "\nambience=" << rnd(ambience * 100) << "\nsouls=" << souls << "\n";
	for (const std::string& d : skills) o << "skill=1 " << d << "\n";
	for (const std::string& d : cleared) o << "cleared=1 " << d << "\n";
	if (hasGhost) o << "ghostdoor=" << ghostDoor << "\n";
	if (hasGhost) o << "ghost=" << ghostDepth << " " << static_cast<int>(ghostCls) << "\n";
	o << "runs=" << stats.runs << "\nwins=" << stats.wins << "\nbest=" << stats.best << "\ntime=" << static_cast<long long>(stats.time) << "\n";
	for (const auto& q : stats.kills) o << "kill=" << q.second << " " << q.first << "\n";
	for (const auto& q : stats.deaths) o << "slain=" << q.second << " " << q.first << "\n";
	for (const auto& q : stats.byClass) o << "played=" << q.second << " " << q.first << "\n";
	for (const auto& q : stats.count) o << "count=" << q.second << " " << q.first << "\n";
	for (const std::string& l : stats.log) o << "log=" << l << "\n";
	return o.str();
}

void Save::read(const std::string& s)
{
	std::istringstream in(s);
	bool tree2 = false;
	for (std::string l; std::getline(in, l);)
	{
		if (!l.empty() && l.back() == '\r') l.pop_back();
		const size_t e = l.find('=');
		if (e == std::string::npos) continue;
		const std::string k = l.substr(0, e), v = l.substr(e + 1);
		std::istringstream q(v);
		int n = 0;
		q >> n;
		std::string rest;
		std::getline(q >> std::ws, rest);
		if (k == "class") cls = static_cast<Cls>(clampi(n, 0, 2));
		else if (k == "mute") volume = n ? 0 : volume; // fra før lyden fikk trinnløs styrke
		else if (k == "volume") volume = clampi(n, 0, 100) / 100.;
		else if (k == "effects") effects = clampi(n, 0, 100) / 100.;
		else if (k == "ambience") ambience = clampi(n, 0, 100) / 100.;
		else if (k == "music") music = clampi(n, 0, 100) / 100.;
		else if (k == "shakes") shakes = clampi(n, 0, 100) / 100.;
		else if (k == "full") full = n != 0;
		else if (k == "tree") tree2 = n >= 2;
		else if (k == "slots") { slots[0] = clampi(n, 0, AbilityCount) - 1; std::istringstream r(rest); for (int i = 1; i < SlotCount && r >> n; i++) slots[static_cast<size_t>(i)] = clampi(n, 0, AbilityCount) - 1; }
		else if (k == "souls") souls = std::max(0, n);
		else if (k == "skill") { if (skillIndex(rest) >= 0 && std::find(skills.begin(), skills.end(), rest) == skills.end()) skills.push_back(rest); }
		else if (k == "ghost") { hasGhost = true; ghostDepth = clampi(n, 0, 3); ghostCls = static_cast<Cls>(rest == "1" ? 1 : rest == "2" ? 2 : 0); }
		else if (k == "ghostdoor") ghostDoor = n;
		else if (k == "cleared" && !done(rest)) cleared.push_back(rest);
		else if (k == "runs") stats.runs = n;
		else if (k == "wins") stats.wins = n;
		else if (k == "best") stats.best = n;
		else if (k == "time") stats.time = n;
		else if (k == "kill") stats.kills[rest] = n;
		else if (k == "slain") stats.deaths[rest] = n;
		else if (k == "count") stats.count[rest] = n;
		else if (k == "played") stats.byClass[rest] = n;
		else if (k == "log" && stats.log.size() < 100) stats.log.push_back(v);
	}
	// Det første treet hadde en annen form. Sjelene kommer tilbake, så de kan brukes på nytt.
	if (!tree2) { for (const std::string& q : skills) souls += oldSkillCost(q); skills.clear(); }
	refresh();
	// Lagringer fra før dørene fantes: en seier teller som at tårnet er klart
	if (stats.wins > 0 && cleared.empty()) cleared = {"steps", "bell"};
}

void Game::record(bool w)
{
	Stats& s = save.stats;
	save.souls += run.souls;
	s.runs++; s.wins += w; s.time += run.time;
	s.best = std::max(s.best, run.loop * 5 + run.i + 1);
	s.byClass[classDef(run.cls).id]++;
	for (const auto& q : run.kills) s.kills[q.first] += q.second;
	if (!w) s.deaths[cause]++;
	std::ostringstream o;
	o << classDef(run.cls).id << " door " << run.door << " seed " << run.seed << " loop " << run.loop + 1 << " floor " << run.i + 1 << " " << F.theme().id << " " << mmss(run.time) << " kills " << total(run.kills) << " damage " << run.dealt << " souls " << run.souls << " " << (w ? "victory" : cause);
	s.log.insert(s.log.begin(), o.str());
	if (s.log.size() > 100) s.log.resize(100);
	saveDirty = true;
}

void Game::endScreen(bool w)
{
	won = w; mode = Mode::End; cardT = 0; focus = 0;
	saveDirty = true;
}

// ---------------------------------------------------------------- menyvalg
void Game::tabs(std::vector<Mode>& m) const
{
	for (const TabDef& d : Tabs) if (d.mode != Mode::Map || home != Mode::Menu) m.push_back(d.mode);
}

/** Åpner vinduet på en fane. Fra spillet står alt stille til det lukkes. */
void Game::open_(Mode m)
{
	if (!window()) home = mode;
	if (mode == m && window()) return;
	mode = m; focus = 0; page = 0; panning = false;
	if (m == Mode::Talents)
	{
		// Begynn der noe kan kjøpes
		panX = panY = 0; picked = -1;
		for (size_t i = 0; i < skillDefs().size() && picked < 0; i++) if (save.ready(static_cast<int>(i)) && skillDefs()[i].cost <= save.souls) picked = static_cast<int>(i);
		if (picked < 0) picked = 0;
	}
	audio.play(Sfx::Click);
}

/** Alle menyer er en liste med ord. Vinduet har faner øverst og kan ha sider til venstre. */
void Game::layout()
{
	buttons.clear();
	const int L = U.W / 14, cy = U.H / 2;
	int x = L, y = cy;
	bool middle = false;
	auto add = [&](int id, const std::string& label)
	{
		const int w = U.textWidth(label, 2);
		buttons.push_back({id, middle ? x - w / 2 : x, y, w, 20, label, 2});
		y += RowH;
	};
	if (mode == Mode::Menu)
	{
		y = cy - 10;
		add(Start, "Enter the tower"); add(OpenRecords, "Records"); add(OpenSettings, "Settings"); add(Quit, "Quit");
		const int X = U.W * 73 / 100, Y = cy + 126;
		buttons.push_back({Prev, X - 88, Y, 16, 20, "", 2, -1, true});
		buttons.push_back({Next, X + 72, Y, 16, 20, "", 2, -1, true});
	}
	else if (window())
	{
		const int W = std::min(U.W - 20, 820), H = std::min(U.H - 20, 480), X = (U.W - W) / 2, Y = (U.H - H) / 2;
		// Sider og valg i ruten til venstre
		int py = Y + TabH + 20;
		auto side = [&](int id, const std::string& label) { buttons.push_back({id, X + 14, py, SideW - 12, 22, label, 1}); py += 26; };
		if (mode == Mode::Records) { side(Page0, "Overview"); side(Page0 + 1, "Enemies"); side(Page0 + 2, "Runs"); }
		if (mode == Mode::Settings)
		{
			side(Page0, "Sound"); side(Page0 + 1, "Screen"); side(Page0 + 2, "Controls");
			int sy = Y + TabH + 62;
			auto row = [&](int id, const char* label, double v) { buttons.push_back({id, X + SideW + 34, sy, W - SideW - 70, 24, label, 1, v}); sy += 36; };
			if (page == 0) { row(VolAll, "Volume", save.volume); row(VolMusic, "Music", save.music); row(VolFx, "Effects", save.effects); row(VolAmb, "Ambience", save.ambience); }
			if (page == 1) { row(Shakes, "Screen shake", save.shakes); buttons.push_back({Full, X + SideW + 34, sy, W - SideW - 70, 24, "Full screen", 1}); }
		}
		if (mode == Mode::Talents)
		{
			const int bx = X + W - 186;
			if (F.spec.hub) buttons.push_back({Learn, bx, Y + H - 66, 172, 24, "", 1});
			if (F.spec.hub && !save.skills.empty()) buttons.push_back({Forget, bx, Y + H - 36, 172, 22, "Forget all", 1, -1, true});
		}
		std::vector<Mode> m;
		tabs(m);
		int tx = X + 12;
		for (const Mode q : m) for (const TabDef& d : Tabs) if (d.mode == q) { const int w = U.textWidth(d.name) + 40; buttons.push_back({Tab0 + static_cast<int>(q), tx, Y + 5, w, TabH - 5, d.name, 1, -1, true}); tx += w + 4; }
		buttons.push_back({Back, X + W - 32, Y + 8, 20, 20, "", 1, -1, true});
	}
	else if (mode == Mode::Pause) { y = cy - 44; add(Resume, "Resume"); add(OpenSettings, "Settings"); add(ToMenu, F.spec.hub ? "Main menu" : "Return to the Hearth"); }
	else if (mode == Mode::End) { middle = true; x = U.W / 2; y = cy + 34; if (won) add(ToMenu, "Return to the Hearth"); add(Again, won ? "Climb again" : "Try again"); if (!won) add(ToMenu, "Return to the Hearth"); }
	if (focus < 0 || focus >= static_cast<int>(buttons.size()) || buttons[static_cast<size_t>(focus)].side) focus = 0;
}

void Game::press(int id, int)
{
	if (id == Learn) { learn(picked); return; }
	if (id >= Tab0) { open_(static_cast<Mode>(id - Tab0)); return; }
	audio.play(Sfx::Click);
	if (id >= Page0) { page = id - Page0; return; }
	switch (id)
	{
	case Prev: case Next: save.cls = static_cast<Cls>((static_cast<int>(save.cls) + (id == Next ? 1 : 2)) % 3); setHero(save.cls); saveDirty = true; break;
	case Start: enterHub(); break;
	case OpenRecords: open_(Mode::Records); break;
	case OpenSettings: open_(Mode::Settings); break;
	case Forget: for (const std::string& q : save.skills) save.souls += skillDefs()[static_cast<size_t>(skillIndex(q))].cost; save.skills.clear(); save.refresh(); saveDirty = true; setHero(save.cls); break;
	case Full: save.full = !save.full; saveDirty = true; break;
	case Quit: quit = true; break;
	case Back: mode = home; focus = 0; break;
	case Resume: pause(false); break;
	case ToMenu:
		// En runde som forlates, teller ikke som runde, men det som er gjort, blir med i statistikken
		if (mode == Mode::Pause && !run.lab) { save.souls += run.souls; for (const auto& q : run.kills) save.stats.kills[q.first] += q.second; save.stats.time += run.time; saveDirty = true; }
		if (F.spec.hub) showMenu(); else enterHub();
		break;
	case Again: again(); break;
	default: break;
	}
}

void Game::slide(int id, double v)
{
	v = clampd(v, 0, 1);
	(id == VolAll ? save.volume : id == VolMusic ? save.music : id == VolFx ? save.effects : id == VolAmb ? save.ambience : save.shakes) = v;
	volumes(); saveDirty = true;
}

/** Der skinnen til en slider begynner, og hvor lang den er. */
static void rail(const Button& b, int& x, int& w) { x = b.x + 130; w = b.w - 180; }

void Game::navigate()
{
	if (window() && (in_.tabPrev || in_.tabNext))
	{
		std::vector<Mode> m;
		tabs(m);
		const int n = static_cast<int>(m.size()), i = static_cast<int>(std::find(m.begin(), m.end(), mode) - m.begin());
		open_(m[static_cast<size_t>((i + (in_.tabNext ? 1 : n - 1)) % n)]);
		return;
	}
	if (window() && in_.back) { press(Back); return; }
	if (buttons.empty() || (mode == Mode::End && endT < .5)) return; // så et siste slag ikke velger noe på dødsskjermen
	const int mx = fl(mouseX * viewW * pixelScale / textScale), my = fl(mouseY * viewH * pixelScale / textScale);
	if (!in_.attackByMouse) drag = 0;
	int rx, rw;
	for (const Button& b : buttons) if (drag && drag == b.id) { rail(b, rx, rw); const double v = (mx - rx) / static_cast<double>(rw); if (std::fabs(v - b.value) > .004) slide(b.id, v); return; }
	int over_ = -1;
	for (size_t i = 0; i < buttons.size(); i++) { const Button& b = buttons[i]; const int g = window() ? 1 : 5; if (mx >= b.x - 8 && my >= b.y - g && mx < b.x + b.w + 8 && my < b.y + b.h + g) over_ = static_cast<int>(i); }
	const int list = static_cast<int>(std::count_if(buttons.begin(), buttons.end(), [](const Button& b) { return !b.side; }));
	if (over_ >= 0 && !buttons[static_cast<size_t>(over_)].side && (in_.mouseMoved || in_.click)) focus = over_;
	if (in_.click && over_ >= 0)
	{
		const Button& b = buttons[static_cast<size_t>(over_)];
		if (b.value < 0) { press(b.id); return; }
		drag = b.id; rail(b, rx, rw);
		if (mx > rx - 8) slide(drag, (mx - rx) / static_cast<double>(rw));
		return;
	}
	if (mode == Mode::Talents) return; // resten av treet styres i talents()
	if (Button& b = buttons[static_cast<size_t>(focus)]; b.value >= 0 && (in_.left || in_.right)) { slide(b.id, std::round(b.value * 10 + (in_.right ? 1 : -1)) / 10); audio.play(Sfx::Click); return; }
	if (in_.click || !list) return;
	if (in_.accept) { press(buttons[static_cast<size_t>(focus)].id); return; }
	if (in_.back) { if (mode == Mode::Pause) press(Resume); return; }
	if (mode == Mode::Menu && (in_.left || in_.right)) { press(in_.right ? Next : Prev); return; }
	const int d = in_.down - in_.up;
	if (!d) return;
	focus = (focus + d + list) % list;
	audio.play(Sfx::Click);
	if (const int id = buttons[static_cast<size_t>(focus)].id; id >= Page0 && id < Tab0) page = id - Page0;
}

void Game::drawButton(const Button& b, bool hot)
{
	const int mx = fl(mouseX * viewW * pixelScale / textScale), my = fl(mouseY * viewH * pixelScale / textScale);
	const bool on = hasMouse && mx >= b.x - 8 && mx < b.x + b.w + 8 && my >= b.y - 1 && my < b.y + b.h + 1;
	if (b.id == Prev || b.id == Next)
	{
		for (int pass = 0; pass < 2; pass++)
			for (int i = 0; i < 6; i++)
			{
				const int h = 20 - i * 3, q = b.id == Next ? b.x + 4 + i * 2 : b.x + 10 - i * 2, g = pass ? 0 : 2;
				U.rect(q - g, b.y + (20 - h) / 2 - g, 2 + g * 2, h + g * 2, pass ? (on ? Bright : Gold) : Line);
			}
		return;
	}
	if (window())
	{
		if (b.id == Back) { for (int i = 0; i < 6; i++) { U.rect(b.x + 4 + i * 2, b.y + 4 + i * 2, 2, 2, on ? Bright : Dim); U.rect(b.x + 14 - i * 2, b.y + 4 + i * 2, 2, 2, on ? Bright : Dim); } return; }
		if (b.id >= Tab0)
		{
			const bool now = b.id == Tab0 + static_cast<int>(mode);
			U.rect(b.x, b.y, b.w, b.h, Line);
			U.rect(b.x + 1, b.y + 1, b.w - 2, b.h - (now ? 0 : 2), now ? Back2 : on ? Back1 : hexColor("#120c14"));
			if (now) U.rect(b.x + 1, b.y + 1, b.w - 2, 2, Gold);
			for (const TabDef& d : Tabs) if (Tab0 + static_cast<int>(d.mode) == b.id) U.icon(b.x + 9, b.y + 8, d.icon, 11, 1, Line, now ? Gold : Dim, now ? Bright : Text);
			U.text(b.x + 27, b.y + 8, b.label, now ? Bright : on ? Text : Dim, 1, true);
			return;
		}
		if (b.id >= Page0)
		{
			const bool now = b.id - Page0 == page;
			if (now || on) U.rect(b.x, b.y, b.w, b.h, now ? Back2 : Back1);
			if (now) U.rect(b.x, b.y, 2, b.h, Gold);
			U.text(b.x + 10, b.y + 5, b.label, now ? Bright : on ? Text : Dim, 1, true);
			return;
		}
		if (b.value >= 0)
		{
			int X, w;
			rail(b, X, w);
			const int k = X + rnd(b.value * w), y = b.y + 12;
			if (hot) U.rect(b.x - 10, b.y - 3, b.w + 20, b.h + 6, Back2);
			U.text(b.x, b.y + 5, b.label, hot ? Bright : Text, 1, true);
			U.rect(X - 2, y - 4, w + 4, 8, Line);
			U.rect(X, y - 2, w, 4, hexColor("#4a3b44"));
			U.rect(X, y - 2, k - X, 4, hot ? Gold : hexColor("#c2955f"));
			for (int i = 0; i <= 10; i++) U.rect(X + i * w / 10, y + 5, 1, i % 5 ? 2 : 4, Rule_);
			U.rect(k - 5, y - 8, 10, 16, Line);
			U.rect(k - 3, y - 6, 6, 12, hot ? Bright : Text);
			const std::string v = std::to_string(rnd(b.value * 100));
			U.text(b.x + b.w - U.textWidth(v), b.y + 5, v, hot ? Bright : Dim, 1, true);
			return;
		}
		if (b.id == Full)
		{
			if (hot) U.rect(b.x - 10, b.y - 3, b.w + 20, b.h + 6, Back2);
			U.text(b.x, b.y + 5, b.label, hot ? Bright : Text, 1, true);
			const int X = b.x + 130;
			U.rect(X - 2, b.y + 3, 40, 18, Line);
			U.rect(X, b.y + 5, 36, 14, save.full ? hexColor("#a8743c") : hexColor("#4a3b44"));
			U.rect(X + (save.full ? 20 : 2), b.y + 7, 14, 10, hot ? Bright : Text);
			U.text(X + 48, b.y + 5, save.full ? "On" : "Off", save.full ? Gold : Dim, 1, true);
			return;
		}
		// Vanlig knapp i vinduet
		U.rect(b.x, b.y, b.w, b.h, Line);
		U.rect(b.x + 1, b.y + 1, b.w - 2, b.h - 2, on ? Gold : hexColor("#7a5238"));
		U.rect(b.x + 2, b.y + 2, b.w - 4, b.h - 4, on ? hexColor("#4a3028") : Back2);
		U.text(b.x + (b.w - U.textWidth(b.label)) / 2, b.y + b.h / 2 - 7, b.label, on ? Bright : Text, 1, true);
		return;
	}
	U.text(b.x, b.y, b.label, hot ? Gold : Text, b.scale, true);
	if (hot) for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 5; i++) { const int g = pass ? 0 : 2, h = 2 + (i < 3 ? i : 4 - i) * 4; U.rect(b.x - 18 + i * 2 - g, b.y + 10 - h / 2 - g, 2 + g * 2, h + g * 2, pass ? Gold : Line); }
}

// ---------------------------------------------------------------- kart
/** Husker det helten har sett: hele rommet hen står i, og et stykke av gangene. */
void Game::look()
{
	const Cell* c = cellAt(p.x, p.z);
	const int room = c ? c->room : -1;
	for (size_t n = 0; n < F.cells.size(); n++)
	{
		const Cell& q = F.cells[n];
		if (q.used && ((room >= 0 && q.room == room) || hyp(q.i - p.x, q.j - p.z) < 3.6)) seen[n] = 1;
	}
}

/** Kart med midten i (cx, cy). Det er vendt slik spillet er på skjermen. Med s = 0 velges størrelsen så hele etasjen får plass. */
void Game::map(int cx, int cy, int s, int clipW, int clipH, bool edge_)
{
	double ox = p.x - p.z, oy = p.x + p.z;
	if (!s)
	{
		int a0 = 999, a1 = -999, b0 = 999, b1 = -999;
		for (const Cell& c : F.cells) if (c.used) { a0 = std::min(a0, c.i - c.j); a1 = std::max(a1, c.i - c.j); b0 = std::min(b0, c.i + c.j); b1 = std::max(b1, c.i + c.j); }
		s = clampi(std::min(clipW / (2 * (a1 - a0 + 4)), clipH / (b1 - b0 + 4)), 1, 4);
		ox = (a0 + a1) / 2.; oy = (b0 + b1) / 2.;
	}
	const int x0 = cx - clipW / 2, x1 = cx + clipW / 2, y0 = cy - clipH / 2, y1 = cy + clipH / 2;
	auto X = [&](double i, double j) { return cx + rnd((i - j - ox) * 2 * s); };
	auto Y = [&](double i, double j) { return cy + rnd((i + j - oy) * s); };
	auto box = [&](int x, int y, int w, int h, u32 c) { const int a = std::max(x, x0), b = std::max(y, y0); U.rect(a, b, std::min(x + w, x1) - a, std::min(y + h, y1) - b, c); };
	const Cell* here = cellAt(p.x, p.z);
	const int room = here ? here->room : -1;
	const u32 now = hexColor("#b39ab8"), old = hexColor("#6f5c7c"), hall = hexColor("#574764");
	for (int pass = 0; pass < 2; pass++)
		for (size_t n = 0; n < F.cells.size(); n++)
		{
			const Cell& c = F.cells[n];
			if (!c.used || !seen[n]) continue;
			const int g = pass ? 0 : 2;
			box(X(c.i, c.j) - 2 * s - g, Y(c.i, c.j) - g, 4 * s + g * 2, s + g * 2, !pass ? Line : c.room < 0 ? hall : c.room == room ? now : old);
		}
	auto mark = [&](double i, double j, u32 c, int r, bool edge)
	{
		int x = X(i, j), y = Y(i, j);
		if (edge) { x = clampi(x, x0 + r + 2, x1 - r - 2); y = clampi(y, y0 + r + 2, y1 - r - 2); }
		else if (x < x0 + r || y < y0 + r || x > x1 - r || y > y1 - r) return;
		for (int pass = 0; pass < 2; pass++) for (int b = -r; b <= r; b++) { const int w = r - std::abs(b), g = pass ? 0 : 2; U.rect(x - w - g, y + b - g, w * 2 + 1 + g * 2, 1 + g * 2, pass ? c : Line); }
	};
	auto known = [&](double x, double z) { const int n = at(rnd(x), rnd(z)); return n >= 0 && seen[static_cast<size_t>(n)]; };
	for (const Actor& f : foes) if (f.alive() && f.type != Foe::Dukke && known(f.x, f.z)) mark(f.x, f.z, Foe_, 2, false);
	if (F.spec.hub) for (size_t i = 0; i < F.doors.size(); i++) { const Cell& c = F.cells[static_cast<size_t>(F.doors[i].front)]; mark(c.i, c.j, unlocked(static_cast<int>(i)) ? Teal : Dim, 4, false); }
	if (!F.theme().boss && !F.spec.hub && known(F.gate_().i, F.gate_().j)) mark(F.gate_().i, F.gate_().j, open ? Teal : Dim, 4, false);
	for (const Candle& l : candles) if (!l.on && known(l.x, l.z)) mark(l.x, l.z, Gold, 3, false);
	double x, z;
	if (!F.spec.hub && target(x, z)) mark(x, z, open ? Teal : Gold, 4, edge_);
	mark(p.x, p.z, Bright, 3, false);
}

/** Tårnet i snitt: én blokk per etasje, nederste først. */
void Game::tower(int x, int y)
{
	const int n = static_cast<int>(run.plan.size());
	for (int i = 0; i < n; i++)
	{
		const bool now = i == run.i, done = i < run.i;
		const int w = 46 - i * 3, yy = y - i * 24;
		U.rect(x - w / 2 - 2, yy - 2, w + 4, 24, Line);
		U.rect(x - w / 2, yy, w, 20, now ? Gold : done ? hexColor("#8a7396") : hexColor("#3a2f45"));
		U.rect(x - 3, yy + 6, 6, 9, now ? Line : done ? hexColor("#ffb14d") : hexColor("#1b1420"));
	}
}

// ---------------------------------------------------------------- under spill
/** Liv og rull nede til venstre, kart og mål oppe til høyre, og sjefens liv nederst. Ikke noe mer. */
void Game::hud()
{
	// Hjelp til det som er foran helten, og de første tastene i den første døren
	std::string head = tip, line = tipB;
	if (!F.spec.hub) { head.clear(); line.clear(); }
	if (run.door == 0 && cardT <= 0)
	{
		if (!run.moved) line = "WASD to move";
		else if (run.i == 0 && !run.struck) line = "Left mouse button to strike";
		else if (run.i == 1 && !run.dashed) line = "Right mouse button or Shift to dash out of the red";
	}
	const int ty = U.H - 74;
	if (!head.empty()) U.text((U.W - U.textWidth(head, 2)) / 2, ty, head, Bright, 2, true);
	if (!line.empty()) U.text((U.W - U.textWidth(line)) / 2, ty + 28, line, Gold, 1, true);
	if (F.spec.hub) return;
	static const char* Heart[] = {".##.##.", "#ab#aa#", "#baaaa#", "#aaaac#", ".#aac#.", "..#c#..", "...#..."};
	const int M = 16, y = U.H - M - 34;
	for (int i = 0; i < p.max; i++)
		for (int b = 0; b < 7; b++)
			for (int a = 0; a < 7; a++)
			{
				const char k = Heart[b][a];
				const bool full = i < p.hp;
				const int hop = red > 0 && i == p.hp ? -rnd(red * 6) : 0;
				if (k != '.') U.rect(M + i * 24 + a * 3, y + b * 3 + hop, 3, 3, k == '#' ? Line : red > .5 && i == p.hp ? Bright : !full ? hexColor("#3a2f3e") : hexColor(k == 'a' ? "#d8322c" : k == 'b' ? "#ffb08a" : "#8c1828"));
			}
	// Sjelene du har samlet i denne runden og fra før
	for (int b = 0; b < 7; b++) { const int h = 3 - std::abs(b - 3); U.rect(M + 4 - h - 1, y - 20 + b * 2 - 1, h * 2 + 4, 4, Line); }
	for (int b = 0; b < 7; b++) { const int h = 3 - std::abs(b - 3); U.rect(M + 4 - h, y - 20 + b * 2, h * 2 + 2, 2, Teal); }
	U.text(M + 18, y - 18, std::to_string(save.souls + run.souls), Teal, 1, true);
	const int w = p.max * 24 - 3, ready = rnd(w * (1 - clampd(p.dcd / (DashCool * (1 - stat(Stat::DashCd) / 100.)), 0, 1)));
	U.rect(M - 2, y + 26, w + 4, 8, Line);
	U.rect(M, y + 28, w, 4, hexColor("#3a2f3e"));
	U.rect(M, y + 28, ready, 4, ready == w ? hexColor("#8fd8f0") : hexColor("#4f7f96"));

	// Evnene: ikon, tast og ventetid
	for (int k = 0; k < SlotCount; k++)
	{
		const int a = save.slots[static_cast<size_t>(k)], x = M + k * 40, sy = y - 62;
		if (a < 0) continue;
		const SkillDef& d = skillDefs()[static_cast<size_t>(skillIndex(abilityDef(a).skill))];
		const double left = p.cool[static_cast<size_t>(a)], part = clampd(left / abilityDef(a).cool, 0, 1);
		const bool can = left <= 0;
		U.rect(x - 2, sy - 2, 35, 35, Line);
		U.rect(x, sy, 31, 31, can ? branchDef(d.branch).color : hexColor("#4a3b44"));
		U.rect(x + 1, sy + 1, 29, 29, hexColor("#1c141c"));
		U.icon(x + 2, sy + 2, d.icon, 9, 3, Line, can ? branchDef(d.branch).color : hexColor("#54434a"), can ? Bright : hexColor("#8b7467"));
		if (!can) { U.rect(x + 1, sy + 1, 29, rnd(29 * part), 0xb0100a12u); const std::string n = std::to_string(cei(left)); U.text(x + 16 - U.textWidth(n) / 2, sy + 9, n, Bright, 1, true); }
		U.text(x + 24, sy + 22, KeyName[k], can ? Bright : Dim, 1, true);
	}

	// Kartet i en tynn ramme, med målet under
	const int mw = 150, mh = 92, mx = U.W - 12 - mw, my = 12;
	U.rect(mx - 2, my - 2, mw + 4, mh + 4, Line);
	U.rect(mx - 1, my - 1, mw + 2, mh + 2, hexColor("#7a5238"));
	U.rect(mx, my, mw, mh, Line);
	U.rect(mx + 1, my + 1, mw - 2, mh - 2, 0xb8140d18u);
	map(mx + mw / 2, my + mh / 2, 1, mw - 4, mh - 4);
	std::string goal;
	switch (F.spec.goal) { case Goal::Sjeler: goal = "Souls"; break; case Goal::Lys: goal = "Candles"; break; case Goal::Nokkel: goal = "Find the key"; break; default: goal = "Defeat the boss"; break; }
	if (open) goal = "Door open";
	else if (F.need > 1 && F.spec.goal != Goal::Boss) goal += " " + std::to_string(std::min(got, F.need)) + "/" + std::to_string(F.need);
	U.text(mx + (mw - U.textWidth(goal)) / 2, my + mh + 7, goal, open ? Teal : Gold, 1, true);

	if (F.theme().boss)
	{
		const Actor* b = boss();
		const int W = std::min(360, U.W / 2), x = (U.W - W) / 2, yy = 34;
		const std::string name = foeDef(F.spec.boss).name;
		U.text((U.W - U.textWidth(name)) / 2, yy - 20, name, Bright, 1, true);
		U.rect(x - 2, yy - 2, W + 4, 10, Line);
		U.rect(x, yy, W, 6, hexColor("#3a1a20"));
		U.rect(x, yy, b ? W * std::max(0, b->hp) / b->max : 0, 6, hexColor("#d8322c"));
	}
}

/** Små knapper nede til høyre, én for hver fane, med tasten under. */
void Game::microbar()
{
	const int n = static_cast<int>(std::size(Tabs)), S = 24, mx = fl(mouseX * viewW * pixelScale / textScale), my = fl(mouseY * viewH * pixelScale / textScale);
	for (int i = 0; i < n; i++)
	{
		const TabDef& d = Tabs[i];
		const int x = U.W - 12 - (n - i) * (S + 3) + 3, y = U.H - 12 - S;
		const bool on = hasMouse && mx >= x && mx < x + S && my >= y && my < y + S;
		bool news = false;
		if (d.mode == Mode::Talents && F.spec.hub) for (size_t k = 0; k < skillDefs().size(); k++) news |= save.ready(static_cast<int>(k)) && skillDefs()[k].cost <= save.souls;
		U.rect(x, y, S, S, Line);
		U.rect(x + 1, y + 1, S - 2, S - 2, on ? Gold : news ? Teal : hexColor("#5a3e30"));
		U.rect(x + 2, y + 2, S - 4, S - 4, Back0);
		U.icon(x + 6, y + 6, d.icon, 11, 1, Line, on ? Gold : hexColor("#b08a5c"), on ? Bright : Text);
		if (on) { const std::string l = std::string(d.name) + " (" + d.key + ")"; U.text(U.W - 12 - U.textWidth(l), y - 18, l, Bright, 1, true); if (in_.click) { open_(d.mode); p.want = 0; } }
	}
}

/** Musepekeren: trådkors i spillet, pil i menyene. */
void Game::pointer()
{
	if (!hasMouse || (mode == Mode::Play && !mouseUsed)) return;
	const int x = fl(mouseX * viewW * pixelScale / textScale), y = fl(mouseY * viewH * pixelScale / textScale);
	if (mode == Mode::Play)
	{
		const int gap = p.hit > .5 ? 7 : 5;
		for (int pass = 0; pass < 2; pass++)
		{
			const int g = pass ? 0 : 1;
			const u32 c = pass ? Bright : Line;
			U.rect(x - gap - 6 - g, y - 1 - g, 6 + g * 2, 2 + g * 2, c); U.rect(x + gap - g, y - 1 - g, 6 + g * 2, 2 + g * 2, c);
			U.rect(x - 1 - g, y - gap - 6 - g, 2 + g * 2, 6 + g * 2, c); U.rect(x - 1 - g, y + gap - g, 2 + g * 2, 6 + g * 2, c);
			U.rect(x - 1 - g, y - 1 - g, 2 + g * 2, 2 + g * 2, pass ? Gold : Line);
		}
		return;
	}
	static const char* Arrow[] = {"#", "##", "#a#", "#aa#", "#aaa#", "#aaaa#", "#aaaaa#", "#aaaaaa#", "#aaaa####", "#a#aa#", "## #aa#", "#  #aa#", "    ##"};
	for (int b = 0; b < 13; b++) for (int a = 0; Arrow[b][a]; a++) if (Arrow[b][a] != ' ') U.rect(x + a * 2, y + b * 2, 2, 2, Arrow[b][a] == '#' ? Line : Bright);
}

namespace
{
std::string plural(int n) { std::string s = std::to_string(n); for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<size_t>(i), " "); return s; }
}

/** Rekordene på tre sider: oversikt, alle fiendene, og de siste rundene. */
void Game::records(int x, int y, int w, int h)
{
	const Stats& s = save.stats;
	const int X = x + SideW, W = w - SideW, mx = fl(mouseX * viewW * pixelScale / textScale), my = fl(mouseY * viewH * pixelScale / textScale);
	U.rect(X - 8, y, 1, h, Rule_);
	auto n = [&](const char* k) { const auto it = s.count.find(k); return it == s.count.end() ? 0 : it->second; };
	auto head = [&](int a, int b, int c, const std::string& l) { U.text(a, b, l, Gold, 1, true); U.rect(a + U.textWidth(l) + 8, b + 7, c - U.textWidth(l) - 8, 1, Rule_); };
	if (page == 0)
	{
		// Helten du bruker mest, i en nisje
		const int nw = 116, nh = h;
		Cls fav = save.cls; int most = 0;
		for (int i = 0; i < 3; i++) { const auto it = s.byClass.find(classDef(static_cast<Cls>(i)).id); if (it != s.byClass.end() && it->second > most) { most = it->second; fav = static_cast<Cls>(i); } }
		U.rect(X, y, nw, nh, Line); U.rect(X + 1, y + 1, nw - 2, nh - 2, hexColor("#5a3e30")); U.rect(X + 2, y + 2, nw - 4, nh - 4, Back1);
		for (int b = 0; b < 40; b++) U.rect(X + 2, y + nh - 88 + b, nw - 4, 1, b % 3 ? Back1 : hexColor("#2a1e2a"));
		const Sheet& S = assets.sheets.at("portrett");
		R.still(U, S, static_cast<int>(fav) * 6 + fl(uiT * 5) % 6, X + nw / 2, y + nh - 62, 1, false);
		auto mid = [&](int yy, const std::string& l, u32 c) { U.text(X + (nw - U.textWidth(l)) / 2, yy, l, c, 1, true); };
		mid(y + nh - 48, classDef(fav).name, Bright);
		mid(y + nh - 32, most ? "Most played" : "Not played yet", Dim);
		mid(y + nh - 18, most ? std::to_string(most) + (most == 1 ? " run" : " runs") : "", Gold);
		// Fire kort
		const int cx = X + nw + 10, cw = W - nw - 10, kw = (cw - 8) / 2, kh = 46;
		const std::pair<const char*, std::string> card[] = {{"Enemies slain", plural(total(s.kills))}, {"Time in the tower", mmss(s.time)}, {"Runs", std::to_string(s.runs)}, {"Victories", std::to_string(s.wins)}};
		for (int i = 0; i < 4; i++)
		{
			const int a = cx + i % 2 * (kw + 8), b = y + i / 2 * (kh + 6);
			U.rect(a, b, kw, kh, Line); U.rect(a + 1, b + 1, kw - 2, kh - 2, Back2); U.rect(a + 1, b + 1, 2, kh - 2, Gold);
			U.text(a + 12, b + 6, card[i].second, Bright, 2, true);
			U.text(a + 12, b + 29, card[i].first, Dim, 1, true);
		}
		// To lister, med tallene rett under hverandre til høyre
		const std::string de = top(s.deaths);
		const std::pair<const char*, std::string> list[2][5] = {
			{{"Damage dealt", plural(n("damage"))}, {"Sword swings", plural(n("swings"))}, {"Arrows shot", plural(n("arrows"))}, {"Bolts cast", plural(n("bolts"))}, {"Hits taken", plural(n("hits taken"))}},
			{{"Souls gathered", plural(n("souls"))}, {"Candles lit", plural(n("candles"))}, {"Things broken", plural(n("broken"))}, {"Dashes", plural(n("dashes"))}, {"Steps taken", plural(n("steps"))}}};
		const int ly = y + 2 * kh + 22, rh = std::min(24, (h - 2 * kh - 22 - 42) / 5);
		for (int c = 0; c < 2; c++)
		{
			const int a = cx + c * (kw + 8);
			head(a, ly, kw, c ? "Journey" : "Combat");
			for (int i = 0; i < 5; i++)
			{
				const int b = ly + 20 + i * rh;
				if (i % 2 == 0) U.rect(a, b - 2, kw, rh, Back1);
				U.text(a + 6, b + (rh - 16) / 2, list[c][i].first, Text, 1, true);
				U.text(a + kw - 6 - U.textWidth(list[c][i].second), b + (rh - 16) / 2, list[c][i].second, Bright, 1, true);
			}
		}
		if (!de.empty()) U.text(cx + 6, y + h - 14, "Slain most often by " + de, Foe_, 1, true);
	}
	else if (page == 1)
	{
		static const Foe row[] = {Foe::Skjelett, Foe::Bueskytter, Foe::Gast, Foe::Skalle, Foe::Vakt, Foe::Druknet, Foe::Gjenferd, Foe::Kaller, Foe::Vokter, Foe::Klokkeren};
		const int kw = (W - 4 * 6) / 5, kh = (h - 26) / 2;
		int met = 0, hot = -1;
		for (int i = 0; i < 10; i++)
		{
			const FoeDef& D = foeDef(row[i]);
			const auto it = s.kills.find(D.id);
			const int k = it == s.kills.end() ? 0 : it->second, a = X + i % 5 * (kw + 6), b = y + i / 5 * (kh + 6);
			const bool on = hasMouse && mx >= a && mx < a + kw && my >= b && my < b + kh, big = i > 7;
			met += k > 0;
			if (on) hot = i;
			U.rect(a, b, kw, kh, Line); U.rect(a + 1, b + 1, kw - 2, kh - 2, on ? Gold : big ? hexColor("#7a3a34") : hexColor("#5a3e30")); U.rect(a + 2, b + 2, kw - 4, kh - 4, Back1);
			const Sheet& S = assets.sheets.at(D.id);
			// Rutene klipper ikke, så sjefene får bare plass hvis de står lavt
			const int fi = R.frame(S, k && on ? "walk" : "idle", .785, k ? fl(uiT * (on ? 9 : 3.2) + i) % (on ? 8 : 4) : 0), fh = -S.f[static_cast<size_t>(fi)].oy;
			(void)fh;
			R.still(U, S, fi, a + kw / 2, b + kh - 24, 1, k == 0);
			const std::string v = k ? plural(k) : "?";
			U.text(a + (kw - U.textWidth(v)) / 2, b + kh - 17, v, k ? (on ? Gold : Bright) : Dim, 1, true);
		}
		std::string l = std::to_string(met) + " of 10 met";
		if (hot >= 0) { const FoeDef& D = foeDef(row[hot]); const auto it = s.kills.find(D.id), d = s.deaths.find(D.name); l = it == s.kills.end() ? "Not met yet" : std::string(D.name) + ":  slain " + plural(it->second) + (d == s.deaths.end() ? "" : ",  has slain you " + std::to_string(d->second)); }
		U.text(X, y + h - 13, l, hot >= 0 ? Bright : Dim, 1, true);
	}
	else
	{
		// Loggen er en linje per runde: klasse, dør, etasje, tid, og hvordan det gikk
		const int col[] = {0, W * 16 / 100, W * 43 / 100, W * 54 / 100, W * 65 / 100, W * 75 / 100};
		const char* title[] = {"Hero", "Door", "Floor", "Time", "Slain", "End"};
		for (int i = 0; i < 6; i++) U.text(X + 6 + col[i], y, title[i], Gold, 1, true);
		U.rect(X, y + 17, W, 1, Rule_);
		if (s.log.empty()) U.text(X + 6, y + 30, "Your runs will be listed here.", Dim, 1, true);
		int b = y + 22;
		for (size_t i = 0; i < s.log.size() && b + 18 <= y + h; i++, b += 20)
		{
			std::istringstream q(s.log[i]);
			std::string cls_, word, time, end;
			int door = 0, floor_ = 0, kills = 0, dmg = 0, last_ = 0; long long seed; int loop;
			q >> cls_ >> word;
			if (word != "door") { b -= 20; continue; } // fra før dørene fantes
			q >> door >> word >> seed >> word >> loop >> word >> floor_ >> word >> time >> word >> kills >> word >> dmg >> word >> last_;
			std::getline(q >> std::ws, end);
			const bool win_ = end == "victory";
			if (i % 2 == 0) U.rect(X, b - 1, W, 20, Back1);
			for (int c = 0; c < 3; c++) if (cls_ == classDef(static_cast<Cls>(c)).id) cls_ = classDef(static_cast<Cls>(c)).name;
			const std::string cell[] = {cls_, doorDefs()[static_cast<size_t>(clampi(door, 0, static_cast<int>(doorDefs().size()) - 1))].name, std::to_string(floor_), time, std::to_string(kills), win_ ? "Victory" : end};
			for (int c = 0; c < 6; c++) U.text(X + 6 + col[c], b + 2, cell[c], c == 5 ? (win_ ? Teal : Foe_) : c ? Text : Bright, 1, true);
		}
	}
}

/** Innstillinger: siden til venstre velger hva som vises. Rundt sliderne er det bare luft. */
void Game::settings(int x, int y, int w, int h)
{
	const int X = x + SideW, W = w - SideW;
	U.rect(X - 8, y, 1, h, Rule_);
	static const char* Title[] = {"Sound", "Screen", "Controls"};
	U.text(X + 16, y + 2, Title[page], Bright, 2, true, true);
	if (page != 2) return;
	const char* rows[][3] = {{"", "Keyboard and mouse", "Controller"}, {"Move", "WASD or arrows", "Left stick"}, {"Attack", "Left mouse or Space", "X"}, {"Dash", "Right mouse or Shift", "A or RB"}, {"Abilities", "Q, R and F", "LB, LT and RT"}, {"Use", "E", "Y"}, {"Map", "M or Tab", "Back"}, {"Talents, Records", "T, J", ""}, {"Pause", "Esc", "Start"}};
	const int rh = std::min(24, (h - 34) / 9);
	for (int i = 0; i < 9; i++)
	{
		const int b = y + 32 + i * rh;
		if (i % 2) U.rect(X, b - 2, W, rh, Back1);
		U.text(X + 16, b + (rh - 16) / 2, rows[i][0], Text, 1, true);
		U.text(X + 16 + W * 28 / 100, b + (rh - 16) / 2, rows[i][1], i ? Bright : Dim, 1, true);
		U.text(X + 16 + W * 65 / 100, b + (rh - 16) / 2, rows[i][2], i ? Bright : Dim, 1, true);
	}
}

/** Hele etasjen til venstre, og til høyre hva du skal gjøre, hva merkene betyr og hvor høyt du er. */
void Game::mapPage(int x, int y, int w, int h)
{
	const int side = 168, mw = w - side - 12;
	U.rect(x, y, mw, h, Line); U.rect(x + 1, y + 1, mw - 2, h - 2, hexColor("#5a3e30")); U.rect(x + 2, y + 2, mw - 4, h - 4, hexColor("#120c16"));
	for (int b = y + 14; b < y + h - 4; b += 16) for (int a = x + 14; a < x + mw - 4; a += 16) U.rect(a, b, 1, 1, hexColor("#2c2030"));
	map(x + mw / 2, y + h / 2, 0, mw - 20, h - 20);
	const int X = x + mw + 12;
	int b = y;
	U.text(X, b, F.name(), Bright, 1, true); b += 18;
	auto para = [&](const std::string& s, u32 c) { for (const std::string& l : U.wrap(s, side)) { U.text(X, b, l, c, 1, true); b += LineH + 1; } b += 5; };
	if (!F.spec.hub) para(open ? "The way up is open." : F.spec.goal == Goal::Boss ? std::string("Defeat ") + (F.spec.boss == Foe::Vokter ? "the " : "") + foeDef(F.spec.boss).name + "." : goalText(F.spec.goal), open ? Teal : Gold);
	else para("Safe ground. Choose a door when you are ready.", Gold);
	if (!F.spec.rules.empty()) para(ruleDef(F.spec.rules[0]).text, Dim);
	U.rect(X, b, side, 1, Rule_); b += 10;
	const std::pair<const char*, u32> key[] = {{"You", Bright}, {"Enemy", Foe_}, {F.spec.hub ? "Door" : F.spec.goal == Goal::Lys ? "Candle or goal" : "Goal", Gold}, {"Open door", Teal}, {"Locked door", Dim}};
	for (int i = 0; i < 5; i++)
	{
		const int a = X + 6 + i % 2 * 82, yy = b + i / 2 * 18;
		for (int pass = 0; pass < 2; pass++) for (int q = -3; q <= 3; q++) { const int k = 3 - std::abs(q), g = pass ? 0 : 1; U.rect(a - k - g, yy + 7 + q - g, k * 2 + 1 + g * 2, 1 + g * 2, pass ? key[i].second : Line); }
		U.text(a + 9, yy, key[i].first, Dim, 1, true);
	}
	if (!run.lab && y + h - b > 80) tower(X + side / 2, y + h - 26);
}

/** Talenttreet. Dra for å flytte utsnittet, klikk for å se på et talent, og klikk igjen eller trykk Enter for å lære det. */
void Game::talents(int x, int y, int w, int h)
{
	constexpr double Step = 47;
	const int side = 184, tw = w - side, mx = fl(mouseX * viewW * pixelScale / textScale), my = fl(mouseY * viewH * pixelScale / textScale), cx = x + tw / 2, cy = y + h / 2;
	const std::vector<SkillDef>& D = skillDefs();
	const bool here = F.spec.hub && home == Mode::Play, over_ = hasMouse && mx >= x && mx < x + tw && my >= y && my < y + h;
	auto X = [&](double q) { return cx + rnd(q * Step - panX); };
	auto Y = [&](double q) { return cy + rnd(q * Step - panY); };
	// Styring
	int hot = -1;
	if (over_) for (size_t i = 0; i < D.size(); i++) if (std::abs(mx - X(D[i].x)) < 19 && std::abs(my - Y(D[i].y)) < 19) hot = static_cast<int>(i);
	if (in_.click && over_ && !panning)
	{
		if (hot >= 0 && hot == picked) learn(hot);
		else if (hot >= 0) { picked = hot; audio.play(Sfx::Click); }
		panning = true; dragX = mx + panX; dragY = my + panY;
	}
	if (!in_.attackByMouse) panning = false;
	if (panning) { panX = dragX - mx; panY = dragY - my; }
	if ((in_.left || in_.right || in_.up || in_.down) && picked >= 0)
	{
		const int dx = in_.right - in_.left, dy = in_.down - in_.up;
		int best = -1; double bd = 1e9;
		for (size_t i = 0; i < D.size(); i++) { const double a = D[i].x - D[static_cast<size_t>(picked)].x, b = D[i].y - D[static_cast<size_t>(picked)].y, q = a * dx + b * dy, c = std::fabs(a * dy) + std::fabs(b * dx); if (q > .1 && q + c * 2 < bd) { bd = q + c * 2; best = static_cast<int>(i); } }
		if (best >= 0) { picked = best; moved = true; audio.play(Sfx::Click); }
	}
	if (in_.accept && picked >= 0) learn(picked);
	if (moved && picked >= 0)
	{
		const double gx = D[static_cast<size_t>(picked)].x * Step, gy = D[static_cast<size_t>(picked)].y * Step;
		panX = lerp(panX, gx, .16); panY = lerp(panY, gy, .16);
		if (hyp(panX - gx, panY - gy) < 1 || panning) moved = false;
	}
	panX = clampd(panX, -7.3 * Step, 7.3 * Step); panY = clampd(panY, -7.3 * Step, 7.3 * Step);

	// Bakgrunn: stjerner som ligger lenger bak enn treet, og en farget glød i hver gren
	auto in = [&](int a, int b, int g) { return a >= x + g && a < x + tw - g && b >= y + g && b < y + h - g; };
	U.rect(x, y, tw, h, hexColor("#0e0913"));
	Rng r(5);
	for (int i = 0; i < 220; i++) { const int a = x + ((fl(r.next() * 900 - panX * .5) % tw) + tw) % tw, b = y + ((fl(r.next() * 900 - panY * .5) % h) + h) % h; U.rect(a, b, 1, 1, i % 7 ? hexColor("#33263c") : hexColor("#6b5478")); }
	auto line = [&](double x0, double y0, double x1, double y1, u32 c, int k)
	{
		const int n = std::max(1, cei(hyp(x1 - x0, y1 - y0) * Step));
		for (int i = 0; i <= n; i++) { const double q = static_cast<double>(i) / n; const int a = X(lerp(x0, x1, q)), b = Y(lerp(y0, y1, q)); if (in(a, b, 3)) U.rect(a - k / 2, b - k / 2, k, k, c); }
	};
	for (int pass = 0; pass < 2; pass++)
		for (size_t i = 0; i < D.size(); i++)
			for (int k = 0; k < 2; k++)
			{
				const int q = D[i].need[static_cast<size_t>(k)];
				if (q < 0 && k) continue;
				const bool from = q < 0 || save.has(q), lit_ = from && save.has(static_cast<int>(i));
				const double a = q < 0 ? 0 : D[static_cast<size_t>(q)].x, b = q < 0 ? 0 : D[static_cast<size_t>(q)].y;
				line(a, b, D[i].x, D[i].y, !pass ? Line : lit_ ? branchDef(D[i].branch).color : from ? hexColor("#b08a5c") : hexColor("#43343f"), pass ? 3 : 7);
			}
	// Midten av treet: sjelen
	if (in(X(0), Y(0), 14)) for (int q = -12; q <= 12; q++) { const int k = 12 - std::abs(q); U.rect(X(0) - k - 2, Y(0) + q - 1, k * 2 + 5, 3, Line); }
	if (in(X(0), Y(0), 14)) for (int q = -12; q <= 12; q++) { const int k = 12 - std::abs(q); U.rect(X(0) - k, Y(0) + q, k * 2 + 1, 1, std::abs(q) < 5 && k > 7 ? Bright : Teal); }
	for (size_t i = 0; i < D.size(); i++)
	{
		const SkillDef& d = D[i];
		const int k = static_cast<int>(i), half = d.kind == 0 ? 13 : d.kind == 3 ? 19 : 17, a = X(d.x), b = Y(d.y);
		if (!in(a, b, half + 4)) continue;
		const u32 col = branchDef(d.branch).color;
		const bool own = save.has(k), can = save.ready(k), buy = can && d.cost <= save.souls, sel = k == picked;
		const u32 rim = own ? col : buy ? Gold : hexColor("#4a3b44"), back = own ? hexColor("#33222c") : hexColor("#1a121b");
		// Små er firkanter, viktige har dobbel kant, evner er runde og nøkler er ruter
		auto shape = [&](int g, u32 c)
		{
			for (int q = -half - g; q <= half + g; q++)
			{
				const int R_ = half + g;
				int e = R_;
				if (d.kind == 2) e = fl(std::sqrt(static_cast<double>(R_ * R_ - q * q)) + .5);
				if (d.kind == 3) e = std::min(R_, R_ + R_ * 6 / 10 - std::abs(q));
				U.rect(a - e, b + q, e * 2 + 1, 1, c);
			}
		};
		shape(5, sel ? Bright : k == hot ? Dim : Line);
		shape(3, Line); shape(2, rim); shape(0, d.kind == 1 ? Line : back);
		if (d.kind == 1) shape(-2, back);
		const int sc = d.kind == 0 ? 2 : 3, off = 9 * sc / 2;
		U.icon(a - off, b - off, d.icon, 9, sc, own || can ? Line : hexColor("#0c080c"), own || buy ? col : can ? mix(col, hexColor("#54434a")) : hexColor("#4c3e46"), own || buy ? Bright : can ? hexColor("#a08c80") : hexColor("#6c5a5a"));
		if (own)
		{
			if (d.stat == Stat::Ability) for (int q = 0; q < SlotCount; q++) if (save.slots[static_cast<size_t>(q)] == d.amount) { U.rect(a + half - 6, b + half - 9, 14, 15, Line); U.text(a + half - 3, b + half - 8, KeyName[q], Gold, 1, true); }
			continue;
		}
		// Pris under dem som kan nås, og hengelås på alt som ikke kan kjøpes ennå
		if (can) { const std::string c = std::to_string(d.cost); U.text(a - U.textWidth(c) / 2, b + half + 3, c, buy ? Gold : Foe_, 1, true); }
		if (!buy)
		{
			static const char* Lock = "..###...#...#..#...#.#######aaaaa##aa#aa##aa#aa########";
			for (int q = 0; q < 56 && Lock[q]; q++) if (Lock[q] != '.') U.rect(a + half - 7 + q % 7 * 1 + (q % 7), b - half - 5 + q / 7 * 2, 2, 2, Lock[q] == 'a' ? (can ? hexColor("#c2955f") : hexColor("#7d6c74")) : q < 21 ? (can ? hexColor("#d8c090") : hexColor("#9a8890")) : Line);
		}
	}
	for (int i = 0; i < 4; i++)
	{
		// Navnet på grenen står ytterst mot midten
		const BranchDef& B = branchDef(i);
		static const double At[4][2] = {{-1.25, -.75}, {-1.35, -1.25}, {1.25, -.75}, {1.35, 1.25}};
		const int a = X(At[i][0]) - U.textWidth(B.name) / 2, b = Y(At[i][1]) - 6;
		if (in(a, b, 6) && in(a + U.textWidth(B.name), b + 14, 6)) U.text(a, b, B.name, B.color, 1, true);
	}
	U.rect(x, y, tw, 1, Rule_); U.rect(x, y + h - 1, tw, 1, Rule_); U.rect(x, y, 1, h, Rule_); U.rect(x + tw - 1, y, 1, h, Rule_);

	// Teksten om det valgte talentet
	const int sx = x + tw + 12, sw = side - 12;
	int b = y;
	for (int q = 0; q < 9; q++) { const int k = 4 - std::abs(q - 4); U.rect(sx + 4 - k, b + 3 + q, k * 2 + 1, 1, Teal); }
	U.text(sx + 14, b, plural(save.souls) + " souls", Teal, 1, true);
	b += 24;
	if (picked < 0) return;
	const SkillDef& d = D[static_cast<size_t>(picked)];
	const u32 col = branchDef(d.branch).color;
	for (const std::string& l : U.wrap(d.name, sw / 2)) { U.text(sx, b, l, Bright, 2, true); b += 23; }
	static const char* Kind[] = {"", "", "Ability, ", "Keystone, "};
	U.text(sx, b, std::string(Kind[d.kind]) + branchDef(d.branch).name, col, 1, true); b += 22;
	for (const std::string& l : U.wrap(d.text, sw)) { U.text(sx, b, l, Text, 1, true); b += LineH + 1; }
	if (d.stat == Stat::Ability) { b += 4; U.text(sx, b, "Ready every " + std::to_string(rnd(abilityDef(d.amount).cool * (1 - stat(Stat::Cooldown) / 100.))) + " seconds", Dim, 1, true); b += LineH; }
	b += 10;
	const bool own = save.has(picked), can = save.ready(picked), rich = save.souls >= d.cost;
	if (own) U.text(sx, b, "Learned", Teal, 1, true);
	else
	{
		U.text(sx, b, std::to_string(d.cost) + " souls", rich ? Teal : Foe_, 1, true); b += 18;
		std::string l;
		if (!can) { l = "Locked. Learn " + std::string(D[static_cast<size_t>(d.need[0])].name) + (d.need[1] >= 0 ? std::string(" or ") + D[static_cast<size_t>(d.need[1])].name : "") + " first."; }
		else if (!rich) l = std::to_string(d.cost - save.souls) + " more souls needed.";
		else if (!here) l = "Learn it at the Altar of Souls.";
		for (const std::string& q : U.wrap(l, sw)) { U.text(sx, b, q, Dim, 1, true); b += LineH + 1; }
	}
	for (Button& q : buttons) if (q.id == Learn)
	{
		int key = -1;
		if (d.stat == Stat::Ability) for (int k = 0; k < SlotCount; k++) if (save.slots[static_cast<size_t>(k)] == d.amount) key = k;
		q.label = own ? (d.stat == Stat::Ability ? (key < 0 ? "Put on a key" : std::string("On ") + KeyName[key] + ".  Change key") : "Learned") : can && rich ? "Learn" : "Locked";
	}
}

void Game::ui(double dt)
{
	endT = mode == Mode::End ? endT + dt : 0;
	U.clear();
	layout();
	const Mode before = mode;
	const int was = page;
	navigate();
	if (mode == Mode::Play) buttons.clear();
	else if (mode != before || page != was || in_.click || in_.accept) layout();
	const int L = U.W / 14, cy = U.H / 2, cx = U.W / 2;
	auto center = [&](int x, int y, const std::string& s, u32 c, int scale = 1, bool title = false) { U.text(x - U.textWidth(s, scale) / 2, y, s, c, scale, true, title); };

	if (mode == Mode::Menu)
	{
		U.text(L, cy - 150, "Hollow", Bright, 4, true, true);
		U.text(L, cy - 98, "Spire", Bright, 4, true, true);
		const ClassDef& C = classDef(save.cls);
		const int X = U.W * 73 / 100;
		center(X, cy + 126, C.name, Bright, 2);
		center(X, cy + 152, C.text, Text);
	}
	else if (window())
	{
		R.dim(2);
		const int W = std::min(U.W - 20, 820), H = std::min(U.H - 20, 480), X = (U.W - W) / 2, Y = (U.H - H) / 2;
		U.panel(X, Y, W, H, Back0);
		U.rect(X + 4, Y + TabH, W - 8, 1, Line);
		U.rect(X + 4, Y + TabH + 1, W - 8, 1, Rule_);
		const int cx0 = X + 14, cy0 = Y + TabH + 12, cw = W - 28, ch = H - TabH - 24;
		if (mode == Mode::Records) records(cx0, cy0, cw, ch);
		else if (mode == Mode::Talents) talents(cx0, cy0, cw, ch);
		else if (mode == Mode::Map) mapPage(cx0, cy0, cw, ch);
		else settings(cx0, cy0, cw, ch);
	}
	else if (mode == Mode::Play) { hud(); microbar(); }
	else if (mode == Mode::Pause)
	{
		R.dim(2);
		U.text(L, cy - 110, "Paused", Bright, 3, true, true);
		U.text(L, cy - 66, F.name(), Gold, 1, true);
	}
	else if (mode == Mode::End)
	{
		R.dim(2);
		center(cx, cy - 96, won ? (F.spec.boss == Foe::Klokkeren ? "The bell is silent" : "The way is open") : "You died", Bright, 4, true);
		center(cx, cy - 38, won ? (opened.empty() ? "For a moment you see the morning." : "A new door has opened: " + opened) : "Slain by " + cause + " on floor " + std::to_string(run.i + 1), Text);
		center(cx, cy - 16, std::to_string(total(run.kills)) + " slain in " + mmss(run.time) + (run.souls ? ",  " + std::to_string(run.souls) + " souls gathered" : ""), run.souls ? Teal : Dim);
	}
	for (size_t i = 0; i < buttons.size(); i++) drawButton(buttons[i], static_cast<int>(i) == focus && !buttons[i].side);
	if (cardT > 0 && mode == Mode::Play)
	{
		const int y = U.H / 7;
		center(cx, y, cardA, Bright, 3, true);
		center(cx, y + 42, cardB, Gold);
		center(cx, y + 60, cardC, Text);
	}
	pointer();
}
}
