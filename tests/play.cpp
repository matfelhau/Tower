// Spiller gjennom situasjonene testteamet følger med på: fiendene, utgangen, sjefene, dørene, håndkontroll, skjermstørrelser og lagring.
// Bygges med -fno-access-control, for testene ser også på det spillet holder for seg selv. Bruker de samme tastene som Unreal-laget: tastelisten leses rett fra TowerGameMode.cpp.
//   play            kjører alt
//   play <gruppe>   fiender | utgang | sjefer | dorer | kontroll | skjerm | lagring
//   play likt       samme runde to ganger, for sak 14 (ikke med i den faste kjøringen)
//   play bilder <mappe>   lagrer bilder (PPM) av menyer og spill i flere skjermstørrelser
// En kjent feil merkes med kjent(saksnummer, ...). Den stopper ikke kjøringen, men sier fra når feilen er rettet, så merket kan fjernes.
#include "Dev.h"
#include "Ui.h"
#include <cstdio>
#include <ctime>
#include <functional>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>
using namespace tower;

static int failed = 0, known = 0;
static void expect(bool ok, const std::string& what) { std::printf("%s %s\n", ok ? "ok   " : "FEIL ", what.c_str()); failed += !ok; }
static void kjent(int sak, bool ok, const std::string& what)
{
	if (ok) { std::printf("FEIL  sak %d ser ut til å være rettet, bytt kjent() med expect(): %s\n", sak, what.c_str()); failed++; }
	else { std::printf("kjent sak %d: %s\n", sak, what.c_str()); known++; }
}

static std::string file(const char* p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }

// ---------------------------------------------------------------- taster
/** Hvilke felt i Input en tast setter, slik det står i TowerGameMode.cpp. */
struct Keys
{
	std::map<std::string, std::set<std::string>> of; std::set<std::string> letters;
	Keys()
	{
		const std::string s = file("unreal/Source/Tower/TowerGameMode.cpp");
		static const std::regex line(R"(In\.(\w+(?:\[\d\])?) = Hit\(\{([^}]*)\}\))"), key(R"(EKeys::(\w+))");
		for (std::sregex_iterator i(s.begin(), s.end(), line), e; i != e; ++i)
		{
			const std::string l = (*i)[2];
			for (std::sregex_iterator k(l.begin(), l.end(), key); k != e; ++k) of[(*k)[1]].insert((*i)[1]);
		}
		if (const size_t at = s.find("Letters[] = {"); at != std::string::npos) { const std::string l = s.substr(at, s.find('}', at) - at); for (std::sregex_iterator k(l.begin(), l.end(), key); k != std::sregex_iterator(); ++k) letters.insert((*k)[1]); }
	}
	bool press(Input& in, const std::string& k) const
	{
		const std::map<std::string, bool Input::*> field = {{"dash", &Input::dash}, {"pause", &Input::pause}, {"tabLeft", &Input::tabLeft}, {"tabRight", &Input::tabRight}, {"zoom", &Input::zoom}, {"use", &Input::use}, {"up", &Input::up}, {"down", &Input::down}, {"left", &Input::left}, {"right", &Input::right}, {"accept", &Input::accept}, {"back", &Input::back}, {"erase", &Input::erase}, {"click", &Input::click}, {"usesPad", &Input::usesPad}};
		const auto q = of.find(k);
		if (q != of.end()) for (int i = 0; i < SlotCount; i++) if (q->second.count("cast[" + std::to_string(i) + "]")) in.cast[static_cast<size_t>(i)] = true;
		if (q != of.end()) for (size_t i = 0; i < in.open.size(); i++) if (q->second.count("open[" + std::to_string(i) + "]")) in.open[i] = true;
		if (q != of.end()) for (size_t i = 0; i < in.digit.size(); i++) if (q->second.count("digit[" + std::to_string(i) + "]")) in.digit[i] = true;
		if (k.size() == 1 && k[0] >= 'A' && k[0] <= 'Z') in.typed = std::string(1, static_cast<char>(k[0] - 'A' + 'a')); // bokstavene til navn står i en egen tabell
		if (k == "SpaceBar") in.typed = " ";
		if (k == "Hyphen" || k == "Apostrophe") in.typed = k == "Hyphen" ? "-" : "'";
		if (q == of.end()) return !in.typed.empty() && (letters.count(k) || k.size() > 1);
		for (const std::string& f : q->second) if (field.count(f)) in.*field.at(f) = true;
		return true;
	}
};

/** Et spill med korte hjelpere. Alt går gjennom tick(), slik Unreal gjør det. */
struct Play
{
	Game g; Keys keys;
	explicit Play(u32 seed = 3)
	{
		static const std::string d = file("unreal/Content/Tower/tower.bin");
		if (!g.init(reinterpret_cast<const u8*>(d.data()), d.size(), seed)) { std::puts("Fikk ikke lest tower.bin (kjør git lfs pull)"); std::exit(1); }
	}
	void wait(double s, Input in = {}) { for (double t = 0; t < s; t += 1 / 60.) g.tick(1 / 60., in); }
	void key(const std::string& k)
	{
		Input in;
		if (!keys.press(in, k)) { expect(false, "tasten " + k + " finnes i TowerGameMode.cpp"); return; }
		if (k == "SpaceBar") in.attack = true;
		g.tick(1 / 60., in); wait(.05);
	}
	/** Et tomt rom med helten i midten og ingen fiender. */
	void room(Cls c = Cls::Warrior, Theme t = Theme::Krypt, int loop = 0)
	{
		Run r; FloorSpec s;
		s.theme = t; s.seed = 12; s.depth = 1;
		r.cls = c; r.lab = true; r.loop = loop; r.plan = {s};
		g.begin(r); g.foes.clear(); g.F.need = 1 << 20;
		const Room& m = g.F.rooms[0];
		g.p.x = m.cx; g.p.z = m.cz; g.p.inv = 0; g.useBot = true; g.botX = g.botZ = 0;
		wait(.3);
	}
	Actor& foe(Foe f, double dx, double dz = 0) { return g.foes[static_cast<size_t>(g.spawn(f, g.p.x + dx, g.p.z + dz))]; }
	/** Ett angrep som er ferdig før funksjonen er tilbake. Fienden kan dø og bli fjernet mens vi venter, og da slås det ikke. */
	void strike(const Actor& f)
	{
		while (g.p.cd > 0) wait(.02);
		if (std::none_of(g.foes.begin(), g.foes.end(), [&](const Actor& a) { return &a == &f; })) return;
		g.p.dir = std::atan2(f.x - g.p.x, f.z - g.p.z);
		g.attack();
		wait(.25);
	}
	/** Går til en rute med spaken eller tastene, aldri ved å flytte helten direkte. */
	bool walk(int cell, double limit = 60, const std::function<bool()>& stop = [] { return false; })
	{
		g.useBot = false;
		// Går utenom de andre døråpningene, for der går helten inn av seg selv
		std::vector<Cell> free = g.F.cells;
		for (const Doorway& w : g.F.doors) if (w.front != cell) free[static_cast<size_t>(w.front)].solid = true;
		const std::vector<int> d = flood(free, cell);
		for (double t = 0; t < limit; t += 1 / 60.)
		{
			if (stop()) return true;
			const int i = rnd(g.p.x), j = rnd(g.p.z), n = at(i, j);
			int bx = cell / GridN, bz = cell % GridN;
			if (n != cell && n >= 0) for (const int m : {at(i + 1, j), at(i - 1, j), at(i, j + 1), at(i, j - 1)}) if (m >= 0 && d[static_cast<size_t>(m)] >= 0 && d[static_cast<size_t>(m)] < d[static_cast<size_t>(n)]) { bx = m / GridN; bz = m % GridN; break; }
			const double x = bx - g.p.x, z = bz - g.p.z, l = hyp(x, z);
			if (n == cell && l < .3) return true;
			Input in; in.moveX = (x - z) / l; in.moveY = -(x + z) / l; in.usesPad = true;
			g.tick(1 / 60., in);
		}
		return false;
	}
	/** Fra ruten foran en dør og rett inn i åpningen, til etasjen skifter. */
	bool enter(size_t door, double limit = 6, bool press = true)
	{
		const Doorway d = g.F.doors[door];
		const int floor = g.run.i; const bool hub = g.F.spec.hub;
		auto moved = [&] { return g.run.i != floor || g.F.spec.hub != hub || (g.mode != Mode::Play && g.mode != Mode::Ask); };
		if (!walk(d.front, 60, moved)) return false;
		for (double t = 0; t < limit && !moved(); t += 1 / 60.)
		{
			const double x = d.x() - (d.fx ? 1 : 0) - g.p.x, z = d.z() - (d.fx ? 0 : 1) - g.p.z, l = std::max(hyp(x, z), 1e-6);
			Input in; in.moveX = (x - z) / l; in.moveY = -(x + z) / l; in.usesPad = true;
			in.use = hub && press && (t < 1 / 90. || (t > .2 && g.mode == Mode::Ask)); // én gang for å spørre og én for å si ja
			g.tick(1 / 60., in);
		}
		return moved();
	}
	void fell(Actor& f) { f.hp = 1; f.st = St::Rest; f.t = 9; g.hitFoe(f, g.p, 99, 1, 0, 0); }
};
static std::string name(Foe f) { return foeDef(f).name; }
static const Foe NewFoes[] = {Foe::Gast, Foe::Kaller, Foe::Vakt, Foe::Skalle};

// ---------------------------------------------------------------- fiendene
static void fiender()
{
	for (const Foe t : NewFoes)
	{
		Play q; q.room();
		Actor& f = q.foe(t, 3);
		bool anims = true;
		for (const char* a : {"idle", "walk", "atk"}) anims &= f.sheet->a.count(a) > 0;
		anims &= f.sheet->a.count("die") > 0 || t == Foe::Skalle; // skallen går rett i oppløsning
		expect(anims, name(t) + " har alle bevegelsene");
		// Forvarselet: helten står stille til første treff
		double wind = 0, longest = 0; const int hp = q.g.p.hp;
		for (int i = 0; i < 60 * 25 && q.g.p.hp == hp; i++) { if (f.st == St::Wind) wind += 1 / 60.; else wind = 0; longest = std::max(longest, wind); q.g.tick(1 / 60., Input()); }
		expect(q.g.p.hp == hp - 1, name(t) + " finner helten og gjør ett hjerte skade");
		expect(longest > .4, name(t) + " varsler angrepet i minst 0,4 sekunder");
		expect(q.g.p.hp == hp || q.g.p.inv > .5, name(t) + ": helten er trygg like etter et treff");
		for (int c = 0; c < 3; c++)
		{
			Play k; k.room(static_cast<Cls>(c)); k.g.p.inv = 1e9;
			k.foe(t, 1.6);
			for (int i = 0; i < 60 && !k.g.foes.empty(); i++) k.strike(k.g.foes[0]);
			expect(k.g.foes.empty() && k.g.run.kills[foeDef(t).id] == 1, name(t) + " kan felles av " + classDef(static_cast<Cls>(c)).name);
		}
	}
	{
		auto run = [](Foe t) { Play q; q.room(); Actor& f = q.foe(t, 5); f.st = St::Chase; f.t = 9; const double x = f.x; q.wait(1); return x - f.x; };
		expect(run(Foe::Gast) > run(Foe::Skjelett) * 1.25, "Ghoul er tydelig raskere enn skjelettet");
	}
	{
		Play q; q.room(); q.g.p.inv = 1e9;
		q.foe(Foe::Kaller, 5);
		size_t most = 0;
		for (int i = 0; i < 60 * 8 && !most; i++) { q.wait(.01); most = std::max(most, q.g.shots.size()); }
		expect(most == 3, "Grave Caller kaster tre kuler");
		Play n; n.room(); n.g.p.inv = 1e9;
		Actor& f = n.foe(Foe::Kaller, 1.5); f.st = St::Chase; f.t = 9;
		n.wait(1);
		expect(hyp(f.x - n.g.p.x, f.z - n.g.p.z) > 2.2, "Grave Caller rygger unna når helten kommer nær");
	}
	{
		auto guard = [](Play& q, Cls c, double turn) -> Actor& { q.room(c); q.g.p.inv = 1e9; Actor& f = q.foe(Foe::Vakt, 1.3); f.st = St::Chase; f.t = 99; f.dir = std::atan2(q.g.p.x - f.x, q.g.p.z - f.z) + turn; return f; };
		{ Play q; Actor& f = guard(q, Cls::Warrior, 0); q.g.hitFoe(f, q.g.p, 1, 1, 0, 0); expect(f.hp == f.max, "Tomb Guard: skjoldet stopper slag forfra"); }
		{ Play q; Actor& f = guard(q, Cls::Warrior, Tau / 2); q.g.hitFoe(f, q.g.p, 1, 1, 0, 0); expect(f.hp == f.max - 1, "Tomb Guard: slag bakfra treffer"); }
		{ Play q; Actor& f = guard(q, Cls::Warrior, 0); q.g.hitFoe(f, q.g.p, 2, 1, 0, 0); expect(f.st == St::Rest, "Tomb Guard: tungt slag slår skjoldet til side"); q.g.hitFoe(f, q.g.p, 1, 1, 0, 0); expect(f.hp == f.max - 1, "Tomb Guard: tar skade når skjoldet er nede"); }
		{ Play q; Actor& f = guard(q, Cls::Hunter, 0); for (int i = 0; i < 3; i++) q.g.hitFoe(f, q.g.p, 1, 1, 0, 0); expect(f.st == St::Rest, "Tomb Guard: tre lette slag åpner skjoldet"); }
	}
	{
		int floors = 0, lone = 0, early = 0;
		for (u32 s = 1; s <= 60; s++) for (const DoorDef& d : doorDefs()) for (const FloorSpec& sp : planDoor(d, s * 17))
		{
			const Floor f = buildFloor(sp);
			std::map<int, int> skulls;
			for (const FoeSpawn& e : f.foes) { if (e.type == Foe::Skalle) skulls[f.cells[static_cast<size_t>(e.cell)].room]++; early += e.type != sp.boss && e.type != Foe::Vokter && foeDef(e.type).grade > sp.grade; }
			for (const auto& e : skulls) { floors++; lone += e.second < 3; }
		}
		expect(floors > 20 && !lone, "Burning Skull kommer alltid i flokk på minst tre");
		expect(!early, "vanskelige fiender kommer ikke bak for lette dører");
	}
	{
		// Alle fiender, også de som flyr og stuper, skal holde seg på gulvet når de slås rundt og angriper ved en vegg
		std::string out;
		for (const Foe t : {Foe::Skjelett, Foe::Druknet, Foe::Gast, Foe::Vakt, Foe::Kaller, Foe::Gjenferd, Foe::Skalle})
		{
			int lost = 0;
			for (int n = 0; n < 8; n++)
			{
				Play q(static_cast<u32>(n + 1)); q.room(); q.g.p.inv = 1e9;
				// Helten står i ruten lengst ut i rommet, i åtte ulike retninger
				const Room& m = q.g.F.rooms[0]; double best = -1e9; const double a = n * Tau / 8; int c = q.g.F.start;
				for (const Cell& e : q.g.F.cells) if (e.isFree() && e.room == 0) { const double v = (e.i - m.cx) * std::sin(a) + (e.j - m.cz) * std::cos(a); if (v > best) { best = v; c = at(e.i, e.j); } }
				q.g.p.x = c / GridN; q.g.p.z = c % GridN;
				Actor& f = q.g.foes[static_cast<size_t>(q.g.spawn(t, m.cx, m.cz))]; f.hp = f.max = 999; f.st = St::Chase;
				for (int i = 0; i < 60 * 10; i++)
				{
					if (i % 90 == 0) q.g.hitFoe(f, q.g.p, 1, f.x - q.g.p.x + .1, f.z - q.g.p.z, 10);
					q.g.step(1 / 60.);
					lost += !q.g.cellAt(f.x, f.z);
				}
			}
			if (lost) out += " " + name(t) + " (" + std::to_string(lost / 48) + " % av tiden)";
		}
		expect(out.empty(), "ingen fiender havner utenfor gulvet" + (out.empty() ? "" : ":" + out));
	}
	{
		Play q; q.room(); Actor& f = q.foe(Foe::Gast, 4); f.elite = true; q.g.p.inv = 1e9;
		q.fell(f); expect(q.g.souls.size() == 3, "en mester gir tre sjeler");
	}
}

// ---------------------------------------------------------------- utgangen
static void utgang()
{
	int bad = 0, early = 0, n = 0; std::string where;
	std::set<int> themes;
	for (u32 s = 1; s <= 6; s++)
	{
		Play q(s); q.g.startRun(1);
		const Floor first = q.g.F;
		themes.insert(static_cast<int>(first.spec.theme));
		q.g.foes.clear(); q.g.F.need = 1 << 20;
		early += q.enter(0, 2);
		q.g.F.need = 0; q.g.p.hp = 1; q.wait(.1);
		if (!q.g.open) { bad++; continue; }
		q.wait(1); // lenkene faller
		if (!q.enter(0) || q.g.run.i != 1 || q.g.p.hp != 3 || q.g.mode != Mode::Play) { bad++; where += " frø " + std::to_string(s); }
		n++;
	}
	expect(!early, "utgangen er stengt til målet er nådd");
	expect(!bad && n == 6, "helten kan gå fra start og ut gjennom døren, og får to hjerter" + where);
	{
		// Hvert mål på ordentlig: lys, nøkkel og sjeler åpner døren
		for (const Goal goal : {Goal::Sjeler, Goal::Lys, Goal::Nokkel})
		{
			Play q; Run r; FloorSpec s; s.theme = goal == Goal::Nokkel ? Theme::Krypt : Theme::Druknet; s.goal = goal; s.seed = 31; r.lab = true; r.plan = {s}; q.g.begin(r);
			const char* what = goal == Goal::Sjeler ? "sjelene åpner utgangen" : goal == Goal::Lys ? "lysene åpner utgangen" : "nøkkelen åpner utgangen";
			for (int i = 0; i < 400 && !q.g.open; i++)
			{
				q.g.p.inv = 9;
				if (goal == Goal::Lys) { for (const Candle& l : q.g.candles) if (!l.on) { q.g.p.x = l.x; q.g.p.z = l.z; break; } }
				else for (Actor& f : q.g.foes) if (f.alive() && (goal == Goal::Sjeler || f.type == Foe::Vokter)) { q.fell(f); q.g.p.x = f.safe / GridN; q.g.p.z = f.safe % GridN; break; }
				q.wait(.2);
			}
			expect(q.g.open, what);
		}
	}
	{
		Play q; q.g.startRun(1); q.g.foes.clear(); q.g.F.need = 0; q.wait(1.2);
		const Doorway d = q.g.F.doors[0]; q.g.p.x = d.fx ? d.x() + .5 : d.x(); q.g.p.z = d.fx ? d.z() : d.z() + .5; q.wait(.1);
		expect(q.g.leaving == 0, "helten går inn når hen står i døren");
		q.g.foes.push_back(Actor()); q.g.foes.clear(); q.g.p.inv = 9;
		const int hp = q.g.p.hp; q.g.hurt(q.g.p, 1, "test"); expect(q.g.p.hp == hp, "helten tar ikke skade på vei ut");
		q.key("P"); expect(q.g.mode == Mode::Pause, "pause på vei gjennom døren"); q.key("P"); q.wait(3);
		expect(q.g.run.i == 1, "neste etasje kommer etter pausen");
	}
}

// ---------------------------------------------------------------- to utganger
static void veier()
{
	{
		// Etasjene: hvor det er to dører, og at begge veiene alltid kan fullføres
		int forks = 0, wrong = 0, far = 0, close_ = 0, stuck = 0, chests = 0, swapped = 0, n = 0; std::array<double, 3> foes{};
		for (u32 s = 1; s <= 40; s++) for (const DoorDef& d : doorDefs())
		{
			const std::vector<FloorSpec> plan = planDoor(d, s * 41);
			for (size_t i = 0; i < plan.size(); i++)
			{
				const bool boss = plan[i].goal == Goal::Boss, may = d.grade && !boss && i + 1 < plan.size() && plan[i + 1].goal != Goal::Boss, want = d.endless ? plan[i].fork : may; // The Endless Stair har dem sjeldnere, se gruppen stair
				wrong += plan[i].fork != want || (want && !may); forks += want;
				if (boss) continue;
				for (const Road r : {Road::None, Road::Souls, Road::Gear})
				{
					FloorSpec q = plan[i]; q.road = r; Floor F = buildFloor(q); n++; const std::vector<int> way = flood(unbarred(F, false), F.start); foes[static_cast<size_t>(r)] += static_cast<double>(F.foes.size());
					wrong += F.spec.seed != q.seed || F.doors.size() != (q.fork ? 2u : 1u);
					for (const Doorway& w : F.doors) { stuck += way[static_cast<size_t>(w.front)] < 0; wrong += (w.road != Road::None) != q.fork; }
					if (q.fork)
					{
						const Cell &a = F.cells[static_cast<size_t>(F.doors[0].front)], &b = F.cells[static_cast<size_t>(F.doors[1].front)]; const double gap = hyp(a.i - b.i, a.j - b.j);
						wrong += a.room != b.room || F.doors[0].road != Road::Souls || F.doors[1].road != Road::Gear; far += gap > 9; close_ += gap < 4; swapped += a.i - a.j < b.i - b.j;
					}
					int here = 0; const std::vector<int> all = flood(unbarred(F, true), F.start);
					for (const Pot& o : F.pots) if (o.road != Road::None)
					{
						here++; const Cell& c = F.cells[static_cast<size_t>(at(rnd(o.x), rnd(o.z)))]; wrong += o.road != r || c.room != F.gate_().room || o.kind < 3;
						stuck += way[static_cast<size_t>(at(c.i, c.j))] < 0; for (const Doorway& w : F.doors) wrong += hyp(w.x() - o.x, w.z() - o.z) < 1.2;
					}
					chests += here != (r != Road::None);
				}
			}
		}
		expect(forks > 300 && !wrong, "to dører i samme rom når neste etasje ikke er sjefens, aldri i The First Steps: " + std::to_string(wrong) + " feil av " + std::to_string(n));
		expect(!stuck, "begge dørene og kisten kan alltid nås"); expect(!chests, "veien har akkurat én kiste med det som ble lovet"); expect(!close_ && far < forks * 3 / 5, "dørene står hver for seg, men nær nok: " + std::to_string(far) + " av " + std::to_string(forks * 3) + " er lenger fra hverandre enn 9 ruter"); expect(swapped > forks / 2 && swapped < forks * 5 / 2, "hvilken side som er trygg, varierer");
		expect(foes[1] < foes[0] * .9 && foes[2] > foes[0] * 1.15, "færre fiender på den trygge veien og flere på den farlige");
	}
	{
		// Bare den som står i døråpningen, går videre (sak 219). Hver rute helten kan stå på, på alle slags etasjer
		int far = 0, dead = 0, floors = 0, sent = 0, missed = 0, tried = 0; std::string where;
		Play q; q.g.save = Save();
		for (u32 s = 1; s <= 25; s++) for (int door = 0; door <= 3; door++)
		{
			q.g.begin(q.g.runFor(door, s)); q.g.foes.clear(); if (q.g.F.theme().boss) continue;
			floors++; const std::vector<int> way = flood(unbarred(q.g.F, false), q.g.F.start); double x = q.g.p.x, z = q.g.p.z;
			for (size_t i = 0; i < way.size(); i++)
			{
				const Cell& c = q.g.F.cells[i]; if (way[i] < 0 || !q.g.stand(c.i, c.j)) continue;
				q.g.p.x = c.i; q.g.p.z = c.j;
				for (const Doorway& d : q.g.F.doors)
				{
					const bool in = q.g.atDoor(d), front = static_cast<int>(i) == d.front; dead += front && !in;
					if (in && !front) { if (!far++) where = ", frø " + std::to_string(s) + " dør " + std::to_string(door); x = c.i; z = c.j; }
				}
			}
			if (floors % 5) continue;
			q.g.p.x = x; q.g.p.z = z; q.g.got = q.g.F.need; q.wait(.1); sent += q.g.leaving >= 0 || q.g.run.i;
		}
		expect(floors > 90 && !far && !sent, "ingen blir sendt videre langt fra døren: " + std::to_string(far) + " ruter på " + std::to_string(floors) + " etasjer" + where); expect(!dead, "og ruten foran døren virker alltid");
		// Dash og full fart rett mot døren, også med få bilder i sekundet og litt på skrå
		for (const double fps : {20., 60., 144.}) for (const double from : {1.2, 2., 3.4}) for (const double skew : {-.3, 0., .3}) for (size_t k = 0; k < 2; k++) for (const bool dash : {false, true})
		{
			q.g.botX = q.g.botZ = 0; q.g.begin(q.g.runFor(1, 7)); q.g.foes.clear(); q.g.save.tree(q.g.p.cls).sum[static_cast<size_t>(Stat::Speed)] = 60; q.g.save.tree(q.g.p.cls).sum[static_cast<size_t>(Stat::DashFar)] = 1;
			q.g.F.need = 0; q.g.p.x = q.g.F.cells[static_cast<size_t>(q.g.F.start)].i; q.wait(1.2); if (q.g.leaving >= 0) { sent++; continue; }
			const Doorway d = q.g.F.doors[k]; q.g.p.x = d.x() + (d.fx ? from : skew); q.g.p.z = d.z() + (d.fx ? skew : from); q.g.p.dash = q.g.p.dcd = 0; if (!q.g.stand(q.g.p.x, q.g.p.z) || !q.g.stand(q.g.p.x - (d.fx ? .5 : 0), q.g.p.z - (d.fx ? 0 : .5))) continue; tried++; q.g.useBot = true; q.g.botX = d.fx ? -1 : 0; q.g.botZ = d.fx ? 0 : -1;
			for (int i = 0; i < fps * 1.5 && q.g.leaving < 0; i++) { Input in; in.dash = dash && !i; q.g.tick(1 / fps, in); }
			missed += q.g.leaving != static_cast<int>(k);
		}
		expect(!missed && !sent && tried > 80, "dash og høy fart inn i døren virker fortsatt: " + std::to_string(missed) + " bom av " + std::to_string(tried));
	}
	for (const int door : {1, 3}) for (const Road r : {Road::Souls, Road::Gear})
	{
		// Hele veien: velge dør, komme fram, og få det skiltet lovet
		Play q; q.g.save = Save(); q.g.save.cleared = {"steps"}; q.g.startRun(door); if (door > 2) for (u32 k_ = 1; !q.g.F.spec.fork; k_++) q.g.begin(q.g.runFor(door, k_)); const std::string at_ = std::string(door > 2 ? "The Endless Stair" : "The Bell Tower") + (r == Road::Gear ? ", farlig: " : ", trygg: "); q.g.foes.clear(); q.g.p.inv = 1e9;
		const size_t k = r == Road::Gear; q.wait(.1); expect(q.g.F.doors.size() == 2 && q.g.F.doors[k].road == r, at_ + "første etasje har to dører");
		const Doorway d = q.g.F.doors[k]; auto stand_ = [&](double o) { q.g.p.x = d.x() + (d.fx ? o : 0); q.g.p.z = d.z() + (d.fx ? 0 : o); };
		stand_(1.4); q.wait(.2); expect(q.g.nearWay() == static_cast<int>(k) && q.g.signBox[2] > 0, at_ + "skiltet vises før dørene er åpne"); stand_(.5); q.wait(.5); expect(q.g.leaving < 0 && q.g.run.i == 0, at_ + "en stengt dør slipper ingen inn");
		q.g.F.need = 0; q.wait(2.5); for (int i = 0; i < 4 && q.g.mode != Mode::Play; i++) { q.key("One"); q.wait(1.5); q.key("Enter"); q.wait(1.5); } expect(q.g.run.i == 1 && q.g.F.spec.road == r && q.g.run.plan[1].road == r, at_ + "neste etasje er den man valgte");
		int found = 0; for (Pot& o : q.g.pots) if (o.road == r) { found++; const int souls = static_cast<int>(q.g.souls.size()); const size_t drops = q.g.drops.size(); q.g.smash(o, 0, 1); expect(r == Road::Souls ? static_cast<int>(q.g.souls.size()) == souls + roadSouls(1) && q.g.drops.size() == drops : q.g.drops.size() == drops + 1 && q.g.drops.back().it.rarity >= Rarity::Rare, at_ + "kisten gir det skiltet lovet"); }
		expect(found == 1 && q.g.save.stats.count[r == Road::Gear ? "roads.gear" : "roads.souls"] == 1, at_ + "og valget telles");
	}
	{
		// Skiltet i ulike størrelser: innenfor skjermen og aldri over helten
		int seen_ = 0, over_ = 0, out = 0, map_ = 0;
		for (const auto& z : {std::pair<int, int>{1280, 720}, {1920, 1080}, {2560, 1440}}) for (u32 s = 1; s <= 12; s++)
		{
			Play q(s); q.g.save = Save(); q.g.save.cleared = {"steps"}; q.g.resize(z.first, z.second); q.g.startRun(s % 3 ? 1 : 3); q.g.foes.clear(); q.g.p.inv = 1e9; if (s % 2) { q.g.F.need = 0; }
			for (const Doorway& d : std::vector<Doorway>(q.g.F.doors)) for (const auto& o : {std::pair<double, double>{1.2, 0}, {1.6, 1.4}, {1.6, -1.4}, {2.6, 0}})
			{
				const double x = d.x() + (d.fx ? o.first : o.second), y = d.z() + (d.fx ? o.second : o.first); if (!q.g.stand(x, y)) continue;
				q.g.p.x = x; q.g.p.z = y; q.wait(1.2); const auto b = q.g.signBox, h = q.g.heroBox; if (!b[2]) { out += q.g.leaving < 0; continue; }
				const auto m = q.g.mapBox(); map_ += b[0] + b[2] > m[0] && b[1] < m[3]; seen_++; over_ += b[0] < h[0] + h[2] && h[0] < b[0] + b[2] && b[1] < h[1] + h[3] && h[1] < b[1] + b[3]; out += b[0] < 0 || b[1] < 0 || b[0] + b[2] > q.g.shownW() || b[1] + b[3] > q.g.shownH();
			}
		}
		expect(!map_, "skiltet ligger aldri over kartet eller teksten under det (" + std::to_string(map_) + ")");
		expect(seen_ > 100 && !over_ && !out, "skiltet dekker aldri helten og er alltid på skjermen (" + std::to_string(seen_) + " plasser, " + std::to_string(over_) + " over helten, " + std::to_string(out) + " utenfor)");
	}
}

// ---------------------------------------------------------------- sjefene
/** Til The Bell Ringer eller vokteren. The Choirmaster har sine egne prøver i choir.cpp. */
static void toBoss(Play& q, int door) { do q.g.startRun(door); while (q.g.run.plan.back().boss != doorDefs()[static_cast<size_t>(door)].boss); q.g.run.i = static_cast<int>(q.g.run.plan.size()) - 1; q.g.enter(); q.g.useBot = true; q.g.botX = q.g.botZ = 0; }

static void sjefer()
{
	for (const int door : {1, 2})
	{
		Play q; toBoss(q, door); q.g.p.inv = 1e9;
		std::set<int> moves; size_t rings = 0, fan = 0, most = 0; bool still = true;
		for (int half = 0; half < 2; half++)
		{
			Actor* b = q.g.boss(); expect(b != nullptr, "The Bell Ringer finnes bak dør " + std::to_string(door + 1));
			if (!b) return;
			if (half) b->hp = b->max / 2 - 1;
			rings = fan = 0;
			for (int i = 0; i < 60 * 60; i++)
			{
				const Room& m = q.g.F.rooms[0]; const double a = i / 60. * .5, r = i % 1200 < 600 ? 4 : 1.8;
				q.g.p.x = b->x + std::sin(a) * r; q.g.p.z = b->z + std::cos(a) * r;
				if (!q.g.cellAt(q.g.p.x, q.g.p.z)) { q.g.p.x = m.cx; q.g.p.z = m.cz; }
				const auto own = [&] { return static_cast<size_t>(std::count_if(q.g.shots.begin(), q.g.shots.end(), [&](const Shot& e) { return !e.mine && e.why == b->D->name; })); }; // pilene til bueskytterne teller ikke
				const size_t before = own();
				q.g.step(1 / 60.);
				if (b->st == St::Wind) moves.insert(static_cast<int>(b->move));
				rings = std::max(rings, q.g.rings.size()); if (b->move == Move::Vifte && b->st == St::Rest) fan = std::max(fan, own() - std::min(before, own()));
				most = std::max(most, q.g.foes.size()); still &= q.g.cellAt(b->x, b->z) != nullptr;
			}
			expect(fan == (half ? 9u : 7u), std::string("viften har ") + (half ? "ni" : "sju") + " kuler " + (half ? "når sjefen er halvveis nede" : "i starten") + " (målt " + std::to_string(fan) + ")");
			expect(rings >= (half ? 2u : 1u), half ? "klokkeslaget gir to ringer når sjefen er halvveis nede" : "klokkeslaget gir en ring");
		}
		expect(moves.count(static_cast<int>(Move::Bolge)) && moves.count(static_cast<int>(Move::Vifte)) && moves.count(static_cast<int>(Move::Vekk)) && moves.count(static_cast<int>(Move::Hugg)), "The Bell Ringer bruker alle fire angrepene");
		expect(most < 12, "sjefen fyller ikke rommet med fiender (flest " + std::to_string(most) + ")");
		expect(still, "sjefen blir i rommet");
	}
	for (const int door : {0, 1, 2}) for (int c = 0; c < 3; c++)
	{
		// Felles med ekte angrep, ikke ved å sette liv til null
		Play q; q.g.save.cls = static_cast<Cls>(c); toBoss(q, door); q.g.p.inv = 1e9;
		const int souls = q.g.save.souls;
		for (int i = 0; i < 900 && q.g.mode == Mode::Play; i++)
		{
			if (const Actor* b = q.g.boss()) { q.g.p.x = b->x; q.g.p.z = b->z + (c ? 3 : 1.4); if (!q.g.cellAt(q.g.p.x, q.g.p.z)) q.g.p.z = b->z - (c ? 3 : 1.4); q.strike(*b); } else q.wait(.2);
		}
		q.wait(.2);
		const std::string who = std::string(classDef(static_cast<Cls>(c)).name) + " feller sjefen bak dør " + std::to_string(door + 1);
		expect(q.g.mode == Mode::End && q.g.won && q.g.save.done(doorDefs()[static_cast<size_t>(door)].id) && q.g.save.souls >= souls + (door ? 25 : 12), who + ", og runden, døren og sjelene lagres");
	}
	{
		Play q; toBoss(q, 1); q.g.p.hp = 1; q.g.p.inv = 0; q.g.hurt(q.g.p, 1, "The Bell Ringer");
		q.fell(*q.g.boss()); q.wait(4);
		expect(q.g.mode == Mode::End && !q.g.won && !q.g.save.done("bell") && q.g.save.stats.runs == 1, "dør begge samtidig, teller det som død, og bare én runde");
	}
}

// ---------------------------------------------------------------- dørene
static void dorer()
{
	Play q; q.g.save = Save(); q.g.enterHub();
	const char* text[] = {"første", "andre", "tredje"};
	for (size_t i = 0; i < 3; i++)
	{
		for (size_t k = i + 1; k < 3; k++) { q.walk(q.g.F.doors[k].front); q.key("E"); q.wait(1.5); expect(q.g.F.spec.hub, std::string("den ") + text[k] + " døren er låst etter " + std::to_string(i) + " seire"); }
		const bool in = q.enter(i);
		expect(in && !q.g.F.spec.hub && q.g.run.door == static_cast<int>(i), std::string("helten går til fots inn den ") + text[i] + " døren");
		if (!in || q.g.F.spec.hub) return;
		q.g.run.i = static_cast<int>(q.g.run.plan.size()) - 1; q.g.enter(); q.wait(1);
		q.g.p.inv = 9; q.fell(*q.g.boss()); q.wait(4);
		expect(q.g.mode == Mode::End && q.g.won, std::string("seier bak den ") + text[i] + " døren");
		// Avslutt og start spillet på nytt: seieren skal være husket
		Save s; s.read(q.g.save.write()); expect(s.cleared == q.g.save.cleared, "seieren huskes etter omstart");
		q.key("Enter"); q.wait(.5); expect(q.g.F.spec.hub, "Enter tar helten tilbake til The Hearth");
		q.wait(4);
	}
	expect(!q.enter(0, 2, false) && q.g.F.spec.hub && q.g.mode == Mode::Play && q.g.close == 0, "å gå mot en dør starter ingen runde, men viser skiltet");
	expect(q.g.openDoor().volume > .3, "en åpen dør høres");
	q.key("E"); expect(q.g.mode == Mode::Ask, "E ved døren spør først"); q.wait(1); expect(q.g.mode == Mode::Ask && q.g.F.spec.hub, "og venter på svar");
	q.key("Escape"); q.wait(1); expect(q.g.mode == Mode::Play && q.g.F.spec.hub, "Escape lar helten bli");
	q.key("E"); q.key("D"); q.key("E"); q.wait(3); expect(!q.g.F.spec.hub, "E to ganger går inn, uansett hvilken knapp som er valgt"); q.g.enterHub(); q.wait(.5);
	q.walk(q.g.F.doors[0].front); q.key("Gamepad_FaceButton_Top"); expect(q.g.useKey() == "Y", "kontroller: skiltet viser Y etter bare ett trykk"); q.key("Gamepad_FaceButton_Right"); expect(q.g.mode == Mode::Play && q.g.F.spec.hub, "kontroller: B lar helten bli");
	q.key("Gamepad_FaceButton_Top"); q.key("Gamepad_FaceButton_Bottom"); q.wait(3); expect(!q.g.F.spec.hub, "kontroller: Y og A går inn"); q.g.enterHub(); q.wait(.5);
	q.enter(0); expect(!q.g.F.spec.hub && q.g.run.door == 0, "en klart dør kan spilles igjen");
}

// ---------------------------------------------------------------- håndkontroll og tastatur
static void kontroll()
{
	Play q; q.g.save = Save(); q.g.showMenu(); q.wait(.1);
	q.key("Gamepad_DPad_Down"); q.key("Gamepad_FaceButton_Bottom"); expect(q.g.mode == Mode::Records, "kontroller: åpner Records fra menyen");
	q.key("Gamepad_FaceButton_Right"); expect(q.g.mode == Mode::Menu, "kontroller: B går tilbake");
	q.key("Gamepad_LeftStick_Right"); expect(q.g.save.cls == Cls::Wizard, "kontroller: spaken velger helt"); q.key("Gamepad_DPad_Left");
	q.key("Gamepad_FaceButton_Bottom"); expect(q.g.mode == Mode::Play && q.g.F.spec.hub, "kontroller: A starter spillet"); q.wait(1);
	q.g.save.souls = 100;
	auto by = [&](int cell) { for (const int m : {cell + 1, cell + GridN, cell - 1, cell - GridN}) if (q.g.F.cells[static_cast<size_t>(m)].isFree()) return q.walk(m); return false; };
	by(q.g.F.altar); q.key("Gamepad_FaceButton_Top"); expect(q.g.mode == Mode::Skills && !q.g.save.tree(q.g.save.cls).spent(), "kontroller: Y åpner alteret uten å kjøpe noe");
	q.key("Gamepad_FaceButton_Bottom"); expect(q.g.save.tree(q.g.save.cls).spent() > 0, "kontroller: A kjøper et talent");
	q.key("Gamepad_FaceButton_Right"); expect(q.g.mode == Mode::Play, "kontroller: B lukker alteret");
	by(q.g.F.stone); q.key("Gamepad_FaceButton_Top"); expect(q.g.mode == Mode::Builds, "kontroller: Y åpner oppsettene ved steinen"); q.key("Gamepad_FaceButton_Right");
	by(q.g.F.posts[0]); const Cls was = q.g.p.cls; q.key("Gamepad_FaceButton_Top"); expect(q.g.p.cls != was, "kontroller: Y bytter helt");
	q.key("Gamepad_Special_Right"); expect(q.g.mode == Mode::Pause, "kontroller: Start gir pause"); q.key("Gamepad_FaceButton_Right"); expect(q.g.mode == Mode::Play, "kontroller: B lukker pausen");
	q.key("Gamepad_Special_Left"); expect(q.g.mode == Mode::Character, "kontroller: Back åpner vinduet"); q.key("Gamepad_Special_Left"); expect(q.g.mode == Mode::Play, "kontroller: Back lukker det igjen");
	expect(q.enter(0) && q.g.run.door == 0, "kontroller: går inn døren med spaken");
	q.g.useBot = false; q.g.foes.clear(); q.wait(.5);
	{
		Input in; in.mouseMoved = in.hasMouse = true; in.mouseX = .1; in.mouseY = .1; q.g.tick(1 / 60., in);
		Actor& f = q.g.foes[static_cast<size_t>(q.g.spawn(Foe::Dukke, q.g.p.x + 1.4, q.g.p.z))]; f.hp = 99;
		Input x; x.attack = x.usesPad = x.hasMouse = true; x.mouseX = x.mouseY = .1; q.g.tick(1 / 60., x);
		expect(std::fabs(wrapAngle(q.g.p.dir - std::atan2(f.x - q.g.p.x, f.z - q.g.p.z))) < .2, "kontroller: X sikter mot nærmeste fiende, ikke mot musen");
		q.wait(1); q.key("Gamepad_FaceButton_Bottom"); expect(q.g.p.dash > 0 || q.g.p.dcd > 0, "kontroller: A gir dash");
	}
	// Tastaturet, med alt hver tast gjør på en gang
	for (const char* k : {"E", "Enter"})
	{
		Play n; n.g.save = Save(); n.g.save.souls = 100; n.g.enterHub(); n.wait(.5);
		auto at_ = [&](int cell) { for (const int m : {cell + 1, cell + GridN, cell - 1, cell - GridN}) if (n.g.F.cells[static_cast<size_t>(m)].isFree()) { n.walk(m); return; } };
		at_(n.g.F.altar); n.key(k);
		const bool e = std::string(k) == "Enter"; // Enter åpner og velger i samme trykk
		auto check = [&](bool ok, const std::string& what) { expect(ok, what); };
		check(n.g.mode == Mode::Skills && !n.g.save.tree(n.g.save.cls).spent(), std::string(k) + " åpner alteret uten å kjøpe noe");
		n.g.mode = Mode::Play; n.wait(.1);
		at_(n.g.F.stone); n.key(k);
		check(n.g.mode == Mode::Builds, std::string(k) + " åpner steinen og lar den stå åpen");
	}
}

// ---------------------------------------------------------------- skjermstørrelser
static const int Screens[][2] = {{1280, 720}, {1280, 800}, {1366, 768}, {1440, 900}, {1600, 900}, {1920, 1080}, {1920, 1200}, {2560, 1080}, {2560, 1440}, {3440, 1440}, {3840, 2160}, {5120, 1440}, {1024, 768}, {800, 600}};

static void skjerm()
{
	{
		// Linjene i What's New må få plass på den smaleste skjermen
		std::string bad;
		for (const auto& z : Screens)
		{
			Play q; q.g.save = Save(); q.g.resize(z[0], z[1]); q.g.showMenu(); q.g.mode = Mode::News; q.wait(.05);
			std::vector<std::array<int, 4>> notes; q.g.U.notes = &notes; q.g.tick(1 / 60., Input()); q.g.U.notes = nullptr;
			for (const auto& a : notes) if (a[0] < 0 || a[0] + a[2] > q.g.shownW() - 4 || a[1] + a[3] > q.g.shownH()) bad += " " + std::to_string(z[0]) + "x" + std::to_string(z[1]) + " y " + std::to_string(a[1]);
		}
		expect(bad.empty(), "What's New får plass på alle skjermer" + bad);
	}
	for (const auto& s : Screens)
	{
		const std::string size = std::to_string(s[0]) + "x" + std::to_string(s[1]);
		Play q; q.g.save.souls = 500; q.g.save.learn(q.g.save.cls, 0);
		q.g.resize(s[0], s[1]);
		bool covers = (q.g.R.VW - 1) * q.g.scale() >= s[0] && (q.g.R.VH - 1) * q.g.scale() >= s[1] && q.g.U.W * q.g.uiScale() >= s[0] && q.g.U.H * q.g.uiScale() >= s[1];
		std::string off;
		auto fits = [&](const char* where)
		{
			q.g.U.clear(); q.g.layout();
			// Bare den synlige delen av grensesnittet teller
			const int W = s[0] / q.g.uiScale(), H = s[1] / q.g.uiScale();
			for (const Button& b : q.g.buttons) if (b.x < 0 || b.y < 0 || b.x + b.w > W || b.y + b.h > H) off += std::string(" ") + where + ":" + (b.label.empty() ? "ikon" : b.label);
			for (size_t i = 0; i < q.g.buttons.size(); i++) for (size_t k = 0; k < i; k++) { const Button &a = q.g.buttons[i], &b = q.g.buttons[k]; if (a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h) off += std::string(" ") + where + ": overlapp"; }
		};
		q.g.showMenu(); fits("meny");
		for (const auto& m : {std::pair<Mode, const char*>{Mode::News, "nytt"}, {Mode::Pause, "pause"}, {Mode::Ask, "spørsmål"}, {Mode::End, "slutt"}}) { q.g.mode = m.first; fits(m.second); }
		expect(covers && off.empty(), size + ": bildet dekker skjermen, og alle knappene er synlige" + off);
		q.g.showMenu(); q.wait(.1); q.g.layout();
		Button b; for (const Button& e : q.g.buttons) if (e.label == "Settings") b = e;
		Input in; in.hasMouse = in.mouseMoved = in.click = in.attackByMouse = true; in.mouseX = (b.x + b.w / 2.) * q.g.uiScale() / s[0]; in.mouseY = (b.y + b.h / 2.) * q.g.uiScale() / s[1];
		q.g.tick(1 / 60., in); expect(q.g.mode == Mode::Settings, size + ": musen treffer knappen den peker på");
	}
	{
		// Bytte mellom vindu og fullskjerm midt i en kamp
		Play q; q.g.startRun(1); q.g.p.inv = 1e9; q.wait(.5);
		const double x = q.g.p.x; const int hp = q.g.p.hp; bool ok = true;
		for (int i = 0; i < 40; i++) { const auto& s = Screens[static_cast<size_t>(i * 5 % 14)]; q.g.resize(s[0], s[1]); q.wait(.05); ok &= q.g.mode == Mode::Play && q.g.R.FB.size() == static_cast<size_t>(q.g.R.VW * q.g.R.VH); }
		expect(ok && q.g.p.x == x && q.g.p.hp == hp, "størrelsen kan byttes midt i spillet uten at noe går galt");
	}
}

// ---------------------------------------------------------------- vinduet med faner
/** Alt er møtt, funnet og besøkt, med store tall. */
// Oppslagsverket: antall fiender (også ditt gamle jeg, som ikke har noen side), sider, sjefer og steder, og siden til The Bell Ringer
constexpr int Foes = static_cast<int>(Foe::Dukke), Leaves = Foes - 1, Masters = 4, Places = static_cast<int>(Theme::Hoffet) + 1, Bell = Leaves - Masters + 1, Leafs = Leaves * 2 + 15 + Places + NamedCount; // Leafs er alle sidene til sammen
static void fillJournal(Stats& S)
{
	for (int i = 0; i < Foes; i++) { const std::string id = foeDef(static_cast<Foe>(i)).id; S.kills[id] = 12345; S.deaths[foeDef(static_cast<Foe>(i)).name] = 1234; S.count["dealt.foe." + id] = 1234567; S.count["taken.foe." + id] = 12345; S.count["first.foe." + id] = 20813; S.count["seen." + id + ".galleri"] = 9; S.count["fastest.boss." + id] = 5999; }
	for (int i = 0; i < EchoCount; i++) { const std::string id = std::string("echo.") + echoDef(static_cast<Echo>(i)).id; S.count["taken." + id] = 12345; S.count["top." + id] = 88; S.count["first." + id] = 20813; }
	for (int i = 0; i < FamilyCount; i++) { const std::string id = std::string("hel.") + familyDef(static_cast<Family>(i)).id; S.count["woken." + id] = 1234; S.count["first." + id] = 20813; }
	for (int i = 0; i < CurseCount; i++) { const std::string id = std::string("curse.") + curseDef(static_cast<Curse>(i)).id; S.count["taken." + id] = 1234; S.count["top." + id] = 12; S.count["first." + id] = 20813; }
	for (int i = 0; i < Places; i++) { const std::string id = std::string("floor.") + themeDef(static_cast<Theme>(i)).id; S.count["visits." + id] = 12345; S.count["cleared." + id] = 12345; S.count["deaths." + id] = 1234; S.count["first." + id] = 20813; }
	for (int i = 0; i < NamedCount; i++) { const std::string id = namedDef(i).id; S.count["slain.named." + id] = 12345; S.count["first.named." + id] = 20813; S.deaths[namedName(i)] = 1234; }
	for (const DoorDef& d : doorDefs()) S.count[std::string("top.door.") + d.id] = d.endless ? 1234 : 5;
}

/** Oppslagsverket: ingenting røpes, og alt kan leses med mus, taster og kontroller. */
static void journal()
{
	// Alt som står på siden, og navnene på knappene
	auto read = [](Play& q) { q.g.tick(1 / 60., Input()); std::vector<Canvas::Drawn> t; q.g.U.drawn = &t; q.g.tick(1 / 60., Input()); q.g.U.drawn = nullptr; std::string s; for (const Canvas::Drawn& d : t) if (!d.s.empty()) s += d.s + "|"; for (const Button& b : q.g.buttons) s += b.label + "|"; return s; };
	auto shows = [&](Play& q, const std::string& word) { return read(q).find(word) != std::string::npos; };
	auto find = [](Play& q, int id) { for (const Button& b : q.g.buttons) if (b.id == id) return b; return Button{0, 0, 0, 0, 0, "", 1}; };
	auto click = [&](Play& q, int id) { const Button b = find(q, id); if (!b.id) return false; Input in; in.hasMouse = in.mouseMoved = in.click = in.attackByMouse = true; in.mouseX = (b.x + b.w / 2.) * q.g.uiScale() / (q.g.viewW * q.g.scale()); in.mouseY = (b.y + b.h / 2.) * q.g.uiScale() / (q.g.viewH * q.g.scale()); q.g.tick(1 / 60., in); q.g.tick(1 / 60., Input()); return true; };
	for (const auto& z : Screens)
	{
		Play q; q.g.save = Save(); q.g.resize(z[0], z[1]); q.g.enterHub(); q.wait(.2); q.key("J"); std::string told;
		std::vector<std::string> names;
		for (int i = 0; i < Foes; i++) names.push_back(foeDef(static_cast<Foe>(i)).name);
		for (int i = 0; i < EchoCount; i++) names.push_back(echoDef(static_cast<Echo>(i)).name);
		for (int i = 0; i < FamilyCount; i++) names.push_back(familyDef(static_cast<Family>(i)).hel);
		for (int i = 0; i < CurseCount; i++) names.push_back(curseDef(static_cast<Curse>(i)).name);
		for (int i = 0; i < Places; i++) names.push_back(themeDef(static_cast<Theme>(i)).name);
		for (int p = 0; p < 3; p++) for (int k = 0; k < 16; k++)
		{
			q.g.page[2] = p; q.g.leaf[static_cast<size_t>(p)] = k; q.g.reading = true; const std::string all = read(q);
			for (const std::string& n : names) if (all.find(n) != std::string::npos) told += " " + n;
		}
		expect(told.empty(), std::to_string(z[0]) + "x" + std::to_string(z[1]) + ": et tomt oppslagsverk røper ingen navn" + told.substr(0, 200));
	}
	{
		Play q; q.g.save = Save(); Stats& S = q.g.save.stats; S.kills["skjelett"] = 812; S.count["first.foe.klokkeren"] = 20813; S.deaths["Ghoul"] = 3; q.g.resize(1920, 1080); q.g.enterHub(); q.wait(.2); q.key("J");
		expect(shows(q, "812") && shows(q, "Skeleton"), "en fiende fra en eldre lagring er møtt"); q.g.leaf[0] = Bell; expect(shows(q, "The Bell Ringer") && shows(q, "1 of " + std::to_string(Masters) + " met") && shows(q, "2 of " + std::to_string(Leaves - Masters) + " met"), "en sjef er møtt også før den er slått");
		q.g.leaf[0] = 0; q.wait(.05); expect(click(q, 36) && q.g.reading && shows(q, "How to fight it"), "musen åpner siden");
		click(q, 39); const int second = q.g.leaf[0]; click(q, 39); const int third = q.g.leaf[0]; click(q, 39); expect(second == 2 && third == Bell && q.g.leaf[0] == 0, "Next blar bare til dem man har møtt"); click(q, 38); expect(q.g.leaf[0] == Bell && shows(q, "Fastest victory"), "Previous blar tilbake, og sjefen har egen rekord");
		q.key("Escape"); expect(q.g.mode == Mode::Journal && !q.g.reading, "Escape går tilbake til alle fiendene"); q.key("Escape"); expect(q.g.mode == Mode::Play, "og så ut");
		q.key("J"); q.g.pick = 60; q.wait(.05); q.key("Right"); q.key("Right"); expect(q.g.leaf[0] == 2, "piltastene velger fienden"); q.key("Enter"); expect(q.g.reading, "Enter åpner siden"); q.key("Enter"); expect(q.g.leaf[0] == Bell, "og blar videre");
		q.key("Gamepad_FaceButton_Right"); expect(q.g.mode == Mode::Journal && !q.g.reading, "kontroller: B går tilbake"); q.g.pick = 61; q.wait(.05); q.key("Enter"); q.key("Enter"); expect(!q.g.reading, "en fiende man ikke har møtt, har ingen side");
		click(q, 51); expect(q.g.page[2] == 1 && shows(q, "0 of 9 found"), "Echoes har egen side"); click(q, 52); expect(shows(q, "0 of " + std::to_string(Places) + " visited"), "og stedene har sin"); click(q, 53); expect(shows(q, "15 met") && !shows(q, "Orrin"), "The Named Dead har sin, og røper ingen navn"); q.g.save.stats.count["first.named.ildmur"] = 20000; q.g.leaf[3] = 0; expect(shows(q, "Orrin the Burning Wall") && shows(q, "1 of 15 met"), "den man har møtt, står med navn");
	}
	{
		// Alle rutene kan nås med piltastene
		std::string lost_;
		for (const auto& z : Screens) for (int p = 0; p < 4; p++)
		{
			Play q; q.g.save = Save(); fillJournal(q.g.save.stats); q.g.resize(z[0], z[1]); q.g.enterHub(); q.wait(.1); q.key("J"); q.g.page[2] = p; q.wait(.05);
			std::set<int> seen{60}; std::vector<int> next{60}; const size_t all = p == 0 ? Leaves : p == 1 || p == 3 ? 15 : Places;
			while (!next.empty()) { const int from = next.back(); next.pop_back(); for (const char* k : {"Up", "Down", "Left", "Right"}) { q.g.pick = from; q.key(k); if (q.g.pick >= 60 && seen.insert(q.g.pick).second) next.push_back(q.g.pick); } }
			if (seen.size() != all) lost_ += " " + std::to_string(z[0]) + "/" + std::to_string(p) + ":" + std::to_string(seen.size());
		}
		expect(lost_.empty(), "piltastene når alle rutene på alle sidene" + lost_);
	}
	{
		// Tallene på sidene kommer fra rundene
		auto n = [](const Save& s, const std::string& k) { const auto it = s.stats.count.find(k); return it == s.stats.count.end() ? 0 : it->second; };
		Play q; q.g.save = Save(); q.g.startRun(0); q.wait(.1); const std::string at_ = q.g.F.theme().id; Actor& f = q.foe(Foe::Gast, 2); q.g.meet(f); q.g.meet(f);
		expect(n(q.g.save, "seen.gast." + at_) == 1, "stedet der en fiende møtes, føres én gang per fiende"); q.g.finish(false); expect(n(q.g.save, "cleared.floor." + at_) == 1 && q.g.run.i == 1, "en klart etasje føres");
		const std::string next = q.g.F.theme().id; q.g.cause = "Ghoul"; q.g.die(); expect(n(q.g.save, "deaths.floor." + next) == 1 && n(q.g.save, "cleared.floor." + next) == 0, "og et dødsfall føres på stedet");
		Save again; again.read(q.g.save.write()); expect(again.stats.count == q.g.save.stats.count, "tallene overlever omstart");
		Play r_; r_.g.save = Save(); r_.room(); r_.g.finish(false); expect(!n(r_.g.save, "cleared.floor.krypt"), "øvingsrommet teller ikke");
	}
	{
		// En lagring fra før tellerne kom, vet bare hvilke dører som er klart
		Play q; q.g.save = Save(); q.g.save.cleared = {"steps", "bell"}; q.g.resize(1920, 1080); q.g.enterHub(); q.wait(.2); q.key("J"); q.g.page[2] = 2; const std::string all = read(q);
		expect(all.find("The First Steps|4/4|") != std::string::npos && all.find("The Bell Tower|5/5|") != std::string::npos && all.find("The Restless Tower|-|") != std::string::npos, "dører klart i en eldre utgave vises som klart");
	}
	{ Play q; bool ok = true; for (int i = 0; i < Places; i++) { const auto v = q.g.assets.views.find(themeDef(static_cast<Theme>(i)).id); ok &= v != q.g.assets.views.end() && v->second.px.size() == static_cast<size_t>(v->second.w * v->second.h); } expect(ok, "alle stedene har et bilde"); }
}

static void vindu()
{
	const Mode All[] = {Mode::Character, Mode::Skills, Mode::Journal, Mode::Map, Mode::Records, Mode::Settings};
	const int Pages[] = {1, 1, 1, 1, 3, 4};
	auto point = [](Play& q, double x, double y, bool click) { Input in; in.hasMouse = in.mouseMoved = true; in.click = in.attackByMouse = click; in.mouseX = x * q.g.uiScale() / (q.g.viewW * q.g.scale()); in.mouseY = y * q.g.uiScale() / (q.g.viewH * q.g.scale()); q.g.tick(1 / 60., in); };
	auto find = [](Play& q, int id) { for (const Button& b : q.g.buttons) if (b.id == id) return b; return Button{0, 0, 0, 0, 0, "", 1}; };
	auto click = [&](Play& q, int id) { const Button b = find(q, id); if (!b.id) return false; point(q, b.x + b.w / 2., b.y + b.h / 2., true); q.g.tick(1 / 60., Input()); return true; };
	{
		Play q; q.g.save = Save(); q.g.enterHub(); q.wait(.5);
		const char* Key[] = {"C", "T", "J", "M", "L"}; bool ok = true;
		for (int i = 0; i < 5; i++) { q.key(Key[i]); ok &= q.g.mode == All[i]; q.key(Key[i]); ok &= q.g.mode == Mode::Play; }
		q.key("Tab"); ok &= q.g.mode == Mode::Map; q.key("T"); ok &= q.g.mode == Mode::Skills; q.key("Escape"); ok &= q.g.mode == Mode::Play;
		expect(ok, "hver fane har en tast som åpner og lukker den");
		q.key("C"); ok = true; for (int i = 1; i <= 6; i++) { q.key("Gamepad_RightShoulder"); ok &= q.g.mode == All[i % 6]; } q.key("Gamepad_LeftShoulder"); ok &= q.g.mode == Mode::Settings;
		expect(ok, "kontroller: skulderknappene går gjennom alle fanene"); q.key("Gamepad_FaceButton_Right"); expect(q.g.mode == Mode::Play, "kontroller: B lukker vinduet");
	}
	{
		Play q; q.room(); q.g.useBot = false; q.g.save.souls = 999; Actor& f = q.foe(Foe::Skjelett, 3); q.wait(.2);
		q.key("M"); const double x = f.x, time = q.g.run.time; const int hp = q.g.p.hp; q.wait(3); expect(f.x == x && q.g.run.time == time && q.g.p.hp == hp, "spillet står stille mens vinduet er åpent");
		q.key("T"); q.key("Enter"); expect(!q.g.save.tree(q.g.save.cls).spent() && q.g.save.souls == 999, "talenter kan leses, men ikke kjøpes, midt i en runde"); q.key("Escape");
		q.key("Escape"); expect(q.g.mode == Mode::Pause, "Escape gir pause"); q.key("S"); q.key("Enter"); expect(q.g.mode == Mode::Settings, "pausen åpner Settings"); q.key("Escape"); expect(q.g.mode == Mode::Pause, "og Escape går tilbake til pausen"); q.key("Escape"); expect(q.g.mode == Mode::Play, "Escape lukker pausen");
	}
	{
		Play q; q.g.save = Save(); q.g.showMenu(); q.wait(.1); q.key("S"); q.key("Enter"); expect(q.g.mode == Mode::Records && !find(q, 43).id && find(q, 41).id, "fra menyen er kartet borte, og resten er der"); q.key("T"); q.key("Enter"); expect(!q.g.save.tree(q.g.save.cls).spent(), "menyen selger ikke talenter"); q.key("Escape"); expect(q.g.mode == Mode::Menu, "Escape går tilbake til menyen");
	}
	{
		// Musen velger først, og kjøper med knappen
		Play q; q.g.save = Save(); q.g.save.souls = 100; q.g.enterHub(); q.wait(.3); q.key("T"); q.wait(.4);
		const int i = talentIndex(q.g.save.cls, "keen"); expect(click(q, 100 + i) && q.g.node == i && !q.g.save.tree(q.g.save.cls).spent(), "et klikk velger et talent uten å kjøpe det");
		point(q, 5, 5, false); expect(click(q, 32) && q.g.save.tree(q.g.save.cls).has(i), "knappen Learn kjøper det"); expect(click(q, 34) && q.g.save.souls == 100 && !q.g.save.tree(q.g.save.cls).spent(), "Forget all gir alt tilbake");
		const double was = q.g.panX; const Button b = find(q, 100 + i); const double x = b.x + 60, y = b.y + 40; point(q, x, y, true); for (int k = 0; k < 10; k++) { Input in; in.hasMouse = in.mouseMoved = in.attackByMouse = true; in.mouseX = (x + k * 5) * q.g.uiScale() / (q.g.viewW * q.g.scale()); in.mouseY = y * q.g.uiScale() / (q.g.viewH * q.g.scale()); q.g.tick(1 / 60., in); }
		expect(q.g.panX > was + 30, "treet kan dras med musen");
		q.key("Z"); expect(q.g.whole, "Z viser hele treet"); q.wait(.1); int n = 0; for (const Button& e : q.g.buttons) n += e.id >= 100; expect(n == TalentCount, "alle talentene er synlige da");
	}
	{
		// Alle talentene kan nås med piltastene
		bool all = true;
		for (const bool whole : {false, true}) for (int c = 0; c < 3; c++)
		{
			Play q; q.g.save = Save(); q.g.save.cls = static_cast<Cls>(c); q.g.resize(1280, 720); q.g.enterHub(); q.wait(.2); q.key("T"); q.g.whole = whole; q.wait(.3);
			std::set<int> found{q.g.node}; std::vector<int> next{q.g.node};
			while (!next.empty())
			{
				const int from = next.back(); next.pop_back();
				for (const char* k : {"Up", "Down", "Left", "Right"}) { q.g.node = from; q.g.pick = 100 + from; q.wait(.05); q.key(k); if (q.g.pick >= 100 && found.insert(q.g.node).second) next.push_back(q.g.node); }
			}
			all &= found.size() == static_cast<size_t>(TalentCount);
		}
		expect(all, "piltastene når alle talentene, tett på og med hele treet");
	}
	{
		Play q; q.g.enterHub(); q.wait(.5); q.g.p.x += 0; const std::array<int, 3> b = q.g.barAt(3);
		point(q, b[0] + 9, b[1] + 9, false); point(q, b[0] + 9, b[1] + 9, true); expect(q.g.mode == Mode::Map, "de små knappene åpner vinduet");
		Play r; r.room(); r.g.useBot = false; r.foe(Foe::Vakt, 3); r.wait(.4); const std::array<int, 3> e = r.g.barAt(3);
		point(r, e[0] + 9, e[1] + 9, false); point(r, e[0] + 9, e[1] + 9, true); r.wait(.05); expect(r.g.danger && r.g.mode == Mode::Play && r.g.p.cd > 0, "i kamp blir et klikk der et slag");
	}
	{
		Play q; q.g.save = Save(); q.g.enterHub(); q.key("L"); q.key("E"); for (int i = 0; i < 1; i++) click(q, 51);
		click(q, 27); click(q, 25); const bool off = !q.g.save.flash && q.g.flipFull; q.g.slide(24, 0); Save s; s.read(q.g.save.write());
		expect(off && !s.flash && s.shake < .001 && s.fadeBar && !s.numbers, "valgene i Settings virker og lagres");
		q.g.shake = 0; q.g.kick(.5, 0); expect(q.g.shake == 0, "uten risting står skjermen i ro"); click(q, 30); expect(q.g.save.flash && q.g.save.shake == 1, "Reset setter dem tilbake");
	}
	{ Play q; q.g.showMenu(); q.wait(.1); q.g.openWindow(Mode::Settings); q.wait(.1); const Button b = find(q, 20); point(q, b.x + b.w * .25, b.y + 9, true); const bool a = std::fabs(q.g.save.volume - .25) < .02; Input in; in.hasMouse = in.mouseMoved = in.attackByMouse = true; in.mouseX = (b.x + b.w * .75) * q.g.uiScale() / (q.g.viewW * q.g.scale()); q.g.tick(1 / 60., in); expect(a && std::fabs(q.g.save.volume - .75) < .02, "lyden kan dras med musen"); }
	{ Play q; bool ok = true; for (int c = 0; c < 3; c++) for (const TalentDef& d : talentDefs(static_cast<Cls>(c))) { static const std::map<std::string, std::string> Loan = {{"boneshield", "bshield"}, {"slam", "leap"}, {"ricochet", "rico"}, {"frostnova", "tomb"}}; const auto l = Loan.find(d.id); if (!q.g.assets.icons.count(l == Loan.end() ? d.id : l->second)) { ok = false; std::printf("  mangler ikon: %s\n", d.id); } } expect(ok, "alle talentene har et ikon"); }
	// Ingen tekst går utenfor vinduet eller over en annen tekst, på noen skjerm
	for (const auto& z : Screens) for (const bool large : {false, true})
	{
		Play q; q.g.save = Save(); q.g.save.large = large; q.g.save.souls = 21450; Stats& S = q.g.save.stats; S.runs = 1340; S.wins = 211; S.best = 15; S.time = 400000;
		for (const char* k : {"damage", "swings", "arrows", "bolts", "abilities", "hits taken", "souls", "candles", "broken", "dashes", "steps"}) S.count[k] = 1234567;
		for (int i = 0; i < Foes; i++) S.kills[foeDef(static_cast<Foe>(i)).id] = 12345; S.deaths["Your Former Self"] = 5; S.byClass["hunter"] = 1234;
		S.log.assign(20, "hunter door 2 seed 1 loop 3 floor 15 klokke 59:59 kills 1234 damage 1 souls 9 Your Former Self"); S.log.push_back("warrior door 1 seed 1 loop 1 floor 5 klokke 17:51 kills 65 damage 9 souls 9 victory");
		q.g.resize(z[0], z[1]); if (large && !q.g.roomForLarge) continue;
		q.g.startRun(1); for (int i = 0; i < 64; i++) q.g.save.learn(q.g.save.cls, i); q.wait(.3); std::string bad;
		for (int m = 0; m < 6; m++) for (int k = 0; k < (m == 1 ? 64 : m == 2 ? Leafs * 2 : Pages[m]); k++)
		{
			q.g.openWindow(All[m]); if (m == 1) q.g.node = k; else if (m == 2) { const int e = k % Leafs, foes_ = Leaves * 2; if (k == Leafs) fillJournal(S); q.g.page[2] = e < foes_ ? 0 : e < foes_ + 15 ? 1 : e < foes_ + 15 + Places ? 2 : 3; q.g.leaf = {e % Leaves, std::max(0, e - foes_) % 15, std::max(0, e - foes_ - 15) % Places, std::max(0, e - foes_ - 15 - Places) % 15}; q.g.reading = e >= Leaves && e < foes_; } else q.g.page[static_cast<size_t>(m)] = k;
			q.g.padUsed = k % 2; q.wait(.05); std::vector<std::array<int, 4>> t; q.g.U.notes = &t; q.g.tick(1 / 60., Input()); q.g.U.notes = nullptr;
			const auto& P = q.g.pane; const int tree = P.X + P.W - (P.small ? 178 : 232) - 10; const std::string at_ = " " + std::to_string(m) + "/" + std::to_string(k);
			// Inne i treet kan navn og priser ligge delvis utenfor utsnittet
			if (m == 1) t.erase(std::remove_if(t.begin(), t.end(), [&](const std::array<int, 4>& e) { return e[0] < tree && e[1] >= P.Y - 10; }), t.end());
			for (size_t i = 0; i < t.size(); i++) { const auto& a = t[i]; if (a[0] < P.x + 4 || a[1] < P.y || a[0] + a[2] > P.x + P.w - 2 || a[1] + a[3] > P.y + P.h) bad += at_ + " utenfor"; for (size_t j = 0; j < i; j++) { const auto& b = t[j]; if (a[2] && b[2] && a[0] < b[0] + b[2] && b[0] < a[0] + a[2] && a[1] < b[1] + b[3] && b[1] < a[1] + a[3]) bad += at_ + " overlapp"; } }
			for (size_t i = 0; i < q.g.buttons.size(); i++) for (size_t j = 0; j < i; j++) { const Button &a = q.g.buttons[i], &b = q.g.buttons[j]; if (a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h) bad += at_ + " knapper"; }
			if (bad.size() > 200) break;
		}
		expect(bad.empty(), std::to_string(z[0]) + "x" + std::to_string(z[1]) + (large ? " stor tekst" : "") + ": alt i vinduet får plass" + bad.substr(0, 200));
	}
}

// ---------------------------------------------------------------- evner og talenter
static void evner()
{
	auto give = [](Play& q, std::initializer_list<const char*> ids) { const Cls c = q.g.p.cls; for (const char* id : ids) { const int i = talentIndex(c, id); if (i < 0) expect(false, std::string(id) + " finnes hos " + classDef(c).name); else q.g.save.tree(c).add(c, i); } };
	// Fiender som bare tar imot, så tallene er rene
	auto still = [](Play& q, double dx, double dz = 0, Foe f = Foe::Skjelett) -> Actor& { Actor& a = q.foe(f, dx, dz); a.st = St::Rest; a.t = 99; a.hp = a.max = 40; return a; };
	auto lost = [](const Actor& a) { return 40 - a.hp; };

	{ Play q; q.room(); expect(!q.g.cast(q.g.p, 0), "uten talentet skjer ingenting"); }
	{
		Play q; q.room(); give(q, {"reap"}); q.g.p.dir = Tau / 4; Actor& a = still(q, 2); still(q, -2);
		expect(q.g.cast(q.g.p, 0) && lost(a) == 3 && lost(q.g.foes[1]) == 0, "Reaper's Arc treffer foran, ikke bak"); expect(!q.g.cast(q.g.p, 0), "evnen må lades opp"); q.wait(10.2); expect(q.g.cast(q.g.p, 0), "og er klar igjen etterpå");
	}
	{
		Play q; q.room(); give(q, {"slam"}); still(q, 1.5); still(q, -1.5); Actor& w = still(q, 0, 1.5); w.st = St::Wind; w.t = .3; w.wl = 1; q.g.p.inv = 0;
		q.g.cast(q.g.p, 0); expect(lost(q.g.foes[0]) == 2 && lost(q.g.foes[1]) == 2 && q.g.foes[2].st == St::Rest && q.g.foes[2].stun > 1, "Grave Slam treffer rundt og avbryter angrep");
	}
	{
		Play q; q.room(); give(q, {"boneshield"}); q.g.cast(q.g.p, 0); const int hp = q.g.p.hp;
		for (int i = 0; i < 3; i++) { q.g.p.inv = 0; q.g.hurt(q.g.p, 1, "x"); } expect(q.g.p.hp == hp - 1, "Bone Shield stopper to treff, ikke tre");
		q.wait(25); q.g.cast(q.g.p, 0); q.wait(8.2); q.g.p.inv = 0; q.g.hurt(q.g.p, 1, "x"); expect(q.g.p.hp == hp - 2, "og varer i åtte sekunder");
	}
	{
		Play q; q.room(Cls::Wizard); give(q, {"lance"}); q.g.p.dir = Tau / 4; for (const double d : {1.5, 2.5, 3.5}) still(q, d); q.g.cast(q.g.p, 0); q.wait(.5);
		expect(lost(q.g.foes[0]) == 3 && lost(q.g.foes[1]) == 3 && lost(q.g.foes[2]) == 3, "Soul Lance går gjennom alle");
	}
	{
		Play q; q.room(Cls::Wizard); give(q, {"frostnova"}); Actor& a = q.foe(Foe::Skjelett, 2); a.st = St::Chase; a.hp = a.max = 40; q.g.p.inv = 0; q.g.cast(q.g.p, 0); const double x = a.x, z = a.z; const int hp = q.g.p.hp; q.wait(1.2);
		expect(hyp(a.x - x, a.z - z) < .1 && q.g.p.hp == hp && a.hp == 40, "Winter Grave fryser, uten skade");
	}
	{
		Play q; q.room(Cls::Wizard); give(q, {"harvest"}); q.g.p.hp = 1; for (int i = 0; i < 6; i++) still(q, 1.6 * std::cos(i), 1.6 * std::sin(i)); q.g.cast(q.g.p, 0);
		expect(q.g.p.hp == 3 && lost(q.g.foes[0]) == 1, "Soul Harvest gir ett hjerte per tre fiender");
	}
	{
		Play q; q.room(Cls::Hunter); give(q, {"fan"}); q.g.p.dir = Tau / 4; for (const double a : {-.5, 0., .5}) still(q, 2.5 * std::cos(a), 2.5 * std::sin(a)); q.g.cast(q.g.p, 0); expect(q.g.shots.size() == 9, "Blade Fan kaster ni kniver"); q.wait(.4);
		expect(lost(q.g.foes[0]) > 0 && lost(q.g.foes[1]) > 0 && lost(q.g.foes[2]) > 0, "og treffer i en vifte");
	}
	{
		Play q; q.room(Cls::Hunter); give(q, {"step"}); q.g.p.dir = Tau / 4; const double x = q.g.p.x; q.g.cast(q.g.p, 0); expect(q.g.p.x > x + 2 && q.g.stand(q.g.p.x, q.g.p.z), "Shadow Step flytter helten fremover, og aldri i en vegg");
		bool ok = true; for (int i = 0; i < 40; i++) { q.g.p.cool.fill(0); q.g.p.dir = i * 1.3; q.g.cast(q.g.p, 0); ok &= q.g.stand(q.g.p.x, q.g.p.z); } expect(ok, "heller ikke etter førti ganger");
	}
	{
		Play q; q.room(Cls::Hunter); give(q, {"rain"}); q.g.p.dir = Tau / 4; Actor& a = still(q, 4); still(q, -4); q.g.cast(q.g.p, 0); expect(lost(a) == 0, "pilene bruker litt tid ned"); q.wait(2.3); expect(lost(q.g.foes[0]) == 4 && lost(q.g.foes[1]) == 0, "Rain of Arrows treffer fire ganger der du sikter");
	}
	// Talentene som endrer evnene
	{ Play q; q.room(); give(q, {"reap", "power"}); q.g.p.dir = Tau / 4; still(q, 2); q.g.cast(q.g.p, 0); expect(lost(q.g.foes[0]) == 4, "Old Words gir evner mer skade"); }
	{ Play q; q.room(); give(q, {"reap", "focus1", "focus2"}); q.g.cast(q.g.p, 0); expect(std::fabs(q.g.p.cool[static_cast<size_t>(Ability::Reap)] - 10 * .86) < .01, "ventetiden blir kortere"); }
	for (const bool wiz : {true, false})
	{
		int hits_ = 0, all = 0;
		for (const double d : {.03, .2, .45}) for (int i = 0; i < 16; i++, all++)
		{
			const double a = i * Tau / 16;
			Play q; q.room(wiz ? Cls::Wizard : Cls::Hunter); give(q, {wiz ? "lance" : "fan"}); q.g.p.dir = a; still(q, d * std::sin(a), d * std::cos(a)); q.g.cast(q.g.p, 0); for (int n = 0; n < 24; n++) q.g.step(1 / 60.); // grovere trinn enn spillets egne: skuddet skal ikke kunne hoppe over noen
			hits_ += lost(q.g.foes[0]) > 0;
		}
		expect(hits_ == all, std::string(wiz ? "Soul Lance" : "Blade Fan") + " treffer en fiende helt inntil, i alle retninger (" + std::to_string(hits_) + " av " + std::to_string(all) + ")");
	}
	for (const bool wiz : {true, false})
	{
		Play q; q.room(wiz ? Cls::Wizard : Cls::Hunter); give(q, {wiz ? "frostnova" : "rain"}); const Sheet& S = q.g.figure(q.g.p); const char* a = wiz ? "nova" : "regn"; const int first = wiz ? 3 : 4, n = wiz ? 8 : 10;
		q.g.cast(q.g.p, 0); std::set<int> seen; bool in = false;
		for (int k = 0; k < 90; k++) { const int now = q.g.heroFrame(q.g.p); in = false; for (int i = first; i < n; i++) if (now == q.g.R.frame(S, a, q.g.p.dir, i)) { seen.insert(i); in = true; } q.wait(1 / 60.); }
		expect(seen.size() == static_cast<size_t>(n - first) && !in, wiz ? "Winter Grave har sin egen bevegelse, og den tar slutt" : "Rain of Arrows har sin egen bevegelse, og den tar slutt");
	}
	{ Play q; q.room(Cls::Wizard); give(q, {"lance", "storm"}); q.g.cast(q.g.p, 0); expect(q.g.shots.size() == 7, "Spirit Storm sender seks kuler"); }
	// Talentene i kampen
	auto blows = [&](std::initializer_list<const char*> ids, int n, int dmg, int hp, Foe f) { Play q; q.room(); give(q, ids); q.g.p.max = 9; q.g.p.hp = hp; Actor& a = still(q, 1.2, 0, f); a.hp = a.max = 100000; for (int i = 0; i < n; i++) { a.st = St::Rest; q.g.hitFoe(a, q.g.p, dmg, 1, 0, 0); } return std::pair<int, int>(100000 - a.hp, q.g.p.hp); };
	const int plain = blows({}, 1000, 1, 6, Foe::Skjelett).first, crit = blows({"keen", "keen2", "keen3"}, 1000, 1, 6, Foe::Skjelett).first, death = blows({"keen", "keen2", "keen3", "deathhand"}, 1000, 1, 6, Foe::Skjelett).first;
	expect(plain == 1000 && crit > 1140 && crit < 1260 && death > 1300 && death < 1500, "doble treff kommer så ofte som det står, og Death's Hand gjør dem tredoble");
	expect(blows({"rage"}, 10, 1, 2, Foe::Skjelett).first == 20 && blows({"rage"}, 10, 1, 3, Foe::Skjelett).first == 10, "Cornered virker bare med to hjerter eller færre");
	expect(blows({"giant"}, 10, 1, 5, Foe::Vokter).first == 20 && blows({"giant"}, 10, 1, 5, Foe::Skjelett).first == 10, "Giant Slayer virker bare mot de store");
	expect(blows({"drinker"}, 45, 1, 2, Foe::Skjelett).second == 5 && blows({"drinker"}, 1000, 1, 2, Foe::Skjelett).second == 9, "Blood Drinker gir ett hjerte per femten treff, og aldri over fullt");
	{ Play q; q.room(); give(q, {"execute"}); Actor& a = still(q, 1.2); a.hp = 2; q.g.hitFoe(a, q.g.p, 1, 1, 0, 0); expect(!a.alive(), "Mercy Stroke fullfører"); }
	{ Play q; q.room(); give(q, {"thorns"}); Actor& a = still(q, 1); a.move = Move::Hugg; a.dir = -Tau / 4; q.g.p.inv = 0; q.g.strike(a, q.g.p, 1, -Tau / 4); expect(lost(a) == 1, "Bone Thorns skader den som slår"); }
	{ Play q; q.room(); give(q, {"stone"}); q.g.p.inv = 0; q.g.hurt(q.g.p, 1, "x"); expect(q.g.p.inv > 1.6, "Stone Blood gir lengre pause etter et treff"); }
	{ Play q; q.room(); give(q, {"skin1", "skin2"}); q.g.p.max = q.g.p.hp = 5000; for (int i = 0; i < 2000; i++) { q.g.p.inv = 0; q.g.hurt(q.g.p, 1, "x"); } const int n = q.g.p.hp - 3000; expect(n > 210 && n < 350, "rustning stopper omtrent 14 av 100"); }
	{ Play q; q.room(); give(q, {"twin"}); q.g.botX = 1; q.g.dash(q.g.p); q.wait(.3); const bool one = q.g.p.dash <= 0; q.g.dash(q.g.p); const bool two = q.g.p.dash > 0; q.wait(.25); q.g.dash(q.g.p); expect(one && two && q.g.p.dash <= 0, "Second Shadow gir to dash på rad, ikke tre"); }
	{ Play q; q.room(); give(q, {"killdash"}); q.g.p.dcd = 5; Actor& a = still(q, 1); a.hp = 1; q.g.hitFoe(a, q.g.p, 1, 1, 0, 0); expect(q.g.p.dcd <= 0, "Death Dance gjør dash klar"); }
	{ Play q; q.room(); give(q, {"wake"}); still(q, 1); q.g.dash(q.g.p); expect(q.g.foes[0].cold > 0, "Cold Wake kjøler"); }
	{ Play q; q.room(); give(q, {"fire", "wild"}); Actor& a = still(q, 1.2); q.g.hitFoe(a, q.g.p, 1, 1, 0, 0); q.wait(1.6); expect(lost(a) == 3, "Wildfire dobler ilden"); }
	{ Play q; q.room(); give(q, {"fire", "contagion"}); Actor& a = still(q, 1.2); still(q, 2.2); a.hp = 1; q.g.hitFoe(a, q.g.p, 1, 1, 0, 0); expect(lost(q.g.foes[1]) == 1, "Pyre sprer seg når en brennende fiende dør"); }
	{ Play q; q.room(); q.g.run.lab = false; give(q, {"greed1", "greed2"}); int n = 0; for (int i = 0; i < 400; i++) { q.g.souls.clear(); q.g.souls.push_back({q.g.p.x, q.g.p.z, 1, false, false, true}); const int was = q.g.run.souls; q.g.world(1 / 60.); n += q.g.run.souls - was; } expect(n > 490 && n < 590, "sjeler teller dobbelt omtrent 35 av 100 ganger"); }
	{
		// Heltene deler ikke talenter i kamp
		Play q; q.room(); give(q, {"heart", "keen"}); Player& w = q.g.join(Cls::Wizard); expect(w.max == classDef(Cls::Wizard).hp && !q.g.skill(w, Stat::Crit) && q.g.skill(q.g.p, Stat::Crit), "hver helt bruker sitt eget tre");
	}
	{
		// Tastene og kontrolleren
		Play q; q.room(); give(q, {"boneshield", "reap", "slam"}); int n = 0;
		for (const char* k : {"Q", "R", "F", "Gamepad_LeftShoulder", "Gamepad_LeftTrigger", "Gamepad_RightTrigger"}) { q.g.p.cool.fill(0); q.key(k); n += std::count_if(q.g.p.cool.begin(), q.g.p.cool.end(), [](double c) { return c > 0; }) == 1; q.wait(.3); }
		expect(n == 6, "tre taster og tre knapper bruker hver sin evne");
		q.g.enterHub(); q.g.p.cool.fill(0); q.wait(.3); expect(!q.g.cast(q.g.p, 0), "ingen evner i The Hearth");
	}
	{
		// Tilfeldige blandinger av talenter, midt i kamp
		Rng r(8); bool ok = true;
		for (int n = 0; n < 24; n++)
		{
			const Cls c = static_cast<Cls>(n % 3); Play q(static_cast<u32>(n) + 1); q.g.save.cls = c; q.g.save.souls = 1 << 20;
			for (int k = r.range(20, 400); k > 0; k--) q.g.save.learn(c, r.range(0, TalentCount - 1));
			q.g.startRun(n % 2 + 1); q.g.useBot = true;
			for (int i = 0; i < 14; i++) if (const Actor* a = &q.g.foes[static_cast<size_t>(q.g.spawn(static_cast<Foe>(r.range(0, 10)), q.g.p.x + r.next() * 6 - 3, q.g.p.z + r.next() * 6 - 3))]; !a) ok = false;
			for (int i = 0; i < 700 && q.g.mode == Mode::Play; i++)
			{
				if (i % 20 == 0) { q.g.botX = r.next() * 2 - 1; q.g.botZ = r.next() * 2 - 1; }
				Input in; in.attack = i % 3 == 0; in.dash = i % 50 == 0; for (size_t s = 0; s < 3; s++) in.cast[s] = i % 30 == static_cast<int>(s) * 7;
				q.g.tick(1 / 60., in);
				ok &= std::isfinite(q.g.p.x) && q.g.p.hp <= q.g.p.max && (q.g.p.dash > 0 || q.g.cellAt(q.g.p.x, q.g.p.z)) && q.g.shots.size() < 400;
			}
		}
		expect(ok, "tilfeldige blandinger av talenter tåler kamp");
	}
	{
		Play q; q.room(Cls::Hunter); give(q, {"rain"}); q.g.cast(q.g.p, 0); q.g.p.shield = 2; q.g.p.shieldT = 8; q.g.loadFloor(q.g.F.spec, false);
		expect(q.g.p.rainT <= 0 && q.g.p.shield == 0, "evner som er i bruk, følger ikke med til neste etasje");
	}
	{
		// Prisen som ble betalt, står i lagringen
		Save s; s.read("version=6\nsouls=5\ntalent=7 warrior heart\n"); Save t; t.read(s.write()); const int kept = t.tree(Cls::Warrior).spent(); t.forget(Cls::Warrior);
		expect(kept == 7 && t.souls == 12, "Forget all gir tilbake det som ble betalt, også når prisen er endret");
	}
	{
		// Gitter og porter stopper alt helten gjør, til de er åpnet
		bool stops = true, still_ = true, opens = true; int tried = 0;
		for (int c = 0; c < 3; c++) for (u32 seed = 1; seed <= 3; seed++)
		{
			Play q; Run r; FloorSpec e; e.theme = Theme::Celler; e.goal = Goal::Sjeler; e.seed = seed; e.depth = 1; r.cls = static_cast<Cls>(c); r.lab = true; r.plan = {e};
			q.g.save = Save(); q.g.begin(r); q.g.foes.clear(); q.wait(.1); q.g.F.need = 1 << 20; q.g.useBot = true; q.g.botX = q.g.botZ = 0;
			for (const char* id : c == 0 ? std::vector<const char*>{"reap", "slam"} : c == 1 ? std::vector<const char*>{"lance", "frostnova", "harvest"} : std::vector<const char*>{"fan", "step"}) q.g.save.tree(static_cast<Cls>(c)).add(static_cast<Cls>(c), talentIndex(static_cast<Cls>(c), id));
			for (size_t k = 0; k < q.g.F.bars.size(); k++)
			{
				const Bars b = q.g.F.bars[k]; const double ux = b.fx ? 1 : 0, uz = b.fx ? 0 : 1;
				if (!q.g.stand(b.x + ux * 1.1, b.z + uz * 1.1) || !q.g.stand(b.x - ux * 1.1, b.z - uz * 1.1)) continue;
				for (const bool open : {false, true})
				{
					if (open) { q.g.latches[k].open = q.g.latches[k].pulled = q.g.latches[k].freed = true; for (const int n : b.tiles) q.g.F.cells[static_cast<size_t>(n)].solid = false; }
					int hits = 0;
					for (int a = -1; a < SlotCount; a++)
					{
						q.g.foes.clear(); q.g.shots.clear(); Player& h = q.g.p; h.x = h.ox = b.x + ux * 1.1; h.z = h.oz = b.z + uz * 1.1; h.inv = 1e9; h.cd = h.hit = h.dash = 0; h.cool = {}; h.dir = h.face = std::atan2(-ux, -uz); h.vx = h.vz = 0; h.lx = h.lz = 0;
						Actor& f = q.g.foes[static_cast<size_t>(q.g.spawn(Foe::Skjelett, b.x - ux * 1.1, b.z - uz * 1.1))]; f.st = St::Rest; f.t = 99; f.hp = f.max = 40;
						h.ctl = Control(); h.ctl.aims = true; h.ctl.dir = h.dir;
						if (a < 0) q.g.attack(); else q.g.cast(h, a);
						q.wait(.6); hits += f.hp < 40;
						const double side = (h.x - b.x) * ux + (h.z - b.z) * uz; if (!open) { still_ &= side > 0; stops &= f.hp == 40; }
					}
					if (open) opens &= hits > 0; else tried++;
				}
			}
		}
		expect(tried > 9 && stops && still_, "gitter og porter stopper slag, skudd, evner og Shadow Step"); expect(opens, "og når de er åpne, treffer alt som før");
	}
	{
		Play q; q.room(Cls::Wizard); q.g.save.tree(Cls::Warrior).add(Cls::Warrior, talentIndex(Cls::Warrior, "edge")); Player& h = q.g.join(Cls::Warrior); h.guest = true;
		const int n = q.g.save.stats.count["abilities"]; expect(!q.g.stat(h, Stat::Third) && !q.g.stat(h, Stat::Hearts) && !q.g.cast(h, 0) && q.g.save.stats.count["abilities"] == n, "en venn får verken talentene eller evnene dine");
	}
}

// ---------------------------------------------------------------- lagring
static void lagring()
{
	Save a; a.souls = 77; a.cleared = {"steps"}; a.learn(Cls::Warrior, 0); a.hasGhost = true; a.ghostDepth = 2; a.ghostDoor = 1; a.stats.runs = 5; a.stats.kills["skjelett"] = 9; a.stats.deaths["Bone Archer"] = 2; a.stats.log = {"x y"};
	const std::string w = a.write(); Save b; b.read(w); expect(b.write() == w, "lagret og lest er helt likt");
	bool cr = true; { std::string win; for (const char c : w) { if (c == '\n') win += '\r'; win += c; } Save c; c.read(win); cr = c.write() == w; } expect(cr, "tåler linjeskift fra Windows");
	{ Save o; o.read("class=2\nmute=0\nruns=4\nwins=1\nbest=5\ntime=900\nkill=12 skjelett\n"); expect(o.cls == Cls::Hunter && o.stats.runs == 4 && o.done("steps") && o.done("bell") && o.souls == 0, "en gammel lagring uten sjeler og dører leses"); }
	Rng r(9); int bad = 0;
	for (int n = 0; n < 3000; n++)
	{
		std::string s = w;
		if (n % 2) s.resize(static_cast<size_t>(r.next() * static_cast<double>(s.size())));
		else for (int k = 0; k < 12; k++) s[static_cast<size_t>(r.next() * static_cast<double>(s.size()))] = static_cast<char>(r.range(1, 126));
		Save c; c.read(s);
		bad += static_cast<int>(c.cls) < 0 || static_cast<int>(c.cls) > 2 || c.ghostDepth < 0 || c.ghostDepth > 9999 || c.souls < 0 || c.volume < 0 || c.volume > 1;
		if (n % 300 == 0) { Play q; q.g.save = c; q.g.enterHub(); q.wait(.2); q.g.startRun(1); q.wait(.2); bad += q.g.mode != Mode::Play; }
	}
	expect(!bad, "en ødelagt lagring gir aldri et ødelagt spill");
	{
		// Hver linje i What's New får plass på den smaleste skjermen
		Play q; std::string wide; q.g.resize(1280, 720); for (const Release& r : releases()) for (const char* l : r.news) if (q.g.U.W / 14 + q.g.U.textWidth(std::string("- ") + l, 1) > q.g.U.W - 20) wide += std::string(" ") + l;
		expect(wide.empty(), "What's New får plass" + wide);
		int y = 720 / q.g.uiScale() / 2 - 104; for (int i = 0; i < 2; i++) y += 34 + static_cast<int>(releases()[static_cast<size_t>(i)].news.size()) * 14;
		expect(y - 10 <= 720 / q.g.uiScale() - 48, "både denne og forrige utgave vises i What's New");
	}
	{
		// Gåing er stille. Et slag i luften høres, så testen vet at lyden er på
		static const std::string snd = file("unreal/Content/Tower/sound.bin");
		Play q; expect(q.g.audio.load(reinterpret_cast<const u8*>(snd.data()), snd.size()), "leser sound.bin");
		q.g.save = Save(); q.g.enterHub(); q.wait(.5); q.g.audio.voices.clear();
		const double was = q.g.p.stride; q.g.useBot = true; q.g.botX = 1; q.wait(.6); q.g.botX = -1; q.wait(.6);
		expect(q.g.p.stride != was && q.g.audio.voices.empty(), "ingen steglyd");
		q.g.audio.play(Sfx::Swing); expect(!q.g.audio.voices.empty(), "andre lyder spilles");
	}
	{
		// Hver fiende viser at et slag kommer før det gjør skade
		std::string low; for (int f = 0; f <= static_cast<int>(Foe::Dukke); f++) if (static_cast<Foe>(f) != Foe::Dukke && foeDef(static_cast<Foe>(f)).wind < .3) low += std::string(" ") + foeDef(static_cast<Foe>(f)).name;
		expect(low.empty(), "alle fiender tar sats før slaget" + low);
	}
	{
		// Tallene til oppslagsverket: samles i runden, overlever omstart, og telles ikke i øvingsrommet eller fra utviklerpanelet
		auto n = [](const Save& s, const char* k) { const auto it = s.stats.count.find(k); return it == s.stats.count.end() ? 0 : it->second; };
		Play q; Dev dev; q.g.save = Save(); q.g.startRun(1); q.wait(.1);
		expect(n(q.g.save, "visits.door.bell") == 1 && n(q.g.save, "first.door.bell") > 20000 && n(q.g.save, "top.door.bell") == 1 && n(q.g.save, "top.hero.warrior") == q.g.run.loop * 5 + 1, "døren og helten føres når etasjen begynner");
		expect(n(q.g.save, (std::string("visits.floor.") + q.g.F.theme().id).c_str()) == 1, "etasjetypen føres");
		q.g.foes.clear(); q.g.candles.clear(); q.g.spawn(Foe::Skjelett, rnd(q.g.p.x), rnd(q.g.p.z)); Actor& f = q.g.foes[0];
		expect(!n(q.g.save, "first.foe.skjelett"), "en fiende som ikke har sett deg, er ikke møtt");
		f.st = St::Chase; q.g.hitFoe(f, q.g.p, 2, 1, 0, 0);
		q.g.p.inv = q.g.p.dash = 0; q.g.hurt(q.g.p, 1, foeDef(Foe::Skjelett).name);
		expect(n(q.g.save, "first.foe.skjelett") > 20000 && n(q.g.save, "dealt.foe.skjelett") == 2 && n(q.g.save, "taken.foe.skjelett") == 1, "møte og skade begge veier føres per fiende");
		q.g.run.time = 90; q.g.pause(true); q.wait(.05); for (const Button& b : std::vector<Button>(q.g.buttons)) if (b.label == "Return to the Hearth") q.g.press(b.id);
		expect(n(q.g.save, "time.hero.warrior") == 90, "tiden føres på helten, også når runden forlates");

		const DoorDef& D = doorDefs()[1]; const std::string boss = std::string(".boss.") + foeDef(D.boss).id;
		auto fight = [&](double t) {
			Run r; r.cls = Cls::Wizard; r.door = 1; r.loop = D.loop; for (u32 seed = 5; r.plan.empty() || r.plan.back().boss != D.boss; seed++) r.plan = planDoor(D, seed); r.i = static_cast<int>(r.plan.size()) - 1; r.time = 10; q.g.begin(r);
			q.g.p.inv = 1e9; Actor* b = q.g.boss(); b->st = St::Chase; b->hp = 1; q.g.foe(*b, 1 / 60.); q.g.run.time = 10 + t; q.g.hitFoe(*b, q.g.p, 9, 1, 0, 0);
			for (int i = 0; i < 900 && q.g.mode == Mode::Play; i++) q.g.tick(1 / 60., Input());
		};
		fight(30); fight(20); fight(40);
		expect(n(q.g.save, ("fights" + boss).c_str()) == 3 && n(q.g.save, ("beaten" + boss).c_str()) == 3 && n(q.g.save, ("fastest" + boss).c_str()) == 200, "møter, seire og raskeste seier føres per sjef");
		expect(n(q.g.save, "wins.hero.wizard") == 3 && !n(q.g.save, "wins.hero.warrior"), "seire føres per helt");
		const auto had = q.g.save.stats.count; Save again; again.read(q.g.save.write()); expect(again.stats.count == had, "tallene overlever omstart");

		q.room(); q.g.spawn(Foe::Gast, rnd(q.g.p.x) + 1, rnd(q.g.p.z)); q.g.hitFoe(q.g.foes[0], q.g.p, 1, 1, 0, 0); q.g.hurt(q.g.p, 1, "Ghoul"); q.wait(.5);
		expect(q.g.save.stats.count == had, "øvingsrommet telles ikke");
		const int runs = q.g.save.stats.runs;
		dev.command(q.g, "door 2 1 5"); q.wait(.3); q.g.hitFoe(q.g.foes[0], q.g.p, 1, 1, 0, 0); q.g.die();
		expect(q.g.save.stats.count == had && q.g.save.stats.runs == runs, "runder fra utviklerpanelet telles ikke");
		q.g.startRun(1); dev.command(q.g, "god"); dev.tick(q.g, 1 / 60., Input(), false); const auto own = q.g.save.stats.count; q.g.hitFoe(q.g.foes[0], q.g.p, 1, 1, 0, 0);
		expect(q.g.save.stats.count == own, "en udødelig helt telles ikke");
		Save old; old.read("class=2\nkill=12 skjelett\ncount=7 arrows\n"); expect(old.stats.kills["skjelett"] == 12 && n(old, "arrows") == 7 && n(old, "first.foe.skjelett") == 0, "en eldre lagring viser 0 for det nye");
	}
	{
		// Ett tre per helt: alt kan nås, og hver helt har tre egne evner
		std::set<int> given; bool reach = true, icons = true, ids = true, slots = true;
		for (const Cls c : {Cls::Warrior, Cls::Wizard, Cls::Hunter})
		{
			const std::vector<TalentDef>& D = talentDefs(c); std::set<std::string> seen; int abilities = 0;
			ids &= D.size() == static_cast<size_t>(TalentCount);
			for (const TalentDef& d : D) { ids &= seen.insert(d.id).second && d.cost > 0; icons &= std::string(d.icon).size() == 81; if (d.stat == Stat::Ability) { abilities++; given.insert(d.amount); slots &= std::string(abilityDef(static_cast<Ability>(d.amount)).talent) == d.id; } }
			slots &= abilities == 3;
			Save s; s.souls = 100000; for (int round = 0; round < TalentCount; round++) for (int i = 0; i < TalentCount; i++) s.learn(c, i);
			for (int i = 0; i < TalentCount; i++) reach &= s.tree(c).has(i);
			for (const int q : s.tree(c).slots) slots &= q >= 0;
		}
		expect(reach, "alle talenter kan nås"); expect(ids, "hvert talent har egen id og en pris"); expect(icons, "ikonene er 9 x 9");
		expect(slots && given.size() == static_cast<size_t>(AbilityCount), "hver helt har tre egne evner, og alle evnene er i bruk");

		// Tilfeldige kjøp for alle heltene: sjelene er felles og går aldri tapt
		Rng q(4); bool sums = true, apart = true, kept = true;
		for (int n = 0; n < 200; n++)
		{
			Save s; s.souls = 900; const int all = 900;
			for (int k = 0; k < 60; k++)
			{
				const Cls c = static_cast<Cls>(q.range(0, 2)); const int i = q.range(0, TalentCount - 1), was = s.souls; const bool can = s.tree(c).ready(c, i) && was >= talentDefs(c)[static_cast<size_t>(i)].cost; const auto others = s.trees;
				sums &= s.learn(c, i) == can && s.souls >= 0 && (can || s.souls == was);
				for (int o = 0; o < 3; o++) if (o != static_cast<int>(c)) apart &= others[static_cast<size_t>(o)].spent() == s.trees[static_cast<size_t>(o)].spent();
			}
			int used = 0; for (int o = 0; o < 3; o++) used += s.trees[static_cast<size_t>(o)].spent();
			sums &= s.souls + used == all;
			Save b; b.read(s.write()); kept &= b.write() == s.write() && b.trees[0].slots == s.trees[0].slots && b.trees[2].stat(Stat::Crit) == s.trees[2].stat(Stat::Crit);
			for (int o = 0; o < 3; o++) s.forget(static_cast<Cls>(o)); sums &= s.souls == all;
		}
		expect(sums, "sjelene stemmer etter hvert kjøp, og glemte talenter gir alt tilbake"); expect(apart, "et kjøp endrer bare treet til den ene helten"); expect(kept, "trærne og tastene overlever omstart");
		Save s; s.read("talent=1 warrior reap\ntalent=1 warrior slam\nslot=0 warrior slam\nslot=1 warrior reap\ntalent=1 warrior meteor\ntalent=1 monk heart\n");
		expect(s.tree(Cls::Warrior).slots[0] == static_cast<int>(Ability::Slam) && s.tree(Cls::Warrior).slots[1] == static_cast<int>(Ability::Reap), "evnene kommer tilbake på samme taster");
		expect(s.write().find("talent=1 warrior meteor\n") != std::string::npos && s.write().find("talent=1 monk heart\n") != std::string::npos, "talenter fra en nyere utgave blir med videre");
		Save old; old.read("souls=5\nskill=1 heart\nskill=1 edge\nskill=1 rest\nskill=1 volley\n"); Save again; again.read(old.write()); expect(old.souls == 5 + 8 + 8 + 16 + 70 && again.souls == old.souls, "sjelene fra det gamle treet gis tilbake");
	}
	{
		// En eldre utgave skal ikke kaste det en nyere har lagt til
		Save s; s.read("version=99\nsouls=5\nskill=1 heart\nskill=1 meteor\ngear=1 helmet\n");
		const std::string o = s.write();
		expect(o.find("version=99\n") == 0 && o.find("gear=1 helmet\n") != std::string::npos && o.find("skill=1 meteor\n") != std::string::npos && s.souls == 13, "ukjente linjer fra en nyere utgave blir med videre");
		Save old; old.read("class=1\nsouls=5\n"); expect(old.version == 0 && old.foreign.empty() && old.write().find("version=" + std::to_string(SaveVersion) + "\n") == 0, "en lagring uten nummer løftes til dette formatet");
	}
	{
		// Fremgangen skal overleve at vinduet lukkes midt i en runde
		Play q; q.g.save = Save(); q.g.startRun(1); q.wait(.3); q.g.run.souls = 40; q.wait(.1);
		Save s; s.read(q.g.save.write()); expect(s.souls == 40, "sjelene fra runden er i lagringen hvis spillet lukkes midt i runden");
	}
	{
		Play q; q.g.save = Save(); q.g.startRun(1); q.wait(.3); q.g.run.souls = 40; q.key("Escape"); q.key("Up"); q.key("Enter");
		expect(q.g.F.spec.hub && q.g.save.souls == 40, "sjelene beholdes når helten går tilbake til The Hearth");
	}
}

// ---------------------------------------------------------------- samme runde to ganger (sak 14)
/** Spiller en runde med faste tastetrykk og gir et avtrykk av tilstanden for hvert sekund. step er tiden per bilde. */
static std::vector<std::string> replay(double step, double seconds)
{
	Play q(7); q.g.save = Save(); q.g.startRun(1); q.g.p.max = q.g.p.hp = 1000;
	std::vector<std::string> log; double next = 1;
	for (double t = 0; t < seconds; t += step)
	{
		Input in; const int s = fl(t / .5 + 1e-6);
		const Rng r(static_cast<u32>(s) * 2654435761u + 1); Rng k = r;
		in.moveX = k.next() * 2 - 1; in.moveY = k.next() * 2 - 1; in.attack = k.next() < .6; in.usesPad = true;
		in.dash = k.next() < .3 && t - s * .5 < step - 1e-6;
		q.g.tick(step, in);
		if (t + step < next - 1e-6) continue;
		next += 1;
		std::ostringstream o; o.precision(9);
		o << q.g.run.i << " helt " << q.g.p.x << "," << q.g.p.z << " liv " << q.g.p.hp << " skade " << q.g.run.dealt;
		for (const Actor& f : q.g.foes) o << " | " << f.D->id << " " << f.x << "," << f.z << " " << f.hp;
		log.push_back(o.str());
	}
	return log;
}

static void likt()
{
	auto same = [](const std::vector<std::string>& a, const std::vector<std::string>& b, const std::string& what)
	{
		size_t i = 0; while (i < a.size() && i < b.size() && a[i] == b[i]) i++;
		const bool ok = i == a.size() && i == b.size();
		expect(ok, what + (ok ? "" : ": skiller lag etter " + std::to_string(i + 1) + " sekunder"));
	};
	const std::vector<std::string> a = replay(1 / 60., 60);
	same(a, replay(1 / 60., 60), "samme frø og samme styring gir samme runde");
	same(a, replay(1 / 120., 60), "runden blir lik ved 60 og 120 bilder i sekundet");
}

static void ppm(const Game& g, int W, int H, const std::string& p)
{
	std::ofstream o(p, std::ios::binary); o << "P6 " << W << " " << H << " 255\n"; const int s = g.scale(), u = g.uiScale();
	const Renderer::Layer& h = g.R.hero; const int hx = rnd((h.x + h.dx - g.R.subX) * s), hy = rnd((h.y + h.dy - g.R.subY) * s), ox = rnd(g.R.subX * s), oy = rnd(g.R.subY * s);
	for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
	{
		const u32 a = g.U.px[static_cast<size_t>(y / u * g.U.W + x / u)]; u32 c = a ? a : g.R.FB[static_cast<size_t>(std::min(g.R.VH - 1, (y + oy) / s) * g.R.VW + std::min(g.R.VW - 1, (x + ox) / s))];
		if (!a && x >= hx && y >= hy && x < hx + h.w * s && y < hy + h.h * s) if (const u32 q = h.px[static_cast<size_t>((y - hy) / s * h.w + (x - hx) / s)]) c = q;
		const char q[3] = {static_cast<char>(c), static_cast<char>(c >> 8), static_cast<char>(c >> 16)}; o.write(q, 3);
	}
}

static void bilder(const std::string& dir)
{
	for (const auto& s : {Screens[0], Screens[3], Screens[7], Screens[11], Screens[13]})
	{
		const std::string size = std::to_string(s[0]) + "x" + std::to_string(s[1]);
		Play q; q.g.resize(s[0], s[1]); q.g.save.souls = 40; q.wait(.1);
		q.g.showMenu(); q.wait(.1); ppm(q.g, s[0], s[1], dir + "/" + size + "-meny.ppm");
		q.g.enterHub(); q.g.mode = Mode::Skills; q.g.focus = 4; q.wait(.1); ppm(q.g, s[0], s[1], dir + "/" + size + "-ferdigheter.ppm");
	}
	Play q; q.g.resize(1280, 720); q.room(); q.g.p.inv = 1e9;
	q.foe(Foe::Gast, 2, -1); q.foe(Foe::Kaller, 4, 2); q.foe(Foe::Vakt, 2, 2); q.foe(Foe::Skalle, -2, 1); q.wait(1.2); ppm(q.g, 1280, 720, dir + "/fiender.ppm");
}

/** Alle kistene kan nås og knuses, og siktet blir rødt over alle fiendene, men ikke ved siden av dem. */
/** Er det eneste som sto på gulvet, borte? Det som er knust, tas ut av listen. */
static bool broken(const Game& g) { return g.pots.empty() || g.pots[0].gone; }

/** Fiender går rundt kister, også i en smal åpning, og bare helten kan åpne dem (sak 213). */
static void kisteVei()
{
	for (const bool narrow : {false, true})
	{
		int lost = 0, stuck = 0, pots = 0;
		for (int k = 0; k < 24; k++)
		{
			Play q; q.room(); Game& g = q.g; g.pots.clear(); g.p.inv = 1e9; g.p.x = std::round(g.p.x); g.p.z = std::round(g.p.z);
			const int i = rnd(g.p.x), j = rnd(g.p.z);
			if (narrow) for (int a = -3; a <= 3; a++) if (a) g.F.cells[static_cast<size_t>(at(i + 2, j + a))].solid = true;
			Pot c{}; c.kind = k == 23 ? 0 : 3; c.x = i + 2 + (k % 3 - 1) * .1; c.z = j + (narrow ? 0 : (k / 3 % 3 - 1) * .1); g.pots.push_back(c);
			Actor& f = q.foe(k % 2 ? Foe::Skjelett : Foe::Vakt, 4); f.st = St::Chase; f.t = 0; f.hp = f.max = 99;
			bool near_ = false; for (int n = 0; n < 60 * 8 && !near_; n++) { g.tick(1 / 60., Input()); near_ = hyp(f.x - g.p.x, f.z - g.p.z) < 1.6; }
			if (c.kind < 3) pots += broken(g); else { lost += broken(g); stuck += !near_; }
		}
		const std::string where = narrow ? " i en smal åpning" : " i et åpent rom";
		expect(!lost, "fiender ødelegger ikke kister" + where + " (" + std::to_string(lost) + ")"); expect(!stuck, "og ingen blir stående fast" + where + " (" + std::to_string(stuck) + ")"); expect(pots == 1 || !narrow, "men krukker tråkker de fortsatt ned");
	}
	{
		Play q; q.room(); Game& g = q.g; g.pots.clear(); Pot c{}; c.kind = 3; c.x = g.p.x + 2; c.z = g.p.z; g.pots.push_back(c);
		Shot s{}; s.x = c.x + 1.5; s.z = c.z; s.y = .6; s.vx = -6; s.dir = -Tau / 4; s.life = 2; s.dmg = 1; s.why = "test"; g.shots.push_back(s); q.wait(1);
		expect(!broken(g) && g.shots.empty(), "skuddet til en fiende stopper i kisten uten å åpne den");
		s.x = c.x - 1; s.vx = 6; s.dir = Tau / 4; s.mine = true; g.shots.push_back(s); q.wait(.6); expect(broken(g), "men helten kan skyte den opp");
	}
}

static void kister()
{
	kisteVei();
	int all = 0, far = 0, whole = 0;
	for (int c = 0; c < 3; c++) for (u32 seed = 1; seed <= 8; seed++)
	{
		Play q; q.g.save = Save(); Run r; r.cls = static_cast<Cls>(c); r.door = 1;
		FloorSpec e; e.theme = static_cast<Theme>(seed % 4); e.goal = Goal::Sjeler; e.seed = seed; r.plan = {e, e};
		q.g.begin(r); q.g.foes.clear(); q.wait(.1); q.g.p.inv = 1e9;
		const std::vector<Pot> pots = q.g.pots;
		for (const Pot& o : pots)
		{
			if (o.kind < 3) continue;
			auto left = [&] { for (const Pot& a : q.g.pots) if (!a.gone && hyp(a.x - o.x, a.z - o.z) < .01) return true; return false; };
			int best = -1; double least = 1e9;
			for (size_t k = 0; k < q.g.F.cells.size(); k++)
			{
				const Cell& a = q.g.F.cells[k]; const double d = hyp(a.i - o.x, a.j - o.z);
				if (a.used && !a.solid && d > .8 && d < least && q.g.stand(a.i, a.j)) { best = static_cast<int>(k); least = d; }
			}
			all++;
			if (best < 0 || !q.walk(best, 40)) { far++; continue; }
			q.g.pots = pots; // en kiste går også i stykker når helten går på den, men her er det slaget som skal gjøre det
			for (int i = 0; i < 240 && left(); i++) { q.g.p.push = 0; q.g.p.dir = std::atan2(o.x - q.g.p.x, o.z - q.g.p.z); q.g.attack(); q.g.p.dir = std::atan2(o.x - q.g.p.x, o.z - q.g.p.z); q.g.tick(1 / 60., Input()); }
			whole += left();
		}
	}
	expect(all > 20 && !far && !whole, "alle kistene kan nås og knuses i de fire etasjetypene (" + std::to_string(all) + " prøvd)");

	for (int f = 0; f < static_cast<int>(Foe::Dukke); f++)
	{
		Play q; q.g.resize(1280, 720); q.room(); q.g.p.inv = 1e9; q.g.foes.clear();
		Actor& a = q.foe(static_cast<Foe>(f), 2); a.st = St::Rest; a.t = 99; q.wait(.1);
		int red = 0, wrong = 0;
		auto over = [&](int dx, int dy)
		{
			int X, Y; q.g.R.project(a.x, a.y, a.z, X, Y);
			Input in; in.hasMouse = in.mouseMoved = true; in.mouseX = (X - q.g.R.subX + dx) / q.g.viewW; in.mouseY = (Y - q.g.R.subY + dy) / q.g.viewH;
			q.g.tick(1 / 240., in); return q.g.aimed;
		};
		for (int dy = -60; dy <= -4; dy += 4) for (int dx = -12; dx <= 12; dx += 4) red += over(dx, dy);
		for (int dy = -60; dy <= -4; dy += 8) wrong += over(110, dy) + over(-110, dy);
		expect(red > 5 && !wrong, "siktet blir rødt over " + name(static_cast<Foe>(f)) + ", men ikke ved siden av");
	}
}

/** Det som ikke skal hope seg opp: bølgene fra The Bell Ringer ryddes mellom etasjene, og det spilles aldri for mange lyder samtidig. */
static void opprydding()
{
	Play q; toBoss(q, 1); q.g.p.inv = 1e9; Actor* b = q.g.boss();
	bool waves = false;
	for (int i = 0; i < 60 * 40 && !waves; i++) { if (b->st == St::Idle) b->st = St::Chase; q.g.p.x = b->x + 3; q.g.p.z = b->z; q.g.step(1 / 60.); waves = !q.g.rings.empty(); }
	expect(waves, "The Bell Ringer slår opp en bølge");
	q.g.startRun(1); expect(q.g.rings.empty(), "bølgene er borte på neste etasje");

	const std::string snd = file("unreal/Content/Tower/sound.bin"); Audio& a = q.g.audio;
	expect(a.load(reinterpret_cast<const u8*>(snd.data()), snd.size()), "leser sound.bin");
	size_t most = 0;
	for (int n = 0; n < 4; n++) for (size_t k = 0; k < SfxCount; k++) { a.since.fill(99); a.play(static_cast<Sfx>(k)); most = std::max(most, a.voices.size()); }
	expect(most == 24, "høyst 24 lyder samtidig (" + std::to_string(most) + ")");
	std::vector<float> out(2048); for (int i = 0; i < 48000 * 10 / 1024; i++) a.render(out.data(), 1024, 2, Audio::Rate);
	expect(a.voices.empty(), "lydene klinger ut");
}

/** En enkel styring for en helt spillet styrer i testen: mot nærmeste fiende, og slå. */
static void drive(Game& g, Player& h)
{
	h.ctl = Control();
	const Actor* f = nullptr; double d = 1e9;
	for (const Actor& e : g.foes) if (e.alive() && hyp(e.x - h.x, e.z - h.z) < d) { d = hyp(e.x - h.x, e.z - h.z); f = &e; }
	if (!f || h.down) return;
	h.ctl.aims = true; h.ctl.dir = std::atan2(f->x - h.x, f->z - h.z);
	const double range = classDef(h.cls).melee ? 1.3 : 4;
	if (d > range) { h.ctl.x = (f->x - h.x) / d; h.ctl.z = (f->z - h.z) / d; }
	h.ctl.attack = d < range + .6;
}

static void helter()
{
	auto fight = [&](double frame, bool draws, int seconds)
	{
		// Samme frø og samme styring. Spilleren går rundt og slår etter en fast plan.
		Play q; Run r; r.lab = true; r.cls = Cls::Warrior; FloorSpec s; s.goal = Goal::Sjeler; s.seed = 77; r.plan = {s}; q.g.begin(r);
		q.g.join(Cls::Hunter); q.g.p.hp = q.g.p.max = 60; q.g.party[1].hp = q.g.party[1].max = 60;
		for (int i = 0; i < 6; i++) q.g.spawn(i % 2 ? Foe::Bueskytter : Foe::Skjelett, q.g.p.x + (i % 3) - 1, q.g.p.z + 1.5, true);
		if (!draws) q.g.sparks = Rng(4242);
		std::ostringstream o; const int n = static_cast<int>(seconds / frame + .5);
		for (int i = 0; i < n; i++)
		{
			Input in; const double at_ = i * frame; const int beat = static_cast<int>(at_ * 2);
			in.moveX = beat % 4 == 0 ? 1 : beat % 4 == 2 ? -1 : 0; in.moveY = beat % 4 == 1 ? 1 : beat % 4 == 3 ? -1 : 0; in.attack = beat % 3 != 0;
			drive(q.g, q.g.party[1]);
			q.g.tick(frame, in);
		}
		for (int i = 0; i < q.g.heroes; i++) { const Player& h = q.g.party[static_cast<size_t>(i)]; o << h.x << " " << h.z << " " << h.hp << " "; }
		for (const Actor& f : q.g.foes) o << f.x << " " << f.z << " " << f.hp << " " << static_cast<int>(f.st) << " ";
		o << q.g.run.dealt;
		return o.str();
	};
	const std::string a = fight(1 / 60., true, 20), b = fight(1 / 60., true, 20), c = fight(1 / 60., false, 20);
	expect(a == b, "samme frø og styring gir samme kamp");
	expect(a == c, "gnister og risting påvirker ikke kampen");
	{
		// Crushing Blow skyver fiendene lenger
		double far[2]; for (int i = 0; i < 2; i++) { Play q; q.room(); if (i) q.g.save.tree(Cls::Warrior).add(Cls::Warrior, talentIndex(Cls::Warrior, "crush")); Actor& f = q.g.foes[static_cast<size_t>(q.g.spawn(Foe::Skjelett, q.g.p.x + 1, q.g.p.z))]; f.st = St::Chase; f.hp = 9; q.g.hitFoe(f, q.g.p, 1, 1, 0, 4); far[i] = f.kx; }
		expect(std::fabs(far[1] / far[0] - 1.5) < 1e-6, "Crushing Blow skyver fiendene lenger");
	}
	{
		// To helter mot en flokk, til den er ferdig
		Play q; Run r; r.lab = true; r.cls = Cls::Wizard; FloorSpec s; s.goal = Goal::Sjeler; s.seed = 12; r.plan = {s}; q.g.begin(r); q.g.foes.clear();
		Player& h = q.g.join(Cls::Warrior); expect(q.g.heroes == 2 && q.g.cellAt(h.x, h.z), "en helt til blir med, på gulvet");
		q.g.p.hp = q.g.p.max = h.hp = h.max = 40;
		for (int i = 0; i < 8; i++) { const Player& by = i % 2 ? q.g.p : h; const double a = std::atan2(h.x - q.g.p.x, h.z - q.g.p.z) + (i % 2 ? Tau / 2 : 0) + (i / 2 - 1.5) * .3; q.g.spawn(i % 3 ? Foe::Skjelett : Foe::Gast, by.x + std::sin(a) * 1.6, by.z + std::cos(a) * 1.6, true); }
		int both[2] = {0, 0}, i = 0;
		for (; i < 60 * 90 && std::any_of(q.g.foes.begin(), q.g.foes.end(), [](const Actor& f) { return f.alive(); }); i++)
		{
			drive(q.g, q.g.p); q.g.useBot = true; q.g.botX = q.g.p.ctl.x; q.g.botZ = q.g.p.ctl.z;
			drive(q.g, h); q.g.tick(1 / 60., Input());
			for (const Actor& f : q.g.foes) if (f.alive() && f.st != St::Rise) both[f.prey]++;
		}
		expect(i < 60 * 90, "to helter slåss til alle fiendene er felt"); expect(both[0] > 0 && both[1] > 0, "fiendene går etter begge heltene: " + std::to_string(both[0]) + " og " + std::to_string(both[1]));
	}
	{
		// Styringen går videre når den ene faller, og runden tar slutt først når begge er nede
		Play q; Run r; r.lab = true; r.cls = Cls::Wizard; FloorSpec s; s.goal = Goal::Sjeler; s.seed = 12; r.plan = {s}; q.g.begin(r); q.g.foes.clear();
		q.g.join(Cls::Hunter); q.wait(2);
		q.g.hurt(q.g.p, 99, "test"); q.wait(.1);
		expect(q.g.p.cls == Cls::Hunter && !q.g.p.down && q.g.party[1].down && q.g.over <= 0 && q.g.mode == Mode::Play, "faller den ene, styrer spilleren den andre");
		q.g.hurt(q.g.p, 99, "test"); q.wait(2); expect(q.g.mode == Mode::End, "runden er tapt når alle er nede");
	}
	{
		// Våpenet er hylstret i The Hearth, men ikke i øvingsrommet og ikke i tårnet
		Play q; q.g.save = Save(); q.g.enterHub(); q.wait(.5); Input in; in.attack = true;
		for (int i = 0; i < 30; i++) q.g.tick(1 / 60., in);
		expect(q.g.p.hit <= 0 && q.g.save.stats.count.empty(), "ingen slag i The Hearth");
		q.g.p.x = q.g.F.rooms[2].cx; q.g.p.z = q.g.F.rooms[2].cz + 1; q.wait(.2); q.g.tick(1 / 60., in); q.g.tick(1 / 60., in); expect(q.g.p.hit > 0, "slag i øvingsrommet");
		q.g.startRun(0); q.wait(.1); q.g.tick(1 / 60., in); q.g.tick(1 / 60., in); expect(q.g.p.hit > 0, "slag i tårnet");
	}
	{
		// Skiltet skal vises rundt hver ting, men aldri over helten
		int seen_ = 0, over_ = 0, away = 0;
		for (const auto& z : {std::pair<int, int>{1280, 720}, {1920, 1080}, {2560, 1440}})
		{
			Play q; q.g.save = Save(); q.g.save.cleared = {"steps"}; q.g.resize(z.first, z.second); q.g.enterHub(); q.wait(.5);
			const auto l = q.g.things();
			for (const auto& a : l) for (int k = 0; k < 8; k++)
			{
				const Cell& c = q.g.F.cells[static_cast<size_t>(a.cell)]; const double x = c.i + std::sin(k * Tau / 8) * 1.2, y = c.j + std::cos(k * Tau / 8) * 1.2;
				if (!q.g.stand(x, y)) continue;
				q.g.p.x = x; q.g.p.z = y; q.wait(1.4);
				const auto s = q.g.signBox, h = q.g.heroBox;
				if (!s[2]) { away += q.g.close >= 0; continue; }
				seen_++;
				const bool hit = s[0] < h[0] + h[2] && h[0] < s[0] + s[2] && s[1] < h[1] + h[3] && h[1] < s[1] + s[3];
				over_ += hit;
				if (hit) std::printf("     %s fra side %d ved %d\n", a.name.c_str(), k, z.first);
			}
		}
		expect(seen_ > 60 && !over_ && !away, "skiltet dekker aldri helten (" + std::to_string(seen_) + " plasser prøvd)");
	}
	{
		// Musen: hånd og omriss over en ting, men et klikk virker bare når helten står ved den. Rødt sikte over en fiende
		Play q; q.g.save = Save(); q.g.enterHub(); q.wait(1);
		auto point = [&](double x, double y, double z, double up, bool click)
		{
			int X, Y; q.g.R.project(x, y, z, X, Y);
			Input in; in.hasMouse = in.mouseMoved = true; in.click = in.attackByMouse = click; in.mouseX = (X - q.g.R.subX) / q.g.viewW; in.mouseY = (Y - up - q.g.R.subY) / q.g.viewH;
			q.g.tick(1 / 60., in);
		};
		auto stone = [&](bool click) { for (const auto& a : q.g.things()) if (a.kind == Game::Thing::Stone) { point(a.x, a.y, a.z, 25, click); return q.g.hover >= 0 && q.g.things()[static_cast<size_t>(q.g.hover)].kind == Game::Thing::Stone; } return false; };
		for (int i = 0; i < 90; i++) stone(false);
		expect(stone(false), "musen finner steinen på avstand"); stone(true); expect(q.g.mode == Mode::Play, "et klikk på avstand gjør ingenting");
		q.walk(q.g.F.stone + 1); for (int i = 0; i < 90; i++) stone(false);
		stone(true); q.wait(.1); expect(q.g.mode == Mode::Builds, "et klikk ved steinen åpner den");
		q.g.enterHub(); q.g.p.x = q.g.F.rooms[2].cx; q.g.p.z = q.g.F.rooms[2].cz + 1; q.wait(.8);
		expect(q.g.p.drawn >= 1, "våpenet er fremme i øvingsrommet");
		for (int i = 0; i < 90; i++) { const Actor& f = q.g.foes[0]; point(f.x, f.y, f.z, 25, false); }
		expect(q.g.aimed, "siktet blir rødt over en fiende");
		{
			// Gangen er ikke øvingsrommet: våpenet legges bort med en gang helten går ut, og trekkes først inne
			const Cell* gang = nullptr; for (const Cell& c : q.g.F.cells) if (c.room < 0 && c.isFree() && (!gang || hyp(c.i - q.g.p.x, c.j - q.g.p.z) < hyp(gang->i - q.g.p.x, gang->j - q.g.p.z))) gang = &c;
			expect(gang, "det er en gang ut av øvingsrommet"); if (gang) { q.g.p.x = gang->i; q.g.p.z = gang->j; } q.wait(1);
			expect(q.g.p.drawn <= 0 && q.g.peaceful(), "våpenet er hylstret i gangen");
		}
		q.g.enterHub(); q.wait(.5); expect(q.g.p.drawn <= 0, "våpenet er hylstret i The Hearth"); q.g.p.x = q.g.F.rooms[1].cx; q.g.p.z = q.g.F.rooms[1].cz; q.wait(1.5); expect(q.g.openDoor().volume == 0, "og er stille når den er lukket");
	}
	{
		// Et trykk går ikke tapt i et bilde som er kortere enn et trinn, og det gjelder bare én gang
		Play q; q.g.save = Save(); q.g.enterHub(); q.wait(1); q.g.p.x = q.g.F.cells[static_cast<size_t>(q.g.F.altar)].i + 1; q.g.p.z = q.g.F.cells[static_cast<size_t>(q.g.F.altar)].j; q.g.slack = 0;
		Input in; in.use = true; q.g.tick(.001, in); for (int i = 0; i < 12; i++) q.g.tick(.001, Input());
		expect(q.g.mode == Mode::Skills, "trykk telles også ved høy bildetakt");
	}
}

/** Echoes: hver for seg, familiene, mange på en gang, og skjermen der man velger. */
static void echoes()
{
	auto still = [](Play& q, double dx, double dz = 0, int hp = 40, Foe f = Foe::Skjelett) -> Actor& { Actor& a = q.foe(f, dx, dz); a.st = St::Rest; a.t = 99; a.hp = a.max = hp; return a; };
	auto lost = [](const Actor& a) { return a.max - a.hp; };
	auto give = [](Play& q, Echo e, int n = 1) { q.g.run.echo[static_cast<size_t>(e)] = n; };
	auto slay = [](Play& q, size_t i) { q.g.hitFoe(q.g.foes[i], q.g.p, 99, 1, 0, 0); };
	{
		Play q; q.room(); still(q, 1.2); q.strike(q.g.foes[0]); expect(q.g.foes[0].burn <= 0, "uten Echoes brenner ingen"); const int plain = lost(q.g.foes[0]);
		Play a; a.room(); give(a, Echo::Ember); still(a, 1.2); a.strike(a.g.foes[0]); expect(a.g.foes[0].burn > 0, "Ember Heart setter fyr"); a.wait(3); expect(lost(a.g.foes[0]) == plain + 1 && a.g.foes[0].burn <= 0, "og ilden biter én gang");
		Play b; b.room(); give(b, Echo::Ember, 3); still(b, 1.2); b.strike(b.g.foes[0]); b.wait(6); expect(lost(b.g.foes[0]) == plain + 3, "nivå tre biter tre ganger");
	}
	{
		Play q; q.room(); give(q, Echo::Pyre); still(q, 1.5, 0, 1); still(q, 2.5); slay(q, 0); q.wait(.3); expect(lost(q.g.foes.back()) == 0, "Pyre: en som ikke brenner, eksploderer ikke");
		Play a; a.room(); give(a, Echo::Pyre); still(a, 1.5, 0, 1); still(a, 2.5); still(a, 6); a.g.ignite(a.g.foes[0], a.g.p); slay(a, 0); a.wait(.3); expect(lost(a.g.foes[a.g.foes.size() - 2]) == 1 && lost(a.g.foes.back()) == 0, "Pyre: en som brenner, tar med seg de nærmeste");
		Play b; b.room(); give(b, Echo::Pyre); for (int i = 0; i < 6; i++) { still(b, -4 + i * 1.3, 2, 1); b.g.ignite(b.g.foes.back(), b.g.p); } slay(b, 0); b.wait(1.2); expect(std::none_of(b.g.foes.begin(), b.g.foes.end(), [](const Actor& f) { return f.alive(); }), "Pyre går i kjede");
	}
	{
		Play q; q.room(); give(q, Echo::Pyre); give(q, Echo::Wildfire); still(q, 1.5, 0, 1); still(q, 2.5); q.g.ignite(q.g.foes[0], q.g.p); slay(q, 0); q.wait(.2); expect(q.g.foes.back().burn > 0, "Wildfire: eksplosjoner tenner på");
		Play a; a.room(); give(a, Echo::Wildfire, 2); still(a, 1.5); still(a, 2.8); a.g.ignite(a.g.foes[0], a.g.p); a.wait(1); expect(a.g.foes[1].burn > 0, "Wildfire på nivå to hopper av seg selv");
		Play b; b.room(); give(b, Echo::Wildfire, 1); still(b, 1.5); still(b, 2.8); b.g.ignite(b.g.foes[0], b.g.p); b.wait(1); expect(b.g.foes[1].burn <= 0, "men ikke på nivå én");
	}
	{
		Play q; q.room(); give(q, Echo::Splinter); still(q, 1.5, 0, 1); slay(q, 0); expect(q.g.shots.size() == 5, "Splinter sender fem splinter"); Play a; a.room(); give(a, Echo::Splinter, 2); still(a, 1.5, 0, 1); slay(a, 0); expect(a.g.shots.size() == 8, "og tre til på nivå to");
		for (int i = 0; i < 10; i++) { const double v = i * Tau / 10; still(a, 1.5 + 1.2 * std::cos(v), 1.2 * std::sin(v)); } a.wait(.5); int n = 0; for (const Actor& f : a.g.foes) n += f.max == 40 ? lost(f) : 0; expect(n > 0 && a.g.p.hp == a.g.p.max, "splintene skader fiender og ikke helten");
	}
	{
		Play q; q.room(); give(q, Echo::Marrow); for (int i = 0; i < 9; i++) { still(q, 2, 0, 1); slay(q, q.g.foes.size() - 1); } expect(q.g.run.grown == 0, "Marrow venter til det tiende drapet"); still(q, 2, 0, 1); slay(q, q.g.foes.size() - 1); expect(q.g.run.grown == 1 && q.g.reach(q.g.p) > 1, "og da vokser helten");
		q.g.run.grown = 2; q.g.foes.clear(); still(q, 1.2); Play a; a.room(); still(a, 1.2); q.strike(q.g.foes[0]); a.strike(a.g.foes[0]); expect(lost(q.g.foes[0]) == lost(a.g.foes[0]) + 1, "en større helt slår hardere");
	}
	{
		Play q; q.room(); give(q, Echo::Choir); still(q, 1.2); still(q, -2); Play a; a.room(); still(a, 1.2); q.strike(q.g.foes[0]); a.strike(a.g.foes[0]); expect(lost(q.g.foes[0]) == lost(a.g.foes[0]) + 1 && lost(q.g.foes[1]) == 1, "Bone Choir: to hender slår hver sin");
		Play b; b.room(); give(b, Echo::Choir, 2); still(b, 1.2); b.strike(b.g.foes[0]); expect(lost(b.g.foes[0]) == lost(a.g.foes[0]) + 4, "fire hender slår den samme når den er alene");
	}
	{
		Play q; q.room(); give(q, Echo::Hungry); still(q, 5); q.g.souls.push_back({q.g.p.x, q.g.p.z, 1, false, false}); q.wait(1.5); expect(lost(q.g.foes[0]) == 1, "Hungry Souls flyr mot fienden");
		Play a; a.room(); give(a, Echo::Hungry); a.g.souls.push_back({a.g.p.x, a.g.p.z, 1, false, false}); a.wait(.1); expect(a.g.shots.empty(), "men ikke når ingen er der");
	}
	{
		Play q; q.room(); give(q, Echo::Step); still(q, -1); q.g.botX = 1; q.wait(.05); q.g.dash(); q.g.botX = 0; q.wait(.6); expect(q.g.doubles.size() == 1 && lost(q.g.foes[0]) > 0, "Echoing Step etterlater en kopi som slår"); q.wait(2); expect(q.g.doubles.empty(), "og den blir borte");
	}
	{
		Play q; q.room(); give(q, Echo::Toll); still(q, 1.2); still(q, 5); for (int i = 0; i < 9; i++) q.g.hitFoe(q.g.foes[0], q.g.p, 1, 1, 0, 0); q.wait(.1); expect(lost(q.g.foes[1]) == 0, "Last Toll venter til det tiende treffet"); q.g.hitFoe(q.g.foes[0], q.g.p, 1, 1, 0, 0); q.wait(.1); expect(lost(q.g.foes[1]) == 1, "og treffer da alle");
	}
	auto family = [&](Play& q, Family k) { for (int i = 0; i < 3; i++) give(q, static_cast<Echo>(static_cast<int>(k) * 3 + i)); };
	{
		Play q; q.room(); family(q, Family::Flame); still(q, .3, .3); q.wait(1); expect(q.g.foes[0].burn > 0, "Hel Flame: bakken brenner der helten går");
		Play a; a.room(); family(a, Family::Bone); for (int i = 0; i < 4; i++) { still(a, 2, 0, 1); slay(a, a.g.foes.size() - 1); } a.wait(.3); expect(a.g.thralls.size() == 1, "Hel Bone: den fjerde døde reiser seg"); a.g.foes.clear(); a.g.shots.clear(); still(a, 3); a.wait(4); expect(lost(a.g.foes[0]) > 0 && a.g.p.hp == a.g.p.max, "og slåss på din side"); a.wait(12); expect(a.g.thralls.empty(), "til kreftene tar slutt");
		Play b; b.room(); family(b, Family::Soul); b.g.p.cool.fill(9); still(b, 2, 0, 1); slay(b, 0); expect(b.g.p.cool[0] <= 0 && b.g.p.cool[AbilityCount - 1] <= 0, "Hel Soul lader evnene ved drap");
	}
	{
		// Vennen man slipper ut, får ikke kreftene til spilleren
		Play q; q.room(); for (int i = 0; i < EchoCount; i++) give(q, static_cast<Echo>(i), 2); Player& h = q.g.join(Cls::Warrior); h.guest = true; still(q, 1.2); q.g.hitFoe(q.g.foes[0], h, 1, 1, 0, 0); expect(q.g.foes[0].burn <= 0 && lost(q.g.foes[0]) == 1, "en venn tenner ikke på noen"); q.g.echoStrike(h); q.g.echoDash(h); expect(q.g.claws.empty() && q.g.doubles.empty(), "og har verken hender eller kopier");
	}
	{
		// Alt på en gang, svært høyt, mot svært mange. Skal ta slutt, holde seg innenfor grensene og ikke fryse bildet
		Play q; q.g.save = Save(); q.room(Cls::Wizard); q.g.p.inv = 1e9; for (int i = 0; i < EchoCount; i++) give(q, static_cast<Echo>(i), 40); q.g.run.lab = false; q.g.run.door = 2;
		size_t shots = 0, floor_ = 0; double worst = 0; const double t0 = q.g.t;
		for (int k = 0; k < 900; k++)
		{
			if (k % 90 == 0) for (int i = 0; i < 40; i++) q.foe(static_cast<Foe>(i % 2 ? 0 : 7), q.g.F.rooms[0].cx - q.g.p.x + 3 * std::cos(i), q.g.F.rooms[0].cz - q.g.p.z + 3 * std::sin(i)).st = St::Chase;
			if (k % 20 == 0) { q.g.attack(); q.g.botX = std::cos(k); q.g.botZ = std::sin(k); } if (k % 55 == 0) q.g.dash();
			const std::clock_t c = std::clock(); q.wait(1 / 60. - 1e-6); worst = std::max(worst, 1000. * static_cast<double>(std::clock() - c) / CLOCKS_PER_SEC);
			shots = std::max(shots, q.g.shots.size()); floor_ = std::max(floor_, q.g.scorched.size());
		}
		expect(shots <= 200 && floor_ <= 60 && q.g.thralls.size() <= 6 && q.g.doubles.size() <= 5, "alle Echoes på nivå 40: tallene holder seg innenfor grensene (" + std::to_string(shots) + " skudd)");
		expect(q.g.quiet == 0, "og tellerne går opp"); expect(q.g.t - t0 > 9, "bildet fryser ikke (" + std::to_string(q.g.t - t0) + " av 15 s)"); std::printf("  dyreste bilde %.1f ms\n", worst);
		int left = 0; for (const Actor& f : q.g.foes) left += f.alive(); expect(left < 5, "flokken faller (" + std::to_string(left) + " igjen)");
	}
	{
		// Valget etter en etasje
		auto climb = [](Play& q) { q.g.run.echoes = true; q.g.F.need = 0; q.wait(.5); q.g.p.x = q.g.F.gate_().i; q.g.p.z = q.g.F.gate_().j; q.wait(2.5); };
		Play q; q.g.save = Save(); q.g.startRun(1); q.wait(.2); climb(q); expect(q.g.mode == Mode::Echoes && q.g.run.i == 0, "etter en etasje velger man en Echo"); expect(std::set<Echo>(q.g.offers.begin(), q.g.offers.end()).size() == 3, "tre ulike");
		const Echo e = q.g.offers[0]; q.wait(1); q.key("One"); expect(q.g.mode == Mode::Play && q.g.run.i == 1 && q.g.level(e) == 1, "tasten 1 velger den første, og neste etasje begynner"); const std::string id = std::string("echo.") + echoDef(e).id; expect(q.g.save.stats.count["taken." + id] == 1 && q.g.save.stats.count["top." + id] == 1 && q.g.save.stats.count.count("first." + id), "valget telles til oppslagsverket");
		climb(q); expect(q.g.mode == Mode::Echoes, "og en gang til"); q.wait(1); const Echo f = q.g.offers[2]; const int had = q.g.level(f); q.key("Right"); q.key("Enter"); expect(q.g.level(f) == had + 1 && q.g.run.i == 2, "piltast og Enter velger også"); expect(q.g.level(e) >= 1, "den første varer videre");
		climb(q); q.wait(1); const Echo g = q.g.offers[1]; const int own = q.g.level(g); Input in; in.hasMouse = in.mouseMoved = in.click = true; in.mouseX = .5; in.mouseY = .5; q.g.tick(1 / 60., in); expect(q.g.level(g) == own + 1, "musen velger kortet i midten");
		q.g.enterHub(); q.g.startRun(1); int all = 0; for (const int n : q.g.run.echo) all += n; expect(all == 0 && !q.g.run.echoes, "en ny runde begynner uten Echoes, og de vanlige dørene gir ingen"); q.wait(.2); q.g.F.need = 0; q.wait(.5); q.g.p.x = q.g.F.gate_().i; q.g.p.z = q.g.F.gate_().j; q.wait(2.5); expect(q.g.mode == Mode::Play && q.g.run.i == 1, "de går rett videre som før");
	}
	{
		Play q; q.g.save = Save(); q.g.startRun(1); bool ok = true, sane = true;
		for (int i = 0; i < 200; i++) { q.g.run.plan[0].seed = static_cast<u32>(i); q.g.run.echo.fill(0); q.g.offer(); ok &= std::set<Echo>(q.g.offers.begin(), q.g.offers.end()).size() == 3; for (const Echo e : q.g.offers) sane &= e != Echo::Pyre && e != Echo::Wildfire; }
		expect(ok, "alltid tre ulike"); expect(sane, "Pyre og Wildfire tilbys først når noe kan brenne"); const auto a = q.g.offers; q.g.offer(); expect(a == q.g.offers, "samme frø gir samme valg");
	}
	for (const int n : {2, 5})
	{
		// Ild som hopper, må slukne av seg selv
		Play q; q.room(); give(q, Echo::Ember, n); give(q, Echo::Wildfire, n); for (int i = 0; i < 4; i++) still(q, 2 + i * .6, i % 2 * .6, 9999); q.g.ignite(q.g.foes[0], q.g.p);
		q.wait(2); expect(q.g.foes[1].burn > 0 || lost(q.g.foes[1]) > 0, "ilden hopper på nivå " + std::to_string(n)); q.wait(8. * n); int all = 0; for (const Actor& f : q.g.foes) all += lost(f); expect(std::none_of(q.g.foes.begin(), q.g.foes.end(), [](const Actor& f) { return f.burn > 0; }) && all <= 4 * n, "og slukner igjen (" + std::to_string(all) + " skade)");
		q.g.hitFoe(q.g.foes[0], q.g.p, 1, 1, 0, 0); expect(q.g.foes[0].burn > 0, "et nytt slag tenner på nytt");
	}
	{
		// En gjenreist død og et skudd dreper en som gir en ny gjenreist død og nye splinter. Kjøres også med minnesjekk i kjor.sh
		Play q; q.room(); for (const Echo e : {Echo::Splinter, Echo::Marrow, Echo::Choir}) give(q, e); q.g.thralls.push_back({q.g.p.x, q.g.p.z, 0, 14}); q.g.thralls.push_back({q.g.p.x - 1, q.g.p.z, 0, 14}); q.g.run.raised = 3; still(q, .6, 0, 1, Foe::Skalle);
		q.wait(.5); expect(q.g.thralls.size() == 3 && (q.g.foes.empty() || !q.g.foes[0].alive()), "en gjenreist død kan reise en til");
		Play a; a.room(Cls::Hunter); give(a, Echo::Splinter); for (int i = 0; i < 12; i++) still(a, 2 + i * .1, 0, 1); a.strike(a.g.foes[0]); a.wait(.6); expect(std::none_of(a.g.foes.begin(), a.g.foes.end(), [](const Actor& f) { return f.alive(); }), "splintene fra en pil feller resten");
	}
	for (const auto& s : {std::pair<int, int>{1280, 720}, {1280, 800}, {1920, 1080}, {2560, 1440}, {3440, 1440}, {800, 600}})
	{
		// Alt på kortene får plass
		Play q; q.g.save = Save(); q.g.resize(s.first, s.second); q.g.startRun(1); q.wait(.2); std::string bad;
		for (int i = 0; i < EchoCount; i++) for (const int n : {0, 1, 9, 120})
		{
			q.g.run.echo.fill(n ? n : 1); q.g.run.echo[static_cast<size_t>(i)] = n; q.g.offer(); q.g.offers = {static_cast<Echo>(i), static_cast<Echo>((i + 1) % EchoCount), static_cast<Echo>((i + 2) % EchoCount)}; q.g.focus = 0;
			std::vector<std::array<int, 4>> notes; q.g.U.notes = &notes; q.g.tick(1 / 60., Input()); q.g.U.notes = nullptr;
			for (size_t a = 0; a < notes.size(); a++)
			{
				const auto& A = notes[a]; if (A[0] < 0 || A[1] < 0 || A[0] + A[2] > q.g.shownW() || A[1] + A[3] > q.g.shownH()) bad = "utenfor " + std::to_string(i) + "/" + std::to_string(n);
				for (size_t b = a + 1; b < notes.size(); b++) { const auto& B = notes[b]; if (A[0] < B[0] + B[2] && B[0] < A[0] + A[2] && A[1] < B[1] + B[3] && B[1] < A[1] + A[3]) bad = "overlapp " + std::to_string(i) + "/" + std::to_string(n) + " y " + std::to_string(A[1]) + " " + std::to_string(B[1]); }
			}
		}
		expect(bad.empty(), std::to_string(s.first) + "x" + std::to_string(s.second) + ": alt på kortene får plass " + bad);
	}
}

/** The Endless Stair: tårnet uten topp, gavene mellom etasjene, forbannelsene og triksene. */
static void stair()
{
	const int door = static_cast<int>(doorDefs().size()) - 1;
	auto climb = [&](Play& q, int i, u32 seed = 77) { Run r = q.g.runFor(door, seed); r.i = i; q.g.begin(r); q.wait(.1); };
	auto done = [](Play& q) { q.g.finish(q.g.F.theme().boss); q.wait(.6); };
	{
		// Døren i The Hearth
		Play q; q.g.save = Save(); q.g.enterHub(); q.wait(.2);
		expect(q.g.F.doors.size() == 4 && q.g.F.doors[3].stair && q.g.unlocked(door), "The Endless Stair har egen, åpen dør");
		q.enter(3, 8); expect(!q.g.F.spec.hub && q.g.run.endless && q.g.run.echoes && q.g.run.i == 0, "og man kommer inn i tårnet uten topp");
	}
	{
		// To dører én gang på hver tiende etasje, aldri rett under sjefen, og ikke alltid på samme sted (sak 215)
		int wrong = 0; std::set<int> spots;
		for (u32 k = 1; k <= 60; k++) for (int ten = 0; ten < 4; ten++) { int n = 0; for (int i = 0; i < 10; i++) if (stairFloor(k * 313, ten * 10 + i).fork) { n++; spots.insert(i); wrong += i % 5 > 2; } wrong += n != 1; }
		expect(!wrong && spots.size() == 6, "The Endless Stair har to dører én gang på hver tiende etasje: " + std::to_string(wrong) + " feil");
	}
	{
		// Alt gear beholdes her. Den som slår alle, åpner alt og alltid velger den farlige veien, skal ikke drukne i det (sak 215)
		Play q; double found = 0; int chests = 0, forks = 0, dull = 0; constexpr int Runs = 12;
		for (int k = 0; k < Runs; k++)
		{
			q.g.save = Save(); q.g.begin(q.g.runFor(door, 1000u + static_cast<u32>(k) * 17)); q.g.luck = Rng(static_cast<u32>(k) * 7919 + 5);
			for (int i = 0; i < 30; i++)
			{
				q.g.run.i = i; q.g.enter(); q.g.leaving = -1; q.g.p.inv = 1e9; q.g.mode = Mode::Play;
				for (size_t n = 0; n < q.g.foes.size() && n < 200; n++) if (q.g.foes[n].alive() && q.g.foes[n].type != Foe::Tyv) { q.g.p.hp = q.g.p.max; q.g.kill(q.g.foes[n]); }
				for (Pot& o : q.g.pots) if (!o.gone) { const size_t was = q.g.drops.size(); const bool road = o.road == Road::Gear; o.shut = 0; q.g.smash(o, 0, 1); if (road) { chests++; dull += q.g.drops.size() != was + 1 || q.g.drops.back().it.rarity < Rarity::Rare; } }
				const std::vector<Drop> l = q.g.drops; q.g.drops.clear(); for (const Drop& o : l) q.g.take(o.it);
				q.g.gains.clear(); q.g.over = q.g.win = 0; if (q.g.F.spec.fork) { forks++; q.g.takeRoad(Road::Gear); }
			}
			found += q.g.run.found;
		}
		found /= Runs; const std::string much = std::to_string(found).substr(0, 4);
		expect(found > 9 && found < 13.2, "rundt 12 ting på 30 etasjer når man tar alt og alltid velger den farlige veien: " + much); expect(chests == forks && chests && !dull, "og kisten på den farlige veien holder det skiltet lover");
	}
	{
		bool same = true, bosses = true, varied = true, rules = true;
		for (u32 s = 1; s < 40; s++) for (int i = 0; i < 60; i++)
		{
			const FloorSpec a = stairFloor(s, i), b = stairFloor(s, i);
			same &= a.seed == b.seed && a.theme == b.theme; bosses &= (a.goal == Goal::Boss) == (i % 5 == 4) && themeDef(a.theme).boss == (i % 5 == 4);
			if (i) varied &= a.theme != stairFloor(s, i - 1).theme;
			rules &= (a.theme == Theme::Celler) == a.has(Rule::Fanger) && (a.goal == Goal::Lys || !a.has(Rule::Morke) || i % 5 == 4) && std::set<Rule>(a.rules.begin(), a.rules.end()).size() == a.rules.size();
		}
		expect(same, "samme frø gir samme tårn"); expect(bosses, "hver femte etasje er en sjef"); expect(varied, "aldri samme sted to ganger på rad"); expect(rules, "lovene passer til stedet, og ingen lov står to ganger");
	}
	{
		// Rekkefølgen på gavene
		Play q; q.g.save = Save(); climb(q, 0); std::string order;
		for (int f = 1; f <= 16; f++)
		{
			done(q); expect(q.g.mode == Mode::Echoes, "gave etter etasje " + std::to_string(f));
			const char* const L = "123"; std::string g; while (q.g.mode == Mode::Echoes) { g += L[static_cast<int>(q.g.gift)]; q.wait(.5); q.key("Enter"); }
			order += g + " "; expect(q.g.run.i == f, "og så videre opp");
		}
		expect(order == "1 1 31 1 2 31 1 1 31 2 1 31 1 1 23 1 ", "valg, handel hver tredje, og tre Echoes etter hver sjef: " + order);
		expect(q.g.run.curse == std::array<int, CurseCount>{}, "Enter med en gang går fra handelen, og gir det vanlige valget");
		int n = 0; for (const int e : q.g.run.echo) n += e; expect(n == 13 + 9, "16 etasjer gir 22 Echoes (" + std::to_string(n) + ")");
	}
	{
		Play q; q.g.save = Save(); climb(q, 2); const int hearts = q.g.p.max; done(q); q.g.curse_ = Curse::Heart; q.wait(.5); q.key("Left"); q.key("Enter");
		int n = 0; for (const int e : q.g.run.echo) n += e; expect(q.g.run.cursed(Curse::Heart) == 1 && n == 2 && q.g.run.i == 3 && q.g.p.max == hearts - 1, "handelen gir én forbannelse og to Echoes, og Cracked Heart tar ett hjerte");
		expect(q.g.save.stats.count["taken.curse.heart"] == 1 && q.g.save.stats.count["top.door.stair"] == 4, "og det telles");
		q.g.p.max = 2; bool heart = false; q.g.run.curse[2] = 1; for (u32 s = 0; s < 99; s++) heart |= q.g.nextCurse(s) != Curse::Swift; expect(!heart, "man får aldri mindre enn to hjerter, og lysene slukkes bare én gang");
	}
	{
		auto time = [&](int n) { Play q; q.room(); q.g.run.curse[0] = n; Actor& f = q.foe(Foe::Druknet, 5); f.st = St::Chase; f.t = 0; q.g.p.inv = 99; double s = 0; while (s < 9 && hyp(q.g.foes[0].x - q.g.p.x, q.g.foes[0].z - q.g.p.z) > 1.4) { q.wait(1 / 60.); s += 1 / 60.; } return s; };
		const double a = time(0), b = time(3); expect(b < a * .85, "Swift Dead gjør dem raskere, og den kan stables");
		// Forvarselet skal alltid være langt nok til at et menneske rekker å reagere
		auto warn = [&](int n) { Play q; q.room(); q.g.run.curse[0] = n; Actor& f = q.foe(Foe::Druknet, 1); f.st = St::Chase; f.t = 0; q.g.p.inv = 99; for (int i = 0; i < 600 && q.g.foes[0].st != St::Wind; i++) q.wait(1 / 60.); return q.g.foes[0].st == St::Wind ? q.g.foes[0].wl : -1; };
		const double w0 = warn(0), w2 = warn(2), w40 = warn(40); expect(w0 > w2 && w2 > w40 && w40 >= .25, "men forvarselet blir aldri kortere enn et kvart sekund (" + std::to_string(w40) + ")");
	}
	{
		Play a; climb(a, 1); const size_t lights = a.g.R.flames.size(); Play b; Run r = b.g.runFor(door, 77); r.i = 1; r.curse[2] = 1; b.g.begin(r); b.wait(.1); expect(b.g.F.spec.unlit && b.g.R.flames.size() < lights, "Dead Candles slukker faklene");
	}
	{
		// Triksene
		auto count = [&](int i) { std::array<int, 4> n{}; for (u32 s = 1; s < 12; s++) { Play q; climb(q, i, s); for (const Actor& f : q.g.foes) n[static_cast<size_t>(f.trick)]++; } return n; };
		const auto a = count(3), b = count(6), c = count(11), d = count(17);
		expect(!a[1] && !a[2] && !a[3], "de første fem etasjene er uten triks"); expect(b[1] && !b[2] && !b[3], "så kommer beinskjold"); expect(c[1] && c[2] && !c[3], "så de som sprekker"); expect(d[1] && d[2] && d[3], "og så flokkene");
	}
	{
		Play q; q.room(); Actor& f = q.foe(Foe::Skjelett, 1.2); f.st = St::Rest; f.t = 99; f.hp = f.max = 20; f.ward = 2;
		q.g.hitFoe(q.g.foes[0], q.g.p, 9, 1, 0, 0); q.g.hitFoe(q.g.foes[0], q.g.p, 9, 1, 0, 0); expect(q.g.foes[0].hp == 20 && !q.g.foes[0].ward, "skjoldet tar to slag"); q.g.hitFoe(q.g.foes[0], q.g.p, 3, 1, 0, 0); expect(q.g.foes[0].hp == 17, "og så er det borte");
	}
	{
		Play q; q.room(); Actor& f = q.foe(Foe::Skjelett, 1.); f.trick = Trick::Burst; f.st = St::Rest; f.t = 99; Actor& e = q.foe(Foe::Skjelett, 2.); e.hp = e.max = 20; e.st = St::Rest; e.t = 99; const int hp = q.g.p.hp;
		q.g.hitFoe(q.g.foes[0], q.g.p, 99, 1, 0, 0); q.wait(.4); expect(q.g.p.hp == hp && q.g.fuses.size() == 1, "man rekker å se varselet"); q.wait(.8); expect(q.g.p.hp == hp - 1 && q.g.foes.back().hp < 20 && q.g.fuses.empty(), "så smeller det, både for helten og de døde");
		Play a; a.room(); Actor& g = a.foe(Foe::Skjelett, 3.); g.trick = Trick::Burst; a.g.hitFoe(a.g.foes[0], a.g.p, 99, 1, 0, 0); a.wait(1.2); expect(a.g.p.hp == a.g.p.max, "den som holder avstand, går fri");
	}
	{
		Play q; q.room(); for (int i = 0; i < 3; i++) { Actor& f = q.foe(Foe::Skjelett, 3. + i, 1); f.trick = Trick::Pack; f.st = St::Idle; } q.g.foes[0].hp = 9; q.g.hitFoe(q.g.foes[0], q.g.p, 1, 1, 0, 0); expect(std::all_of(q.g.foes.begin(), q.g.foes.end(), [](const Actor& f) { return f.st != St::Idle; }), "flokken våkner sammen");
	}
	{
		// Slutten og rekorden. De vanlige rekordene røres ikke
		Play q; q.g.save = Save(); climb(q, 6); q.g.p.inv = 0; q.g.hurt(q.g.p, 99, "Ghoul"); q.wait(2.5);
		expect(q.g.mode == Mode::End && q.g.save.stats.count["top.door.stair"] == 7 && !q.g.save.stats.best && q.g.save.stats.runs == 1, "slutten: rekorden for tårnet er 7, og Best floor er urørt");
		Save s; s.read(q.g.save.write()); expect(s.stats.count["top.door.stair"] == 7 && s.ghostDoor == door && s.ghostDepth == 6, "og den er der etter lagring");
		q.key("Enter"); expect(q.g.mode == Mode::Play && q.g.run.endless && q.g.run.i == 0 && q.g.run.best == 7 && std::all_of(q.g.run.echo.begin(), q.g.run.echo.end(), [](int n) { return !n; }), "Climb again starter nederst, uten Echoes og med rekorden");
	}
	{
		// Rekorden og livslinjen til sjefen, og overskriftene i handelen, har hver sin plass (sak 168)
		std::string bad;
		for (const auto& z : Screens) for (const bool large : {false, true})
		{
			Play q; q.g.save = Save(); q.g.save.large = large; q.g.resize(z[0], z[1]); if (large && !q.g.roomForLarge) continue;
			climb(q, 124); q.g.run.best = 125; q.g.arriveT = 2;
			auto alone = [&](const std::string& word)
			{
				std::vector<Canvas::Drawn> l; q.g.U.drawn = &l; q.g.tick(1 / 60., Input()); q.g.U.drawn = nullptr; bool found = false;
				for (const Canvas::Drawn& a : l) if (a.s == word) { found = true; for (const Canvas::Drawn& b : l) if (&a != &b && a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h) { bad += " " + word + " " + std::to_string(z[0]) + (large ? "L" : "") + " over " + (b.s.empty() ? std::to_string(b.x - a.x) + "," + std::to_string(b.y - a.y) + " " + std::to_string(b.w) + "x" + std::to_string(b.h) : b.s); break; } }
				if (!found) bad += " mangler " + word + " " + std::to_string(z[0]);
			};
			alone("Best 125"); q.g.offer(Gift::Bargain); q.wait(.5); alone("You suffer"); alone("You gain");
		}
		expect(bad.empty(), "ingenting ligger over rekorden eller overskriftene i handelen" + bad.substr(0, 400));
	}
	for (const auto& s : {std::pair<int, int>{1280, 720}, {1280, 800}, {1920, 1080}, {2560, 1440}, {3440, 1440}, {800, 600}})
	{
		std::string bad; Play q; q.g.save = Save(); q.g.resize(s.first, s.second); climb(q, 14);
		auto fits = [&](const std::string& what)
		{
			std::vector<std::array<int, 4>> notes; q.g.U.notes = &notes; q.g.tick(1 / 60., Input()); q.g.U.notes = nullptr;
			for (size_t a = 0; a < notes.size(); a++)
			{
				const auto& A = notes[a]; if (A[0] < 0 || A[1] < 0 || A[0] + A[2] > q.g.shownW() || A[1] + A[3] > q.g.shownH()) bad += " utenfor: " + what + " " + std::to_string(A[0]) + "," + std::to_string(A[1]) + "+" + std::to_string(A[2]);
				for (size_t b = a + 1; b < notes.size(); b++) { const auto& B = notes[b]; if (A[0] < B[0] + B[2] && B[0] < A[0] + A[2] && A[1] < B[1] + B[3] && B[1] < A[1] + A[3]) bad += " overlapp: " + what + " y " + std::to_string(A[1]) + "/" + std::to_string(B[1]); }
			}
		};
		for (const int n : {0, 1, 12, 120})
		{
			q.g.run.echo.fill(n); q.g.run.curse = {n, n, n > 0}; q.g.offer(Gift::Three); fits("tre " + std::to_string(n));
			for (int c = 0; c < CurseCount; c++) for (int e = 0; e < EchoCount; e++) { q.g.offer(Gift::Bargain); q.g.curse_ = static_cast<Curse>(c); q.g.offers = {static_cast<Echo>(e), static_cast<Echo>((e + 1) % EchoCount), Echo::Ember}; fits("handel " + std::to_string(n)); }
			q.g.mode = Mode::Play; q.g.cardT = 0; q.g.run.best = 99; q.g.p.inv = 9; fits("spill " + std::to_string(n));
			for (const int best : {0, 3, 14, 15, 16, 200}) { q.g.run.best = best; q.g.cause = "Bursting Dead"; q.g.run.souls = 1234; q.g.run.time = 7000; q.g.endScreen(false); fits("slutt " + std::to_string(n) + "/" + std::to_string(best)); }
			q.g.mode = Mode::Play;
		}
		expect(bad.empty(), std::to_string(s.first) + "x" + std::to_string(s.second) + ": alt får plass" + bad.substr(0, 400));
	}
}

/** Gear: lageret, lagringen, det som faller, og panelet (sak 113). */
static void gear()
{
	auto ids = [](const Gear& g) { std::multiset<int> s; for (const Item& i : g.items) s.insert(i.id); return s; };
	auto unique = [&](const Gear& g) { const auto s = ids(g); return std::set<int>(s.begin(), s.end()).size() == s.size() && !s.count(0); };
	auto make = [](const char* base, Rarity r, std::vector<std::pair<const char*, int>> l)
	{
		Item it; it.rarity = r;
		for (size_t i = 0; i < baseDefs().size(); i++) if (std::string(baseDefs()[i].id) == base) it.base = static_cast<int>(i);
		for (const auto& q : l) for (size_t i = 0; i < powerDefs().size(); i++) if (std::string(powerDefs()[i].id) == q.first) it.powers.push_back({static_cast<int>(i), q.second});
		return it;
	};
	{
		// Tusen tilfeldige bytter, kast og lagringer. Ingen gjenstand blir borte eller til to
		Rng r(9); Save s; bool ok = true, same = true, worn = true; size_t many = 0;
		for (int i = 0; i < 1000; i++)
		{
			if (r.next() < .3) { s.gear.add(rollItem(r, static_cast<Cls>(r.range(0, 2)), r.range(0, 9))); many++; }
			if (many) { const int id = s.gear.items[static_cast<size_t>(r.range(0, static_cast<int>(many) - 1))].id; s.gear.wear(static_cast<Cls>(r.range(0, 2)), static_cast<GearSpot>(r.range(0, SpotCount - 1)), id); }
			if (r.next() < .2) s.gear.strip(static_cast<Cls>(r.range(0, 2)), static_cast<GearSpot>(r.range(0, SpotCount - 1)));
			std::set<int> on; for (const auto& h : s.gear.worn) for (const int id : h) if (id) worn &= on.insert(id).second && s.gear.find(id);
			ok &= unique(s.gear) && s.gear.items.size() == many;
			if (i % 10) continue;
			Save t; t.read(s.write()); same &= t.write() == s.write() && t.gear.worn == s.gear.worn && t.gear.next == s.gear.next; s = t;
		}
		expect(ok && many > 200, "tusen bytter: ingen gjenstand blir borte eller til to"); expect(worn, "og ingen er på to steder samtidig"); expect(same, "og alt er likt etter lagring");
	}
	{
		Rng r(4); std::string bad; std::array<int, 4> n{};
		for (int i = 0; i < 6000; i++)
		{
			const Item it = rollItem(r, static_cast<Cls>(i % 3), i % 5, i % 5 ? Rarity::Common : Rarity::Rare); n[static_cast<size_t>(it.rarity)]++;
			if (static_cast<int>(it.powers.size()) != rarityDef(it.rarity).lines) bad += " " + it.name() + " mangler egenskaper";
			std::set<int> once; for (const auto& q : it.powers) { const PowerDef& d = powerDefs()[static_cast<size_t>(q.first)]; if (!once.insert(q.first).second || q.second < d.lo || q.second > d.hi || std::find(d.wears.begin(), d.wears.end(), it.def().wear) == d.wears.end()) bad += " feil egenskap på " + it.name(); }
			if (i % 5 == 0 && it.rarity == Rarity::Common) bad += " for vanlig";
		}
		expect(bad.empty() && n[0] > n[2] && n[1] && n[2] && !n[3], "det som rulles, har rett antall egenskaper som passer plassen" + bad.substr(0, 300));
		Play q; for (const BaseDef& b : baseDefs()) for (int k = 0; k < 4; k++) for (const char* p : {"", "g_"}) if (const std::string w = std::string(p) + b.icon + "_" + rarityDef(static_cast<Rarity>(k)).icon; !q.g.assets.icons.count(w)) bad += " " + w;
		expect(bad.empty(), "alt gear har ikon i menyen og på gulvet" + bad);
	}
	{
		// Lagringer fra før gear, og fra nyere utgaver
		Save s; s.read("souls=40\n"); expect(s.souls == 40 && s.gear.items.empty() && s.gear.next == 1, "en lagring uten gear leses som før");
		s = Save(); s.read("wear=2 warrior ring1\ngear=2 ring rare crit:4 frost:3\ngear=5 lantern rare glow:2\ngear=7 helm mythic crit:3\nwear=5 warrior head\nwear=2 warrior ring1\nwear=2 wizard ring2\ngear=2 ring rare crit:4 frost:3\ngear=9 helm common hearts:1\nwear=9 wizard head\n");
		expect(s.gear.items.size() == 2 && unique(s.gear), "samme linje to ganger gir én gjenstand"); expect(s.gear.on(Cls::Warrior, GearSpot::Ring1) == 2 && !s.gear.on(Cls::Wizard, GearSpot::Ring2) && !s.gear.on(Cls::Wizard, GearSpot::Head), "ringen er bare på én helt, og hjelmen til Warrior passer ikke Wizard");
		const std::string w = s.write(); bool kept = true; for (const char* l : {"frost:3", "gear=5 lantern rare glow:2", "gear=7 helm mythic crit:3", "wear=5 warrior head"}) kept &= w.find(l) != std::string::npos;
		expect(kept, "det en nyere utgave har lagret, blir med videre"); expect(s.gear.add(make("ring", Rarity::Common, {{"crit", 3}})) > 9, "og ny gear får aldri samme nummer");
		Save t; t.read("gear=x\ngear=\ngear=0 ring rare\ngear=-3 ring rare\ngear=3 ring rare crit:99999999 crit crit:\nwear=\nwear=3\nnextgear=-9\n"); expect(unique(t.gear) && t.gear.next > 3 && t.gear.stat(Cls::Warrior, Stat::Crit) == 0, "skadede linjer krasjer ikke");
	}
	{
		// Numre nær grensen, numre som er brukt to ganger, og numre til ting denne utgaven ikke kjenner
		for (const char* bad : {"nextgear=2147483647\n", "gear=2147483647 ring rare crit:4\n", "gear=1000000000 lantern rare glow:2\nnextgear=1000000000\n"})
		{
			Save s; s.read(std::string(bad) + "gear=1 ring common crit:3\ngear=2 lantern rare glow:1\n"); const size_t had = s.gear.items.size(); bool ok = true;
			for (int i = 0; i < 10; i++) { for (int k = 0; k < 2; k++) { const int id = s.gear.add(make("helm", Rarity::Common, {{"crit", 4}})); ok &= id > 0 && id != 2; } Save t; t.read(s.write()); s = t; }
			expect(ok && unique(s.gear) && s.gear.items.size() == had + 20, std::string("etter en skadet linje blir ny gear med videre: ") + std::string(bad).substr(0, std::string(bad).find('\n')));
		}
		Save s; s.read("gear=4 ring rare crit:4\ngear=4 helm common crit:3\ngear=4 helm common crit:3\ngear=5 amulet common mend:1\nwear=4 warrior ring1\n");
		expect(s.gear.items.size() == 3 && unique(s.gear) && s.gear.on(Cls::Warrior, GearSpot::Ring1) == 4, "to ulike ting med samme nummer blir begge med: " + std::to_string(s.gear.items.size()));
	}
	{
		// Figuren viser det helten har på, i The Hearth og i tårnet, og bare hos den som har det
		static const std::string look = file("unreal/Content/Tower/gear.bin");
		Play q; q.g.save = Save(); Gear& G = q.g.save.gear; const Sheet* plain = &q.g.figure(q.g.p);
		expect(q.g.loadLook(reinterpret_cast<const u8*>(look.data()), look.size()) && &q.g.figure(q.g.p) == plain, "uten gear ser helten ut som før");
		G.wear(Cls::Warrior, GearSpot::Neck, G.add(make("amulet", Rarity::Epic, {{"mend", 1}}))); expect(q.g.figure(q.g.p).f.size() == plain->f.size(), "en amulett synes ikke, men skader ikke");
		G.wear(Cls::Warrior, GearSpot::Head, G.add(make("helm", Rarity::Epic, {{"crit", 4}}))); const Sheet& s = q.g.figure(q.g.p); const std::vector<u8> was = s.r;
		expect(&s != plain && s.f.size() == plain->f.size() && s.r != plain->r, "en hjelm synes på figuren"); expect(&q.g.dressed(Cls::Wizard) == &q.g.assets.sheets.at("wizard"), "og bare hos den som har den");
		q.g.enterHub(); q.wait(.5); q.g.startRun(1); q.wait(.5); expect(q.g.figure(q.g.p).r == was, "den er den samme i The Hearth og i tårnet");
		G.strip(Cls::Warrior, GearSpot::Head); q.wait(.1); expect(&q.g.figure(q.g.p) == plain, "og borte når den tas av");
		Play b; expect(!b.g.loadLook(reinterpret_cast<const u8*>(look.data()), 5000) && &b.g.figure(b.g.p) == &b.g.assets.sheets.at("warrior"), "en ødelagt fil gir bare de vanlige klærne");
	}
	{
		// Det store bildet i Character følger med når man bytter, uten rester av det forrige
		static const std::string look = file("unreal/Content/Tower/gear.bin");
		auto shot = [&](std::initializer_list<Rarity> l)
		{
			Play q; q.g.loadLook(reinterpret_cast<const u8*>(look.data()), look.size()); q.g.save = Save(); q.g.resize(1920, 1080); q.g.enterHub(); q.g.openWindow(Mode::Character); q.g.uiT = 0;
			for (const Rarity r : l) { q.g.save.gear = Gear(); for (const char* b : {"sword", "helm", "plate", "greaves"}) { Item it = make(b, r, {}); const int id = q.g.save.gear.add(it); q.g.save.gear.wear(Cls::Warrior, q.g.save.gear.best(Cls::Warrior, it), id); } q.g.uiT = 0; q.g.tick(0, Input()); }
			std::vector<u32> p; for (int y = q.g.pane.Y + 60; y < q.g.pane.Y + 330; y++) for (int x = q.g.pane.X + 60; x < q.g.pane.X + 290; x++) p.push_back(q.g.U.px[static_cast<size_t>(y * q.g.U.W + x)]);
			return p;
		};
		const auto epic = shot({Rarity::Epic}), rare = shot({Rarity::Rare});
		expect(epic != rare, "gear synes på det store bildet"); expect(shot({Rarity::Rare, Rarity::Epic}) == epic && shot({Rarity::Epic, Rarity::Rare}) == rare, "og det følger med når man bytter");
	}
	{
		// The Endless Stair gir færre funn jo flere man har, ellers fylles sekken på én runde
		Play q; q.g.save = Save(); q.g.begin(q.g.runFor(3, 5)); const double first = q.g.scarce(); q.g.run.found = 6; const double later = q.g.scarce(); q.g.run.endless = false;
		expect(first == .5 && later < .1 && q.g.scarce() == 1, "færre funn etter hvert i The Endless Stair, men ikke bak vanlige dører");
	}
	{
		// Døden tar bare det runden ga. Seier, å gå hjem og The Endless Stair beholder alt
		for (int k = 0; k < 4; k++)
		{
			Play q; q.g.save = Save(); Gear& G = q.g.save.gear;
			const int old = G.add(make("helm", Rarity::Common, {{"hearts", 1}})); G.wear(Cls::Warrior, GearSpot::Head, old);
			q.g.startRun(k == 3 ? 3 : 1); const int max = q.g.p.max;
			q.g.take(make("helm", Rarity::Epic, {{"crit", 5}, {"armor", 4}, {"ready", 4}})); const int got = G.items.back().id;
			q.g.gearId = got; q.g.into = GearSpot::Head; q.g.behind = Mode::Play; q.g.equip();
			expect(G.on(Cls::Warrior, GearSpot::Head) == got && q.g.p.max == max - 1 && q.g.p.hp <= q.g.p.max && G.items.size() == 2, "byttet: den gamle hjelmen er i sekken, og hjertet den ga er borte");
			if (k == 0) { q.g.run.i = 2; q.g.cause = "Ghoul"; q.g.record(false); } else if (k == 1) q.g.record(true); else if (k == 2) { q.g.pause(true); q.g.press(10); } else { q.g.cause = "Ghoul"; q.g.record(false); }
			const bool keeps = k > 0;
			expect(G.items.size() == (keeps ? 2u : 1u) && G.on(Cls::Warrior, GearSpot::Head) == (keeps ? got : old), std::string(k == 0 ? "døden: det nye er borte, og hjelmen fra før er på igjen" : k == 1 ? "seier: alt er med hjem" : k == 2 ? "å gå hjem: alt er med" : "The Endless Stair: alt er med"));
			expect(std::none_of(G.items.begin(), G.items.end(), [](const Item& i) { return i.loose; }), "og ingenting er løst lenger");
		}
	}
	{
		// Gear virker sammen med talentene, og hver egenskap har et tak på tvers av alle plassene
		Play q; q.g.save = Save(); Gear& G = q.g.save.gear; q.room();
		auto put = [&](GearSpot s, Item it) { G.wear(Cls::Warrior, s, G.add(std::move(it))); };
		auto capOf = [](Stat s) { for (const PowerDef& d : powerDefs()) if (d.stat == s) return d.cap; return 0; };
		put(GearSpot::Weapon, make("sword", Rarity::Epic, {{"haste", 40}, {"life", 1}, {"might", 1}})); put(GearSpot::Ring1, make("ring", Rarity::Rare, {{"haste", 30}, {"life", 1}}));
		expect(q.g.stat(q.g.p, Stat::Haste) == capOf(Stat::Haste) && q.g.stat(q.g.p, Stat::Lifesteal) == 2 && q.g.stat(q.g.p, Stat::AbilityDmg) == 1, "angrepsfarten fra gear stopper på taket");
		put(GearSpot::Ring2, make("ring", Rarity::Rare, {{"life", 9}})); expect(q.g.stat(q.g.p, Stat::Lifesteal) == capOf(Stat::Lifesteal), "lifesteal har tak");
		{
			// Sammenligningen lover bare det helten faktisk får
			const Item more = make("ring", Rarity::Common, {{"haste", 3}}); expect(G.compare(Cls::Warrior, more, nullptr).empty(), "over taket lover sammenligningen ingenting");
			expect(std::string(G.same(Cls::Warrior, more)) == "At the limit" && std::string(G.same(Cls::Wizard, more)) == "No difference", "og sier at taket er nådd");
			expect(G.compare(Cls::Wizard, more, nullptr) == std::vector<std::pair<int, int>>{{more.powers[0].first, 3}}, "under taket står hele tallet");
		}
		for (int k = 0; k < 3; k++)
		{
			const bool talent = k == 1; const Cls c = k == 2 ? Cls::Hunter : Cls::Warrior; // bare Warrior har talentet
			Play r; r.g.save = Save(); r.g.save.cls = c; Gear& W = r.g.save.gear; W.wear(c, GearSpot::Ring1, W.add(make("ring", Rarity::Rare, {{"life", 1}})));
			if (talent) r.g.save.tree(c).sum[static_cast<size_t>(Stat::Lifesteal)] = 1;
			r.room(c); const int every = r.g.lifeEvery(r.g.p);
			expect(every == (talent ? 14 : c == Cls::Warrior ? 42 : 70), "lifesteal fra gear er en liten hjelp, mest for nærkamp: hvert " + std::to_string(every) + ". treff");
			r.g.p.hp = 1; r.g.p.max = 5; r.g.p.strikes = 0; Actor& f = r.foe(Foe::Skjelett, 1); f.hp = f.max = 999; int strikes = 0; while (r.g.p.hp < 2 && strikes < 99) { r.g.hitFoe(f, r.g.p, 1, 1, 0, 0); strikes++; }
			expect(strikes == every, "og gir et hjerte akkurat da: " + std::to_string(strikes));
		}
		expect(make("helm", Rarity::Epic, {}).kind() == "Epic helm" && make("sword", Rarity::Rare, {}).kind() == "Rare axe", "det står hva slags ting det er");
		{
			// Pilen på rutene i sekken lover aldri for mye
			Gear W; auto put2 = [&](GearSpot s, Item it) { W.wear(Cls::Wizard, s, W.add(std::move(it))); };
			expect(W.better(Cls::Wizard, make("hat", Rarity::Common, {{"crit", 2}})) && !W.better(Cls::Wizard, make("helm", Rarity::Common, {{"crit", 2}})), "pil på det helten kan bruke, ikke på det andre");
			put2(GearSpot::Head, make("hat", Rarity::Rare, {{"crit", 2}, {"armor", 2}}));
			expect(W.better(Cls::Wizard, make("hat", Rarity::Rare, {{"crit", 3}, {"armor", 2}})) && !W.better(Cls::Wizard, make("hat", Rarity::Rare, {{"crit", 3}})) && !W.better(Cls::Wizard, make("hat", Rarity::Rare, {{"crit", 2}, {"armor", 2}})), "bare når noe blir bedre og ingenting dårligere");
		}
		{
			// Forslaget om hvilken ring som byttes er alltid det som gir helten mest (sak 202)
			for (const bool turned : {false, true})
			{
				Gear W; const int three = W.add(make("ring", Rarity::Common, {{"haste", 3}})), one = W.add(make("ring", Rarity::Common, {{"haste", 1}}));
				W.wear(Cls::Wizard, turned ? GearSpot::Ring2 : GearSpot::Ring1, three); W.wear(Cls::Wizard, turned ? GearSpot::Ring1 : GearSpot::Ring2, one);
				const Item two = make("ring", Rarity::Common, {{"haste", 2}}); const std::string how = turned ? ", den svake først" : ", den sterke først";
				expect(W.on(Cls::Wizard, W.best(Cls::Wizard, two)) == one && W.better(Cls::Wizard, two), "ringen på 2 % bytter ut den på 1 % og får pil" + how);
				W.wear(Cls::Wizard, W.best(Cls::Wizard, two), W.add(two)); expect(W.stat(Cls::Wizard, Stat::Haste) == 5, "og summen blir 5 %" + how);
				const Item weak = make("ring", Rarity::Common, {{"haste", 1}}); expect(!W.better(Cls::Wizard, weak) && W.on(Cls::Wizard, W.best(Cls::Wizard, weak)) != three, "en svakere ring får ingen pil, og foreslår å bytte den man taper minst på" + how);
			}
			// Tilfeldige ringer: pilen er der akkurat når ett av byttene er bedre, og forslaget er da det byttet
			Rng r(12); int wrong = 0, arrows = 0;
			for (int i = 0; i < 3000; i++)
			{
				Gear W; auto ring = [&] { Item it; do it = rollItem(r, Cls::Wizard, r.range(0, 8)); while (it.def().wear != Wear::Ring); return it; };
				W.wear(Cls::Wizard, GearSpot::Ring1, W.add(ring())); W.wear(Cls::Wizard, GearSpot::Ring2, W.add(ring())); const Item it = ring();
				auto gain = [&](GearSpot s) { const auto l = W.compare(Cls::Wizard, it, W.find(W.on(Cls::Wizard, s))); return !l.empty() && std::all_of(l.begin(), l.end(), [](const std::pair<int, int>& q_) { return q_.second > 0; }); };
				const bool any = gain(GearSpot::Ring1) || gain(GearSpot::Ring2); arrows += any; wrong += W.better(Cls::Wizard, it) != any || (any && !gain(W.best(Cls::Wizard, it)));
			}
			expect(!wrong && arrows > 100, "pilen vises når ett av byttene er bedre: " + std::to_string(wrong) + " feil, " + std::to_string(arrows) + " piler");
		}
		{
			// Talentene teller med når noe er på grensen (sak 203)
			Save S; S.souls = 5000; Gear& W = S.gear; const Cls c = Cls::Wizard; auto shoes = [&](int n) { return make("shoes", Rarity::Common, {{"dash", n}}); };
			W.wear(c, GearSpot::Feet, W.add(shoes(7))); expect(W.better(c, shoes(12)), "uten talenter er 12 % bedre enn 7 %");
			for (const char* id : {"foot", "drift", "hands", "fleet", "throw", "thread"}) S.learn(c, talentIndex(c, id));
			expect(S.tree(c).stat(Stat::DashCd) == 53 && !W.better(c, shoes(12)) && std::string(W.same(c, shoes(12))) == "At the limit", "med 53 % fra talenter er grensen nådd: ingen pil, og det står hvorfor");
			Save T; T.read(S.write()); expect(!T.gear.better(c, shoes(12)), "også etter at spillet er åpnet på nytt");
			W.wear(c, GearSpot::Feet, W.add(shoes(6))); expect(W.better(c, shoes(7)), "6 til 7 % hjelper, og får pil");
			expect(W.compare(c, shoes(12), W.find(W.on(c, GearSpot::Feet))) == std::vector<std::pair<int, int>>{{shoes(1).powers[0].first, 1}}, "og 12 % lover bare den ene prosenten helten får");
			S.makeBuild(c, false); S.changeBuild(c); W.wear(c, GearSpot::Feet, W.add(shoes(7))); expect(W.better(c, shoes(12)), "et oppsett uten talentene er ikke på grensen"); S.changeBuild(c); expect(!W.better(c, shoes(12)) || W.stat(c, Stat::DashCd) < 7, "og det første er det fortsatt");
			S.forget(c); W.wear(c, GearSpot::Feet, W.add(shoes(7))); expect(W.better(c, shoes(12)), "glemmes talentene, hjelper skoene igjen");
		}
		{
			// Ting fra de første etasjene er svakere enn ting høyt oppe, og ingen er over taket alene
			Rng r(5); int low = 0, high = 0; bool over = false;
			for (int i = 0; i < 4000; i++) for (const int tier : {0, 8}) for (const auto& p : rollItem(r, Cls::Warrior, tier, Rarity::Epic).powers) { const PowerDef& d = powerDefs()[static_cast<size_t>(p.first)]; over = over || p.second > d.cap || p.second < 1; if (d.stat == Stat::Reach) (tier ? high : low) += p.second; }
			expect(!over && high > low * 5 / 4, "ting høyt oppe er sterkere: " + std::to_string(low) + " mot " + std::to_string(high));
		}
		expect(q.g.worth(Cls::Wizard, Stat::Haste) == 0, "bare helten som har det på, får det");
	}
	{
		// The Vault: hyllene fylles med samlingen, og ved disken kan man kle på alle heltene
		auto props = [](int pieces, bool legend) { std::string l; for (const Fixture& x : buildHub(pieces, legend).fixtures) l += std::string(x.prop) + " "; return l; };
		expect(props(0, false) == props(9, false) && props(9, false) != props(10, false) && props(10, false) == props(39, false) && props(39, false) != props(40, false) && props(40, false) != props(40, true), "hyllene er tomme, halvfulle eller fulle");
		for (const int room : {3, 4}) for (const int n : {0, 20, 60})
		{
			const Floor h = buildHub(n, n > 40); const std::vector<int> way = flood(h.cells, h.start); size_t lost = 0;
			for (const Cell& c : h.cells) if (c.used && c.isFree() && c.room == room && way[static_cast<size_t>(at(c.i, c.j))] < 0) lost++;
			expect(!lost, std::string("helten kommer til hver ledige rute i ") + (room == 3 ? "The Vault" : "The Forge"));
		}
		Play q; q.g.save = Save(); q.g.save.cleared = {"steps"}; Gear& G = q.g.save.gear;
		const int stout = G.add(make("ring", Rarity::Common, {{"hearts", 1}})), hat = G.add(make("hat", Rarity::Rare, {{"crit", 2}})); G.wear(Cls::Warrior, GearSpot::Ring1, stout);
		q.g.enterHub(); q.wait(.5); const int max = q.g.p.max; const Cell& desk = q.g.F.cells[static_cast<size_t>(q.g.F.desk)]; q.g.p.x = desk.i; q.g.p.z = desk.j + 1.3; q.wait(1);
		q.key("E"); q.wait(.1); expect(q.g.mode == Mode::Character && q.g.vault && q.g.shown() == Cls::Warrior, "E ved disken åpner lageret");
		for (const auto& z : {std::pair<int, int>{1920, 1080}, {1280, 720}})
		{
			Play w; w.g.save = q.g.save; w.g.resize(z.first, z.second); w.g.enterHub(); w.wait(.5); const Cell& at_ = w.g.F.cells[static_cast<size_t>(w.g.F.desk)];
			bool over_ = true; for (const auto& o : {std::pair<double, double>{-1.2, 1.4}, {-.7, 1.5}, {0, 1.3}, {.8, 1.5}}) { w.g.p.x = at_.i + o.first; w.g.p.z = at_.j + o.second; w.wait(4); int X, Y; w.g.R.project(at_.i, 0, at_.j - .35, X, Y); const int x = rnd((X - w.g.R.subX) * w.g.pixelScale / w.g.textScale); over_ &= w.g.signBox[2] > 0 && w.g.signBox[0] - 8 < x && w.g.signBox[0] + w.g.signBox[2] + 8 > x; }
			expect(over_, "skiltet står over disken i " + std::to_string(z.first));
			w.key("E"); w.g.press(HeroAfter); w.g.gearId = stout; w.g.into = GearSpot::Ring1; std::vector<std::array<int, 4>> notes; w.g.U.notes = &notes; w.g.tick(1 / 60., Input()); w.g.U.notes = nullptr;
			bool inside = true; for (const auto& n : notes) inside &= n[0] + n[2] <= w.g.pane.X + w.g.pane.W + 2; expect(inside, "teksten om hvem som har ringen på, får plass");
		}
		q.g.press(HeroAfter); expect(q.g.shown() == Cls::Wizard && q.g.save.cls == Cls::Warrior, "man kan se på en annen helt uten å bytte til den");
		const std::vector<int> l = q.g.bag(); const int place = static_cast<int>(std::find(l.begin(), l.end(), hat) - l.begin()); q.wait(.1);
		expect(q.g.pick <= FirstSpot + SpotCount, "Enter rett etter åpning bytter ikke helt"); q.g.pickPiece(q.g.pick = FirstBag + place); q.key("Enter");
		expect(G.on(Cls::Wizard, GearSpot::Head) == hat && !G.on(Cls::Warrior, GearSpot::Head) && q.g.p.max == max, "hatten er på Wizard, og helten man spiller er som før");
		q.g.gearId = stout; q.g.into = GearSpot::Ring1; q.g.equip();
		expect(G.on(Cls::Wizard, GearSpot::Ring1) == stout && !G.on(Cls::Warrior, GearSpot::Ring1) && q.g.p.max == max - 1 && q.g.p.hp <= q.g.p.max, "tar en annen helt ringen, mister helten man spiller hjertet med en gang");
		q.g.press(HeroBefore); q.g.press(HeroBefore); expect(q.g.shown() == Cls::Hunter, "og bakover rundt til den siste");
		q.wait(.1); q.key("Escape"); expect(q.g.mode == Mode::Play && !q.g.vault && q.g.shown() == Cls::Warrior, "Esc lukker, og Character viser helten man spiller igjen");
		q.key("C"); q.wait(.1); expect(q.g.mode == Mode::Character && !q.g.vault, "C åpner det vanlige vinduet"); bool arrows = false; for (const Button& b : q.g.buttons) arrows |= b.id == HeroAfter; expect(!arrows, "uten piler til de andre heltene");
	}
	{
		// The Forge: tusen tilfeldige salg, tilbakekjøp, oppgraderinger og bytter, med lagring innimellom. Ingenting blir borte eller til to
		Play q; q.g.save = Save(); q.g.save.cleared = {"steps"}; q.g.enterHub(); q.wait(.3); Rng r(21); Save& S = q.g.save; size_t made = 0; bool all = true, once = true, same = true, paid = true, kept = true; long long value = 0;
		auto worthOf = [&] { long long n = S.gold; for (const Item& i : S.gear.items) n += i.price(); for (const Item& i : S.gear.sold) n += 0 * i.price(); return n; };
		for (int i = 0; i < 40; i++) { S.gear.add(rollItem(r, static_cast<Cls>(i % 3), 6)); made++; }
		S.gold = 4000; S.iron = 60; S.souls = 9000; q.g.openWindow(Mode::Forge); value = worthOf();
		for (int i = 0; i < 1500; i++)
		{
			const int gold = S.gold, iron = S.iron, souls = S.souls; const std::string was = S.gear.write(); q.g.openForge(r.range(0, 2)); q.g.forgePage = r.range(0, 2); q.g.tick(1 / 60., Input());
			if (r.next() < .3 && !S.gear.items.empty()) { const Item& it = r.pick(S.gear.items); const Cls c = it.def().hero < 0 ? static_cast<Cls>(r.range(0, 2)) : static_cast<Cls>(it.def().hero); S.gear.wear(c, S.gear.best(c, it), it.id); }
			for (int k = 0; k < 4; k++) { std::vector<int> ids; for (const Button& b : q.g.buttons) if (b.id <= ForgeLast) ids.push_back(b.id); if (ids.empty()) break; q.g.press(r.pick(ids)); q.g.tick(1 / 60., Input()); if (!q.g.windowed()) break; }
			all &= S.gear.items.size() + S.gear.sold.size() == made; std::multiset<std::string> two; for (const Item& it : S.gear.items) two.insert(std::to_string(it.id)); for (const std::string& t : two) once &= two.count(t) == 1;
			for (const auto& h : S.gear.worn) for (const int id : h) kept &= !id || S.gear.find(id);
			paid &= S.gold >= 0 && S.iron >= 0 && S.souls >= 0 && S.iron <= iron && S.souls <= souls && (S.gold >= gold || S.gear.write() != was);
			Save t; t.read(S.write()); same &= t.write() == S.write() && t.gear.sold.size() == S.gear.sold.size() && t.gear.turn.id == S.gear.turn.id && t.gold == S.gold && t.iron == S.iron; if (i % 5 == 0) S = t;
			if (S.gear.sold.size() > 25) { made -= S.gear.sold.size(); S.gear.sold.clear(); while (made < 40) { S.gear.add(rollItem(r, static_cast<Cls>(made % 3), 6)); made++; } S.gold = 4000; S.iron = 60; S.souls = 9000; }
		}
		expect(all && once && kept, "The Forge: ingen gjenstand blir borte eller til to, og ingen selger det noen har på"); expect(paid, "og ingen kan betale med mer enn man har"); expect(same, "og alt er likt etter lagring, også valget som venter"); (void)value;
	}
	{
		Play q; q.g.save = Save(); q.g.save.cleared = {"steps"}; Gear& G = q.g.save.gear;
		const int axe = G.add(make("sword", Rarity::Rare, {{"haste", 2}, {"crit", 3}})), stout = G.add(make("ring", Rarity::Common, {{"hearts", 1}})), spare = G.add(make("helm", Rarity::Common, {{"crit", 1}})), star = G.add(make("helm", Rarity::Legendary, {{"crit", 3}}));
		G.wear(Cls::Warrior, GearSpot::Ring1, stout); q.g.enterHub(); q.wait(.3);
		for (const auto& w : {std::pair<int, int>{q.g.F.anvil, 0}, {q.g.F.runes, 2}}) { const Cell& c = q.g.F.cells[static_cast<size_t>(w.first)]; q.g.p.x = c.i; q.g.p.z = c.j + 1.2; q.wait(.6); q.key("E"); q.wait(.1); expect(q.g.mode == Mode::Forge && q.g.forgeTab == w.second, w.second ? "E ved runebordet åpner Enchant" : "E ved ambolten åpner Sell"); q.key("Escape"); q.wait(.1); expect(q.g.mode == Mode::Play, "og Esc lukker"); }
		q.g.openWindow(Mode::Forge); q.g.openForge(0); q.wait(.1); const std::vector<int> l = q.g.pieces(); expect(l.size() == 2 && !std::count(l.begin(), l.end(), stout) && !std::count(l.begin(), l.end(), star), "det noen har på, og legendaries, er ikke til salg");
		q.g.press(ForgeAll); expect(q.g.basket == std::set<int>{spare}, "Pick all common tar bare det vanlige"); q.g.press(ForgeDo); expect(q.g.save.gold == 8 && !G.find(spare) && G.sold.size() == 1 && q.g.save.stats.count["gold"] == 8, "salget gir gull");
		q.wait(.1); q.g.press(ForgeSwap); q.wait(.1); q.key("Enter"); expect(q.g.save.gold == 0 && G.items.size() == 4 && G.sold.empty(), "og kan kjøpes tilbake for det samme"); q.g.press(ForgeSold); expect(G.items.size() == 4, "men bare en gang");
		q.g.openForge(1); q.g.forgeId = stout; q.wait(.1); q.g.press(ForgeDo); expect(G.find(stout)->level == 0, "uten gull blir ingenting bedre");
		q.g.save.gold = 1000; q.g.save.iron = 20; const int max = q.g.p.max; q.g.press(ForgeDo); expect(G.find(stout)->level == 3 && q.g.p.max == max + 1 && q.g.save.gold == 1000 - 205 && q.g.save.iron == 13, "ringen hopper over nivåene som ikke gir noe, og helten får hjertet med en gang");
		q.g.press(ForgeDo); expect(q.g.save.gold == 795, "en ferdig oppgradert ting koster ikke mer");
		{
			// Fanene viser siden der den valgte tingen ligger
			Play f; f.g.save.cleared = {"steps"}; for (int i = 0; i < 40; i++) f.g.save.gear.add(make("ring", Rarity::Rare, {{"crit", 1}})); f.g.enterHub(); f.wait(.3); f.g.openWindow(Mode::Forge);
			auto shown = [&] { const std::vector<int> all_ = f.g.pieces(); const int per = f.g.pane.small ? 7 : 8, at = static_cast<int>(std::find(all_.begin(), all_.end(), f.g.forgeId) - all_.begin()); return at / per == f.g.forgePage; };
			f.g.openForge(1); f.wait(.1); f.g.press(ForgeOn); f.wait(.1); f.g.press(ForgeCell + 3); const int id = f.g.forgeId; f.g.openForge(2); f.wait(.1); expect(f.g.forgeId == id && f.g.forgePage == 1 && shown(), "bytter man fane i smia, vises siden med tingen man har valgt");
			f.g.press(ForgeBack); f.wait(.1); expect(!f.g.forgePage, "og man kan fortsatt bla");
		}
		q.g.openForge(2); q.g.forgeId = axe; q.g.save.souls = 100; q.wait(.1); q.g.press(ForgeLine + 1); q.g.press(ForgeDo); expect(G.turn.id == axe && G.turn.line == 1 && G.turn.to.size() == 3 && q.g.save.souls == 65, "enchanting koster sjeler og gir tre valg");
		q.key("Escape"); Save t; t.read(q.g.save.write()); expect(t.gear.turn.id == axe && t.gear.turn.to == G.turn.to, "lukker man midt i valget, venter de samme tre"); const auto pickd = G.turn.to[1];
		q.g.openWindow(Mode::Forge); q.g.openForge(2); q.wait(.1); q.key("Two"); expect(!G.turn.id && G.find(axe)->powers[1] == pickd && G.find(axe)->powers[0].second == 2 && G.find(axe)->soulsToTurn() == 70, "tasten 2 velger det andre, resten er som før, og neste bytte koster mer");
		q.g.save.souls = 200; q.wait(.1); q.g.press(ForgeDo); q.wait(.1); q.g.press(ForgeKeep); expect(G.find(axe)->powers[1] == pickd && q.g.save.souls == 130 && !G.turn.id, "Keep the old one beholder, men sjelene er brukt");
		G.sell(spare); q.g.shutWindow(); q.g.startRun(0); expect(G.sold.empty(), "det solgte er borte når neste runde begynner");
	}
	{
		// Hvert bytte gir tre ulike egenskaper, og ingen ting blir sterkere enn taket
		Rng r(8); std::string bad;
		for (int i = 0; i < 3000; i++)
		{
			Gear G; const int id = G.add(rollItem(r, static_cast<Cls>(i % 3), i % 9)); const Item was = *G.find(id); const int line = r.range(0, static_cast<int>(was.powers.size()) - 1);
			if (!G.offer(id, line, r) || G.turn.to.size() != 3) { bad += " " + was.name(); continue; }
			std::set<int> kinds; for (const auto& o : G.turn.to) { const PowerDef& d = powerDefs()[static_cast<size_t>(o.first)]; if (!kinds.insert(o.first).second || o == was.powers[static_cast<size_t>(line)] || o.second < d.lo || o.second > d.hi || d.least > was.rarity) bad += " feil valg på " + was.name(); }
			G.choose(r.range(-1, 2)); std::set<int> own; for (const auto& o : G.find(id)->powers) if (!own.insert(o.first).second) bad += " to like på " + was.name();
			int steps = 0; for (int n = was.price(); G.raise(id); steps++) { if (G.find(id)->price() <= n) bad += " billigere etter oppgradering"; n = G.find(id)->price(); }
			if (steps > 3) bad += " for mange nivåer"; for (const auto& o : G.find(id)->lines()) if (o.second > powerDefs()[static_cast<size_t>(o.first)].cap) bad += " over taket: " + was.name();
		}
		expect(bad.empty(), "enchanting gir alltid tre ulike valg, og oppgradering stopper ved taket" + bad.substr(0, 300));
		// Eldre utgaver kjenner ikke ordene, og skadede linjer skal ikke stenge noe
		Save s; s.read("gear=1 ring rare crit:2 frost:3 level:2 turned:1\nsold=1 helm common crit:1\nturn=9 0 crit:2\ngold=70\niron=-4\n"); expect(s.gear.items.size() == 1 && s.gear.items[0].level == 2 && s.gear.sold.size() == 1 && !s.gear.turn.id && s.gold == 70 && s.iron == 0, "nivå, salg, gull og et valg uten ting leses riktig");
		const std::string w = s.write(); expect(w.find("frost:3") != std::string::npos && w.find("level:2") != std::string::npos, "og ukjente egenskaper blir med videre");
		Save b; b.read("gear=1 ring rare crit:2 level:99\nturn=1 7 crit:2\nturn=1 0 bogus:2\nturn=x\nsold=\nsold=5 lantern rare\n"); expect(b.gear.items[0].level == 3 && !b.gear.turn.id && b.gear.sold.empty(), "skadede linjer krasjer ikke");
	}
	{
		// Two Builds: sjeler og gear forsvinner aldri, og ingen ting er på to helter, uansett hvor mye man bytter
		Rng r(31); Save S; S.souls = 3000; for (int i = 0; i < 30; i++) S.gear.add(rollItem(r, static_cast<Cls>(i % 3), 5)); std::array<std::string, 3> was; bool pool = true, once = true, same = true, back = true;
		auto side = [](const Save& s, Cls c) { std::string o; for (int i = 0; i < TalentCount; i++) if (s.tree(c).has(i)) o += std::to_string(i) + ","; for (const int q : s.tree(c).slots) o += "/" + std::to_string(q); return o; };
		for (int i = 0; i < 2000; i++)
		{
			const Cls c = static_cast<Cls>(r.range(0, 2)); auto total_ = [&] { long long n = S.souls; for (int k = 0; k < 3; k++) n += S.trees[static_cast<size_t>(k)].spent(); return n; }; const long long had = total_(); const int act = r.range(0, 9);
			if (act < 4) S.learn(c, r.range(0, TalentCount - 1)); else if (act == 4) S.makeBuild(c, r.next() < .5); else if (act == 5 && r.next() < .1) S.forget(c);
			else if (act < 8) { const std::string left = side(S, c); if (S.changeBuild(c)) { pool &= total_() == had; if (S.leftAfter(c) >= 0) { S.changeBuild(c); back &= side(S, c) == left; S.changeBuild(c); } } }
			else { const Item& it = r.pick(S.gear.items); if (it.def().hero < 0 || it.def().hero == static_cast<int>(c)) S.gear.wear(c, S.gear.best(c, it), it.id); }
			pool &= total_() == had && S.souls >= 0; std::set<int> on; for (const auto& h : S.gear.worn) for (const int id : h) once &= !id || on.insert(id).second; once &= S.gear.items.size() == 30;
			Save t; t.read(S.write()); same &= t.write() == S.write() && t.gear.kept == S.gear.kept && t.builds[0].active == S.builds[0].active; S = t;
		}
		expect(pool && back, "to oppsett: sjelene er de samme etter hvert bytte, og et bytte fram og tilbake endrer ingenting"); expect(once, "ingen ting er på to steder"); expect(same, "og alt er likt etter lagring");
		// 0.2.0 kjenner ikke linjene, tar vare på dem og leser det som er i bruk
		Save o; o.read("souls=50\ntalent=20 warrior heart\n"); expect(!o.build(Cls::Warrior).made && o.build(Cls::Warrior).title(0) == "First Build" && o.tree(Cls::Warrior).spent() == 20, "en eldre lagring blir det første oppsettet");
		Save b; b.read("build=7 warrior\nbuild=1 knight\nbuildname=0 wizard " + std::string(300, 'x') + "\nbuildname=1 wizard \x01\x02\ntalent2=5 warrior nothing\nwear2=999 warrior head\nwear2=x\nslot2=9 warrior slam\n"); expect(b.build(Cls::Wizard).title(0).size() == 16 && b.build(Cls::Wizard).title(1) == "Second Build" && b.write().find("knight") != std::string::npos, "skadede linjer krasjer ikke"); b.changeBuild(Cls::Warrior); expect(!b.gear.on(Cls::Warrior, GearSpot::Head), "og gir ikke gear som ikke finnes");
	}
	{
		// Alt som er solgt, kan kjøpes tilbake: også etter lagring (sak 209), og det eldste uten å kjøpe det nyeste først (sak 210)
		for (const auto& z : {std::pair<int, int>{1920, 1080}, {1280, 720}})
		{
			Play q; q.g.save.cleared = {"steps"}; q.g.resize(z.first, z.second); Gear& G = q.g.save.gear; const std::string at_ = " (" + std::to_string(z.first) + ")"; const int first = G.add(make("ring", Rarity::Common, {{"crit", 1}})); q.g.enterHub(); q.wait(.3); q.g.openWindow(Mode::Forge); q.g.openForge(0); q.wait(.1); q.g.press(ForgeAll); q.g.press(ForgeDo);
			for (int i = 0; i < 600; i++) G.add(make("ring", Rarity::Common, {{"haste", 1}})); q.g.press(ForgeAll); q.g.press(ForgeDo); expect(G.items.empty() && G.sold.size() == 601 && G.sold[0].id == first, "601 ting er solgt" + at_);
			Save t; t.read(q.g.save.write()); expect(t.gear.sold.size() == 601 && t.write() == q.g.save.write(), "alle salgene er der etter lagring" + at_);
			q.g.save.gold = 8; q.g.press(ForgeSwap); q.wait(.1); std::set<int> seen_; int pages = 0;
			for (; pages < 200; pages++)
			{
				for (const Button& b : q.g.buttons) if (b.id >= ForgeSold && b.id < ForgeSold + 9) seen_.insert(static_cast<int>(G.sold.size()) - 1 - q.g.soldPage * q.g.soldRows - (b.id - ForgeSold));
				if (std::none_of(q.g.buttons.begin(), q.g.buttons.end(), [](const Button& b) { return b.id == ForgeOlder; })) break;
				q.g.press(ForgeOlder); q.wait(.05);
			}
			expect(seen_.size() == 601 && *seen_.begin() == 0, "man kan bla til alt som er solgt" + at_ + ": " + std::to_string(seen_.size()));
			const int last = 600 - q.g.soldPage * q.g.soldRows; q.g.press(ForgeSold + last); expect(G.items.size() == 1 && G.items[0].name() == make("ring", Rarity::Common, {{"crit", 1}}).name() && !q.g.save.gold && G.sold.size() == 600, "og kjøpe det eldste først" + at_); q.wait(.1); expect(q.g.soldPage * q.g.soldRows < 600, "siden finnes fortsatt" + at_);
			q.g.press(ForgeNewer); q.g.press(ForgeSwap); q.g.press(ForgeSwap); q.wait(.1); expect(!q.g.soldPage, "listen begynner på det nyeste" + at_);
		}
		Gear full; for (int i = 0; i < Gear::MostSold + 3; i++) { const int id = full.add(make("ring", Rarity::Common, {{"haste", 1}})); full.sell(id); } expect(static_cast<int>(full.sold.size()) == Gear::MostSold, "listen har et tak, og det er det eldste som går ut");
	}
	{
		// Å selge og kjøpe tilbake er ikke å tjene gull, og en linje som står to ganger, er én ting
		Play q; q.g.save.cleared = {"steps"}; Gear& G = q.g.save.gear; const int ring = G.add(make("ring", Rarity::Rare, {{"crit", 1}})); q.g.enterHub(); q.wait(.3); q.g.openWindow(Mode::Forge); q.g.openForge(0); q.wait(.1); const int had = q.g.save.stats.count["gold"];
		q.g.press(ForgeCell); q.g.press(ForgeDo); expect(!G.find(ring) && q.g.save.stats.count["gold"] > had, "solgt gear teller som tjent gull"); q.g.press(ForgeSold); expect(G.items.size() == 1 && q.g.save.stats.count["gold"] == had, "men ikke når det kjøpes tilbake");
		q.g.press(ForgeCell); q.g.press(ForgeDo); std::string w = q.g.save.write(); const size_t a = w.find("sold="), b = w.find('\n', a); w += w.substr(a, b - a + 1); Save t; t.read(w); expect(a != std::string::npos && t.gear.sold.size() == 1, "samme sold-linje to ganger kan bare kjøpes tilbake én gang");
		q.g.openWindow(Mode::Builds); q.g.press(BuildName); for (const char* k : {"R", "Hyphen", "Apostrophe", "S"}) q.key(k); expect(q.g.draft == "R-'s", "navn kan ha apostrof og bindestrek: " + q.g.draft);
	}
	{
		Play q; q.g.save = Save(); q.g.save.cleared = {"steps"}; q.g.save.souls = 1000; Gear& G = q.g.save.gear; const int stout = G.add(make("ring", Rarity::Common, {{"hearts", 1}})), helm = G.add(make("helm", Rarity::Common, {{"crit", 1}})); G.wear(Cls::Warrior, GearSpot::Ring1, stout); q.g.save.learn(Cls::Warrior, 0);
		q.g.enterHub(); q.wait(.3); const Cell& c = q.g.F.cells[static_cast<size_t>(q.g.F.stone)]; q.g.p.x = c.i + 1; q.g.p.z = c.j; q.wait(.6); q.key("E"); q.wait(.1); expect(q.g.mode == Mode::Builds, "E ved The Stone of Deeds åpner oppsettene");
		const int max = q.g.p.max, souls = q.g.save.souls, spent = q.g.save.tree(Cls::Warrior).spent(); q.g.press(BuildSwap); expect(!q.g.save.build(Cls::Warrior).active, "uten et andre oppsett er det ingenting å bytte til");
		q.g.press(BuildEmpty); q.wait(.1); expect(q.g.save.build(Cls::Warrior).made && !q.g.save.build(Cls::Warrior).active && q.g.save.souls == souls, "å lage det andre koster ingenting og bytter ikke"); q.key("Enter");
		expect(q.g.save.build(Cls::Warrior).active == 1 && !q.g.save.tree(Cls::Warrior).spent() && q.g.save.souls == souls + spent && !G.on(Cls::Warrior, GearSpot::Ring1) && q.g.p.max < max, "Switch: alle sjelene er tilbake, uten talenter og gear");
		expect(!G.sell(stout), "gear i det andre oppsettet kan ikke selges"); G.wear(Cls::Wizard, GearSpot::Ring1, stout); q.g.save.souls = 0; q.g.press(BuildSwap); expect(q.g.save.build(Cls::Warrior).active == 1 && q.g.save.souls == 0, "er sjelene brukt på noe annet, må man samle flere først");
		q.g.save.souls = spent; q.g.press(BuildSwap); expect(!q.g.save.build(Cls::Warrior).active && !q.g.save.souls && q.g.save.tree(Cls::Warrior).has(0) && !G.on(Cls::Warrior, GearSpot::Ring1) && G.on(Cls::Wizard, GearSpot::Ring1) == stout, "ringen blir hos helten som tok den"); (void)helm;
		q.wait(.1); q.g.press(BuildName2); for (const char* k : {"T", "H", "E", "SpaceBar", "Q", "BackSpace", "W", "O", "L", "F"}) q.key(k); expect(q.g.mode == Mode::Builds && q.g.naming == 1 && q.g.draft == "The wolf", "bokstavene skriver navnet, også E, Q og mellomrom: " + q.g.draft); q.key("Enter"); expect(q.g.naming < 0 && q.g.save.build(Cls::Warrior).title(1) == "The wolf" && q.g.mode == Mode::Builds, "Enter lagrer det");
		q.g.press(BuildName2); q.key("X"); q.key("Escape"); expect(q.g.save.build(Cls::Warrior).title(1) == "The wolf" && q.g.mode == Mode::Builds, "Esc beholder det gamle"); q.key("Escape"); expect(q.g.mode == Mode::Play, "og Esc en gang til lukker");
		q.g.startRun(0); q.wait(.3); q.g.buildPress(BuildSwap); expect(!q.g.save.build(Cls::Warrior).active, "midt i en runde kan man ikke bytte");
	}
	{
		// Kister og sjefer gir gull og jern, og det beholdes også når man dør
		Play b; b.g.save = Save(); Run r = b.g.runFor(1, 4); r.i = static_cast<int>(r.plan.size()) - 1; b.g.begin(r); b.g.arriveT = 2; b.g.kill(*b.g.boss()); expect(b.g.save.gold == 30 && b.g.save.iron == 2, "en sjef gir gull og jern: " + std::to_string(b.g.save.gold));
		Play q; q.g.save = Save(); q.g.begin(q.g.runFor(2, 77)); int n = 0; for (Pot& o : q.g.pots) if (o.kind > 2 && !o.gone) { q.g.smash(o, 0, 0); n++; } const int had = q.g.save.gold; expect(n && had >= n * 7, "kister gir gull: " + std::to_string(had) + " fra " + std::to_string(n)); q.g.cause = "Ghoul"; q.g.record(false); expect(q.g.save.gold == had, "og det er trygt når man dør");
		Play l; l.g.save = Save(); l.room(); l.g.earn(50, 5); expect(!l.g.save.gold && !l.g.save.iron, "øvingsrommet gir ingenting");
	}
	for (const auto& z : Screens) for (const bool large : {false, true})
	{
		std::string bad; Play q; q.g.save = Save(); q.g.save.large = large; q.g.resize(z[0], z[1]); if (large && !q.g.roomForLarge) continue; q.g.save.cleared = {"steps"}; q.g.enterHub(); q.wait(.2); Gear& G = q.g.save.gear;
		auto look = [&](const std::string& what)
		{
			std::vector<std::array<int, 4>> notes; q.g.U.notes = &notes; q.g.tick(1 / 60., Input()); q.g.U.notes = nullptr;
			for (size_t a = 0; a < notes.size(); a++)
			{
				const auto& A = notes[a]; if (A[0] < q.g.pane.x || A[1] < q.g.pane.y || A[0] + A[2] > q.g.pane.X + q.g.pane.W + 14 || A[1] + A[3] > q.g.pane.Y + q.g.pane.H + 6) if (A[0] >= q.g.pane.x && A[0] < q.g.pane.x + q.g.pane.w && A[1] >= q.g.pane.y && A[1] < q.g.pane.y + q.g.pane.h) bad += " utenfor: " + what + " " + std::to_string(A[0] + A[2] - q.g.pane.X - q.g.pane.W) + "," + std::to_string(A[1] + A[3] - q.g.pane.Y - q.g.pane.H);
				for (size_t b = a + 1; b < notes.size(); b++) { const auto& B = notes[b]; if (A[0] < B[0] + B[2] && B[0] < A[0] + A[2] && A[1] < B[1] + B[3] && B[1] < A[1] + A[3]) bad += " overlapp: " + what + " " + std::to_string(A[0]) + "," + std::to_string(A[1]) + " mot " + std::to_string(B[0]) + "," + std::to_string(B[1]); }
			}
		};
		q.g.save.gold = q.g.save.souls = 1234567; q.g.save.iron = 12345; q.g.openWindow(Mode::Forge); q.g.cardT = 0;
		for (int tab = 0; tab < 3; tab++) { q.g.openForge(tab); look("tomt " + std::to_string(tab)); }
		Rng r(2); for (int i = 0; i < 160; i++) { Item it = rollItem(r, static_cast<Cls>(i % 3), 8, i % 2 ? Rarity::Epic : Rarity::Common); it.level = i % 4; G.add(it); } for (int i = 1; i < 30; i++) { const Item& it = *G.find(i); const Cls c = it.def().hero < 0 ? static_cast<Cls>(i % 3) : static_cast<Cls>(it.def().hero); G.wear(c, G.best(c, it), i); }
		q.g.openForge(0); q.g.pick = ForgeAll; look("salg"); for (int i = 0; i < 24; i++) { q.g.pick = ForgeCell + i; look("ser på " + std::to_string(i)); q.g.pick = ForgeAll; } q.g.press(ForgeCell); look("en"); q.g.press(ForgeAll); look("alle"); q.g.press(ForgeDo); look("solgt"); q.g.press(ForgeSwap); look("tilbake");
		std::set<std::string> done; for (int tab = 1; tab < 3; tab++) { q.g.openForge(tab); for (const Item& i : std::vector<Item>(G.items)) { if (!done.insert(std::to_string(tab) + i.name()).second) continue; const std::vector<int> l = q.g.pieces(); q.g.forgePage = static_cast<int>(std::find(l.begin(), l.end(), i.id) - l.begin()) / (q.g.pane.small ? 7 : 8); q.g.forgeId = i.id; look(i.name()); for (int k = 0; tab == 2 && k < 2; k++) { q.g.press(ForgeDo); if (!G.turn.id) bad += " ingen valg: " + i.name(); look("valg: " + i.name()); q.g.press(ForgeOffer + k); q.g.save.souls = 1234567; } } }
		q.g.save.gold = q.g.save.iron = q.g.save.souls = 0; for (int tab = 1; tab < 3; tab++) { q.g.openForge(tab); look("fattig"); }
		// Oppsettene: ett, to, med navn, uten sjeler og mens navnet skrives
		q.g.save.souls = 1234567; for (int h = 0; h < 3; h++)
		{
			const Cls who = q.g.save.cls = static_cast<Cls>(h); const std::string name_ = classDef(who).name; Save::Builds& b = q.g.save.build(who); q.g.openWindow(Mode::Builds); look("første gang " + name_); for (int i = 0; i < TalentCount; i++) q.g.save.tree(who).add(who, i);
			q.g.press(BuildCopy); look("kopi " + name_); for (int i = 0; i < 2; i++) b.rename(i, "WWWWWWWW MMMMMMM"); look("lange navn " + name_); q.g.press(BuildSwap); look("byttet " + name_); q.g.naming = 0; q.g.draft = "WWWWWWWW MMMMMMM"; look("skriver " + name_); q.g.naming = -1; const int had = q.g.save.souls; q.g.save.tree(who) = Talents(); q.g.save.souls = 0; look("for få sjeler " + name_); q.g.save.souls = had;
			for (const Mode m : {Mode::Character, Mode::Skills}) for (const bool pad : {false, true}) { q.g.openWindow(m); q.g.padUsed = pad; look("merket " + name_); }
		}
		expect(bad.empty(), "The Forge i " + std::to_string(z[0]) + "x" + std::to_string(z[1]) + (large ? ", stor tekst" : "") + bad.substr(0, 700));
	}
	{
		// Sjefer kaller på nye fiender så lenge kampen varer. De slipper ikke gear, ellers kan man stå der og samle
		size_t n = 0;
		for (u32 seed = 1; seed <= 12; seed++)
		{
			Play b(seed); b.g.save = Save(); Run r = b.g.runFor(2, seed); r.i = static_cast<int>(r.plan.size()) - 1; b.g.begin(r); b.g.arriveT = 2;
			for (int i = 0; i < 60; i++) { b.g.kill(b.foe(Foe::Druknet, 2)); n += b.g.drops.size(); b.g.drops.clear(); }
		}
		expect(n == 0, "fiendene en sjef kaller på, slipper ikke gear: " + std::to_string(n));
	}
	{
		// Fiender, kister og bosser slipper gear, og E plukker det opp
		int foes = 0, chests = 0, bosses = 0; bool reach = true, apart = true, picked = true, quiet = true;
		for (u32 seed = 1; seed <= 12; seed++)
		{
			Play q(seed); q.g.save = Save(); q.g.begin(q.g.runFor(2, seed * 77)); q.wait(.2);
			for (size_t i = 0; i < q.g.foes.size(); i++) if (q.g.foes[i].alive() && q.g.foes[i].type != Foe::Vokter) q.g.kill(q.g.foes[i]);
			foes += static_cast<int>(q.g.drops.size());
			for (Pot& o : q.g.pots) if (!o.gone && o.kind > 2) { const size_t was = q.g.drops.size(); for (int i = 0; i < 4; i++) q.g.smash(o, 0, 0); chests += q.g.drops.size() > was; }
			q.g.p.inv = 99; q.wait(.6);
			for (size_t a = 0; a < q.g.drops.size(); a++)
			{
				const Drop& d = q.g.drops[a]; const Cell* c = q.g.cellAt(d.x, d.z); reach &= c && c->isFree(); for (size_t b = 0; b < a; b++) apart &= hyp(d.x - q.g.drops[b].x, d.z - q.g.drops[b].z) > .5;
			}
			while (!q.g.drops.empty())
			{
				const Drop d = q.g.drops.back(); const size_t was = q.g.save.gear.items.size(), left = q.g.drops.size(); q.g.p.x = d.x; q.g.p.z = d.z; q.g.close = -1; q.g.latches.assign(q.g.latches.size(), Latch{true, true}); q.g.souls.clear(); q.wait(.05);
				if (q.g.atDrop < 0) { picked = false; break; }
				q.key("E"); picked &= q.g.save.gear.items.size() == was + 1 && q.g.drops.size() == left - 1 && q.g.save.gear.items.back().loose;
			}
			quiet &= unique(q.g.save.gear);
			// Bossen
			Play b(seed); b.g.save = Save(); Run r = b.g.runFor(1, seed); r.i = static_cast<int>(r.plan.size()) - 1; b.g.begin(r); b.g.arriveT = 2; b.g.kill(*b.g.boss());
			bosses += b.g.save.gear.items.size() == 1 && b.g.save.gear.items[0].rarity >= Rarity::Rare;
		}
		expect(foes > 3 && chests > 3, "fiender og kister slipper gear: " + std::to_string(foes) + " og " + std::to_string(chests)); expect(bosses == 12, "en boss gir alltid minst rare: " + std::to_string(bosses));
		expect(reach && apart, "det lander på gulvet, og aldri oppå noe annet"); expect(picked && quiet, "E plukker opp én om gangen");
		Play q; q.g.save = Save(); q.room(); q.g.drop(q.g.p.x, q.g.p.z); q.g.take(make("ring", Rarity::Rare, {{"crit", 4}})); expect(q.g.drops.empty() && q.g.save.gear.items.empty(), "øvingsrommet og utviklerpanelet gir ingen gear");
	}
	const std::vector<Item> all = [] { std::vector<Item> l; Rng r(2); for (int i = 0; i < 400; i++) l.push_back(rollItem(r, static_cast<Cls>(i % 3), 8, i % 2 ? Rarity::Epic : Rarity::Common)); return l; }();
	for (const auto& z : Screens) for (const bool large : {false, true})
	{
		std::string bad; Play q; q.g.save = Save(); q.g.save.large = large; q.g.resize(z[0], z[1]); if (large && !q.g.roomForLarge) continue;
		auto look = [&](const std::string& what)
		{
			std::vector<std::array<int, 4>> notes; q.g.U.notes = &notes; q.g.tick(1 / 60., Input()); q.g.U.notes = nullptr;
			for (size_t a = 0; a < notes.size(); a++)
			{
				const auto& A = notes[a]; if (A[0] < 0 || A[1] < 0 || A[0] + A[2] > q.g.shownW() || A[1] + A[3] > q.g.shownH()) bad += " utenfor: " + what;
				if (q.g.windowed() && (A[0] + A[2] > q.g.pane.X + q.g.pane.W + 6 || A[1] + A[3] > q.g.pane.Y + q.g.pane.H + 6) && A[1] > q.g.pane.Y) bad += " utenfor vinduet: " + what + " " + std::to_string(A[0] + A[2] - q.g.pane.X - q.g.pane.W) + "," + std::to_string(A[1] + A[3] - q.g.pane.Y - q.g.pane.H);
				for (size_t b = a + 1; b < notes.size(); b++) { const auto& B = notes[b]; if (A[0] < B[0] + B[2] && B[0] < A[0] + A[2] && A[1] < B[1] + B[3] && B[1] < A[1] + A[3]) bad += " overlapp: " + what + " " + std::to_string(A[0]) + "," + std::to_string(A[1]) + " mot " + std::to_string(B[0]) + "," + std::to_string(B[1]); }
			}
		};
		q.g.save.souls = 12345; q.g.startRun(1); q.wait(.3); q.g.openWindow(Mode::Character); look("tomt");
		Gear& G = q.g.save.gear; for (const Item& i : all) G.add(i);
		look("full sekk"); std::set<std::string> seen_;
		for (const Item& i : G.items)
		{
			// Alle gjenstander mot noe annet på samme plass, og på plassen selv
			q.g.save.cls = i.def().hero < 0 ? Cls::Warrior : static_cast<Cls>(i.def().hero);
			q.g.gearId = i.id; q.g.into = G.best(q.g.save.cls, i); if (!seen_.insert(i.name() + std::to_string(i.id % 3)).second) continue;
			look(i.name()); G.wear(q.g.save.cls, q.g.into, i.id); q.g.gearId = i.id; look("på: " + i.name());
		}
		q.g.shutWindow(); q.g.save.cls = q.g.run.cls; q.g.foes.clear(); q.g.p.inv = 99; q.g.cardT = 0; q.wait(.3);
		for (int k = 0; k < 60; k++)
		{
			q.g.drops.clear(); q.g.cardT = 0; Drop d; d.x = d.fx = q.g.p.x + (k % 3 - 1) * .6; d.z = d.fz = q.g.p.z + (k / 3 % 3 - 1) * .6; d.t = 1; d.it = all[static_cast<size_t>(k * 6)]; q.g.drops.push_back(d);
			if (k % 2) { d.x += 1.5; d.it = all[static_cast<size_t>(k * 6 + 1)]; q.g.drops.push_back(d); d.z += 1.6; q.g.drops.push_back(d); }
			q.g.gains.clear(); if (k % 4 == 0) for (int i = 0; i < 3; i++) q.g.gains.push_back({all[static_cast<size_t>(k + i)], .5});
			look("gulvet " + d.it.name());
		}
		expect(bad.empty(), std::to_string(z[0]) + "x" + std::to_string(z[1]) + (large ? " stor" : "") + ": alt i panelet og på gulvet får plass" + bad.substr(0, 500));
	}
	{
		// Panelet med tastene, uten mus
		Play q; q.g.save = Save(); Gear& G = q.g.save.gear; q.g.enterHub(); q.wait(.3);
		const int a = G.add(make("ring", Rarity::Common, {{"crit", 3}})), b = G.add(make("signet", Rarity::Rare, {{"haste", 5}, {"greed", 6}})), c = G.add(make("ring", Rarity::Epic, {{"crit", 6}, {"haste", 6}, {"mend", 1}})); G.add(make("bow", Rarity::Rare, {{"crit", 4}, {"reach", 6}}));
		G.wear(Cls::Warrior, GearSpot::Ring1, a); G.wear(Cls::Warrior, GearSpot::Ring2, b); q.key("C"); q.g.pick = -60; q.key("Enter"); expect(q.g.gearId == c && q.g.into == GearSpot::Ring1, "den dårligste ringen er foreslått");
		q.key("Enter"); expect(G.on(Cls::Warrior, GearSpot::Ring1) == c && G.on(Cls::Warrior, GearSpot::Ring2) == b, "et trykk til bytter");
		q.g.pick = -60; q.g.pickPiece(-60); q.g.press(-30 + 13); q.g.equip(); expect(G.on(Cls::Warrior, GearSpot::Ring1) == a && G.on(Cls::Warrior, GearSpot::Ring2) == b, "man velger selv hvilken ring som byttes");
		const std::vector<int> l = q.g.bag(); q.g.gearId = l.back(); q.g.into = GearSpot::Weapon; q.g.equip(); expect(!G.on(Cls::Warrior, GearSpot::Weapon) && G.items.size() == 4, "Warrior kan ikke bruke en bue, og den ligger sist i sekken");
		q.g.gearId = a; q.g.equip(); expect(!G.on(Cls::Warrior, GearSpot::Ring1), "det man har på, kan tas av");
		std::set<int> found{-60}; std::vector<int> next{-60};
		while (!next.empty()) { const int from = next.back(); next.pop_back(); for (const char* k : {"Up", "Down", "Left", "Right"}) { q.g.pick = from; q.wait(.05); q.key(k); if (q.g.pick < 0 && found.insert(q.g.pick).second) next.push_back(q.g.pick); } }
		std::string at_; for (const int f : found) at_ += " " + std::to_string(f); expect(found.size() == 7 + q.g.bag().size() + (q.g.gearId ? 1 : 0), "pilene når plassene og sekken" + at_);
	}
}

int main(int c, char** v)
{
	const std::string only = c > 1 ? v[1] : "";
	if (only == "bilder") { bilder(c > 2 ? v[2] : "."); return 0; }
	const std::pair<const char*, void (*)()> groups[] = {{"fiender", fiender}, {"utgang", utgang}, {"veier", veier}, {"sjefer", sjefer}, {"dorer", dorer}, {"kontroll", kontroll}, {"skjerm", skjerm}, {"vindu", vindu}, {"journal", journal}, {"gear", gear}, {"lagring", lagring}, {"evner", evner}, {"echoes", echoes}, {"stair", stair}, {"helter", helter}, {"likt", likt}, {"kister", kister}, {"opprydding", opprydding}};
	int ran = 0;
	for (const auto& q : groups) if (only.empty() || only == q.first) { std::printf("-- %s\n", q.first); q.second(); ran++; }
	if (!ran) { std::printf("Ukjent gruppe: %s\n", only.c_str()); return 2; }
	std::printf("%d feil, %d kjente feil\n", failed, known);
	return failed;
}
