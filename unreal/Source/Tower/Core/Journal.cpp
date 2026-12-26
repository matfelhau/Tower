// JOURNALEN: fiendene man har møtt, Echoes man har funnet og stedene man har vært.
// Alt leses fra tellerne i lagringen. Det spilleren ikke har møtt, vises bare som en silhuett eller et spørsmålstegn.
#include "Ui.h"

namespace tower
{
using namespace ink;
namespace
{
/** Fiendene i Bestiary, i rekkefølgen de vanligvis dukker opp. Sjefene står sist. */
struct Page { Foe foe; const char* text; const char* lore; };
const Page Pages[] = {
	{Foe::Skjelett, "In the Bone Crypt it rises again, unless you smash the bones.", "Pilgrims once. They still walk toward the bell."},
	{Foe::Bueskytter, "Shoots from afar. Close in between the arrows.", "It kept the walls in life, and nobody told it to stop."},
	{Foe::Gast, "Fast. Do not let a pack surround you.", "Hunger is all it remembers."},
	{Foe::Skalle, "Flies straight at you. One hit puts it out.", "A thought that would not go out with the body."},
	{Foe::Vakt, "The shield stops blows from the front. Strike from behind.", "Sworn to guard a grave. It no longer knows whose."},
	{Foe::Druknet, "Slow and tough. Keep to dry floor.", "The water rose in one night. They never left."},
	{Foe::Gjenferd, "Weaker near lit candles.", "It fears the light, and misses it."},
	{Foe::Kaller, "Calls up the dead. Slay it first.", "It learned the names of the dead, and they answer."},
	{Foe::Falsk, "Looks like a prisoner until you open the cell.", "The tower learned what mercy looks like."},
	{Foe::Sanger, "Every singer has an attack. Silence her, and it stops.", "She has held one note for a hundred years."},
	{Foe::Tyv, "Never strikes. Catch him before he reaches his portal.", "He robs the dead, and the dead have not noticed."},
	{Foe::Vokter, "Slow, heavy blows. Step aside, then strike back.", "He locked every door, and swallowed the key."},
	{Foe::Klokkeren, "Rings the great bell. Dash through the waves.", "He rings so the dead will not sleep."},
	{Foe::Kormester, "He strikes on the beat. Watch his hands, and the light on the floor.", "He is still waiting for one perfect note."},
	{Foe::Dronning, "Water is her road. Stand on stone, and watch for the shadow.", "Her court drowned with her. They still answer when she calls."}};
/** Arket med figuren. Sangerne har tre. */
const char* sheetOf(Foe f) { return f == Foe::Sanger ? "singergold" : foeDef(f).id; }
constexpr int PageCount = static_cast<int>(std::size(Pages)), Bosses = 4, PlaceCount = static_cast<int>(Theme::Hoffet) + 1, FoundCount = EchoCount + FamilyCount + CurseCount;
const u32 Violet = hexColor("#b86cc4"), Night = hexColor("#120c15"), Lit = hexColor("#241923");

/** Dager siden 1970 som dato. */
std::string date(int days)
{
	static const char* const Month[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
	const int z = days + 719468, era = z / 146097, doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153, m = mp < 10 ? mp + 2 : mp - 10;
	return std::to_string(doy - (153 * mp + 2) / 5 + 1) + " " + Month[m] + " " + std::to_string(yoe + era * 400 + (m < 2));
}
std::string orDash(int n) { return n ? big(n) : "-"; }
std::string foeId(int i) { return foeDef(Pages[i].foe).id; }
}

int Game::counted(const std::string& what) const { const auto it = save.stats.count.find(what); return it == save.stats.count.end() ? 0 : it->second; }

/** Eldre lagringer har bare drepte og dødsfall, så de teller også som møter. */
bool Game::met(int i) const
{
	const FoeDef& d = foeDef(Pages[i].foe);
	return counted("first.foe." + foeId(i)) || save.stats.kills.count(d.id) || save.stats.deaths.count(d.name);
}

void Game::statRow(int x, int y, int w, const std::string& what, const std::string& n, int row, u32 c)
{
	const int h = pane.small ? 18 : 26;
	if (row % 2 == 0) U.rect(x - 5, y - (h - 10) / 2, w + 10, h, Row);
	U.text(x, y, what, Dim, 1, true); right(x + w, y, n, c);
}

/** Velger en rute. Den som alt er valgt, åpner siden sin. */
void Game::choose(int i)
{
	int& at_ = leaf[static_cast<size_t>(page[2])];
	if (page[2] == 0 && at_ == i && met(i)) { press(OpenFoe); return; }
	at_ = i;
}

/** Blar til neste fiende man har møtt. */
void Game::turn(int by)
{
	do leaf[0] = (leaf[0] + by + PageCount) % PageCount; while (!met(leaf[0]));
}

void Game::journal()
{
	leaf = {clampi(leaf[0], 0, PageCount - 1), clampi(leaf[1], 0, FoundCount - 1), clampi(leaf[2], 0, PlaceCount - 1), clampi(leaf[3], 0, NamedCount - 1)};
	switch (side({"Bestiary", "Echoes", "Places", "The Named"}))
	{
	case 0: if (reading && met(leaf[0])) foePage(); else { reading = false; bestiary(); } break;
	case 1: foundEchoes(); break;
	case 2: places(); break;
	default: namedPage(); break;
	}
}

// ---------------------------------------------------------------- fiendene
void Game::bestiary()
{
	const bool s = pane.small;
	const int info = s ? 150 : 196, X = pane.X + (s ? 108 : 138), gw = pane.X + pane.W - X - info - (s ? 16 : 26), gp = s ? 4 : 6, cols = s ? (PageCount + 1) / 2 : (PageCount - Bosses + 1) / 2, cw = (gw - gp * (cols - 1)) / cols, head = 20;
	const int ch = s ? (pane.H - gp) / 2 : (pane.H - head * 2 - gp - 10) / 3;
	int known = 0, masters = 0;
	for (int i = 0; i < PageCount; i++)
	{
		const bool boss_ = !s && i >= PageCount - Bosses;
		const int k = boss_ ? i - (PageCount - Bosses) : i, x = X + k % cols * (cw + gp), y = pane.Y + (s ? 0 : head) + (boss_ ? 2 * (ch + gp) + 4 + head : k / cols * (ch + gp));
		const FoeDef& d = foeDef(Pages[i].foe); const auto kills = save.stats.kills.find(d.id);
		const bool seen_ = met(i), on = leaf[0] == i, hot = hit(FirstLeaf + i, x, y, cw, ch, seen_ ? d.name : "Not met yet");
		(i < PageCount - Bosses ? known : masters) += seen_;
		box(x, y, cw, ch, on ? Gold : hot ? Edge : Rule_, on ? Lit : Night);
		const Sheet& S = assets.sheets.at(sheetOf(Pages[i].foe));
		const int fi = R.frame(S, seen_ && hot ? "walk" : "idle", .785, seen_ ? fl(uiT * (hot ? 9 : 3.2) + i) : 0); const Frame& f = S.f[static_cast<size_t>(fi)];
		const int feet = y + ch - 26, wide = f.w > cw - 4 ? (f.ox * 2 + f.w) / 2 : 0; // de brede midtstilles, så ingen mister bare den ene siden
		U.clip(x + 2, y + 2, cw - 4, ch - 4); figure(S, fi, x + cw / 2 - wide, feet, 1, !seen_); U.clip();
		middle(x + cw / 2, y + ch - 18, seen_ ? big(kills == save.stats.kills.end() ? 0 : kills->second) : "?", !seen_ ? Faint : on ? Gold : Dim);
	}
	if (!s)
	{
		const int y = pane.Y + head + 2 * (ch + gp) + 4;
		U.text(X, pane.Y, "Enemies", Bright, 1, true); right(X + gw, pane.Y, std::to_string(known) + " of " + std::to_string(PageCount - Bosses) + " met", Dim);
		U.text(X, y, "Bosses", Bright, 1, true); right(X + gw, y, std::to_string(masters) + " of " + std::to_string(Bosses) + " met", Dim);
	}
	const int i = leaf[0], rx = pane.X + pane.W - info, feet = pane.Y + (s ? 118 : 136);
	const bool seen_ = met(i); const FoeDef& d = foeDef(Pages[i].foe); const Sheet& S = assets.sheets.at(sheetOf(Pages[i].foe)); const std::string id = d.id;
	U.rect(rx - (s ? 9 : 13), pane.Y, 1, pane.H, Rule_);
	const Frame& f = S.f[static_cast<size_t>(R.frame(S, "idle", .785, 0))];
	int k = 2; if (f.h * 2 > feet - pane.Y + 10 || f.w * 2 > info + 8) k = 1;
	U.clip(rx - 6, pane.Y - 6, info + 12, pane.H); figure(S, R.frame(S, seen_ ? "walk" : "idle", .785, seen_ ? fl(uiT * 9) % 8 : 0), rx + info / 2, feet, k, !seen_); U.clip();
	int y = feet + (s ? 14 : 20);
	const std::string name = seen_ ? d.name : "Not met yet"; const int size = !s && U.textWidth(name, 2) <= info ? 2 : 1;
	U.text(rx, y, name, size == 2 ? Bright : Gold, size, true); y += s ? 22 : 36;
	if (seen_)
	{
		const auto kills = save.stats.kills.find(id), deaths = save.stats.deaths.find(d.name); const int step = s ? 18 : 26;
		statRow(rx, y, info, "Slain", big(kills == save.stats.kills.end() ? 0 : kills->second), 0, Bright);
		statRow(rx, y + step, info, "Slain you", big(deaths == save.stats.deaths.end() ? 0 : deaths->second), 1, deaths == save.stats.deaths.end() ? Bright : Red);
		statRow(rx, y + step * 2, info, "Damage dealt", orDash(counted("dealt.foe." + id)), 2, Bright);
		statRow(rx, y + step * 3, info, "Damage taken", orDash(counted("taken.foe." + id)), 3, Bright);
		if (!s) para(rx, y + step * 4 + 6, info, Pages[i].text, Text, 17);
		bigButton(OpenFoe, rx, pane.Y + pane.H - 26, info, "Open page", true);
	}
	else para(rx, y, info, "Meet it in the tower to fill this page.", Dim, 17);
	if (s) U.text(rx, pane.Y + pane.H - (seen_ ? 44 : 12), std::to_string(known + masters) + " of " + std::to_string(PageCount) + " met", Dim, 1, true);
}

void Game::foePage()
{
	const bool s = pane.small;
	const int X = pane.X + (s ? 108 : 138), lw = s ? 150 : 250, rx = X + lw + (s ? 22 : 30), rw = pane.X + pane.W - rx, i = leaf[0], end = pane.X + pane.W;
	const FoeDef& d = foeDef(Pages[i].foe); const Sheet& S = assets.sheets.at(sheetOf(Pages[i].foe)); const std::string id = d.id;
	bigButton(AllFoes, X, pane.Y - 4, 112, "All enemies", true);
	bigButton(FoeBefore, end - 172, pane.Y - 4, 82, "Previous", true); bigButton(FoeAfter, end - 82, pane.Y - 4, 82, "Next", true);
	const int feet = pane.Y + pane.H - (s ? 40 : 82), mid = X + lw / 2;
	const Frame& f = S.f[static_cast<size_t>(R.frame(S, "idle", .785, 0))];
	int k = s ? 3 : 4; while (k > 1 && (f.h * k > feet - pane.Y - 34 || f.w * k > lw + 30)) k--;
	for (int q = 0; q < 7; q++) { const int r = (s ? 62 : 108) - q * (s ? 7 : 11); U.rect(mid - r, feet + 6 - q * 5, r * 2, 5, blend(Ground, Rust, .12 + q * .05)); }
	U.clip(X - 4, pane.Y + 26, lw + 8, pane.H); figure(S, R.frame(S, "walk", .785, fl(uiT * 8) % 8), mid, feet, k, false); U.clip();
	U.rect(X + lw + (s ? 10 : 14), pane.Y + 34, 1, pane.H - 34, Rule_);
	int y = pane.Y + 34;
	U.text(rx, y, d.name, s ? Gold : Bright, s ? 1 : 2, true); y += s ? 17 : 32;
	y = para(rx, y, rw, Pages[i].lore, Dim, s ? 14 : 17) + (s ? 7 : 12);
	const auto kills = save.stats.kills.find(id), deaths = save.stats.deaths.find(d.name);
	std::string most; int n = 0;
	for (int q = 0; q < PlaceCount; q++) { const ThemeDef& T = themeDef(static_cast<Theme>(q)); if (const int c = counted("seen." + id + "." + T.id); c > n) { n = c; most = T.name; } }
	const int first = counted("first.foe." + id), fast = counted("fastest.boss." + id);
	std::vector<std::pair<const char*, std::string>> rows = {{"Slain", big(kills == save.stats.kills.end() ? 0 : kills->second)}, {"Slain you", big(deaths == save.stats.deaths.end() ? 0 : deaths->second)}, {"Damage you dealt", orDash(counted("dealt.foe." + id))}, {"Damage it dealt to you", orDash(counted("taken.foe." + id))}, {"First met", first ? date(first) : "-"}};
	if (i >= PageCount - Bosses) rows.push_back({"Fastest victory", fast ? mmss(fast / 10.) : "-"}); else rows.push_back({"Seen most in", most.empty() ? "-" : most});
	for (size_t q = 0; q < rows.size(); q++) { statRow(rx, y, rw, rows[q].first, rows[q].second, static_cast<int>(q), q == 1 && deaths != save.stats.deaths.end() ? Red : Bright); y += s ? 18 : 26; }
	y += s ? 5 : 14;
	U.text(rx, y, "How to fight it", Gold, 1, true); para(rx, y + (s ? 15 : 20), rw, Pages[i].text, Text, s ? 14 : 17);
}

// ---------------------------------------------------------------- Echoes
void Game::foundEchoes()
{
	const bool s = pane.small;
	const int info = s ? 150 : 196, X = pane.X + (s ? 108 : 138), gw = pane.X + pane.W - X - info - (s ? 16 : 26), size = s ? 50 : 72, cw = s ? 60 : 94, pitch = s ? 62 : 90, left = s ? 44 : 58, top_ = pane.Y + (s ? 20 : 24);
	const int at_ = leaf[1];
	auto name = [](int i) { return i < EchoCount ? std::string("echo.") + echoDef(static_cast<Echo>(i)).id : i < EchoCount + FamilyCount ? std::string("hel.") + familyDef(static_cast<Family>(i - EchoCount)).id : std::string("curse.") + curseDef(static_cast<Curse>(i - EchoCount - FamilyCount)).id; };
	auto times = [&](int i) { return counted((i < EchoCount || i >= EchoCount + FamilyCount ? "taken." : "woken.") + name(i)); };
	auto icon = [](int i) { return std::string(i < EchoCount ? echoDef(static_cast<Echo>(i)).icon : i < EchoCount + FamilyCount ? familyDef(static_cast<Family>(i - EchoCount)).icon : curseDef(static_cast<Curse>(i - EchoCount - FamilyCount)).icon); };
	int found = 0;
	for (int i = 0; i < EchoCount; i++) found += times(i) > 0;
	U.text(X, pane.Y, "Echoes", Bright, 1, true); right(X + gw, pane.Y, std::to_string(found) + " of " + std::to_string(EchoCount) + " found", Dim);
	for (int r = 0; r < FamilyCount; r++)
	{
		const FamilyDef& K = familyDef(static_cast<Family>(r)); const int y = top_ + r * pitch;
		U.text(X, y + size / 2 - 5, K.name, K.color, 1, true);
		for (int c = 0; c < 4; c++)
		{
			const bool great = c == 3; const int i = great ? EchoCount + r : r * 3 + c, x = X + left + c * cw + (great ? (s ? 6 : 10) : 0);
			const bool have = times(i) > 0, on = at_ == i, hot = hit(FirstLeaf + i, x, y, size, size, "");
			box(x, y, size, size, on ? Gold : hot ? Edge : have ? blend(K.color, Line, great ? .1 : .45) : Rule_, have ? blend(K.color, Night, .88) : Night);
			if (have) pic(icon(i) + (s ? "" : "48"), x + (size - (s ? 24 : 48)) / 2, y + (s ? 6 : 5)); else middle(x + size / 2, y + (s ? 13 : 16), "?", Faint, s ? 1 : 2);
			const std::string word = great ? (have ? "Awake" : "Asleep") : have ? roman(counted("top." + name(i))) : s ? "" : "Not found";
			middle(x + size / 2, y + size - 16, word, have ? Gold : Faint);
			if (great) U.rect(x - (s ? 6 : 9), y + size / 2, s ? 3 : 7, 1, Edge);
		}
	}
	const int cy = top_ + FamilyCount * pitch + (s ? 2 : 6);
	U.rect(X, cy - (s ? 7 : 10), gw, 1, Rule_); U.text(X, cy + 10, "Curses", Violet, 1, true);
	for (int c = 0; c < CurseCount; c++)
	{
		const int i = EchoCount + FamilyCount + c, at0 = left + (s ? 6 : 0), step = (gw - at0) / CurseCount, x = X + at0 + c * step, w = s ? 32 : step - 4; const bool have = times(i) > 0, on = at_ == i, hot = hit(FirstLeaf + i, x, cy, w, 32, "");
		if (s || on || hot) box(x, cy, w, 32, on ? Gold : hot ? Edge : Rule_, Night);
		if (have) pic(icon(i), x + 4, cy + 4); else if (s) middle(x + 16, cy + 11, "?", Faint);
		if (!s) U.text(x + 32, cy + 11, have ? curseDef(static_cast<Curse>(c)).name : "Not found", have ? Text : Faint, 1, true);
	}
	const int i = at_, rx = pane.X + pane.W - info; const bool have = times(i) > 0, curse = i >= EchoCount + FamilyCount, great = !curse && i >= EchoCount; const std::string id = name(i);
	U.rect(rx - (s ? 9 : 13), pane.Y, 1, pane.H, Rule_);
	int y = pane.Y;
	if (!have)
	{
		middle(rx + info / 2, y + 34, "?", Faint, 2); y += s ? 80 : 108;
		U.text(rx, y, great ? "Still asleep" : "Not found yet", s ? Gold : Bright, s || great ? 1 : 2, true);
		para(rx, y + (s ? 20 : 32), info, great ? "Carry all three Echoes of a family to wake it." : curse ? "The Bargain in the Endless Stair will offer it." : "Climb the Endless Stair to find it.", Dim, 17);
		return;
	}
	pic(icon(i) + "48", rx + info / 2 - (s ? 24 : 48), y, s ? 1 : 2); y += s ? 58 : 108;
	const FamilyDef& K = familyDef(great ? static_cast<Family>(i - EchoCount) : curse ? Family::Flame : familyOf(static_cast<Echo>(i))); const CurseDef& C = curseDef(curse ? static_cast<Curse>(i - EchoCount - FamilyCount) : Curse::Swift); const EchoDef& D = echoDef(i < EchoCount ? static_cast<Echo>(i) : Echo::Ember);
	const std::string title = curse ? C.name : great ? K.hel : D.name; const int size_ = !s && U.textWidth(title, 2) <= info ? 2 : 1;
	U.text(rx, y, title, size_ == 2 ? Bright : Gold, size_, true); y += s ? 16 : 28;
	U.text(rx, y, curse ? "Curse" : K.name, curse ? Violet : K.color, 1, true);
	y = para(rx, y + (s ? 17 : 24), info, curse ? C.text : great ? K.text : D.first, Text, s ? 15 : 17) + (s ? 6 : 12);
	const int step = s ? 18 : 26, first = counted("first." + id); int row = 0;
	statRow(rx, y, info, curse ? "Times suffered" : great ? "Times woken" : "Times chosen", big(times(i)), row++, Bright); y += step;
	if (!great) { statRow(rx, y, info, curse ? "Most at once" : "Highest level", curse ? big(counted("top." + id)) : roman(counted("top." + id)), row++, Bright); y += step; }
	statRow(rx, y, info, s ? "First" : great ? "First woken" : "First found", first ? date(first) : "-", row, Bright); y += step + (s ? 4 : 8);
	if (!curse && !great) para(rx, y, info, std::string("Next level: ") + D.again, Gold, s ? 15 : 17);
}

// ---------------------------------------------------------------- stedene
void Game::places()
{
	const bool s = pane.small;
	const int info = s ? 150 : 196, X = pane.X + (s ? 108 : 138), gw = pane.X + pane.W - X - info - (s ? 16 : 26), gx = s ? 8 : 14, gy = s ? 6 : 10, cols = 2, rows_ = (PlaceCount + cols - 1) / cols, cw = (gw - gx * (cols - 1)) / cols, ch = (pane.H - 20 - gy * (rows_ - 1)) / rows_, foot = s ? 18 : 22;
	const int at_ = leaf[2];
	auto visits = [&](int i) { return counted(std::string("visits.floor.") + themeDef(static_cast<Theme>(i)).id); };
	int seen_ = 0;
	for (int i = 0; i < PlaceCount; i++)
	{
		const ThemeDef& T = themeDef(static_cast<Theme>(i)); const int x = X + i % cols * (cw + gx), y = pane.Y + 20 + i / cols * (ch + gy), n = visits(i);
		const bool on = at_ == i, hot = hit(FirstLeaf + i, x, y, cw, ch, n ? T.name : "Not visited yet"); seen_ += n > 0;
		box(x, y, cw, ch, on ? Gold : hot ? Edge : Rule_, Deep);
		if (const auto v = assets.views.find(T.id); n && v != assets.views.end())
		{
			U.clip(x + 1, y + 1, cw - 2, ch - foot - 1); U.image(x + (cw - v->second.w) / 2, y + 1 + (ch - foot - v->second.h) / 2, v->second.px, v->second.w, v->second.h); U.clip();
		}
		else middle(x + cw / 2, y + (ch - foot) / 2 - 8, "?", Faint, 2);
		const std::string count = big(n); const int ty = y + ch - foot + (s ? 5 : 7);
		U.text(x + 6, ty, n ? T.name : "Not visited yet", !n ? Faint : on ? Gold : Text, 1, true);
		if (n && U.textWidth(T.name) + U.textWidth(count) + 22 < cw) right(x + cw - 7, ty, count, Dim);
	}
	U.text(X, pane.Y, "Floors", Bright, 1, true); right(X + gw, pane.Y, std::to_string(seen_) + " of " + std::to_string(PlaceCount) + " visited", Dim);
	const int rx = pane.X + pane.W - info, n = visits(at_), step = s ? 18 : 26; const ThemeDef& T = themeDef(static_cast<Theme>(at_)); const std::string id = T.id;
	U.rect(rx - (s ? 9 : 13), pane.Y, 1, pane.H, Rule_);
	int y = pane.Y;
	for (const std::string& l : U.wrap(n ? T.name : "Not visited yet", s ? info : info / 2)) { U.text(rx, y, l, s ? Gold : Bright, s ? 1 : 2, true); y += s ? 16 : 24; }
	y = para(rx, y + (s ? 2 : 8), info, !n ? "Reach it in the tower to fill this page." : T.rule < 0 ? "The top of the tower. A boss waits here." : ruleDef(static_cast<Rule>(T.rule)).text, Dim, s ? 15 : 17) + (s ? 6 : 12);
	if (n)
	{
		const std::tuple<const char*, std::string, u32> rows[] = {{"Visits", big(n), Bright}, {"Cleared", orDash(counted("cleared.floor." + id)), Bright}, {"Deaths here", orDash(counted("deaths.floor." + id)), counted("deaths.floor." + id) ? Red : Bright}, {"First visit", counted("first.floor." + id) ? date(counted("first.floor." + id)) : "-", Bright}};
		for (int i = 0; i < 4; i++) { statRow(rx, y, info, std::get<0>(rows[i]), std::get<1>(rows[i]), i, std::get<2>(rows[i])); y += step; }
	}
	y += s ? 6 : 14; U.text(rx, y, "Doors", Bright, 1, true); y += s ? 19 : 26; int row = 0;
	for (const DoorDef& d : doorDefs())
	{
		const int all = d.floors.empty() ? 5 : static_cast<int>(d.floors.size()), high = save.done(d.id) && !d.endless ? all : counted(std::string("top.door.") + d.id); // eldre lagringer har bare listen over klarte dører
		statRow(rx, y, info, d.name, !high ? "-" : d.endless ? big(high) : std::to_string(std::min(high, all)) + "/" + std::to_string(all), row++, high ? Gold : Faint); y += step;
	}
}

// ---------------------------------------------------------------- The Named Dead
void Game::namedPage()
{
	const bool s = pane.small;
	const int info = s ? 150 : 196, X = pane.X + (s ? 108 : 138), gw = pane.X + pane.W - X - info - (s ? 16 : 26), gp = s ? 4 : 6, cols = 5, head = s ? 16 : 20, cw = (gw - gp * (cols - 1)) / cols, ch = (pane.H - head - gp * 2) / 3;
	const auto slain = [&](int i) { return counted(std::string("slain.named.") + namedDef(i).id); };
	const auto known = [&](int i) { return slain(i) || counted(std::string("first.named.") + namedDef(i).id); };
	const auto sheet = [&](int i) -> const Sheet& { return assets.sheets.at(std::string("n_") + namedDef(i).id); };
	int many = 0;
	for (int i = 0; i < NamedCount; i++)
	{
		const int x = X + i % cols * (cw + gp), y = pane.Y + head + i / cols * (ch + gp);
		const bool seen_ = known(i), on = leaf[3] == i, hot = hit(FirstLeaf + i, x, y, cw, ch, seen_ ? namedName(i).c_str() : "Not met yet"); many += seen_;
		box(x, y, cw, ch, on ? Gold : hot ? Edge : Rule_, on ? Lit : Night);
		const Sheet& S = sheet(i); const int fi = R.frame(S, "idle", .785, seen_ ? fl(uiT * 2 + i) % 2 : 0); const Frame& f = S.f[static_cast<size_t>(fi)];
		// Bare den øvre delen får plass i ruten, så hodet er alltid med
		U.clip(x + 2, y + 2, cw - 4, ch - (s ? 4 : 18)); figure(S, fi, x + cw / 2, s ? std::max(y + ch - 8, y + 6 - f.oy) : y + ch - 20, 1, !seen_); U.clip();
		if (!s) middle(x + cw / 2, y + ch - 15, seen_ ? namedDef(i).name : "?", !seen_ ? Faint : on ? Gold : Dim);
	}
	U.text(X, pane.Y, "The Named Dead", Bright, 1, true); right(X + gw, pane.Y, std::to_string(many) + " of " + std::to_string(NamedCount) + " met", Dim);
	const int i = leaf[3], rx = pane.X + pane.W - info, feet = pane.Y + (s ? 104 : 132); const bool seen_ = known(i); const NamedDef& d = namedDef(i); const Sheet& S = sheet(i);
	U.rect(rx - (s ? 9 : 13), pane.Y, 1, pane.H, Rule_);
	U.clip(rx - 6, pane.Y - 6, info + 12, pane.H); figure(S, R.frame(S, seen_ ? "walk" : "idle", .785, seen_ ? fl(uiT * 8) % 8 : 0), rx + info / 2, feet, 1, !seen_); U.clip();
	int y = feet + (s ? 12 : 20);
	y = para(rx, y, info, seen_ ? namedName(i) : "Not met yet", seen_ ? mightDef(d.first).color : Gold, s ? 13 : 17) + (s ? 3 : 5);
	if (!seen_) { para(rx, y, info, "Some of the dead kept their names. Each of them carries two powers.", Dim, 17); return; }
	for (const Might q : {d.first, d.second})
	{
		const MightDef& w = mightDef(q);
		y = para(rx, y, info, w.text, w.color, s ? 13 : 17); y = para(rx, y, info, w.friends, Dim, s ? 13 : 17) + (s ? 3 : 8);
	}
	const int step = s ? 17 : 26, first = counted(std::string("first.named.") + d.id); const auto deaths = save.stats.deaths.find(namedName(i));
	y += s ? 2 : 6;
	statRow(rx, y, info, "Slain", big(slain(i)), 0, Bright);
	statRow(rx, y + step, info, "Slain you", big(deaths == save.stats.deaths.end() ? 0 : deaths->second), 1, deaths == save.stats.deaths.end() ? Bright : Red);
	if (!s) statRow(rx, y + step * 2, info, "First met", first ? date(first) : "-", 2, Bright);
}
}
