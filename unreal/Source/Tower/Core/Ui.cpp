// GRENSESNITTET: menyer, HUD, lagring og statistikk. Alt tegnes i de samme pikslene som spillet.
#include "TowerCore.h"
#include <cstdio>
#include <sstream>

namespace tower
{
namespace
{
const u32 Text = hexColor("#f3e6c8"), Dim = hexColor("#b8a58f"), Gold = hexColor("#ffd36a"), Bright = hexColor("#fff3d2"), Line = hexColor("#0b0610");
const u32 Stone = hexColor("#3a2f45"), Hi = hexColor("#6b5a78"), Lo = hexColor("#1f1728"), Deep = hexColor("#140c1c");
enum Id { Class0 = 1, Class1, Class2, Start, OpenLab, OpenStats, OpenControls, Mute, Quit, LabTheme, LabRule, LabGoal, LabLayout, LabGo, Back, Resume, ToMenu, Again };
constexpr int ColumnW = 300, LineH = 14;
enum Style { Plain, Go, Choice, Pick };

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
	if (hasGhost) o << "ghost=" << ghostDepth << " " << static_cast<int>(ghostCls) << "\n";
	o << "runs=" << stats.runs << "\nwins=" << stats.wins << "\nbest=" << stats.best << "\ntime=" << static_cast<long long>(stats.time) << "\n";
	for (const auto& q : stats.kills) o << "kill=" << q.second << " " << q.first << "\n";
	for (const auto& q : stats.deaths) o << "death=" << q.second << " " << q.first << "\n";
	for (const auto& q : stats.byClass) o << "played=" << q.second << " " << q.first << "\n";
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
		else if (k == "runs") stats.runs = n;
		else if (k == "wins") stats.wins = n;
		else if (k == "best") stats.best = n;
		else if (k == "time") stats.time = n;
		else if (k == "kill") stats.kills[rest] = n;
		else if (k == "death") stats.deaths[rest] = n;
		else if (k == "played") stats.byClass[rest] = n;
		else if (k == "log" && stats.log.size() < 100) stats.log.push_back(v);
	}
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
	o << classDef(run.cls).id << " frø " << run.seed << " runde " << run.loop + 1 << " etasje " << run.i + 1 << " " << F.theme().id << " " << mmss(run.time) << " felt " << total(run.kills) << " skade " << run.dealt << " dyttet " << run.pushed << " " << (w ? "seier" : cause);
	s.log.insert(s.log.begin(), o.str());
	if (s.log.size() > 100) s.log.resize(100);
	saveDirty = true;
}

void Game::endScreen(bool w)
{
	won = w; mode = Mode::End; cardT = 0; focus = 0;
	saveDirty = true;
}

// ---------------------------------------------------------------- knapper
void Game::layout()
{
	buttons.clear();
	auto add = [&](int id, int x, int y, int w, int h, const std::string& label, const std::string& sub = "", int style = Plain, bool selected = false) { buttons.push_back({id, x, y, w, h, label, sub, style, selected}); };
	const int L = U.W / 22, cx = U.W / 2, cy = U.H / 2;
	if (mode == Mode::Menu)
	{
		const int y = cy - 66;
		for (int i = 0; i < 3; i++) { const ClassDef& C = classDef(static_cast<Cls>(i)); add(Class0 + i, L + i * 102, y, 96, 42, C.name, C.weapon, Choice, save.cls == static_cast<Cls>(i)); }
		add(Start, L, y + 108, ColumnW, 38, "Våkn opp", "", Go);
		add(OpenLab, L, y + 154, 147, 26, "Etasjeverksted");
		add(OpenStats, L + 153, y + 154, 147, 26, "Statistikk");
		add(OpenControls, L, y + 186, 147, 26, "Kontroller");
		add(Mute, L + 153, y + 186, 70, 26, save.mute ? "Lyd av" : "Lyd på");
		add(Quit, L + 229, y + 186, 71, 26, "Avslutt");
	}
	else if (mode == Mode::Lab)
	{
		const int y = cy - 92;
		add(LabTheme, L, y, ColumnW, 26, "Tema", themeDef(static_cast<Theme>(labTheme)).name, Pick);
		add(LabRule, L, y + 32, ColumnW, 26, "Lov", labRule < 4 ? ruleDef(static_cast<Rule>(labRule)).name : "Ingen", Pick);
		add(LabGoal, L, y + 64, ColumnW, 26, "Mål", goalText(static_cast<Goal>(labGoal)), Pick);
		add(LabLayout, L, y + 96, ColumnW, 26, "Planløsning", labLayout ? layoutName(static_cast<Layout>(labLayout - 1)) : "Tilfeldig", Pick);
		add(LabGo, L, y + 136, ColumnW, 38, "Bygg og spill", "", Go);
		add(Back, L, y + 182, 147, 26, "Tilbake");
	}
	else if (mode == Mode::Stats || mode == Mode::Controls) add(Back, L, cy + 100, 147, 26, "Tilbake");
	else if (mode == Mode::Pause) { add(Resume, cx - 134, cy, 130, 34, "Fortsett", "", Go); add(ToMenu, cx + 4, cy, 130, 34, "Til start"); add(Mute, cx - 134, cy + 42, 130, 26, save.mute ? "Lyd av" : "Lyd på"); add(Quit, cx + 4, cy + 42, 130, 26, "Avslutt"); }
	else if (mode == Mode::End) { add(Again, cx - 134, cy + 44, 130, 34, won && !run.lab ? "Stig videre" : "Prøv igjen", "", Go); add(ToMenu, cx + 4, cy + 44, 130, 34, "Til start"); }
	const int first = mode == Mode::Menu ? 3 : 0;
	if (focus < 0 || focus >= static_cast<int>(buttons.size())) focus = first;
}

void Game::press(int id, int dir)
{
	auto cycle = [&](int& v, int n) { v = ((v + dir) % n + n) % n; };
	auto go = [&](Mode m, int f) { mode = m; focus = f; };
	audio.play(Sfx::Click);
	switch (id)
	{
	case Class0: case Class1: case Class2: save.cls = static_cast<Cls>(id - Class0); setHero(save.cls); saveDirty = true; break;
	case Start: startRun(0); break;
	case OpenLab: go(Mode::Lab, 4); break;
	case OpenStats: go(Mode::Stats, 0); break;
	case OpenControls: go(Mode::Controls, 0); break;
	case Mute: save.mute = !save.mute; audio.setMute(save.mute); saveDirty = true; break;
	case Quit: quit = true; break;
	case LabTheme: cycle(labTheme, 4); labRule = labTheme; labGoal = static_cast<int>(themeDef(static_cast<Theme>(labTheme)).goals[0]); break;
	case LabRule: cycle(labRule, 5); break;
	case LabGoal: cycle(labGoal, 3); break;
	case LabLayout: cycle(labLayout, 5); break;
	case LabGo:
	{
		Run r;
		FloorSpec s;
		s.theme = static_cast<Theme>(labTheme);
		if (labRule < 4) s.rules = {static_cast<Rule>(labRule)};
		s.goal = static_cast<Goal>(labGoal); s.layout = labLayout - 1; s.seed = static_cast<u32>(rand() * 1e9); s.depth = 1;
		r.cls = save.cls; r.lab = true; r.plan = {s};
		begin(r);
		break;
	}
	case Back: go(Mode::Menu, 3); break;
	case Resume: pause(false); break;
	case ToMenu: showMenu(); break;
	case Again: again(); break;
	default: break;
	}
}

void Game::navigate()
{
	if (buttons.empty()) return;
	const int mx = fl(mouseX * U.W), my = fl(mouseY * U.H);
	int over_ = -1;
	for (size_t i = 0; i < buttons.size(); i++) { const Button& b = buttons[i]; if (mx >= b.x && my >= b.y && mx < b.x + b.w && my < b.y + b.h) over_ = static_cast<int>(i); }
	if (over_ >= 0 && (in_.mouseMoved || in_.click)) focus = over_;
	const Button cur = buttons[static_cast<size_t>(focus)];
	if (in_.click && over_ >= 0) { press(cur.id, cur.style == Pick && mx < cur.x + cur.w / 2 ? -1 : 1); return; }
	if (in_.accept) { press(cur.id); return; }
	if (in_.back) { if (mode == Mode::Lab || mode == Mode::Stats || mode == Mode::Controls) press(Back); else if (mode == Mode::Pause) press(Resume); return; }
	if (cur.style == Pick && (in_.left || in_.right)) { press(cur.id, in_.right ? 1 : -1); return; }
	const int dx = in_.right - in_.left, dy = in_.down - in_.up;
	if (!dx && !dy) return;
	double best = 1e9;
	int to = focus;
	for (size_t i = 0; i < buttons.size(); i++)
	{
		const Button& b = buttons[i];
		const double x = b.x + b.w / 2. - cur.x - cur.w / 2., y = b.y + b.h / 2. - cur.y - cur.h / 2., along = x * dx + y * dy, side = std::fabs(dx ? y : x);
		if (along <= 1 || (dx && side > 2)) continue;
		const double s = along * 3 + side;
		if (s < best) { best = s; to = static_cast<int>(i); }
	}
	if (to != focus) { focus = to; audio.play(Sfx::Click); }
	if (buttons[static_cast<size_t>(focus)].style == Choice && (dx || cur.style == Choice)) press(buttons[static_cast<size_t>(focus)].id);
}

/** Steinflate med lys kant oppe til venstre og avkuttede hjørner. */
void Game::panel(int x, int y, int w, int h, u32 stone, u32 hi, u32 lo)
{
	U.rect(x - 2, y, w + 4, h, Line); U.rect(x, y - 2, w, h + 4, Line);
	U.rect(x, y, w, h, stone);
	U.rect(x, y, w, 2, hi); U.rect(x, y, 2, h, hi);
	U.rect(x, y + h - 2, w, 2, lo); U.rect(x + w - 2, y + 2, 2, h - 2, lo);
}

void Game::drawButton(const Button& b, bool hot)
{
	u32 s = Stone, hi = Hi, lo = Lo, c = Text;
	if (b.style == Go) { s = hexColor(hot ? "#cc5526" : "#b8441f"); hi = hexColor("#f59a4a"); lo = hexColor("#6e2018"); c = Bright; }
	else if (b.selected) { s = hexColor("#7c5a2a"); hi = Gold; lo = hexColor("#4a2f1c"); c = Bright; }
	else if (hot) s = hexColor("#4c3f5a");
	if (hot) { U.rect(b.x - 4, b.y - 2, b.w + 8, b.h + 4, Bright); U.rect(b.x - 2, b.y - 4, b.w + 4, b.h + 8, Bright); }
	panel(b.x, b.y, b.w, b.h, s, hi, lo);
	if (b.style == Pick)
	{
		const int y = b.y + (b.h - 10) / 2;
		U.text(b.x + 10, y, b.label, Dim);
		U.text(b.x + b.w - 22 - U.textWidth(b.sub), y, b.sub, Bright);
		for (int i = 0; i < 5; i++) U.rect(b.x + b.w - 15 + i, b.y + b.h / 2 - 5 + i, 1, 10 - i * 2, Gold);
		return;
	}
	const bool two = !b.sub.empty();
	const int k = b.style == Go && b.w > 200 ? 2 : 1, y = b.y + (b.h - 10 * k - (two ? 16 : 0)) / 2;
	U.text(b.x + (b.w - U.textWidth(b.label, k)) / 2, y, b.label, c, k);
	if (two) U.text(b.x + (b.w - U.textWidth(b.sub)) / 2, y + 16, b.sub, b.selected ? hexColor("#ffe0a0") : Dim);
}

void Game::hud()
{
	static const char* Heart[] = {".##.##.", "#ab#aa#", "#baaaa#", "#aaaac#", ".#aac#.", "..#c#..", "...#..."};
	const ThemeDef& T = F.theme();
	U.text(14, 14, T.name, Bright, 2, true);
	for (int i = 0; i < p.max; i++)
		for (int b = 0; b < 7; b++)
			for (int a = 0; a < 7; a++)
			{
				const char k = Heart[b][a];
				const bool full = i < p.hp;
				if (k != '.') U.rect(14 + i * 24 + a * 3, 44 + b * 3, 3, 3, k == '#' ? hexColor(full ? "#1a0710" : "#6b5468") : !full ? hexColor("#1a0f1c") : hexColor(k == 'a' ? "#d8322c" : k == 'b' ? "#ffb08a" : "#8c1828"));
			}
	std::string goal = open ? "Gå gjennom porten" : goalText(F.spec.goal);
	if (!open && F.need > 1) goal += " " + std::to_string(std::min(got, F.need)) + "/" + std::to_string(F.need);
	U.text(14, 76, goal, Gold, 1, true);
	int y = 94;
	for (const Rule r : F.spec.rules) for (const std::string& l : U.wrap(ruleDef(r).text, 230)) { U.text(14, y, l, hexColor("#d8c6ac"), 1, true); y += LineH; }
	// Tårnet: én blokk per etasje, nederste først
	const int n = static_cast<int>(run.plan.size());
	for (int i = 0; i < n; i++)
	{
		const u32 c = themeDef(run.plan[static_cast<size_t>(i)].theme).flame;
		const bool now = i == run.i;
		const int w = now ? 34 : 26, h = 16, x = U.W - 34 - w / 2, yy = 18 + (n - 1 - i) * 22;
		if (now) U.rect(x - 4, yy - 4, w + 8, h + 8, c);
		panel(x, yy, w, h, now ? Stone : hexColor("#2a2033"), now ? Hi : hexColor("#4a3c56"), Lo);
		U.rect(x + w / 2 - 3, yy + 5, 6, 7, i <= run.i ? c : Line);
	}
	if (T.boss)
	{
		const Actor* b = boss();
		const int w = std::min(460, U.W * 7 / 10), x = (U.W - w) / 2, yy = U.H - 32;
		U.text((U.W - U.textWidth("Klokkeren", 2)) / 2, yy - 28, "Klokkeren", Bright, 2, true);
		panel(x, yy, w, 14, Deep, Lo, Stone);
		const int q = b ? std::max(1, (w - 8) * std::max(0, b->hp) / b->max) : 0;
		U.rect(x + 4, yy + 4, q, 2, hexColor("#ff7a4a"));
		U.rect(x + 4, yy + 6, q, 4, hexColor("#c8281f"));
	}
}

void Game::drawTestRing(double dt)
{
	ringT += dt;
	const u32 ramp[] = {hexColor("#7a2417"), hexColor("#cc5526"), hexColor("#f0a03c"), hexColor("#ffe9a8")};
	const int B = 3, step = static_cast<int>(ringT * 9);
	// Hver blokk langs kanten får en egen høyde, som skifter litt i utakt med naboene.
	auto height = [&](int i) { const u32 h = static_cast<u32>(i * 7 + (step + i * 5) / 3) * 2654435761u; return 2 + static_cast<int>((h >> 28) & 3); };
	auto side = [&](int length, int seed, auto put)
	{
		for (int i = 0; i * B < length; i++)
		{
			const int h = height(i + seed);
			for (int k = 0; k < h; k++) put(i * B, k * B, ramp[std::max(0, 3 - k - (h < 4 ? 1 : 0))]);
		}
	};
	side(U.W, 0, [&](int a, int d, u32 c) { U.rect(a, d, B, B, c); });
	side(U.W, 900, [&](int a, int d, u32 c) { U.rect(a, U.H - B - d, B, B, c); });
	side(U.H, 1800, [&](int a, int d, u32 c) { U.rect(d, a, B, B, c); });
	side(U.H, 2700, [&](int a, int d, u32 c) { U.rect(U.W - B - d, a, B, B, c); });
}

void Game::ui(double dt)
{
	U.clear();
	layout();
	const Mode before = mode;
	navigate();
	if (mode == Mode::Play) buttons.clear();
	else if (mode != before) layout();
	const int L = U.W / 22, cy = U.H / 2, cx = U.W / 2;
	auto center = [&](int y, const std::string& s, u32 c, int scale = 1, bool title = false) { U.text(cx - U.textWidth(s, scale) / 2, y, s, c, scale, true, title); };

	if (mode == Mode::Menu)
	{
		U.text(L, cy - 156, "Det våkne", Bright, 3, true, true);
		U.text(L, cy - 112, "tårnet", Bright, 3, true, true);
		const ClassDef& C = classDef(save.cls);
		int y = cy - 14;
		for (const std::string& l : U.wrap(std::string(C.text) + " " + std::to_string(C.hp) + " liv.", ColumnW)) { U.text(L, y, l, hexColor("#d8c6ac"), 1, true); y += LineH; }
	}
	else if (mode == Mode::Lab || mode == Mode::Stats || mode == Mode::Controls)
	{
		U.text(L, cy - 144, mode == Mode::Lab ? "Verksted" : mode == Mode::Stats ? "Statistikk" : "Kontroller", Bright, 3, true, true);
		std::vector<std::pair<std::string, std::string>> rows;
		const Stats& s = save.stats;
		if (mode == Mode::Stats)
		{
			const std::string cl = top(s.byClass), de = top(s.deaths);
			std::string name = "-";
			for (int i = 0; i < 3; i++) if (cl == classDef(static_cast<Cls>(i)).id) name = classDef(static_cast<Cls>(i)).name;
			rows = {{"Runder", std::to_string(s.runs)}, {"Klokkeren felt", std::to_string(s.wins)}, {"Høyeste etasje", s.best ? std::to_string(s.best) : "-"}, {"Fiender felt", std::to_string(total(s.kills))}, {"Tid i tårnet", mmss(s.time)}, {"Vanligste død", de.empty() ? "-" : de}, {"Mest brukt", name}};
		}
		else if (mode == Mode::Controls) rows = {{"Gå", "WASD, piler, venstre spak"}, {"Angrip", "Mus, mellomrom, X"}, {"Rull", "Shift, høyreklikk, A"}, {"Pause", "Esc, Start"}};
		if (!rows.empty()) panel(L, cy - 92, ColumnW, static_cast<int>(rows.size()) * 24 + 12, Lo, Stone, Deep);
		int y = cy - 79;
		for (const auto& q : rows) { U.text(L + 12, y, q.first, Dim); U.text(L + ColumnW - 12 - U.textWidth(q.second), y, q.second, Gold); y += 24; }
	}
	else hud();
	if (mode == Mode::Pause || mode == Mode::End) { R.dim(3, false); U.clear(); }
	if (mode == Mode::Pause) center(cy - 60, "Tårnet venter", Bright, 3, true);
	if (mode == Mode::End)
	{
		center(cy - 104, run.lab ? (won ? "Etasjen er klar" : "Du falt") : won ? "Klokken tier" : "Tårnet tok deg", Bright, 3, true);
		std::string s = won ? (run.lab ? "" : "For et øyeblikk ser du morgenen. Så bygger tårnet seg om, og lovene bytter etasje. ") : "Felt av " + cause + " i " + F.theme().name + ". " + (run.lab ? "" : "Skjelettet ditt blir igjen der. ");
		s += std::to_string(total(run.kills)) + " felt, " + mmss(run.time) + ".";
		int y = cy - 46;
		for (const std::string& l : U.wrap(s, 380)) { center(y, l, Text); y += LineH + 2; }
	}
	for (size_t i = 0; i < buttons.size(); i++) drawButton(buttons[i], static_cast<int>(i) == focus);
	if (cardT > 0 && mode == Mode::Play)
	{
		// Under helten, og over helten mot sjefen, der livslinjen står nederst.
		const int top = F.theme().boss ? cy - 66 : cy + 44;
		center(top, cardA, Bright, 3, true);
		int y = top + 46;
		for (const std::string& l : U.wrap(cardB, 380)) { center(y, l, Text); y += LineH + 2; }
	}
	if (testRing) drawTestRing(dt);
}
}
