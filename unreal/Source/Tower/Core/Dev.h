// UTVIKLERPANELET: hopper rett til en situasjon, måler bildetiden og fører logg. Lages bare i testkjøringer (-TowerTest),
// så det finnes aldri i utgaven spilleren bruker. Kommandoene er beskrevet i Dev::command.
#pragma once
#include "TowerCore.h"

namespace tower
{
class Dev
{
public:
	bool open = false, immortal = false, meter = true;

	/** Brukes i stedet for Game::tick. toggle er sant i bildet der panelets egen tast trykkes. */
	void tick(Game& g, double dt, const Input& in, bool toggle);
	/**
	 * Én eller flere kommandoer, skilt med semikolon. Stopper ved, og gir falsk for, den første som ikke er gyldig.
	 *   door <dør> <etasje> [frø]   begge telles fra 1
	 *   boss <dør>                  siste etasje bak døren
	 *   hearth                      den trygge etasjen
	 *   choir                       kampen mot The Choirmaster
	 *   queen                       kampen mot The Drowned Queen
	 *   hero <warrior|wizard|hunter>
	 *   foe <id fra Data.cpp> <antall>
	 *   echo <id> [antall]          og echo on: velg en etter hver etasje
	 *   souls <antall>    skills <all|none>    god    heal    exit
	 */
	bool command(Game& g, const std::string& line);
	/** Millisekunder spillet bruker på ett bilde, målt over de siste bildene. Unreals egen tid kommer i tillegg. */
	double average() const;
	double worst() const;
	/** Nye linjer siden sist. Den som eier panelet, skriver dem til fil. */
	std::string takeLog() { std::string s; s.swap(text); return s; }

private:
	int row = 0, door = 0, floor = 0, foeKind = 0, count = 3, hero = 0, lastHp = 0, lastFloor = -1, slow = 0, frames = 0;
	double clock = 0, reported = 0, gap = 0; Mode lastMode = Mode::Menu; size_t at_ = 0;
	std::vector<double> times; std::string text, answer; bool wasOpen = false;

	bool one(Game& g, const std::string& line);
	bool jump(Game& g, int d, int f, u32 seed);
	bool place(Game& g, Foe type, int n);
	void change(int by);
	std::string rowText(int i) const;
	std::string rowCommand(int i) const;
	void draw(Game& g);
	void watch(Game& g, double dt, double ms);
	void note(const std::string& s);
};
}
