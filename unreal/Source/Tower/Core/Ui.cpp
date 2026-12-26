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
enum Id { Start = 1, OpenRecords, OpenSettings, Quit, Prev, Next, Mute, Back, Resume, ToMenu, Again };
constexpr int LineH = 14, RowH = 30;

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
	o << "class=" << static_cast<int>(cls) << "\nmute=" << mute << "\n";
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
		else if (k == "mute") mute = n != 0;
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
	// Lagringer fra før dørene fantes: en seier teller som at tårnet er klart
	if (stats.wins > 0 && cleared.empty()) cleared = {"steps", "bell"};
}

void Game::record(bool w)
{
	Stats& s = save.stats;
	s.runs++; s.wins += w; s.time += run.time;
	s.best = std::max(s.best, run.loop * 5 + run.i + 1);
	s.byClass[classDef(run.cls).id]++;
	for (const auto& q : run.kills) s.kills[q.first] += q.second;
	if (!w) s.deaths[cause]++;
	std::ostringstream o;
	o << classDef(run.cls).id << " door " << run.door << " seed " << run.seed << " loop " << run.loop + 1 << " floor " << run.i + 1 << " " << F.theme().id << " " << mmss(run.time) << " kills " << total(run.kills) << " damage " << run.dealt << " pushed " << run.pushed << " " << (w ? "victory" : cause);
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
/** Alle menyer er en liste med ord. Bare klassevalget har piler på siden. */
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
		buttons.push_back({Prev, X - 88, Y, 16, 20, "", 2});
		buttons.push_back({Next, X + 72, Y, 16, 20, "", 2});
	}
	else if (mode == Mode::Records || mode == Mode::Settings)
	{
		y = cy - 76;
		if (mode == Mode::Settings) add(Mute, save.mute ? "Sound: off" : "Sound: on");
		y = cy + 118;
		add(Back, "Back");
	}
	else if (mode == Mode::Pause) { y = cy - 44; add(Resume, "Resume"); add(OpenSettings, "Settings"); add(ToMenu, F.spec.hub ? "Main menu" : "Return to the Hearth"); }
	else if (mode == Mode::End) { middle = true; x = U.W / 2; y = cy + 34; if (won) add(ToMenu, "Return to the Hearth"); add(Again, won ? "Climb again" : "Try again"); if (!won) add(ToMenu, "Return to the Hearth"); }
	if (focus < 0 || focus >= static_cast<int>(buttons.size())) focus = 0;
}

void Game::press(int id, int)
{
	auto go = [&](Mode m) { mode = m; focus = 0; };
	audio.play(Sfx::Click);
	switch (id)
	{
	case Prev: case Next: save.cls = static_cast<Cls>((static_cast<int>(save.cls) + (id == Next ? 1 : 2)) % 3); setHero(save.cls); saveDirty = true; break;
	case Start: enterHub(); break;
	case OpenRecords: go(Mode::Records); break;
	case OpenSettings: fromPause = mode == Mode::Pause; go(Mode::Settings); break;
	case Mute: save.mute = !save.mute; audio.setMute(save.mute); saveDirty = true; break;
	case Quit: quit = true; break;
	case Back: go(fromPause ? Mode::Pause : fromHub ? Mode::Play : Mode::Menu); fromPause = fromHub = false; break;
	case Resume: pause(false); break;
	case ToMenu:
		// En runde som forlates, teller ikke som runde, men det som er gjort, blir med i statistikken
		if (mode == Mode::Pause && !run.lab) { for (const auto& q : run.kills) save.stats.kills[q.first] += q.second; save.stats.time += run.time; saveDirty = true; }
		if (F.spec.hub) showMenu(); else enterHub();
		break;
	case Again: again(); break;
	default: break;
	}
}

void Game::navigate()
{
	if (buttons.empty() || (mode == Mode::End && endT < .5)) return; // så et siste slag ikke velger noe på dødsskjermen
	const int mx = fl(mouseX * U.W), my = fl(mouseY * U.H);
	int over_ = -1;
	for (size_t i = 0; i < buttons.size(); i++) { const Button& b = buttons[i]; if (mx >= b.x - 8 && my >= b.y - 5 && mx < b.x + b.w + 8 && my < b.y + b.h + 5) over_ = static_cast<int>(i); }
	const int list = static_cast<int>(buttons.size()) - (mode == Mode::Menu ? 2 : 0); // pilene ved klassen er bare for musen
	if (over_ >= 0 && over_ < list && (in_.mouseMoved || in_.click)) focus = over_;
	if (in_.click) { if (over_ >= 0) press(buttons[static_cast<size_t>(over_)].id); return; }
	if (in_.accept) { press(buttons[static_cast<size_t>(focus)].id); return; }
	if (in_.back) { if (mode == Mode::Records || mode == Mode::Settings) press(Back); else if (mode == Mode::Pause) press(Resume); return; }
	if (mode == Mode::Menu && (in_.left || in_.right)) { press(in_.right ? Next : Prev); return; }
	const int d = in_.down - in_.up;
	if (d) { focus = (focus + d + list) % list; audio.play(Sfx::Click); }
}

void Game::drawButton(const Button& b, bool hot)
{
	const int mx = fl(mouseX * U.W), my = fl(mouseY * U.H);
	if (b.id == Prev || b.id == Next)
	{
		const bool on = mx >= b.x - 8 && mx < b.x + b.w + 8 && my >= b.y - 5 && my < b.y + b.h + 5 && hasMouse;
		for (int pass = 0; pass < 2; pass++)
			for (int i = 0; i < 6; i++)
			{
				const int h = 20 - i * 3, q = b.id == Next ? b.x + 4 + i * 2 : b.x + 10 - i * 2, g = pass ? 0 : 2;
				U.rect(q - g, b.y + (20 - h) / 2 - g, 2 + g * 2, h + g * 2, pass ? (on ? Bright : Gold) : Line);
			}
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
void Game::map(int cx, int cy, int s, int clipW, int clipH)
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
	const u32 now = hexColor("#b39ab8"), old = hexColor("#6f5c7c"), way = hexColor("#574764");
	for (int pass = 0; pass < 2; pass++)
		for (size_t n = 0; n < F.cells.size(); n++)
		{
			const Cell& c = F.cells[n];
			if (!c.used || !seen[n]) continue;
			const int g = pass ? 0 : 2;
			box(X(c.i, c.j) - 2 * s - g, Y(c.i, c.j) - g, 4 * s + g * 2, s + g * 2, !pass ? Line : c.room < 0 ? way : c.room == room ? now : old);
		}
	auto mark = [&](double i, double j, u32 c, int r, bool edge)
	{
		int x = X(i, j), y = Y(i, j);
		if (edge) { x = clampi(x, x0 + r + 2, x1 - r - 2); y = clampi(y, y0 + r + 2, y1 - r - 2); }
		else if (x < x0 + r || y < y0 + r || x > x1 - r || y > y1 - r) return;
		for (int pass = 0; pass < 2; pass++) for (int b = -r; b <= r; b++) { const int w = r - std::abs(b), g = pass ? 0 : 2; U.rect(x - w - g, y + b - g, w * 2 + 1 + g * 2, 1 + g * 2, pass ? c : Line); }
	};
	auto known = [&](double x, double z) { const int n = at(rnd(x), rnd(z)); return n >= 0 && seen[static_cast<size_t>(n)]; };
	for (const Actor& f : foes) if (f.alive() && known(f.x, f.z)) mark(f.x, f.z, Foe_, 2, false);
	for (size_t i = 0; i < F.doors.size(); i++) { const Cell& c = F.cells[static_cast<size_t>(F.doors[i])]; mark(c.i, c.j, unlocked(static_cast<int>(i)) ? Teal : Dim, 4, false); }
	if (!F.theme().boss && !F.spec.hub && known(F.gate_().i, F.gate_().j)) mark(F.gate_().i, F.gate_().j, open ? Teal : Dim, 4, false);
	for (const Candle& l : candles) if (!l.on && known(l.x, l.z)) mark(l.x, l.z, Gold, 3, false);
	double x, z;
	if (!F.spec.hub && target(x, z)) mark(x, z, open ? Teal : Gold, 4, true);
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
	const int w = p.max * 24 - 3, ready = rnd(w * (1 - clampd(p.dcd / DashCool, 0, 1)));
	U.rect(M - 2, y + 26, w + 4, 8, Line);
	U.rect(M, y + 28, w, 4, hexColor("#3a2f3e"));
	U.rect(M, y + 28, ready, 4, ready == w ? hexColor("#8fd8f0") : hexColor("#4f7f96"));

	const int mw = 150, mh = 90, mx = U.W - M - mw / 2;
	map(mx, M + mh / 2, 1, mw, mh);
	std::string goal;
	switch (F.spec.goal) { case Goal::Sjeler: goal = "Souls"; break; case Goal::Lys: goal = "Candles"; break; case Goal::Nokkel: goal = "Find the key"; break; default: break; }
	if (open) goal = "Gate open";
	else if (F.need > 1) goal += " " + std::to_string(std::min(got, F.need)) + "/" + std::to_string(F.need);
	U.text(U.W - M - U.textWidth(goal), M + mh + 8, goal, open ? Teal : Gold, 1, true);

	if (F.theme().boss)
	{
		const Actor* b = boss();
		const int W = std::min(360, U.W / 2), x = (U.W - W) / 2, yy = U.H - M - 8;
		const std::string name = foeDef(F.spec.boss).name;
		U.text((U.W - U.textWidth(name)) / 2, yy - 18, name, Bright, 1, true);
		U.rect(x - 2, yy - 2, W + 4, 10, Line);
		U.rect(x, yy, W, 6, hexColor("#3a1a20"));
		U.rect(x, yy, b ? W * std::max(0, b->hp) / b->max : 0, 6, hexColor("#d8322c"));
	}
}

/** Musepekeren: trådkors i spillet, pil i menyene. */
void Game::pointer()
{
	if (!hasMouse || (mode == Mode::Play && !mouseUsed)) return;
	const int x = fl(mouseX * U.W), y = fl(mouseY * U.H);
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

void Game::ui(double dt)
{
	endT = mode == Mode::End ? endT + dt : 0;
	U.clear();
	layout();
	const Mode before = mode;
	navigate();
	if (mode == Mode::Play) buttons.clear();
	else if (mode != before || in_.click || in_.accept) layout();
	const int L = U.W / 14, cy = U.H / 2, cx = U.W / 2;
	auto center = [&](int x, int y, const std::string& s, u32 c, int scale = 1, bool title = false) { U.text(x - U.textWidth(s, scale) / 2, y, s, c, scale, true, title); };

	if (mode == Mode::Menu)
	{
		U.text(L, cy - 150, "The Waking", Bright, 4, true, true);
		U.text(L, cy - 98, "Tower", Bright, 4, true, true);
		const ClassDef& C = classDef(save.cls);
		const int X = U.W * 73 / 100;
		center(X, cy + 126, C.name, Bright, 2);
		center(X, cy + 152, C.text, Text);
	}
	else if (mode == Mode::Records || mode == Mode::Settings)
	{
		if (fromPause || fromHub) R.dim(2);
		U.text(L, cy - 150, mode == Mode::Records ? "Records" : "Settings", Bright, 3, true, true);
		std::vector<std::pair<std::string, std::string>> rows;
		const Stats& s = save.stats;
		if (mode == Mode::Records)
		{
			const std::string de = top(s.deaths);
			rows = {{"Runs", std::to_string(s.runs)}, {"Victories", std::to_string(s.wins)}, {"Highest floor", s.best ? std::to_string(s.best) : "-"}, {"Enemies slain", std::to_string(total(s.kills))}, {"Time in the tower", mmss(s.time)}, {"Slain most by", de.empty() ? "-" : de}};
			for (const auto& q : {std::pair<const char*, const char*>{"Sword swings", "swings"}, {"Arrows shot", "arrows"}, {"Bolts cast", "bolts"}, {"Dashes", "dashes"}, {"Damage dealt", "damage"}, {"Steps taken", "steps"}}) { const auto it = s.count.find(q.second); rows.push_back({q.first, std::to_string(it == s.count.end() ? 0 : it->second)}); }
		}
		else rows = {{"Move", "WASD / left stick"}, {"Attack", "Left mouse / X"}, {"Dash", "Right mouse, Shift / A"}, {"Map and pause", "Tab, Esc / Start"}};
		int y = mode == Mode::Records ? cy - 98 : cy - 26;
		for (const auto& q : rows) { U.text(L, y, q.first, Dim, 1, true); U.text(L + 150, y, q.second, Text, 1, true); y += mode == Mode::Records ? 17 : 26; }
	}
	else if (mode == Mode::Play) hud();
	else if (mode == Mode::Pause)
	{
		R.dim(2);
		U.text(L, cy - 110, "Paused", Bright, 3, true, true);
		const int X = U.W * 64 / 100, w = U.W * 48 / 100, h = U.H * 60 / 100;
		center(X, cy - h / 2 - 42, F.name(), Bright, 2);
		if (!F.spec.hub) center(X, cy - h / 2 - 16, F.spec.goal == Goal::Boss ? std::string("Defeat ") + (F.spec.boss == Foe::Vokter ? "the " : "") + foeDef(F.spec.boss).name : goalText(F.spec.goal), Gold);
		map(X, cy + 10, 0, w, h);
		if (!F.spec.rules.empty()) center(X, cy + h / 2 + 22, ruleDef(F.spec.rules[0]).text, Dim);
		if (!run.lab) tower(U.W - L - 20, cy + 60);
	}
	else if (mode == Mode::End)
	{
		R.dim(2);
		center(cx, cy - 96, won ? (F.spec.boss == Foe::Klokkeren ? "The bell is silent" : "The way is open") : "You died", Bright, 4, true);
		center(cx, cy - 38, won ? (opened.empty() ? "For a moment you see the morning." : "A new door has opened: " + opened) : "Slain by " + cause + " on floor " + std::to_string(run.i + 1), Text);
		center(cx, cy - 16, std::to_string(total(run.kills)) + " slain in " + mmss(run.time), Dim);
	}
	for (size_t i = 0; i < buttons.size(); i++) drawButton(buttons[i], static_cast<int>(i) == focus);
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
