// TWO BUILDS: to oppsett per helt, med egne talenter, evner og gear. De byttes gratis ved The Stone of Deeds.
// Følger skissene i skisser/two-builds. Kortene bytter aldri plass, bare rammen og «Active» flytter seg.
#include "Ui.h"
#include "Look.h"

namespace tower
{
using namespace ink;
namespace
{
/** Navn man kan bla gjennom med kontrolleren, som ikke har bokstaver. */
constexpr const char* Names[] = {"The Reaper", "The Long Wall", "Starfire", "Winter Tide", "The Wolf", "Grave Walker", "Old Oath", "Last Light"};
void pen(Canvas& U, int x, int y, u32 c) { for (int i = 0; i < 8; i++) U.rect(x + i, y + 9 - i, 3, 3, c); U.rect(x - 1, y + 11, 2, 2, Dim); }
}

/** Skriver navnet. Sann mens tastene hører til det, så E, Q og mellomrom ikke gjør noe annet. */
bool Game::writing()
{
	if (naming < 0) return false;
	auto done = [&](bool keep_) { if (keep_) { save.build(save.cls).rename(naming, draft); saveDirty = true; } audio.play(Sfx::Click); pick = BuildName + naming; naming = -1; };
	if (in_.erase) { if (!draft.empty()) draft.pop_back(); return true; }
	if (in_.click) { done(true); return true; }
	for (const char q : in_.typed) if (draft.size() < Save::Builds::Longest && !(q == ' ' && draft.empty())) draft += draft.empty() && q >= 'a' && q <= 'z' ? static_cast<char>(q - 'a' + 'A') : q;
	if (!in_.typed.empty()) return true;
	if (in_.back || in_.pause) done(false); else if (in_.accept) done(true);
	return true;
}

void Game::buildPress(int id)
{
	if (!mayLearn()) { audio.play(Sfx::Locked, .7); return; }
	Save::Builds& b = save.build(save.cls);
	if (id == BuildDeeds) { openWindow(Mode::Records); return; }
	if (id == BuildName || id == BuildName2)
	{
		const int i = id - BuildName; audio.play(Sfx::Click);
		if (!padUsed) { naming = i; draft = b.name[static_cast<size_t>(i)]; return; }
		size_t n = 0; while (n < std::size(Names) && b.title(i) != Names[n]) n++;
		do n = (n + 1) % std::size(Names); while (b.title(1 - i) == Names[n]);
		b.rename(i, Names[n]); saveDirty = true; return;
	}
	if (id == BuildSwap)
	{
		if (!save.changeBuild(save.cls)) { audio.play(Sfx::Locked, .7); return; }
		setHero(save.cls); audio.play(Sfx::Equip); gearId = 0; pick = BuildSwap; saveDirty = true; return;
	}
	if (save.makeBuild(save.cls, id == BuildCopy)) { audio.play(Sfx::Learn); pick = BuildSwap; saveDirty = true; }
}

void Game::buildHead(int x, int y, int w, int h)
{
	const bool s = pane.small; const int tx = x + (s ? 14 : 20), k = s ? 1 : 2;
	U.text(tx, y + (s ? 10 : 7), "Two Builds", s ? Gold : Bright, k, true, !s); U.text(tx + U.textWidth("Two Builds", k) + 14, y + (s ? 10 : 13), classDef(save.cls).name, Dim, 1, true);
	const std::string deeds = "Read your deeds"; const int dw = U.textWidth(deeds) + 20, dx = x + w - h - 8 - dw; const bool hot = hit(BuildDeeds, dx, y, dw, h, deeds); U.text(dx + 10, y + (s ? 10 : 13), deeds, hot ? Bright : Gold, 1, true);
}

/** Hvilket oppsett man endrer, øverst i Character og Talents. room er plassen fra fanene. */
void Game::buildMark(int right_, int y, int room)
{
	const Save::Builds& b = save.build(save.cls); if (!b.made) return;
	const std::string n = b.title(b.active); const int w = U.textWidth(n) + 30; const bool words = w <= room; if (!words && room < 26) return;
	const int x = right_ - (words ? w : 24);
	for (int i = 0; i < 2; i++) { const bool on = i == b.active; U.rect(x + i * 12, y, 10, 10, Line); U.rect(x + i * 12 + 1, y + 1, 8, 8, on ? Gold : Rule_); if (on) U.rect(x + i * 12 + 3, y + 3, 4, 4, Rust); }
	if (words) U.text(x + 30, y, n, Gold, 1, true);
}

void Game::buildCard(int i, int x, int y, int w, int h)
{
	const bool s = pane.small; const Cls c = save.cls; const Save::Builds& b = save.build(c); const Gear& G = save.gear;
	const bool active = i == b.active, fresh = !active && !b.made; const Talents& T = active ? save.tree(c) : b.other; const auto& worn = active ? G.worn[static_cast<size_t>(c)] : G.kept[static_cast<size_t>(c)];
	const int pad = s ? 10 : 16, fw = s ? 92 : 146, foot = y + h - (s ? 34 : 42);
	if (active) U.rect(x - 3, y - 3, w + 6, h + 6, blend(Gold, Line, .6));
	box(x, y, w, h, active ? Gold : Rule_, hexColor(active ? "#221722" : "#17101b"));

	// Navnet, og blyanten som endrer det
	const std::string n = b.title(i); const int k = U.textWidth(n, 2) <= w - pad * 2 - (active ? 92 : 24) ? 2 : 1, ny = y + (s ? 9 : 14);
	if (naming == i)
	{
		box(x + pad - 4, ny - 5, w - pad * 2 + 8, 31, Teal, hexColor("#0b0a10")); const int dk = U.textWidth(draft, 2) <= w - pad * 2 - 12 ? 2 : 1;
		U.text(x + pad + 4, ny + (dk == 2 ? 0 : 5), draft, Bright, dk, true); if (std::fmod(uiT, 1) < .6) U.rect(x + pad + 6 + U.textWidth(draft, dk), ny, 2, 20, Teal);
	}
	else
	{
		const int nw = U.textWidth(n, k) + 30; const bool hot = hit(BuildName + i, x + pad - 4, ny - 4, nw, 28, "Name");
		U.text(x + pad, ny + (k == 2 ? 0 : 5), n, hot ? Bright : active ? Gold : Text, k, true); pen(U, x + pad + U.textWidth(n, k) + 9, ny + 4, hot ? Gold : Dim);
		if (active) { const int aw = U.textWidth("Active"), ax = x + w - pad - aw, ay = ny + 5; for (int q = 0; q < 3; q++) U.rect(ax - 15 + q, ay + 4 + q, 2, 2, Teal); for (int q = 0; q < 6; q++) U.rect(ax - 12 + q, ay + 6 - q, 2, 2, Teal); U.text(ax, ay, "Active", Teal, 1, true); }
	}

	// Helten med gearet i dette oppsettet
	const int mid = x + pad + fw / 2 + 5, feet = y + (s ? 206 : 256);
	for (int q = -8; q <= 8; q++) { const int r = rnd((s ? 44 : 64) * std::sqrt(1 - q * q / 72.)); U.rect(mid - r, feet - 4 + q, r * 2, 1, hexColor(active ? "#38242e" : "#241a28")); }
	std::vector<std::string> on; std::string key = std::string(classDef(c).id) + (s ? " s" : " l");
	for (const GearSpot g : {GearSpot::Weapon, GearSpot::Head, GearSpot::Chest, GearSpot::Feet}) if (const Item* it = G.find(worn[static_cast<size_t>(g)])) { on.push_back(it->icon()); key += " " + it->icon(); }
	Card& art = cards_[static_cast<size_t>(i)];
	if (look_ && art.key != key) { R.forget(art.s); art.key = look_->portrait(classDef(c).id, on, art.s, !s) ? key : ""; }
	const bool own = look_ && !art.key.empty(); const Sheet& P = own ? art.s : assets.sheets.at("portrett");
	U.clip(x + 1, y + 1, w - 2, h - 2); figure(P, (own ? 0 : static_cast<int>(c) * 6) + (active ? fl(uiT * 5) % 6 : 0), mid, feet, 1, fresh); U.clip();

	const int tx = x + pad + fw + (s ? 8 : 16), tw = x + w - pad - tx; int v = y + (s ? 42 : 60);
	const long long left = active ? save.souls : save.leftAfter(c);
	if (fresh)
	{
		v = para(tx, v + (s ? 6 : 16), tw, big(bounded(static_cast<long long>(save.souls) + save.tree(c).spent())) + " souls are yours to spend again here.", Teal, s ? 16 : 18);
		para(tx, v + (s ? 6 : 12), tw, "The first build keeps everything it has.", Dim, s ? 16 : 18);
		const int half = (w - pad * 2 - 8) / 2;
		if (s) { bigButton(BuildCopy, x + pad, foot, half, "Copy the first", true); bigButton(BuildEmpty, x + pad + half + 8, foot, half, "Start empty", true); }
		else { bigButton(BuildCopy, x + pad, foot - 36, w - pad * 2, "Copy the first", true); bigButton(BuildEmpty, x + pad, foot, w - pad * 2, "Start empty", true); }
		return;
	}
	const std::vector<TalentDef>& D = talentDefs(c); const char* const* Keys = padUsed ? CastPad : CastKeys;
	for (int q = 0; q < SlotCount; q++)
	{
		const int a = T.slots[static_cast<size_t>(q)], e = s ? 26 : 34, ay = v + q * (s ? 30 : 40), lx = tx + e + (s ? 7 : 10); const TalentDef* d = a < 0 ? nullptr : &D[static_cast<size_t>(talentIndex(c, abilityDef(static_cast<Ability>(a)).talent))];
		box(tx, ay, e, e, d ? Edge : Rule_, hexColor(d ? "#2a1c26" : "#120c15")); if (d) pic(d->id, tx + (e - 24) / 2, ay + (e - 24) / 2); else U.rect(tx + e / 2 - 4, ay + e / 2, 8, 1, Faint);
		U.text(lx, ay + (s ? 8 : 3), d ? d->name : "Empty", d ? Text : Faint, 1, true); if (!s) U.text(lx, ay + 19, Keys[q], Dim, 1, true);
	}
	v += s ? 94 : 128;
	std::array<int, 4> in{}; int all = 0; for (int q = 0; q < TalentCount; q++) if (T.has(q)) { in[static_cast<size_t>(D[static_cast<size_t>(q)].branch)]++; all++; }
	if (!s) { U.text(tx, v, std::to_string(all) + (all == 1 ? " talent" : " talents"), Dim, 1, true); v += 18; }
	for (int q = 0; q < 4; q++)
	{
		const int m = in[static_cast<size_t>(q)]; const u32 col = m ? branchDef(q).color : Faint;
		if (s) { const int bx = tx + q * (tw / 4); U.rect(bx, v + 1, 9, 9, Line); U.rect(bx + 1, v + 2, 7, 7, col); U.text(bx + 13, v, std::to_string(m), m ? Text : Faint, 1, true); continue; }
		U.text(tx, v + q * 15, branchDef(q).name, col, 1, true); const int bx = tx + 58, bw = tw - 58 - 24; U.rect(bx - 1, v + q * 15 + 3, bw + 2, 7, Line); U.rect(bx, v + q * 15 + 4, bw, 5, Rule_); U.rect(bx, v + q * 15 + 4, bw * std::min(m, 16) / 16, 5, col); right(tx + tw, v + q * 15, std::to_string(m), m ? Text : Faint);
	}

	// Gearet, det beste først
	std::vector<const Item*> l; for (const int id : worn) if (const Item* it = G.find(id)) l.push_back(it);
	std::stable_sort(l.begin(), l.end(), [](const Item* p_, const Item* q) { return p_->rarity > q->rarity; });
	const int gs = s ? 34 : 44, most = s ? 4 : 5, gx = s ? tx : x + pad, gy = y + (s ? 164 : 284);
	for (int q = 0; q < std::min(most, static_cast<int>(l.size())); q++)
	{
		const Item& it = *l[static_cast<size_t>(q)]; const int a = gx + q * (gs + (s ? 4 : 8)); itemCell(a, gy, gs, &it, blend(rarityDef(it.rarity).color, Line, .35), false);
		Cls who; GearSpot at_; if (G.wearer(it.id, who, at_) && who != c) wornMark(a + gs - 13, gy + 3, who); // den blir hos den andre helten
	}
	if (l.empty()) U.text(gx, gy + gs / 2 - 5, "No gear", Faint, 1, true);
	else if (const int more = static_cast<int>(l.size()) - most; more > 0) { if (s) U.text(gx, gy + 40, "and " + std::to_string(more) + " more", Dim, 1, true); else { U.text(gx + most * 52 + 4, gy + 8, "and " + std::to_string(more), Dim, 1, true); U.text(gx + most * 52 + 4, gy + 24, "more", Dim, 1, true); } }

	// Det lengste som får plass ved siden av knappen
	const int room = w - pad * 2 - 18 - (active ? 0 : (s ? 84 : 120) + 8); std::string purse_ = left ? "" : "All souls spent";
	for (const char* q : {" left", " souls left", " souls left to spend"}) if (left > 0 && (purse_.empty() || U.textWidth(big(bounded(left)) + q) <= room)) purse_ = big(bounded(left)) + q;
	for (const char* q : {" short", " souls short", " more souls needed"}) if (left < 0 && (purse_.empty() || U.textWidth(big(static_cast<int>(-left)) + q) <= room)) purse_ = big(static_cast<int>(-left)) + q;
	pic("soul", x + pad - 2, foot + 5); U.text(x + pad + 18, foot + 8, purse_, left < 0 ? Red : left ? Teal : Dim, 1, true);
	if (!active) bigButton(BuildSwap, x + w - pad - (s ? 84 : 120), foot, s ? 84 : 120, "Switch", left >= 0);
}

void Game::builds()
{
	const bool s = pane.small; const Save::Builds& b = save.build(save.cls);
	const int x = pane.x + (s ? 12 : 20), y = pane.y + (s ? 38 : 48), w = pane.w - (x - pane.x) * 2, gap = s ? 10 : 16, cw = (w - gap) / 2, h = pane.y + pane.h - y - (s ? 26 : 32);
	for (int i = 0; i < 2; i++) buildCard(i, x + i * (cw + gap), y, cw, h);
	const long long left = save.leftAfter(save.cls);
	middle(pane.x + pane.w / 2, pane.y + pane.h - (s ? 17 : 22), naming >= 0 ? "Enter saves the name. Esc keeps the old one." : !b.made ? "Both builds share every soul you have earned." : left < 0 ? "You have spent souls elsewhere since. Gather some more to switch." : "Souls count for both builds. Switching is free.", Dim);
}
}
