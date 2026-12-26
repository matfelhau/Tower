// GRENSESNITTET: menyer, HUD, kart, musepeker, lagring og statistikk. Alt tegnes som piksler over spillbildet.
#include "Ui.h"
#include <set>
#include <sstream>

namespace tower
{
using namespace ink;

const std::vector<Release>& releases()
{
	static const std::vector<Release> l = {
		{"0.2.1", {"The Forge: sell gear, and upgrade it with gold and iron.", "The Rune Table trades one property of your gear for souls.", "Two Builds: switch talents, abilities and gear at the Stone of Deeds."}},
		{"0.2.0", {"Gear: enemies and chests drop it, and a boss always does. Press E to pick it up.", "Fill seven places with gear, and see it on your hero.", "Character shows what gets better or worse before you change anything.", "The Vault, behind the Altar Room, keeps it all. Dress any hero there.", "Die, and you lose only what you found on that climb."}},
		{"0.1.3", {"The Choirmaster: every blow lands on the beat. Silence the singers first.", "The Drowned Queen: the water rises. Find stones to stand on, or freeze it.", "Three bosses now share the top of the two hardest towers."}},
		{"0.1.2", {"The Horde: clear a locked room fast, and win a better chest.", "Killing Spree: keep killing without a pause to grow faster and earn more souls.", "The Journal holds every enemy, Echo and place you have met.", "Fire, magic and blasts now light up the room around them."}},
		{"0.1.1", {"The Endless Stair: a tower without a top, behind a door of its own in the Hearth.", "Nine Echoes make you stronger. Three of a kind wake something greater.", "The Bargain: take a curse, and gain two Echoes for it.", "The higher you climb, the more the dead have learned."}},
		{"0.1.0", {"Nine abilities, three for each hero, on Q, R and F.", "Every hero has a talent tree of their own, with sixty-four talents.", "Souls spent in the old tree are yours to spend again.", "A new window for hero, talents, bestiary, map, records and settings.", "A cleaner screen in the tower, with a map of the rooms around you.", "New settings: full screen, large text, screen shake, flashes and damage numbers."}},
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
	o << "version=" << std::max(version, SaveVersion) << "\nclass=" << static_cast<int>(cls) << "\nvolume=" << rnd(volume * 100) << "\nmusic=" << rnd(music * 100) << "\neffects=" << rnd(effects * 100) << "\nambience=" << rnd(ambience * 100) << "\nshake=" << rnd(shake * 100) << "\nflash=" << flash << "\nfadebar=" << fadeBar << "\nnumbers=" << numbers << "\nspree=" << spree << "\nlarge=" << large << "\nsouls=" << bounded(static_cast<long long>(souls) + pending) << "\ngold=" << gold << "\niron=" << iron << "\n";
	for (int c = 0; c < 3; c++)
	{
		const Builds& b = builds[static_cast<size_t>(c)]; const std::string who = classDef(static_cast<Cls>(c)).id;
		if (b.made) o << "build=" << b.active << " " << who << "\n";
		for (int i = 0; i < 2; i++) if (!b.name[static_cast<size_t>(i)].empty()) o << "buildname=" << i << " " << who << " " << b.name[static_cast<size_t>(i)] << "\n";
		// Det som er i bruk, har de samme navnene som før, så eldre utgaver leser det. Det andre har et 2-tall
		for (const bool second : {false, true})
		{
		const Talents& T = second ? b.other : trees[static_cast<size_t>(c)]; const char* const two = second ? "2=" : "=";
		for (int i = 0; i < TalentCount; i++) if (T.has(i)) o << "talent" << two << T.price(i) << " " << who << " " << talentDefs(static_cast<Cls>(c))[static_cast<size_t>(i)].id << "\n";
		for (int i = 0; i < SlotCount; i++) if (T.slots[static_cast<size_t>(i)] >= 0) o << "slot" << two << i << " " << who << " " << abilityDef(static_cast<Ability>(T.slots[static_cast<size_t>(i)])).talent << "\n";
		}
	}
	o << gear.write();
	for (int c = 0; c < HeroCount; c++) for (int s = 0; s < SpotCount; s++) if (const int id = gear.kept[static_cast<size_t>(c)][static_cast<size_t>(s)]) o << "wear2=" << id << " " << classDef(static_cast<Cls>(c)).id << " " << spotDef(static_cast<GearSpot>(s)).id << "\n";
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
	std::set<std::string> old; int back = 0; std::vector<std::pair<int, std::string>> worn;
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
		else if (k == "shake") shake = clampi(n, 0, 100) / 100.;
		else if (k == "flash") flash = n != 0;
		else if (k == "fadebar") fadeBar = n != 0;
		else if (k == "spree") spree = n != 0;
		else if (k == "numbers") numbers = n != 0;
		else if (k == "large") large = n != 0;
		else if (k == "souls") souls = bounded(n);
		else if (k == "gold") gold = bounded(n);
		else if (k == "iron") iron = bounded(n);
		else if (k == "skill")
		{
			// Treet fra før 0.1.0 finnes ikke lenger. Sjelene gis tilbake, én gang per ferdighet
			if (!oldSkillCost(rest)) foreign.push_back(l);
			else if (old.insert(rest).second) back += oldSkillCost(rest);
		}
		else if (k == "build" || k == "buildname")
		{
			std::istringstream w(rest); std::string who, called; w >> who; std::getline(w >> std::ws, called); bool known = false;
			for (int c = 0; c < 3; c++) if (who == classDef(static_cast<Cls>(c)).id && n >= 0 && n < 2) { known = true; Builds& b = builds[static_cast<size_t>(c)]; if (k == "build") { b.made = true; b.active = n; } else b.rename(n, called); }
			if (!known) foreign.push_back(l);
		}
		else if (k == "wear2")
		{
			std::istringstream w(rest); std::string who, spot; w >> who >> spot; bool known = false;
			for (int c = 0; c < HeroCount; c++) for (int i = 0; i < SpotCount; i++) if (n > 0 && who == classDef(static_cast<Cls>(c)).id && spot == spotDef(static_cast<GearSpot>(i)).id) { known = true; gear.kept[static_cast<size_t>(c)][static_cast<size_t>(i)] = n; }
			if (!known) foreign.push_back(l);
		}
		else if (k == "talent" || k == "slot" || k == "talent2" || k == "slot2")
		{
			std::istringstream w(rest); std::string who, id; w >> who >> id;
			bool known = false;
			for (int c = 0; c < 3; c++)
			{
				const Cls hero = static_cast<Cls>(c);
				const int i = who == classDef(hero).id ? talentIndex(hero, id) : -1;
				if (i < 0) continue;
				const bool second = k.back() == '2'; if (second) build(hero).made = true;
				Talents& T = second ? build(hero).other : tree(hero);
				const TalentDef& d = talentDefs(hero)[static_cast<size_t>(i)];
				if (k == "talent" || k == "talent2") { known = true; T.add(hero, i, n); }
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
		else if (k == "wear") worn.push_back({n, l}); // først når alt gear er lest
		else if (k == "gear" || k == "nextgear" || k == "sold" || k == "turn") { if (!gear.read(k, n, rest)) foreign.push_back(l); }
		else if (k == "ghost") { hasGhost = true; ghostDepth = clampi(n, 0, 9999); ghostCls = static_cast<Cls>(rest == "1" ? 1 : rest == "2" ? 2 : 0); }
		else if (k == "ghostdoor") ghostDoor = n;
		else if (k == "cleared") { if (!done(rest)) cleared.push_back(rest); }
		else if (k == "runs") stats.runs = bounded(n);
		else if (k == "wins") stats.wins = bounded(n);
		else if (k == "best") stats.best = bounded(n);
		else if (k == "time") stats.time = bounded(n);
		else if (k == "kill") stats.kills[rest] = bounded(n);
		else if (k == "slain") stats.deaths[rest] = bounded(n);
		else if (k == "count") stats.count[rest] = bounded(n);
		else if (k == "played") stats.byClass[rest] = bounded(n);
		else if (k == "log") { if (stats.log.size() < 100) stats.log.push_back(v); }
		else foreign.push_back(l);
	}
	souls = bounded(static_cast<long long>(souls) + back);
	gear.finish(); counted();
	for (const auto& q : worn) { std::istringstream w(q.second.substr(5)); int id; std::string rest; w >> id; std::getline(w >> std::ws, rest); if (!gear.read("wear", q.first, rest)) foreign.push_back(q.second); }
	// Lagringer fra før dørene fantes: en seier teller som at tårnet er klart
	if (stats.wins > 0 && cleared.empty()) cleared = {"steps", "bell"};
}

/** Sjelene fra runden blir helten sine. */
void Game::bank()
{
	save.souls = bounded(static_cast<long long>(save.souls) + run.souls); run.paid = true; save.pending = 0;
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
	save.gear.settle(counts() && (w || run.endless), run.wore); // i tårnet uten topp mister man ikke gear
	if (!counts()) { saveDirty = true; return; }
	keep();
	s.runs++; s.wins += w;
	if (!run.endless) s.best = std::max(s.best, run.loop * 5 + run.i + 1); // tårnet uten topp har egen rekord
	s.byClass[classDef(run.cls).id]++;
	if (!w) { s.deaths[cause]++; tally(std::string("deaths.floor.") + F.theme().id); }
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
	else if (mode == Mode::News) { y = U.H - 40; add(Back, "Back"); }
	else if (mode == Mode::Ask)
	{
		const int left = (U.W - AskW) / 2 + 24, w = (AskW - 60) / 2, top_ = (U.H - AskH) / 2 + 104;
		buttons.push_back({EnterDoor, left, top_, w, 26, "Enter", 1}); buttons.push_back({Stay, left + w + 12, top_, w, 26, "Stay", 1});
	}
	else if (mode == Mode::Pause)
	{
		int row = cy - PauseH / 2 + 78;
		for (const auto& q : {std::pair<int, const char*>{Resume, "Resume"}, {OpenSettings, "Settings"}, {ToMenu, F.spec.hub ? "Main menu" : "Return to the Hearth"}}) { buttons.push_back({q.first, (U.W - PauseW) / 2 + 24, row, PauseW - 48, 26, q.second, 1}); row += 34; }
	}
	else if (mode == Mode::End && run.endless)
	{
		const bool s = tight(); const int X = s ? 196 : U.W / 2 - 124, Y = s ? U.H - 36 : U.H / 2 + 190;
		buttons.push_back({Again, X, Y, s ? 130 : 170, 26, "Climb again", 1}); buttons.push_back({ToMenu, X + (s ? 142 : 186), Y, s ? 170 : 190, 26, "Return to the Hearth", 1});
	}
	else if (mode == Mode::End) { middle = true; x = U.W / 2; y = cy + 34; if (won) add(ToMenu, "Return to the Hearth"); add(Again, won ? "Climb again" : "Try again"); if (!won) add(ToMenu, "Return to the Hearth"); }
	if (focus < 0 || focus >= static_cast<int>(buttons.size())) focus = 0;
}

void Game::press(int id)
{
	auto go = [&](Mode m) { mode = m; focus = 0; };
	if (id <= BuildLast) { buildPress(id); return; }
	if (id <= ForgeLast) { forgePress(id); return; }
	if (id < 0) { gearPress(id); return; }
	if (mode == Mode::Forge && id >= FirstTab && id < FirstSide) { if (forgeTab != id - FirstTab) openForge(id - FirstTab); return; }
	if (id >= FirstSkill) { if (mayLearn()) learn(id - FirstSkill); else audio.play(Sfx::Locked, .7); return; }
	if (id >= FirstEcho) { gain(offers[static_cast<size_t>(id - FirstEcho)]); mode = Mode::Play; buttons.clear(); climb(); return; }
	audio.play(Sfx::Click);
	switch (id)
	{
	case Prev: case Next: save.cls = static_cast<Cls>((static_cast<int>(save.cls) + (id == Next ? 1 : 2)) % 3); setHero(save.cls); saveDirty = true; break;
	case Start: enterHub(); break;
	case OpenRecords: openWindow(Mode::Records); break;
	case OpenNews: go(Mode::News); break;
	case OpenSettings: openWindow(Mode::Settings); break;
	case Forget: if (!mayLearn()) break; save.forget(save.cls); saveDirty = true; setHero(save.cls); break;
	case LearnIt: press(FirstSkill + node); break;
	case Zoom: whole = !whole; panT = 0; break;
	case Shut: shutWindow(); break;
	case FullScreen: flipFull = true; break;
	case LargeText: save.large = !save.large; saveDirty = true; break; // laget rundt kaller resize() før neste bilde
	case Flashes: save.flash = !save.flash; saveDirty = true; break;
	case SpreeCount: save.spree = !save.spree; saveDirty = true; break;
	case FadeBar: save.fadeBar = !save.fadeBar; saveDirty = true; break;
	case Numbers: save.numbers = !save.numbers; saveDirty = true; break;
	case Reset:
	{
		const Save fresh; const int sub = page[static_cast<size_t>(TabCount - 1)];
		if (sub == 0) { save.volume = fresh.volume; save.music = fresh.music; save.effects = fresh.effects; save.ambience = fresh.ambience; volumes(); }
		else if (sub == 1) { save.shake = fresh.shake; save.flash = fresh.flash; save.large = fresh.large; }
		else { save.fadeBar = fresh.fadeBar; save.numbers = fresh.numbers; save.spree = fresh.spree; }
		saveDirty = true; break;
	}
	case OpenFoe: reading = true; pick = FoeAfter; break;
	case AllFoes: reading = false; pick = FirstLeaf + leaf[0]; break;
	case FoeBefore: turn(-1); break;
	case FoeAfter: turn(1); break;
	case Quit: quit = true; break;
	case Back: go(Mode::Menu); break;
	case Resume: pause(false); break;
	case ToMenu:
		// En runde som forlates, teller ikke som runde, men det som er gjort, blir med i statistikken
		if (mode == Mode::Pause && !run.lab) { bank(); keep(); save.gear.settle(counts(), run.wore); saveDirty = true; }
		if (F.spec.hub) showMenu(); else enterHub();
		break;
	case Again: again(); break;
	case TakeAll: for (const Echo e : offers) gain(e); taken(true); break;
	case Strike: suffer(curse_); gain(offers[0]); gain(offers[1]); taken(true); break;
	case Walk: taken(false); break;
	case Stay: go(Mode::Play); break;
	case EnterDoor: go(Mode::Play); leave(asking); break;
	default:
		if (id >= FirstLeaf) choose(id - FirstLeaf);
		else if (id >= FirstSide) { page[static_cast<size_t>(static_cast<int>(mode) - static_cast<int>(Mode::Character))] = id - FirstSide; reading = false; }
		else if (id >= FirstTab && tabs()[static_cast<size_t>(id - FirstTab)].mode != mode) openWindow(tabs()[static_cast<size_t>(id - FirstTab)].mode);
		break;
	}
}

void Game::slide(int id, double v)
{
	v = clampd(v, 0, 1);
	(id == ShakeBy ? save.shake : id == VolAll ? save.volume : id == VolMusic ? save.music : id == VolFx ? save.effects : save.ambience) = v;
	volumes(); saveDirty = true;
}

void Game::navigate()
{
	if (windowed()) { steer(); return; }
	if (mode == Mode::Echoes) { choosing(); return; }
	if (buttons.empty() || (mode == Mode::End && endT < .5)) return; // så et siste slag ikke velger noe på dødsskjermen
	const int mx = mouseAtX(), my = mouseAtY();
	int over_ = -1;
	for (size_t i = 0; i < buttons.size(); i++) { const Button& b = buttons[i]; if (mx >= b.x - 8 && my >= b.y - 5 && mx < b.x + b.w + 8 && my < b.y + b.h + 5) over_ = static_cast<int>(i); }
	const int list = static_cast<int>(buttons.size()) - (mode == Mode::Menu ? 2 : 0); // pilene ved klassen er bare for musen
	if (over_ >= 0 && over_ < list && (in_.mouseMoved || in_.click)) focus = over_;
	if (in_.click) { if (over_ >= 0) press(buttons[static_cast<size_t>(over_)].id); return; }
	if (in_.accept) { press(buttons[static_cast<size_t>(focus)].id); return; }
	if (mode == Mode::Ask && in_.use) { press(EnterDoor); return; }
	if (in_.back) { if (mode == Mode::Ask) press(Stay); else if (mode == Mode::News) press(Back); else if (mode == Mode::Pause) press(Resume); return; }
	if (mode == Mode::Menu && (in_.left || in_.right)) { press(in_.right ? Next : Prev); return; }
	const int d = clampi(in_.down - in_.up + (mode == Mode::Ask || (mode == Mode::End && run.endless) ? in_.right - in_.left : 0), -1, 1);
	if (d) { focus = (focus + d + list) % list; audio.play(Sfx::Click); }
}

void Game::drawButton(const Button& b, bool hot)
{
	const int mx = mouseAtX(), my = mouseAtY();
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

// ---------------------------------------------------------------- under spill
/** Hva som må gjøres i etasjen, og hvor langt helten er kommet. */
std::string Game::goalLine() const
{
	if (open) return "Door open";
	std::string s = F.spec.goal == Goal::Sjeler ? "Souls" : F.spec.goal == Goal::Lys ? "Candles" : F.spec.goal == Goal::Nokkel ? "Find the key" : std::string("Defeat ") + (F.spec.boss == Foe::Vokter ? "the " : "") + foeDef(F.spec.boss).name;
	if (F.need > 1) s += " " + std::to_string(std::min(got, F.need)) + "/" + std::to_string(F.need);
	return s;
}

int Game::titleSize(const std::string& s) const
{
	const int room = shownW() / 2 - (tight() ? 12 + 124 : 16 + 176) - 12; // fra midten til kartet
	return U.textWidth(s, 3) / 2 <= room ? 3 : 2;
}

/** Liv, dash og evner nede til venstre, kart og mål oppe til høyre, fanene nede til høyre, og sjefens liv øverst. */
void Game::hud()
{
	const bool small = tight();
	const int W = shownW(), H = shownH(), M = small ? 12 : 16;
	// Hjelp til det som er foran helten, og de første tastene i den første døren
	std::string line;
	if (run.door == 0 && cardT <= 0)
	{
		if (!run.moved) line = "WASD to move";
		else if (run.i == 0 && !run.struck) line = "Left mouse button to strike";
		else if (run.i == 1 && !run.dashed) line = "Right mouse button or Shift to dash away from a blow";
	}
	if (!line.empty()) U.text((W - U.textWidth(line)) / 2, H - 92, line, Gold, 1, true);
	if (F.spec.hub) { hearth(); microbar(); return; }
	if (!F.bars.empty()) { murmurs(); hearth(); }
	static const char* Heart[] = {".##.##.", "#ab#aa#", "#baaaa#", "#aaaac#", ".#aac#.", "..#c#..", "...#..."};
	const int y = H - M - 30;
	for (int i = 0; i < p.max; i++)
		for (int b = 0; b < 7; b++)
			for (int a = 0; a < 7; a++)
			{
				const char k = Heart[b][a];
				const bool full_ = i < p.hp;
				const int hop = red > 0 && i == p.hp ? -rnd(red * 6) : 0;
				if (k != '.') U.rect(M + i * 24 + a * 3, y + b * 3 + hop, 3, 3, k == '#' ? Line : red > .5 && i == p.hp ? Bright : !full_ ? hexColor("#3a2f3e") : hexColor(k == 'a' ? "#d8322c" : k == 'b' ? "#ffb08a" : "#8c1828"));
			}
	// Sjelene du har samlet i denne runden og fra før
	pic("soul", M, y - 23); U.text(M + 18, y - 22, std::to_string(save.souls + run.souls), Teal, 1, true);
	const int w = p.max * 24 - 3, ready = rnd(w * (1 - clampd(p.dcd / (dashCool(p)), 0, 1)));
	U.rect(M - 1, y + 24, w + 2, 6, Line);
	U.rect(M, y + 25, w, 4, hexColor("#33262e"));
	U.rect(M, y + 25, ready, 4, ready == w ? hexColor("#8fd8f0") : hexColor("#4f7f96"));
	abilities();
	dropSigns();
	waySign();
	hordeSign(); namedSign(); spreeSign();
	int sy = M, taken_ = 0; // hvor langt inn teksten øverst til venstre går
	if (run.endless)
	{
		const std::string at_ = "Floor " + std::to_string(run.i + 1);
		U.text(M, M - 2, at_, Bright, 2, true, true);
		taken_ = M + U.textWidth(at_, 2) + 12;
		if (run.best) { const std::string best = "Best " + std::to_string(run.best); U.text(taken_, M + 8, best, run.i + 1 > run.best ? Gold : Dim, 1, true); taken_ += U.textWidth(best) + 12; }
		sy += small ? 28 : 36;
	}
	echoStrip(M, sy);

	const int mw = small ? 124 : 176, mh = small ? 78 : 108, mx = W - M - mw;
	U.rect(mx - 3, M - 3, mw + 6, mh + 6, Line); U.rect(mx - 2, M - 2, mw + 4, mh + 4, Rust); U.rect(mx, M, mw, mh, Deep);
	plan(mx, M, mw, mh, 2, true);
	for (const int a : {mx - 3, mx + mw - 2}) for (const int b : {M - 3, M + mh - 2}) { U.rect(a - 1, b - 1, 7, 7, Line); U.rect(a, b, 5, 5, Edge); }
	right(W - M, M + mh + (small ? 7 : 10), F.name(), Bright);
	right(W - M, M + mh + (small ? 22 : 27), goalLine(), open ? Teal : Gold);
	if (run.endless)
	{
		int boss_ = 0; const std::string s = ahead(boss_); int y0 = M + mh + (small ? 40 : 52);
		if (!s.empty()) { right(W - M, y0, s, hexColor("#b86cc4")); y0 += small ? 15 : 17; }
		if (boss_) right(W - M, y0, boss_ == 1 ? "Boss on the next floor" : "Boss in " + std::to_string(boss_) + " floors", Dim);
	}
	microbar();

	if (F.theme().boss)
	{
		const Actor* b = boss();
		const int bw = std::min(360, W - 2 * std::max(mw + 2 * M, taken_)), x = (W - bw) / 2, yy = M + 18;
		const std::string name = foeDef(F.spec.boss).name;
		U.text((W - U.textWidth(name)) / 2, M, name, Bright, 1, true);
		U.rect(x - 2, yy - 2, bw + 4, 10, Line);
		U.rect(x, yy, bw, 6, hexColor("#3a1a20"));
		U.rect(x, yy, b ? bw * std::max(0, b->hp) / b->max : 0, 6, hexColor("#d8322c"));
	}
	for (const Number& n : hits)
	{
		int X, Y; R.project(n.x, n.y, n.z, X, Y);
		middle(rnd((X - R.subX) * pixelScale / textScale), rnd((Y - R.subY) * pixelScale / textScale - (.8 - n.t) * 30), std::to_string(n.n), n.n > 2 ? Gold : Bright);
	}
}

/** Evnene på tastene, ved siden av hjertene. Det mørke feltet synker når evnen snart er klar. Tomme taster vises når helten har minst én evne. */
void Game::abilities()
{
	const Talents& T = save.tree(p.cls);
	if (std::all_of(T.slots.begin(), T.slots.end(), [](int i) { return i < 0; })) return;
	const bool small = tight();
	const int M = small ? 12 : 16, s = small ? 36 : 40, y = shownH() - M - s;
	int x = M + p.max * 24 + (small ? 10 : 18);
	for (int i = 0; i < SlotCount; i++)
	{
		const int id = T.slots[static_cast<size_t>(i)];
		const double left = id < 0 ? 0 : p.cool[static_cast<size_t>(id)];
		box(x, y, s, s, id < 0 ? Rule_ : left > 0 ? Rust : Edge, hexColor("#1a121c"));
		if (id >= 0)
		{
			const Ability a = static_cast<Ability>(id);
			pic(abilityDef(a).talent, x + (s - 24) / 2, y + 4, 1, left > 0 ? 1 : 0);
			if (left > 0) { U.shade(x + 1, y + 1, s - 2, rnd((s - 2) * clampd(left / std::max(.01, coolOf(p, a)), 0, 1))); middle(x + s / 2, y + 11, std::to_string(cei(left)), Bright); }
		}
		else for (int q = 0; q < 3; q++) U.rect(x + s / 2 - 6 + q * 5, y + 15, 2, 2, Faint);
		right(x + s - 3, y + s - 13, padUsed ? CastPad[i] : CastKeys[i], id < 0 ? Dim : Gold);
		x += s + (small ? 4 : 8);
	}
}

/** Musepekeren: trådkors der man kan slåss, rødt over en fiende. Ellers pil, og hånd over det som kan trykkes på. */
void Game::pointer()
{
	if (!hasMouse || (mode == Mode::Play && !mouseUsed)) return;
	const int x = mouseAtX(), y = mouseAtY();
	if (mode == Mode::Play && !peaceful() && barOver() < 0)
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
	bool hand = mode == Mode::Play && (hover >= 0 || barOver() >= 0);
	const int gx = windowed() ? 0 : 8, gy = windowed() ? 0 : 5;
	for (const Button& b : buttons) hand |= x >= b.x - gx && y >= b.y - gy && x < b.x + b.w + gx && y < b.y + b.h + gy;
	for (int b = 0; b < 16; b++)
	{
		const char* row = (hand ? Hand : Arrow)[b];
		for (int a = 0; row[a]; a++) if (row[a] != '.') U.rect(x + a - (hand ? 4 : 0), y + b, 1, 1, row[a] == '#' ? Line : row[a] == 'x' ? hexColor(hand ? "#c08a3c" : "#b09a86") : hexColor(hand ? "#ffe9b0" : "#f3e6c8"));
	}
}

void Game::ui(double dt)
{
	endT = mode == Mode::End ? endT + dt : 0;
	U.clear();
	if (!windowed() && mode != Mode::Echoes) layout(); // valget av Echo lager knappene sine selv
	const Mode before = mode;
	navigate();
	if (mode == Mode::Play) buttons.clear();
	else if (windowed()) { window(); pointer(); return; }
	else if (mode != Mode::Echoes && (mode != before || in_.click || in_.accept)) layout();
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
	else if (mode == Mode::Play && arriving()) drawArrival();
	else if (mode == Mode::Play) hud();
	else if (mode == Mode::Pause)
	{
		plate(PauseW, PauseH);
		U.text(cx - U.textWidth("Paused", 2) / 2, cy - PauseH / 2 + 16, "Paused", Gold, 2, true, true);
		middle(cx, cy - PauseH / 2 + 48, F.spec.hub ? std::string("The Hearth") : std::string(F.name()) + ", " + goalLine(), Text);
		for (size_t i = 0; i < buttons.size(); i++) { const Button& b = buttons[i]; const bool hot = static_cast<int>(i) == focus; box(b.x, b.y, b.w, b.h, hot ? Gold : Edge, hexColor(hot ? "#4a3022" : "#2e1f22")); middle(b.x + b.w / 2, b.y + 8, b.label, hot ? Bright : Gold); }
	}
	else if (mode == Mode::End && run.endless) { stairEnd(); pointer(); return; }
	else if (mode == Mode::End)
	{
		R.dim(2);
		center(cx, cy - 96, won ? (F.spec.boss == Foe::Klokkeren ? "The bell is silent" : F.spec.boss == Foe::Kormester ? "The choir is silent" : F.spec.boss == Foe::Dronning ? "The water is still" : "The way is open") : "You died", Bright, 4, true);
		center(cx, cy - 38, won ? (opened.empty() ? "For a moment you see the morning." : "A new door has opened: " + opened) : "Slain by " + cause + " on floor " + std::to_string(run.i + 1), Text);
		center(cx, cy - 16, std::to_string(total(run.kills)) + " slain in " + mmss(run.time) + (run.souls ? ",  " + std::to_string(run.souls) + " souls gathered" : ""), run.souls ? Teal : Dim);
		if (run.found) center(cx, cy + 6, std::to_string(run.found) + (run.found == 1 ? " piece" : " pieces") + " of gear " + (won ? "brought home" : "lost in the tower"), won ? Gold : Dim);
	}
	if (mode == Mode::Ask) ask();
	else if (mode == Mode::Echoes) echoScreen();
	else if (mode != Mode::Pause) for (size_t i = 0; i < buttons.size(); i++) drawButton(buttons[i], static_cast<int>(i) == focus);
	if (cardT > 0 && mode == Mode::Play)
	{
		const int y = U.H / 7;
		const int size = titleSize(cardA);
		center(cx, y + (3 - size) * 7, cardA, Bright, size, true);
		center(cx, y + 42, cardB, Gold);
		center(cx, y + 60, cardC, Text);
	}
	pointer();
}
}
