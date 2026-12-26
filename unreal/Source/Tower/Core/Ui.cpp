// GRENSESNITTET: menyer, HUD, kart, musepeker, lagring og statistikk. Alt tegnes som piksler over spillbildet.
#include "TowerCore.h"
#include <set>
#include <cstdio>
#include <sstream>

namespace tower
{
namespace
{
const u32 Text = hexColor("#f3e6c8"), Dim = hexColor("#a4937f"), Gold = hexColor("#ffd36a"), Bright = hexColor("#fff3d2"), Line = hexColor("#0b0610");
const u32 Teal = hexColor("#6af0d0"), Foe_ = hexColor("#f0503a");
enum Id { Start = 1, OpenRecords, OpenNews, OpenSettings, Quit, Prev, Next, VolAll, VolMusic, VolFx, VolAmb, OpenControls, Back, Resume, ToMenu, Again, Forget, EnterDoor, Stay, FirstSkill = 100 };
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

const std::vector<Release>& releases()
{
	static const std::vector<Release> l = {
		{"0.0.9", {"A new floor: The Endless Cells. Levers open cells and gates.", "Prisoners may join you, hide treasure or attack. Listen before you pull.", "The Bell Tower now draws four of five kinds of floor each run."}},
		{"0.0.8", {"Floors are built from twenty-eight rooms, each furnished in three ways.", "Every full floor hides a treasure room and a quiet room.", "Rooms come in many sizes, and pools lie open in the floor."}},
		{"0.0.7", {"The Warrior's blows stop common enemies before they strike.", "The Hunter keeps the bow raised between shots.", "Heroes draw their weapons as they enter the training room.", "Heroes keep their colors in bright light.", "Signs in the Hearth no longer cover your hero."}},
		{"0.0.6", {"A new Hunter, the Nightwood Ranger.", "Things you can use in the Hearth light up, with their name above them.", "A door asks before you go in, and light drifts out of it.", "Weapons are put away in the Hearth. The new crosshair turns red over an enemy.", "Chests stand straight and can be smashed. They always hold a soul.", "Enemies flinch when they are hit, and candles light without a hitch."}},
		{"0.0.5", {"New sound effects, and music in every part of the tower.", "The Hunter draws the bow before the arrow flies.", "Pots, crates and barrels can be smashed. Some of them hide a soul.", "Enemies no longer mark their attacks on the floor. Watch how they move.", "Doors and the light behind them are easier to tell apart.", "Progress follows you between versions, and is kept if you quit during a run."}},
		{"0.0.4", {"The Altar of Souls: spend souls on twenty skills.", "A larger Hearth with a training room.", "Ghouls, grave callers, grave guards and burning skulls.", "The way out of a floor is a chained door."}},
		{"0.0.3", {"The Hearth, a safe floor with three doors.", "The First Steps, a short tower for learning."}},
		{"0.0.2", {"Map, statistics and a simpler screen."}},
		{"0.0.1", {"The first version of the tower."}}};
	return l;
}

// ---------------------------------------------------------------- lagring: én linje per verdi
std::string Save::write() const
{
	std::ostringstream o;
	o << "version=" << std::max(version, SaveVersion) << "\nclass=" << static_cast<int>(cls) << "\nvolume=" << rnd(volume * 100) << "\nmusic=" << rnd(music * 100) << "\neffects=" << rnd(effects * 100) << "\nambience=" << rnd(ambience * 100) << "\nsouls=" << souls + pending << "\n";
	for (int c = 0; c < 3; c++)
	{
		const Talents& T = trees[static_cast<size_t>(c)];
		const std::string who = classDef(static_cast<Cls>(c)).id;
		for (int i = 0; i < TalentCount; i++) if (T.has(i)) o << "talent=" << T.price(i) << " " << who << " " << talentDefs(static_cast<Cls>(c))[static_cast<size_t>(i)].id << "\n";
		for (int i = 0; i < SlotCount; i++) if (T.slots[static_cast<size_t>(i)] >= 0) o << "slot=" << i << " " << who << " " << abilityDef(static_cast<Ability>(T.slots[static_cast<size_t>(i)])).talent << "\n";
	}
	for (const std::string& d : cleared) o << "cleared=1 " << d << "\n";
	if (hasGhost) o << "ghostdoor=" << ghostDoor << "\n";
	if (hasGhost) o << "ghost=" << ghostDepth << " " << static_cast<int>(ghostCls) << "\n";
	o << "runs=" << stats.runs << "\nwins=" << stats.wins << "\nbest=" << stats.best << "\ntime=" << static_cast<long long>(stats.time) << "\n";
	for (const auto& q : stats.kills) o << "kill=" << q.second << " " << q.first << "\n";
	for (const auto& q : stats.deaths) o << "slain=" << q.second << " " << q.first << "\n";
	for (const auto& q : stats.byClass) o << "played=" << q.second << " " << q.first << "\n";
	for (const auto& q : stats.count) o << "count=" << q.second << " " << q.first << "\n";
	for (const std::string& l : stats.log) o << "log=" << l << "\n";
	for (const std::string& l : foreign) o << l << "\n";
	return o.str();
}

void Save::read(const std::string& s)
{
	std::istringstream in(s);
	version = 0;
	std::set<std::string> old; int back = 0;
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
		if (k == "version") version = std::max(0, n);
		else if (k == "class") cls = static_cast<Cls>(clampi(n, 0, 2));
		else if (k == "mute") volume = n ? 0 : volume; // fra før lyden fikk trinnløs styrke
		else if (k == "volume") volume = clampi(n, 0, 100) / 100.;
		else if (k == "effects") effects = clampi(n, 0, 100) / 100.;
		else if (k == "music") music = clampi(n, 0, 100) / 100.;
		else if (k == "ambience") ambience = clampi(n, 0, 100) / 100.;
		else if (k == "souls") souls = std::max(0, n);
		else if (k == "skill")
		{
			// Treet fra før 0.1.0 finnes ikke lenger. Sjelene gis tilbake, én gang per ferdighet
			if (!oldSkillCost(rest)) foreign.push_back(l);
			else if (old.insert(rest).second) back += oldSkillCost(rest);
		}
		else if (k == "talent" || k == "slot")
		{
			std::istringstream w(rest); std::string who, id; w >> who >> id;
			bool known = false;
			for (int c = 0; c < 3; c++)
			{
				const Cls hero = static_cast<Cls>(c);
				const int i = who == classDef(hero).id ? talentIndex(hero, id) : -1;
				if (i < 0) continue;
				Talents& T = tree(hero);
				const TalentDef& d = talentDefs(hero)[static_cast<size_t>(i)];
				if (k == "talent") { known = true; T.add(hero, i, n); }
				else if (n >= 0 && n < SlotCount && T.has(i) && d.stat == Stat::Ability)
				{
					// Talentene står først i filen, så evnen har alt fått en plass. Den flyttes hit
					known = true;
					for (int& has_ : T.slots) if (has_ == d.amount) has_ = T.slots[static_cast<size_t>(n)];
					T.slots[static_cast<size_t>(n)] = d.amount;
				}
			}
			if (!known) foreign.push_back(l);
		}
		else if (k == "ghost") { hasGhost = true; ghostDepth = clampi(n, 0, 3); ghostCls = static_cast<Cls>(rest == "1" ? 1 : rest == "2" ? 2 : 0); }
		else if (k == "ghostdoor") ghostDoor = n;
		else if (k == "cleared") { if (!done(rest)) cleared.push_back(rest); }
		else if (k == "runs") stats.runs = n;
		else if (k == "wins") stats.wins = n;
		else if (k == "best") stats.best = n;
		else if (k == "time") stats.time = n;
		else if (k == "kill") stats.kills[rest] = n;
		else if (k == "slain") stats.deaths[rest] = n;
		else if (k == "count") stats.count[rest] = n;
		else if (k == "played") stats.byClass[rest] = n;
		else if (k == "log") { if (stats.log.size() < 100) stats.log.push_back(v); }
		else if (foreign.size() < 5000) foreign.push_back(l);
	}
	souls += back;
	// Lagringer fra før dørene fantes: en seier teller som at tårnet er klart
	if (stats.wins > 0 && cleared.empty()) cleared = {"steps", "bell"};
}

/** Sjelene fra runden blir helten sine. */
void Game::bank()
{
	save.souls += run.souls; run.paid = true; save.pending = 0;
}

void Game::keep()
{
	if (!counts()) return;
	Stats& s = save.stats;
	s.time += run.time;
	s.count[std::string("time.hero.") + classDef(run.cls).id] += static_cast<int>(run.time);
	for (const auto& q : run.kills) s.kills[q.first] += q.second;
}

void Game::record(bool w)
{
	Stats& s = save.stats;
	bank();
	if (!counts()) { saveDirty = true; return; }
	keep();
	s.runs++; s.wins += w;
	s.best = std::max(s.best, run.loop * 5 + run.i + 1);
	s.byClass[classDef(run.cls).id]++;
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
		add(Start, "Enter the tower"); add(OpenRecords, "Records"); add(OpenNews, "What's New"); add(OpenSettings, "Settings"); add(Quit, "Quit");
		const int X = U.W * 73 / 100, Y = cy + 126;
		buttons.push_back({Prev, X - 88, Y, 16, 20, "", 2});
		buttons.push_back({Next, X + 72, Y, 16, 20, "", 2});
	}
	else if (mode == Mode::Settings)
	{
		y = cy - 78;
		for (const auto& q : {std::pair<int, double>{VolAll, save.volume}, {VolMusic, save.music}, {VolFx, save.effects}, {VolAmb, save.ambience}})
		{
			add(q.first, q.first == VolAll ? "Volume" : q.first == VolMusic ? "Music" : q.first == VolFx ? "Effects" : "Ambience");
			buttons.back().value = q.second; buttons.back().w = 330; y += 6;
		}
		y += 8;
		add(OpenControls, "Controls"); add(Back, "Back");
	}
	else if (mode == Mode::Records || mode == Mode::News || mode == Mode::Controls) { y = U.H - 40; add(Back, "Back"); }
	else if (mode == Mode::Skills)
	{
		// Hele treet vises, med røttene i midten. Det strekkes i bredden der det er plass
		const double sy = (U.H - 78) / 14.9, sx = std::min(sy * 1.6, (U.W - L - 236) / 14.9);
		const int s = 15, mx = L + rnd(sx * 7.45), my = 50 + rnd(sy * 7.45);
		for (int i = 0; i < TalentCount; i++) { const TalentDef& d = talentDefs(save.cls)[static_cast<size_t>(i)]; buttons.push_back({FirstSkill + i, mx + rnd(d.x * sx) - s / 2, my + rnd(d.y * sy) - s / 2, s, s, "", 1}); }
		x = U.W - 200; y = U.H - 40;
		if (save.tree(save.cls).spent()) { add(Back, "Back"); const std::string f = "Forget all"; buttons.push_back({Forget, U.W - 24 - U.textWidth(f), U.H - 34, U.textWidth(f), 10, f, 1}); }
		else add(Back, "Back");
	}
	else if (mode == Mode::Ask)
	{
		const int left = (U.W - AskW) / 2 + 24, w = (AskW - 60) / 2, top_ = (U.H - AskH) / 2 + 104;
		buttons.push_back({EnterDoor, left, top_, w, 26, "Enter", 1}); buttons.push_back({Stay, left + w + 12, top_, w, 26, "Stay", 1});
	}
	else if (mode == Mode::Pause) { y = cy - 44; add(Resume, "Resume"); add(OpenSettings, "Settings"); add(ToMenu, F.spec.hub ? "Main menu" : "Return to the Hearth"); }
	else if (mode == Mode::End) { middle = true; x = U.W / 2; y = cy + 34; if (won) add(ToMenu, "Return to the Hearth"); add(Again, won ? "Climb again" : "Try again"); if (!won) add(ToMenu, "Return to the Hearth"); }
	if (focus < 0 || focus >= static_cast<int>(buttons.size())) focus = 0;
}

void Game::press(int id, int)
{
	auto go = [&](Mode m) { mode = m; focus = 0; };
	if (id >= FirstSkill) { learn(id - FirstSkill); return; }
	audio.play(Sfx::Click);
	switch (id)
	{
	case Prev: case Next: save.cls = static_cast<Cls>((static_cast<int>(save.cls) + (id == Next ? 1 : 2)) % 3); setHero(save.cls); saveDirty = true; break;
	case Start: enterHub(); break;
	case OpenRecords: go(Mode::Records); break;
	case OpenNews: go(Mode::News); break;
	case OpenSettings: fromPause = mode == Mode::Pause; go(Mode::Settings); break;
	case OpenControls: go(Mode::Controls); break;
	case Forget: save.forget(save.cls); saveDirty = true; setHero(save.cls); focus = 0; break;
	case Quit: quit = true; break;
	case Back:
		if (mode == Mode::Controls) { go(Mode::Settings); break; }
		if (mode == Mode::Skills) { go(Mode::Play); break; }
		go(fromPause ? Mode::Pause : fromHub ? Mode::Play : Mode::Menu); fromPause = fromHub = false; break;
	case Resume: pause(false); break;
	case ToMenu:
		// En runde som forlates, teller ikke som runde, men det som er gjort, blir med i statistikken
		if (mode == Mode::Pause && !run.lab) { bank(); keep(); saveDirty = true; }
		if (F.spec.hub) showMenu(); else enterHub();
		break;
	case Again: again(); break;
	case Stay: go(Mode::Play); break;
	case EnterDoor: go(Mode::Play); leave(asking); break;
	default: break;
	}
}

void Game::slide(int id, double v)
{
	v = clampd(v, 0, 1);
	(id == VolAll ? save.volume : id == VolMusic ? save.music : id == VolFx ? save.effects : save.ambience) = v;
	volumes(); saveDirty = true;
}

void Game::navigate()
{
	if (buttons.empty() || (mode == Mode::End && endT < .5)) return; // så et siste slag ikke velger noe på dødsskjermen
	const int mx = fl(mouseX * viewW * pixelScale / textScale), my = fl(mouseY * viewH * pixelScale / textScale);
	if (!in_.attackByMouse) drag = 0;
	for (const Button& b : buttons) if (drag == b.id && b.value >= 0) { const double v = (mx - b.x - 130) / 160.; if (std::fabs(v - b.value) > .004) slide(b.id, v); return; }
	int over_ = -1;
	for (size_t i = 0; i < buttons.size(); i++) { const Button& b = buttons[i]; if (mx >= b.x - 8 && my >= b.y - 5 && mx < b.x + b.w + 8 && my < b.y + b.h + 5 && (b.id < FirstSkill || (mx >= b.x - 2 && my >= b.y - 2 && mx < b.x + b.w + 2 && my < b.y + b.h + 2))) over_ = static_cast<int>(i); }
	const int list = static_cast<int>(buttons.size()) - (mode == Mode::Menu ? 2 : 0); // pilene ved klassen er bare for musen
	if (over_ >= 0 && over_ < list && (in_.mouseMoved || in_.click)) focus = over_;
	if (in_.click && over_ >= 0 && buttons[static_cast<size_t>(over_)].value >= 0) { drag = buttons[static_cast<size_t>(over_)].id; if (mx > buttons[static_cast<size_t>(over_)].x + 120) slide(drag, (mx - buttons[static_cast<size_t>(over_)].x - 130) / 160.); return; }
	if (Button& b = buttons[static_cast<size_t>(focus)]; b.value >= 0 && (in_.left || in_.right)) { slide(b.id, std::round(b.value * 10 + (in_.right ? 1 : -1)) / 10); audio.play(Sfx::Click); return; }
	if (mode == Mode::Skills && (in_.left || in_.right || in_.up || in_.down) && !in_.click)
	{
		// Nærmeste valg i den retningen
		const Button& b = buttons[static_cast<size_t>(focus)];
		const int dx = in_.right - in_.left, dy = in_.down - in_.up;
		int best = focus; double bd = 1e9;
		for (size_t i = 0; i < buttons.size(); i++) { const double x = buttons[i].x - b.x, y = buttons[i].y - b.y, a = x * dx + y * dy, c = std::fabs(x * dy) + std::fabs(y * dx); if (a > 4 && a + c * 2.5 < bd) { bd = a + c * 2.5; best = static_cast<int>(i); } }
		if (best != focus) { focus = best; audio.play(Sfx::Click); }
		return;
	}
	if (in_.click) { if (over_ >= 0) press(buttons[static_cast<size_t>(over_)].id); return; }
	if (in_.accept) { press(buttons[static_cast<size_t>(focus)].id); return; }
	if (mode == Mode::Ask && in_.use) { press(EnterDoor); return; }
	if (in_.back) { if (mode == Mode::Ask) press(Stay); else if (mode == Mode::Records || mode == Mode::News || mode == Mode::Settings || mode == Mode::Controls || mode == Mode::Skills) press(Back); else if (mode == Mode::Pause) press(Resume); return; }
	if (mode == Mode::Menu && (in_.left || in_.right)) { press(in_.right ? Next : Prev); return; }
	const int d = clampi(in_.down - in_.up + (mode == Mode::Ask ? in_.right - in_.left : 0), -1, 1);
	if (d) { focus = (focus + d + list) % list; audio.play(Sfx::Click); }
}

void Game::drawButton(const Button& b, bool hot)
{
	const int mx = fl(mouseX * viewW * pixelScale / textScale), my = fl(mouseY * viewH * pixelScale / textScale);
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
	if (b.id >= FirstSkill) return; // tegnes av skillTree
	U.text(b.x, b.y, b.label, hot ? Gold : Text, b.scale, true);
	if (b.value >= 0)
	{
		const int X = b.x + 130, w = 160, k = X + rnd(b.value * w);
		U.rect(X - 2, b.y + 6, w + 4, 8, Line);
		U.rect(X, b.y + 8, w, 4, hexColor("#4a3b44"));
		U.rect(X, b.y + 8, k - X, 4, hot ? Gold : hexColor("#c2955f"));
		U.rect(k - 5, b.y, 10, 20, Line);
		U.rect(k - 3, b.y + 2, 6, 16, hot ? Bright : Text);
		U.text(X + w + 14, b.y + 5, std::to_string(rnd(b.value * 100)), hot ? Bright : Dim, 1, true);
	}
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
	std::string line;
	if (run.door == 0 && cardT <= 0)
	{
		if (!run.moved) line = "WASD to move";
		else if (run.i == 0 && !run.struck) line = "Left mouse button to strike";
		else if (run.i == 1 && !run.dashed) line = "Right mouse button or Shift to dash away from a blow";
	}
	const int ty = U.H - 74;
	if (!line.empty()) U.text((U.W - U.textWidth(line)) / 2, ty + 28, line, Gold, 1, true);
	if (F.spec.hub) { hearth(); return; }
	if (!F.bars.empty()) { murmurs(); hearth(); }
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
	const int w = p.max * 24 - 3, ready = rnd(w * (1 - clampd(p.dcd / (dashCool(p)), 0, 1)));
	U.rect(M - 2, y + 26, w + 4, 8, Line);
	U.rect(M, y + 28, w, 4, hexColor("#3a2f3e"));
	U.rect(M, y + 28, ready, 4, ready == w ? hexColor("#8fd8f0") : hexColor("#4f7f96"));

	abilities();
	const int mw = 150, mh = 90, mx = U.W - M - mw / 2;
	map(mx, M + mh / 2, 1, mw, mh);
	std::string goal;
	switch (F.spec.goal) { case Goal::Sjeler: goal = "Souls"; break; case Goal::Lys: goal = "Candles"; break; case Goal::Nokkel: goal = "Find the key"; break; default: break; }
	if (open) goal = "Door open";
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

/** Musepekeren: trådkors der man kan slåss, rødt over en fiende. Ellers pil, og hånd over det som kan trykkes på. */
void Game::pointer()
{
	if (!hasMouse || (mode == Mode::Play && !mouseUsed)) return;
	const int x = fl(mouseX * viewW * pixelScale / textScale), y = fl(mouseY * viewH * pixelScale / textScale);
	if (mode == Mode::Play && !peaceful())
	{
		const int gap = p.hit > .5 ? 8 : 6;
		const u32 c = aimed ? hexColor("#ff5038") : Bright;
		for (const int g : {1, 0})
		{
			auto bar = [&](int a, int b, int w, int h) { U.rect(x + a - g, y + b - g, w + g * 2, h + g * 2, g ? Line : c); };
			bar(-1, -1, 2, 2);
			if (!aimed) { bar(-1, -gap - 6, 2, 6); bar(-1, gap, 2, 6); bar(-gap - 6, -1, 6, 2); bar(gap, -1, 6, 2); continue; }
			const int r = gap + 5;
			for (const int a : {-1, 1}) for (const int b : {-1, 1}) { bar(a < 0 ? -r : r - 6, b < 0 ? -r : r - 2, 6, 2); bar(a < 0 ? -r : r - 2, b < 0 ? -r : r - 6, 2, 6); }
		}
		return;
	}
	static const char* const Arrow[] = {"#", "##", "#o#", "#oo#", "#ooo#", "#oooo#", "#ooooo#", "#oooooo#", "#ooooooo#", "#oooooooo#", "#ooooo#####", "#oo#xo#", "#o#.#xo#", "##..#xo#", "#....#xo#", ".....###"};
	static const char* const Hand[] = {"....##", "...#oo#", "...#oo#", "...#oo#", "...#oo###", "...#oo#oo###", "...#oo#oo#oo##", ".###oo#oo#oo#o#", "#oo#oooooooo#o#", "#ooooooooooooo#", ".#oooooooooooo#", "..#ooooooooooo#", "..#oooooooooo#", "...#xxxxxxxx#", "...#xxxxxxxx#", "...##########"};
	bool hand = mode == Mode::Play && hover >= 0;
	for (const Button& b : buttons) hand |= x >= b.x - 8 && y >= b.y - 5 && x < b.x + b.w + 8 && y < b.y + b.h + 5;
	for (int b = 0; b < 16; b++)
	{
		const char* row = (hand ? Hand : Arrow)[b];
		for (int a = 0; row[a]; a++) if (row[a] != '.') U.rect(x + a - (hand ? 4 : 0), y + b, 1, 1, row[a] == '#' ? Line : row[a] == 'x' ? hexColor(hand ? "#c08a3c" : "#b09a86") : hexColor(hand ? "#ffe9b0" : "#f3e6c8"));
	}
}

/** Rekordene: fire store tall, to lister, og alle fiendene du har slått på rekke. */
void Game::records()
{
	R.dim(1);
	const Stats& s = save.stats;
	const int L = U.W / 14, w = U.W - 2 * L;
	U.text(L, 18, "Records", Bright, 3, true, true);
	auto n = [&](const char* k) { const auto it = s.count.find(k); return it == s.count.end() ? 0 : it->second; };
	auto line = [&](int x, int y, int W_) { U.rect(x, y, W_, 2, hexColor("#5a4550")); };
	const std::pair<const char*, std::string> big[] = {{"Runs", std::to_string(s.runs)}, {"Victories", std::to_string(s.wins)}, {"Enemies slain", std::to_string(total(s.kills))}, {"Time in the tower", mmss(s.time)}};
	for (int i = 0; i < 4; i++) { const int x = L + i * w / 4; U.text(x, 62, big[i].second, Gold, 3, true); U.text(x, 98, big[i].first, Dim, 1, true); }
	line(L, 118, w);
	const std::string de = top(s.deaths);
	const std::pair<const char*, std::string> list[2][5] = {
		{{"Sword swings", std::to_string(n("swings"))}, {"Arrows shot", std::to_string(n("arrows"))}, {"Bolts cast", std::to_string(n("bolts"))}, {"Damage dealt", std::to_string(n("damage"))}, {"Hits taken", std::to_string(n("hits taken"))}},
		{{"Souls gathered", std::to_string(n("souls"))}, {"Candles lit", std::to_string(n("candles"))}, {"Things broken", std::to_string(n("broken"))}, {"Steps taken", std::to_string(n("steps"))}, {"Slain most by", de.empty() ? "-" : de}}};
	for (int c = 0; c < 2; c++)
		for (int i = 0; i < 5; i++)
		{
			const int x = L + c * w / 2, y = 128 + i * 16;
			U.text(x, y, list[c][i].first, Text, 1, true);
			U.text(x + 124, y, list[c][i].second, Bright, 1, true);
		}
	line(L, 212, w);
	// Fiendene står på rekke. De du ikke har slått ennå, er bare skygger.
	static const Foe row[] = {Foe::Skjelett, Foe::Bueskytter, Foe::Gast, Foe::Skalle, Foe::Vakt, Foe::Druknet, Foe::Gjenferd, Foe::Kaller, Foe::Vokter, Foe::Klokkeren};
	const int count = 10, feet = U.H - 68, mx = fl(mouseX * viewW * pixelScale / textScale), my = fl(mouseY * viewH * pixelScale / textScale);
	static const double At[] = {.04, .13, .22, .305, .395, .49, .58, .67, .79, .94}; // sjefene er brede
	std::string name = "Defeat enemies to see them here.";
	int seenN = 0;
	for (int i = 0; i < count; i++)
	{
		const FoeDef& D = foeDef(row[i]);
		const auto it = s.kills.find(D.id);
		const int k = it == s.kills.end() ? 0 : it->second, x = L + rnd(w * At[i]);
		seenN += k > 0;
		const Sheet& S = assets.sheets.at(D.id);
		const bool hot = hasMouse && std::abs(mx - x) < (i < 8 ? w / 22 : w / 14) && my > 214 && my < U.H - 50;
		R.still(S, R.frame(S, k && hot ? "walk" : "idle", .785, k ? fl(uiT * (hot ? 9 : 3.2) + i) % (hot ? 8 : 4) : 0), rnd(x * static_cast<double>(textScale) / pixelScale + R.subX), rnd(feet * static_cast<double>(textScale) / pixelScale + R.subY), k == 0);
		const std::string v = k ? std::to_string(k) : "?";
		U.text(x - U.textWidth(v) / 2, feet + 8, v, hot ? Gold : k ? Bright : Dim, 1, true);
		if (hot) name = k ? D.name + std::string(", slain ") + std::to_string(k) : "Not met yet";
	}
	if (seenN && name[0] == 'D') name = std::to_string(seenN) + " of " + std::to_string(count) + " enemies met";
	U.text(U.W - L - U.textWidth(name), U.H - 34, name, Dim, 1, true);
}

/** Ikon på 9 x 9 ruter: # mørk, a hovedfarge, b lys. */
void Game::icon(int x, int y, const char* s, int scale, u32 main, bool lit_)
{
	for (int k = 0; k < 81; k++)
	{
		if (s[k] == '.') continue;
		const u32 on = s[k] == '#' ? Line : s[k] == 'b' ? Bright : main, off = s[k] == '#' ? hexColor("#120c12") : s[k] == 'b' ? hexColor("#8b7467") : hexColor("#54434a");
		U.rect(x + k % 9 * scale, y + k / 9 * scale, scale, scale, lit_ ? on : off);
	}
}

static const char* const CastKeys[] = {"Q", "R", "F"};
static const char* const CastPad[] = {"LB", "LT", "RT"};

/** Evnene på tastene, ved siden av hjertene. Det mørke feltet synker når evnen snart er klar. */
void Game::abilities()
{
	const Talents& T = save.tree(p.cls);
	int x = 16 + p.max * 24 + 14;
	for (int i = 0; i < SlotCount; i++)
	{
		const int id = T.slots[static_cast<size_t>(i)];
		if (id < 0) continue;
		const Ability a = static_cast<Ability>(id);
		const TalentDef& d = talentDefs(p.cls)[static_cast<size_t>(talentIndex(p.cls, abilityDef(a).talent))];
		const double left = p.cool[static_cast<size_t>(id)];
		const int y = U.H - 52, s = 31, shade = rnd(s * clampd(left / std::max(.01, coolOf(p, a)), 0, 1));
		U.rect(x - 4, y - 4, s + 8, s + 8, Line);
		U.rect(x - 2, y - 2, s + 4, s + 4, left > 0 ? hexColor("#4a3b44") : Gold);
		U.rect(x, y, s, s, hexColor("#33222c"));
		icon(x + 2, y + 2, d.icon, 3, branchDef(d.branch).color, left <= 0);
		if (shade > 0) for (int row = 0; row < shade; row += 2) U.rect(x, y + row, s, 1, Line);
		const std::string k = padUsed ? CastPad[i] : CastKeys[i];
		U.text(x + (s - U.textWidth(k)) / 2, y + s + 6, k, left > 0 ? Dim : Bright, 1, true);
		x += s + 12;
	}
}

void Game::skillTree()
{
	R.dim(1);
	const int L = U.W / 14;
	const std::vector<TalentDef>& D = talentDefs(save.cls);
	const Talents& T = save.tree(save.cls);
	const std::string title = classDef(save.cls).name;
	U.text(L, 14, title + " talents", Bright, 2, true, true);
	const std::string have = std::to_string(save.souls) + " souls";
	U.text(U.W - 24 - U.textWidth(have, 2), 14, have, Teal, 2, true);
	auto node = [&](int i) -> const Button* { for (const Button& b : buttons) if (b.id == FirstSkill + i) return &b; return nullptr; };
	auto rope = [&](const Button& a, const Button& b, int w, u32 c)
	{
		const int x0 = a.x + a.w / 2, y0 = a.y + a.h / 2, x1 = b.x + b.w / 2, y1 = b.y + b.h / 2, n = std::max({1, std::abs(x1 - x0), std::abs(y1 - y0)});
		for (int k = 0; k <= n; k++) U.rect(x0 + (x1 - x0) * k / n - w / 2, y0 + (y1 - y0) * k / n - w / 2, w, w, c);
	};
	for (const int w : {5, 2})
		for (int i = 0; i < TalentCount; i++)
			for (const int q : D[static_cast<size_t>(i)].need)
				if (const Button *a = q < 0 ? nullptr : node(q), *b = node(i); a && b) rope(*a, *b, w, w == 5 ? Line : T.has(q) && T.has(i) ? branchDef(D[static_cast<size_t>(i)].branch).color : hexColor("#4a3b44"));
	for (size_t q = 0; q < buttons.size(); q++)
	{
		const Button& b = buttons[q];
		const int i = b.id - FirstSkill;
		if (i < 0) continue;
		const TalentDef& d = D[static_cast<size_t>(i)];
		const u32 color = branchDef(d.branch).color;
		const bool hot = static_cast<int>(q) == focus, own = T.has(i), can = T.ready(save.cls, i), buy = can && save.souls >= d.cost;
		const int g = d.kind >= 2 ? 1 : 0; // evner og nøkler er litt større
		U.rect(b.x - 2 - g, b.y - 2 - g, b.w + 4 + g * 2, b.h + 4 + g * 2, hot ? Bright : Line);
		U.rect(b.x - g, b.y - g, b.w + g * 2, b.h + g * 2, own ? color : buy ? Gold : hexColor("#4a3b44"));
		U.rect(b.x + 1, b.y + 1, b.w - 2, b.h - 2, own ? hexColor("#33222c") : hexColor("#1c141c"));
		icon(b.x + 3, b.y + 3, d.icon, 1, color, own || can);
	}
	const int X = U.W - 200, i = buttons.empty() ? -1 : buttons[static_cast<size_t>(focus)].id - FirstSkill;
	int y = 52;
	if (i < 0) { for (const std::string& l : U.wrap("Every hero has a tree of their own. The souls are shared.", 176)) { U.text(X, y, l, Dim, 1, true); y += LineH + 2; } return; }
	const TalentDef& d = D[static_cast<size_t>(i)];
	const BranchDef& B = branchDef(d.branch);
	icon(X, y, d.icon, 3, B.color, true); y += 36;
	for (const std::string& l : U.wrap(d.name, 88)) { U.text(X, y, l, Bright, 2, true); y += 22; }
	y += 4;
	U.text(X, y, std::string(B.name) + ": " + B.text, B.color, 1, true);
	y += 20;
	for (const std::string& l : U.wrap(d.text, 176)) { U.text(X, y, l, Text, 1, true); y += LineH + 1; }
	y += 8;
	if (T.has(i))
	{
		U.text(X, y, "Learned", Teal, 1, true); y += 18;
		if (d.stat == Stat::Ability) for (int k = 0; k < SlotCount; k++) if (T.slots[static_cast<size_t>(k)] == d.amount) for (const std::string& l : U.wrap(std::string("On ") + (padUsed ? CastPad[k] : CastKeys[k]) + ". Choose again to move it.", 176)) { U.text(X, y, l, Gold, 1, true); y += LineH; }
		return;
	}
	U.text(X, y, std::to_string(d.cost) + " souls", save.souls >= d.cost ? Teal : Foe_, 2, true);
	y += 26;
	const std::string how = !T.ready(save.cls, i) ? "Learn the one before it first." : save.souls < d.cost ? "Not enough souls yet." : std::string("Click or press ") + (padUsed ? "A" : "Enter") + " to learn.";
	for (const std::string& l : U.wrap(how, 176)) { U.text(X, y, l, T.ready(save.cls, i) && save.souls >= d.cost ? Gold : Dim, 1, true); y += LineH; }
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
		U.text(L, cy - 150, GameTitle[0], Bright, 4, true, true);
		U.text(L, cy - 98, GameTitle[1], Bright, 4, true, true);
		U.text(L, U.H - 24, std::string("Version ") + GameVersion, Dim, 1, true);
		const ClassDef& C = classDef(save.cls);
		const int X = U.W * 73 / 100;
		center(X, cy + 126, C.name, Bright, 2);
		center(X, cy + 152, C.text, Text);
	}
	else if (mode == Mode::News)
	{
		U.text(L, cy - 150, "What's New", Bright, 3, true, true);
		int y = cy - 104;
		for (const Release& r : releases())
		{
			if (y + 24 + static_cast<int>(r.news.size()) * 14 > U.H - 48) break;
			U.text(L, y, std::string("Version ") + r.version, r.version == releases()[0].version ? Gold : Dim, 2, true);
			y += 24;
			for (const char* q : r.news) { U.text(L, y, std::string("- ") + q, Text, 1, true); y += 14; }
			y += 10;
		}
	}
	else if (mode == Mode::Settings || mode == Mode::Controls)
	{
		if (fromPause || fromHub) R.dim(2);
		U.text(L, cy - 150, mode == Mode::Settings ? "Settings" : "Controls", Bright, 3, true, true);
		if (mode == Mode::Controls)
		{
			const char* rows[][3] = {{"", "Keyboard and mouse", "Controller"}, {"Move", "WASD or arrows", "Left stick"}, {"Attack", "Left mouse or Space", "X"}, {"Dash", "Right mouse or Shift", "A"}, {"Abilities", "Q, R and F", "LB, LT and RT"}, {"Use", "E", "Y"}, {"Map and pause", "Tab or Esc", "Start"}};
			int y = cy - 92;
			for (const auto& q : rows) { const bool h = !q[0][0]; U.text(L, y, q[0], Text, 1, true); U.text(L + 130, y, q[1], h ? Dim : Gold, 1, true); U.text(L + 310, y, q[2], h ? Dim : Gold, 1, true); y += 26; }
		}
	}
	else if (mode == Mode::Records) records();
	else if (mode == Mode::Skills) skillTree();
	else if (mode == Mode::Play && arriving()) drawArrival();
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
		center(cx, cy - 16, std::to_string(total(run.kills)) + " slain in " + mmss(run.time) + (run.souls ? ",  " + std::to_string(run.souls) + " souls gathered" : ""), run.souls ? Teal : Dim);
	}
	if (mode == Mode::Ask) ask();
	else for (size_t i = 0; i < buttons.size(); i++) drawButton(buttons[i], static_cast<int>(i) == focus);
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
