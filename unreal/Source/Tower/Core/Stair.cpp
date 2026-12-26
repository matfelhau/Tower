// THE ENDLESS STAIR: tårnet uten topp. Gavene mellom etasjene, forbannelsene i The Bargain, triksene fiendene lærer, og sluttskjermen.
// Etasjene selv lages av stairFloor() i Gen.cpp, og kreftene ligger i Echoes.cpp.
#include "Ui.h"

namespace tower
{
using namespace ink;
namespace
{
const u32 Violet = hexColor("#b86cc4"), VioletMid = hexColor("#3c1c48"), VioletDeep = hexColor("#170a1e"), BoneCol = hexColor("#e8d7ac");
constexpr double FuseTime = .85, FuseReach = 1.7;
/** Etasjen (fra 0) der fiendene lærer hvert triks. Det kommer alltid et nytt rett etter en sjef. */
constexpr int LearnShield = 5, LearnBurst = 10, LearnPack = 15;
}

const CurseDef& curseDef(Curse c)
{
	static const CurseDef D[CurseCount] = {
		{"swift", "c_swift", "Swift Dead", "Enemies move and strike faster."},
		{"heart", "c_heart", "Cracked Heart", "You have one heart less."},
		{"dark", "c_dark", "Dead Candles", "Every torch in the tower goes out."}};
	return D[static_cast<size_t>(c)];
}

// ---------------------------------------------------------------- mellom etasjene
void Game::reward()
{
	const int floor = run.i + 1;
	offer(floor % 5 == 0 ? Gift::Three : floor % 3 == 0 ? Gift::Bargain : Gift::One);
}

/** Etter en sjef kan handelen komme i tillegg. Den som går fra en handel, får det vanlige valget i stedet. */
void Game::taken(bool struck)
{
	const int floor = run.i + 1; const Gift was = gift;
	mode = Mode::Play; buttons.clear();
	if (was == Gift::Three && floor % 3 == 0) offer(Gift::Bargain);
	else if (was == Gift::Bargain && !struck && floor % 5) offer(Gift::One);
	else climb();
}

/** Forbannelsen som tilbys. Lysene kan bare slukkes én gang, og man skal alltid ha minst to hjerter igjen. */
Curse Game::nextCurse(u32 seed) const
{
	std::vector<Curse> l = {Curse::Swift};
	if (p.max > 2) l.push_back(Curse::Heart);
	if (!run.cursed(Curse::Dark)) l.push_back(Curse::Dark);
	Rng r(seed + 5u);
	return r.pick(l);
}

void Game::suffer(Curse c)
{
	run.curse[static_cast<size_t>(c)]++;
	if (c == Curse::Heart) for (int i = 0; i < heroes; i++) { Player& h = party[static_cast<size_t>(i)]; h.max = std::max(1, h.max - 1); h.hp = std::min(h.hp, h.max); }
	const std::string id = std::string("curse.") + curseDef(c).id;
	tally("taken." + id); tallyFirst("first." + id); tallyTop("top." + id, run.cursed(c));
	audio.play(Sfx::Bell);
}

/** Hva som venter: teksten om handelen, og hvor mange etasjer det er til neste sjef (0 når den er her). */
std::string Game::ahead(int& bossIn) const
{
	const int floor = run.i + 1;
	bossIn = (5 - floor % 5) % 5;
	return floor % 3 == 0 ? "The Bargain after this floor" : floor % 3 == 2 ? "The Bargain on the next floor" : "";
}

// ---------------------------------------------------------------- fiendene
/** Ekstra liv høyere oppe. Det vokser sakte først, og fortere enn kreftene til slutt, så alle runder tar slutt. */
int Game::stairLife(Foe type) const
{
	if (!run.endless || type == Foe::Dukke) return 0;
	const int i = run.i;
	return type == Foe::Klokkeren || type == Foe::Vokter || type == Foe::Minne ? i / 5 * 14 + i * i / 25 : i / 4 + i * i / 80;
}

void Game::teach(Actor& f, Rng& r)
{
	const bool grand = f.type == Foe::Vokter || f.type == Foe::Klokkeren || f.type == Foe::Minne || f.type == Foe::Skalle;
	if (run.i < LearnShield || grand || r.next() > std::min(.65, .2 + .015 * run.i)) return;
	std::vector<Trick> l = {Trick::Shield};
	if (run.i >= LearnBurst) l.push_back(Trick::Burst);
	if (run.i >= LearnPack) l.push_back(Trick::Pack);
	f.trick = r.pick(l);
	if (f.trick == Trick::Shield) f.ward = std::min(6, 1 + run.i / 10);
}

/** De som jakter i flokk, våkner sammen. */
void Game::pack(const Actor& f)
{
	const bool lead = f.named >= 0; // en navngitt vekker vennene sine
	if (f.trick != Trick::Pack && !lead) return;
	if (lead) audio.play(Sfx::Named, near(f.x, f.z));
	const double x = f.x, z = f.z;
	for (Actor& e : foes) if ((lead || e.trick == Trick::Pack) && e.st == St::Idle && hyp(e.x - x, e.z - z) < 8) { e.st = St::Chase; e.t = .2 + rand() * .4; }
}

void Game::burnFuses(double dt)
{
	if (fuses.empty()) return;
	std::vector<Fuse> due;
	for (Fuse& q : fuses) if ((q.t += dt) >= FuseTime) due.push_back(q);
	fuses.erase(std::remove_if(fuses.begin(), fuses.end(), [](const Fuse& q) { return q.t >= FuseTime; }), fuses.end());
	for (const Fuse& q : due)
	{
		fx.push_back({true, q.x, 0, q.z, 0, 1, false, 0});
		burst(q.x, .5, q.z, hexColor("#ffb14d"), 16, 5);
		audio.play(Sfx::Flame, near(q.x, q.z));
		for (Player* h : standing()) if (hyp(h->x - q.x, h->z - q.z) < FuseReach) hurt(*h, 1, "Bursting Dead");
		// Den tar med seg de andre døde også, så den som lokker dem sammen, får igjen for det
		for (size_t i = 0; i < foes.size(); i++) if (foes[i].alive() && hyp(foes[i].x - q.x, foes[i].z - q.z) < FuseReach) echoDamage(foes[i], p, 2 + run.i / 10, q.x, q.z, 5);
	}
}

/** Varselet på gulvet: ringen er så stor som eksplosjonen, og fylles til den går av. */
void Game::drawFuses()
{
	for (const Fuse& q : fuses)
	{
		const double k = q.t / FuseTime;
		R.ground(q.x, q.z, groundH(q.x, q.z), FuseReach, [&](double a, double b, int X, int Y)
		{
			const double d = hyp(a, b) / FuseReach;
			return d > 1 ? Ink{} : d > .94 ? Ink{hexColor("#ffb14d"), 2} : Ink{hexColor("#db5033"), d < k && .55 > R.dither(X, Y) ? 1 : 0};
		});
	}
}

/** Beinsplinter i ring rundt fienden, en for hvert slag skjoldet tåler. */
void Game::drawWard(const Actor& f)
{
	for (int i = 0; i < f.ward; i++)
	{
		const double a = t * 2.2 + f.ph + i * Tau / f.ward, x = f.x + std::sin(a) * .55, z = f.z + std::cos(a) * .55, y = f.y + .75 * f.sz + std::sin(a * 2) * .06;
		int X, Y; R.project(x, y, z, X, Y);
		const double d = Renderer::depth(x, y, z) - .3;
		for (int q = -7; q <= 7; q++) for (int o = -3; o <= 3; o++)
		{
			// Et lite knokkelben: to knoker og et tynt skaft, med mørk kant
			const bool knob = std::abs(q) > 3; const int wide = knob ? 2 : 1;
			if (std::abs(o) <= wide + 1) R.pxz(X + o, Y + q, std::abs(o) <= wide && std::abs(q) < 7 && !(knob && !o && std::abs(q) == 6) ? BoneCol : R.Ink0, d);
		}
	}
}

// ---------------------------------------------------------------- gaveskjermene
namespace
{
/** Plassen til de tre kortene i handelen: forbannelsen for seg, og lenken til de to den gir. */
struct Trade { int w, h, y; std::array<int, 3> x; };
Trade trade(int W, int w, int h, int y, bool s)
{
	const int link = s ? 32 : 88, gap = s ? 20 : 22, x0 = (W - w * 3 - link - gap) / 2;
	const int down = s ? 4 : 0; // gir plass til overskriftene på små skjermer
	return {w, h - down, y + down, {x0, x0 + w + link, x0 + w * 2 + link + gap}};
}
}

void Game::giftButtons()
{
	const bool s = tight(); const Cards c = cards(); const int cx = shownW() / 2, y = c.y + c.h + (s ? 10 : 16);
	buttons.clear();
	if (gift == Gift::Three) buttons.push_back({TakeAll, cx - 90, y, 180, 24, "Take all three", 1});
	else { buttons.push_back({Strike, cx - 190, y, 180, 24, "Strike the bargain", 1}); buttons.push_back({Walk, cx + 10, y, 180, 24, "Walk away", 1}); }
	const int n = static_cast<int>(buttons.size());
	focus = clampi(focus, 0, n - 1);
	if (uiT - chooseT < .4) return; // så et siste slag ikke velger noe
	int over_ = -1;
	const int mx = mouseAtX(), my = mouseAtY();
	for (int i = 0; i < n; i++) { const Button& b = buttons[static_cast<size_t>(i)]; if (hasMouse && mx >= b.x && my >= b.y - 3 && mx < b.x + b.w && my < b.y + b.h + 3) over_ = i; }
	if (over_ >= 0 && over_ != focus && (in_.mouseMoved || in_.click)) { focus = over_; audio.play(Sfx::Click, .6); }
	if ((in_.click && over_ >= 0) || in_.accept) { press(buttons[static_cast<size_t>(focus)].id); return; }
	const int d = clampi(in_.right - in_.left + in_.down - in_.up, -1, 1);
	if (d && n > 1) { focus = (focus + d + n) % n; audio.play(Sfx::Click); }
}

void Game::frameButton(const Button& b, bool hot)
{
	box(b.x, b.y, b.w, b.h, hot ? Gold : Edge, hexColor(hot ? "#4a3022" : "#2e1f22"));
	middle(b.x + b.w / 2, b.y + b.h / 2 - 5, b.label, hot ? Bright : Gold);
}

void Game::curseIcon(Curse c, int x, int y)
{
	box(x, y, 28, 28, blend(Violet, Line, .45), blend(Violet, Ground, .86));
	pic(curseDef(c).icon, x + 2, y + 2);
	if (run.cursed(c) > 1) right(x + 27, y + 16, std::to_string(run.cursed(c)), Bright);
}

void Game::curseCard(int x, int y, int w, int h)
{
	const bool s = tight(); const CurseDef& D = curseDef(curse_);
	int ty = cardTop(D.icon, D.name, Violet, VioletMid, VioletDeep, x, y, w, h, false);
	middle(x + w / 2, ty, run.cursed(curse_) ? "You bear it already" : "Curse", Violet); ty += s ? 17 : 22;
	for (const std::string& l : U.wrap(run.cursed(curse_) ? std::string("It grows worse. ") + D.text : D.text, w - 24)) { middle(x + w / 2, ty, l, Text); ty += s ? 14 : 17; }
}

void Game::giftScreen()
{
	const bool s = tight(), three = gift == Gift::Three; const Cards c = cards(); const int cx = shownW() / 2;
	R.dim(2);
	const std::string name = three ? (F.spec.boss == Foe::Vokter ? "The " : "") + std::string(foeDef(F.spec.boss).name) + " falls" : "The Bargain";
	const int scale_ = s ? 2 : 3, ty = s ? (three ? 8 : 5) : c.y - 88;
	U.text(cx - U.textWidth(name, scale_) / 2, ty, name, Bright, scale_, true, true);
	middle(cx, ty + (s ? (three ? 25 : 23) : 46), three ? "Every fifth floor gives you three Echoes at once." : s ? "Take the curse, and both Echoes are yours." : "Take the curse, and both Echoes are yours. All three last until you fall.", Dim);
	if (three) for (int i = 0; i < 3; i++) echoCard(offers[static_cast<size_t>(i)], c.x + i * (c.w + c.gap), c.y + (s ? 6 : 10), c.w, c.h, true, 0);
	else
	{
		const Trade q = trade(shownW(), c.w, c.h, c.y + (s ? 6 : 10), s); const int up = s ? 6 : 10;
		// Kjeden mellom det man lider og det man får
		for (int i = 0, x = q.x[0] + q.w + 6; x < q.x[1] - 12; i++, x += 9) { const int a = i % 2, y = q.y + q.h / 2 - (a ? 3 : 5); U.rect(x, y, 11, a ? 6 : 10, Line); U.rect(x + 1, y + 1, 9, a ? 4 : 8, hexColor("#8290a0")); if (!a) U.rect(x + 3, y + 3, 5, 4, Line); }
		curseCard(q.x[0], q.y - up, q.w, q.h);
		for (int i = 0; i < 2; i++) echoCard(offers[static_cast<size_t>(i)], q.x[static_cast<size_t>(i) + 1], q.y, q.w, q.h, true, 0);
		const int ly = q.y - up - 24;
		middle(q.x[0] + q.w / 2, ly, "You suffer", Violet); middle((q.x[1] + q.x[2] + q.w) / 2, ly, "You gain", Gold);
	}
	for (size_t i = 0; i < buttons.size(); i++) frameButton(buttons[i], static_cast<int>(i) == focus);
	echoRow(cx, c.y + c.h + (s ? 40 : 50));
}

// ---------------------------------------------------------------- slutten
/** Tårnet man klatret. Hver etasje er ett steg, og lysene står der man har vært. */
void Game::tower(int x, int y, int h)
{
	const int fell = run.i + 1, n = std::max(run.best, fell) + 4, bw = tight() ? 60 : 84;
	const double eh = static_cast<double>(h) / n;
	auto up = [&](int i) { return y + h - rnd(i * eh); };
	const int every = std::max(1, cei(5 / eh)); // høye tårn får færre vinduer, så de ikke renner sammen
	for (int i = 0; i < n; i++)
	{
		const bool been = i < fell; const int w = bw - i * 30 / n, y0 = up(i + 1), hh = std::max(1, up(i) - y0), X = x - w / 2;
		U.rect(X - 1, y0, w + 2, hh, Line); U.rect(X, y0, w, hh, hexColor(been ? "#6b5872" : "#2a2033"));
		U.rect(X, y0, 4, hh, hexColor(been ? "#8d7894" : "#352941")); U.rect(X + w - 10, y0, 10, hh, hexColor(been ? "#4d3f56" : "#1f1828"));
		if (i % every == 0 || i == fell - 1) { const int m = y0 + hh / 2; U.rect(x - 3, m - 3, 6, 6, Line); U.rect(x - 2, m - 2, 4, 4, !been ? Line : i == fell - 1 ? Red : hexColor("#ffc258")); }
	}
	for (int i = 5; i <= n; i += 5) { const int w = bw - i * 30 / n; U.rect(x - w / 2 - 5, up(i), w + 10, 3, Line); U.rect(x - w / 2 - 4, up(i), w + 8, 2, i <= fell ? Edge : hexColor("#4a3a45")); }
	auto mark = [&](int floor, const std::string& s, u32 c, int nudge)
	{
		const int m = up(floor) + rnd(eh / 2) + nudge, a = x + bw / 2 + 4;
		for (int i = 0; i < 16; i += 4) U.rect(a + i, m, 2, 1, c);
		U.text(a + 20, m - 6, s, c, 1, true);
	};
	// Står merkene tett, skyves de fra hverandre
	const bool record_ = fell > run.best; const int apart = std::abs(up(fell) - up(run.best)), push = run.best && apart < 16 ? (17 - apart) / 2 + 1 : 0;
	mark(fell, "You", Red, record_ ? -push : push);
	if (run.best) mark(run.best, record_ ? "Old best" : "Best " + std::to_string(run.best), Gold, record_ ? push : -push);
}

void Game::stairEnd()
{
	const bool s = tight(); const int W = shownW(), H = shownH(), floor = run.i + 1; const bool higher = floor > run.best;
	const int x = s ? 196 : W / 2 - 124, w = std::min(560, W - x - 14), y0 = s ? 12 : H / 2 - 226;
	R.dim(1);
	tower(s ? 60 : W / 2 - 300, y0 + (s ? 4 : 0), s ? H - 40 : 440);
	U.text(x, y0, higher ? "A new height" : "You fell", higher ? Gold : Dim, 1, true);
	const std::string at_ = "Floor " + std::to_string(floor); const int big_ = s ? 2 : 4;
	U.text(x, y0 + 16, at_, Bright, big_, true, true);
	const std::string gap_ = higher ? (run.best ? "The old best was " + std::to_string(run.best) : std::string()) : floor == run.best ? "As high as your best" : std::to_string(run.best - floor) + " below your best";
	U.text(x + U.textWidth(at_, big_) + 16, y0 + (s ? 26 : 56), gap_, higher ? Gold : Dim, 1, true);
	int y = y0 + (s ? 44 : 92);
	U.text(x, y, "Ended by " + cause, Red, 1, true); y += s ? 18 : 24;
	U.rect(x, y, w, 1, Rule_); y += s ? 8 : 12;
	const std::pair<const char*, std::string> facts[] = {{"Enemies slain", big(total(run.kills))}, {"Time", mmss(run.time)}, {"Souls to keep", big(run.souls)}, {"Highest hit", big(run.top)}};
	for (int i = 0; i < 4; i++) { const int a = x + i * w / 4; U.text(a, y, facts[i].second, i == 2 ? Teal : Gold, s ? 1 : 2, true); U.text(a, y + (s ? 14 : 26), facts[i].first, Dim, 1, true); }
	y += s ? 34 : 50; U.rect(x, y, w, 1, Rule_); y += s ? 8 : 12;
	U.text(x, y, "What you became", Bright, 1, true); y += s ? 18 : 24;
	bool any = false;
	for (int k = 0; k <= FamilyCount; k++)
	{
		const bool ill = k == FamilyCount, whole_ = !ill && run.hel(static_cast<Family>(k)); int X = x + 64, n = 0;
		if (ill) { for (int i = 0; i < CurseCount; i++) if (run.curse[static_cast<size_t>(i)]) { curseIcon(static_cast<Curse>(i), X, y); X += 34; n++; } }
		else
		{
			const FamilyDef& K = familyDef(static_cast<Family>(k));
			if (whole_) { box(X, y, 28, 28, K.color, K.mid); pic(K.icon, X + 2, y + 2); U.text(X + 38, y + 1, K.hel, K.color, 1, true); U.text(X + 38, y + 16, "Awake", Dim, 1, true); X += 134; }
			for (int i = k * 3; i < k * 3 + 3; i++) if (run.echo[static_cast<size_t>(i)]) { echoIcon(static_cast<Echo>(i), X, y); X += 34; n++; }
		}
		if (!n) continue;
		U.text(x, y + 9, ill ? "Curses" : familyDef(static_cast<Family>(k)).name, ill ? Violet : familyDef(static_cast<Family>(k)).color, 1, true);
		y += s ? 32 : 38; any = true;
	}
	if (!any) U.text(x, y, "You carried no Echoes yet.", Dim, 1, true);
	for (size_t i = 0; i < buttons.size(); i++) frameButton(buttons[i], static_cast<int>(i) == focus);
}
}
