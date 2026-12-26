// GEAR PÅ FIGUREN: se Look.h.
#include "Look.h"
#include <cstring>

namespace tower
{
namespace
{
struct Bits
{
	const u8 *p, *end; u32 acc = 0; int n = 0; bool ok = true;
	int take(int k)
	{
		while (n < k) { if (p < end) acc |= static_cast<u32>(*p++) << n; else ok = false; n += 8; }
		const u32 v = acc & ((1u << k) - 1); acc >>= k; n -= k;
		return static_cast<int>(v);
	}
};
/** Kodene i en blokk, sortert etter lengde (kanonisk Huffman). */
struct Codes
{
	std::array<u16, 16> count{}; std::array<u16, 288> symbol{};
	void build(const u8* len, int n)
	{
		count.fill(0);
		for (int i = 0; i < n; i++) count[len[i]]++;
		count[0] = 0;
		std::array<int, 16> at{};
		for (size_t i = 1; i < 15; i++) at[i + 1] = at[i] + count[i];
		for (int i = 0; i < n; i++) if (len[i]) symbol[static_cast<size_t>(at[len[i]]++)] = static_cast<u16>(i);
	}
	int read(Bits& b) const
	{
		int code = 0, first = 0, index = 0;
		for (size_t l = 1; l < 16; l++)
		{
			code |= b.take(1);
			const int c = count[l];
			if (code - c < first) return symbol[static_cast<size_t>(index + code - first)];
			index += c; first = (first + c) << 1; code <<= 1;
			if (!b.ok) break;
		}
		b.ok = false;
		return 0;
	}
};
template <class T> T number(const u8* p) { T v; std::memcpy(&v, p, sizeof(T)); return v; }
}

bool inflate(const u8* data, size_t size, std::vector<u8>& out)
{
	static const u16 LenBase[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258}, DistBase[] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
	static const u8 LenMore[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0}, DistMore[] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13}, Order[] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
	Bits b{data, data + size}; size_t o = 0; bool last = false;
	while (!last && b.ok)
	{
		last = b.take(1) != 0;
		const int kind = b.take(2);
		if (kind == 0)
		{
			b.acc = 0; b.n = 0;
			if (b.end - b.p < 4) return false;
			const size_t n = number<u16>(b.p); b.p += 4;
			if (static_cast<size_t>(b.end - b.p) < n || out.size() - o < n) return false;
			std::copy(b.p, b.p + n, out.begin() + static_cast<std::ptrdiff_t>(o)); b.p += n; o += n;
			continue;
		}
		if (kind == 3) return false;
		std::array<u8, 320> len{}; Codes lit, dist;
		if (kind == 1)
		{
			for (size_t i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
			lit.build(len.data(), 288); len.fill(5); dist.build(len.data(), 30);
		}
		else
		{
			const int nl = b.take(5) + 257, nd = b.take(5) + 1, nc = b.take(4) + 4;
			for (int i = 0; i < nc; i++) len[Order[i]] = static_cast<u8>(b.take(3));
			Codes c; c.build(len.data(), 19); len.fill(0);
			for (int i = 0; i < nl + nd && b.ok;)
			{
				const int s = c.read(b);
				if (s < 16) { len[static_cast<size_t>(i++)] = static_cast<u8>(s); continue; }
				if (s == 16 && i == 0) return false;
				const u8 v = s == 16 ? len[static_cast<size_t>(i - 1)] : static_cast<u8>(0);
				int n = s == 16 ? 3 + b.take(2) : s == 17 ? 3 + b.take(3) : 11 + b.take(7);
				if (i + n > nl + nd) return false;
				while (n--) len[static_cast<size_t>(i++)] = v;
			}
			if (nl > 286 || nd > 30) return false;
			lit.build(len.data(), nl); dist.build(len.data() + nl, nd);
		}
		while (b.ok)
		{
			const int s = lit.read(b);
			if (s == 256) break;
			if (s < 256) { if (o >= out.size()) return false; out[o++] = static_cast<u8>(s); continue; }
			if (s > 285) return false;
			size_t n = LenBase[s - 257] + static_cast<size_t>(b.take(LenMore[s - 257]));
			const int d = dist.read(b);
			if (d > 29) return false;
			const size_t back = DistBase[d] + static_cast<size_t>(b.take(DistMore[d]));
			if (back > o || out.size() - o < n) return false;
			for (; n; n--, o++) out[o] = out[o - back];
		}
	}
	return b.ok && o == out.size();
}

bool GearLook::load(const u8* data, size_t size)
{
	layers.clear();
	const u8 *p = data, *end = data + size;
	const auto need = [&](size_t n) { return static_cast<size_t>(end - p) >= n; };
	while (p < end) // én del per helt
	{
		if (!need(8) || std::memcmp(p, "GEAR", 4) != 0) return false;
		const int count = number<u16>(p + 4); const size_t shots = number<u16>(p + 6);
		p += 8;
		for (int i = 0; i < count; i++)
		{
			if (!need(1) || !need(1 + static_cast<size_t>(*p) + shots * 6 + 8)) return false;
			const size_t n = *p++; Layer& l = layers[std::string(reinterpret_cast<const char*>(p), n)];
			p += n; size_t area = 0;
			for (size_t k = 0; k < shots; k++, p += 6) { l.shots.push_back({p[0], p[1], number<std::int16_t>(p + 2), number<std::int16_t>(p + 4)}); area += static_cast<size_t>(p[0]) * p[1]; }
			l.size = number<u32>(p); l.packed = number<u32>(p + 4); p += 8;
			if (l.size != area * 4 || !need(l.packed)) return false;
			l.data = p; p += l.packed;
		}
	}
	return !layers.empty();
}

bool GearLook::dress(const std::string& hero, const Sheet& base, const std::vector<std::string>& worn, Sheet& out) const
{
	Sheet s; s.a = base.a; s.names = base.names; s.flames = base.flames;
	if (!build("", hero, base.f.size(), worn, s)) return false;
	out = std::move(s);
	return true;
}

bool GearLook::portrait(const std::string& hero, const std::vector<std::string>& worn, Sheet& out, bool large) const
{
	Sheet s;
	if (!build(large ? "large_" : "portrait_", hero, 6, worn, s)) return false;
	out = std::move(s);
	return true;
}

/** before er teksten foran navnene på lagene. Legger bildene i s. */
bool GearLook::build(const std::string& before, const std::string& hero, size_t shots, const std::vector<std::string>& worn, Sheet& s) const
{
	// Klærne helten alltid har på, og plasser som er tomme uten gear. Skuldre og kappe fra brystplaten vises bare når helten ikke har egne
	static const char *Slots[] = {"weapon", "helm", "chest", "boots"}, *More[] = {"shoulder", "cape", "gloves", "belt", "legs", "wrist"};
	const auto grade = [&](const std::string& slot) // sjeldenheten på en plass. Gear som er felles for alle heltene, heter alle_
	{
		std::string g;
		for (const std::string& w : worn) for (const std::string& who : {hero, std::string("alle")}) { const std::string q = who + "_" + slot + "_"; if (w.compare(0, q.size(), q) == 0) g = w.substr(q.size()); }
		return g;
	};
	std::vector<const Layer*> use;
	const auto body = layers.find(before + hero + "_body");
	if (body == layers.end()) return false;
	use.push_back(&body->second);
	for (const char* slot : Slots)
	{
		const std::string g = grade(slot);
		const auto it = layers.find(before + hero + "_" + slot + "_" + (g.empty() ? "common" : g));
		if (it == layers.end()) return false;
		use.push_back(&it->second);
	}
	for (const std::string slot : {"shoulder", "cape"})
	{
		if (!grade(slot).empty()) continue;
		const std::string g = grade("chest"), own = before + hero + "_own_" + slot + "_";
		auto it = layers.find(own + (g.empty() ? "common" : g));
		if (it == layers.end()) it = layers.find(own + "common"); // kappen til Warrior er den samme til alle brystplatene
		if (it != layers.end()) use.push_back(&it->second);
	}
	for (const char* slot : More)
	{
		const std::string g = grade(slot);
		if (g.empty()) continue;
		const auto it = layers.find(before + hero + "_" + slot + "_" + g);
		if (it == layers.end()) return false;
		use.push_back(&it->second);
	}
	std::vector<std::vector<u8>> px(use.size());
	for (size_t i = 0; i < use.size(); i++)
	{
		if (use[i]->shots.size() != shots) return false;
		px[i].resize(use[i]->size);
		if (!inflate(use[i]->data, use[i]->packed, px[i])) return false;
	}
	s.f.resize(shots); s.W = 1024;
	// Hvor stort hvert bilde blir, og en plass i arket. De høyeste først, så det blir lite tomrom
	std::vector<size_t> order(shots);
	for (size_t k = 0; k < shots; k++)
	{
		int x0 = 1 << 20, y0 = x0, x1 = -x0, y1 = -x0;
		for (const Layer* l : use) { const Shot& q = l->shots[k]; if (q.w) { x0 = std::min(x0, q.ox); y0 = std::min(y0, q.oy); x1 = std::max(x1, q.ox + q.w); y1 = std::max(y1, q.oy + q.h); } }
		if (x1 <= x0) return false;
		s.f[k] = {0, 0, x1 - x0, y1 - y0, x0, y0}; order[k] = k;
	}
	std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return s.f[a].h > s.f[b].h; });
	int x = 0, y = 0, row = 0;
	for (const size_t k : order)
	{
		Frame& f = s.f[k];
		if (x + f.w > s.W) { x = 0; y += row; row = 0; }
		f.x = x; f.y = y; x += f.w; row = std::max(row, f.h);
	}
	s.H = y + row;
	const size_t area = static_cast<size_t>(s.W) * static_cast<size_t>(s.H);
	s.r.assign(area, 255); s.g.assign(area, 0); s.b.assign(area, 0);
	std::vector<int> depth(area, 999); // minste dybde vinner, og ved likhet det første laget
	for (size_t i = 0; i < use.size(); i++)
	{
		const size_t plane = px[i].size() / 4; const u8* q = px[i].data();
		for (size_t k = 0; k < shots; k++)
		{
			const Shot& l = use[i]->shots[k]; const Frame& f = s.f[k];
			for (int v = 0; v < l.h; v++)
			{
				u8 z = 0; size_t to = static_cast<size_t>(f.y + l.oy - f.oy + v) * static_cast<size_t>(s.W) + static_cast<size_t>(f.x + l.ox - f.ox);
				for (int u = 0; u < l.w; u++, q++, to++)
				{
					z = static_cast<u8>(z + q[plane * 3]);
					const int far = z + (*q == 250 ? 2 : 0); // konturen ligger litt bak
					if (*q == 255 || far >= depth[to]) continue;
					depth[to] = far; s.r[to] = *q; s.g[to] = q[plane]; s.b[to] = q[plane * 2];
				}
			}
		}
	}
	return true;
}
}
