// Kjør fra roten med tower.bin og -fno-access-control som i tests/kjor.sh.
#include "Ui.h"
#include <fstream>
#include <iterator>
using namespace tower;

int main()
{
    std::ifstream file("unreal/Content/Tower/tower.bin", std::ios::binary);
    const std::string data(std::istreambuf_iterator<char>(file), {});
    Game g;
    if (data.empty() || !g.init(reinterpret_cast<const u8*>(data.data()), data.size(), 1)) {
        std::puts("FEIL frø 1: tower.bin");
        return 1;
    }
    int remote = 0, wrong = 0, forced = 0;
    for (u32 seed = 1; seed <= 100; ++seed) {
        g.save = Save();
        g.begin(g.runFor(1, seed));
        if (g.F.doors.size() != 2) {
            std::printf("FEIL frø %u: forventet to dører\n", seed);
            return 1;
        }
        const auto reachable = flood(unbarred(g.F, false), g.F.start);
        double x = g.p.x, z = g.p.z;
        bool failed = false, aligned = false;
        for (size_t i = 0; i < reachable.size(); ++i) {
            const Cell& c = g.F.cells[i];
            if (reachable[i] < 0 || !g.stand(c.i, c.j)) continue;
            g.p.x = c.i;
            g.p.z = c.j;
            for (const Doorway& d : g.F.doors) {
                // Velg en fjern rute uavhengig av hva atDoor svarer.
                if (!aligned && (d.fx ? c.j == d.j && c.i < d.i : c.i == d.i && c.j < d.j)
                    && g.nearWay() < 0) {
                    x = c.i;
                    z = c.j;
                    aligned = true;
                }
                if (!g.atDoor(d) || hyp(g.p.x - d.x(), g.p.z - d.z()) < 1) continue;
                if (!failed && remote < 3)
                    std::printf("FEIL frø %u, etasjefrø %u: (%d,%d) utløser (%.1f,%.1f)\n",
                                seed, g.F.spec.seed, c.i, c.j, d.x(), d.z());
                failed = true;
            }
        }
        remote += failed;
        for (size_t i = 0; i < 2; ++i) {
            const Cell& c = g.F.cells[g.F.doors[i].front];
            g.p.x = c.i;
            g.p.z = c.j;
            if (!g.atDoor(g.F.doors[i]) || g.atDoor(g.F.doors[1 - i])) {
                std::printf("FEIL frø %u: feil treff ved dør %zu\n", seed, i);
                ++wrong;
            }
        }
        // Fullfør målet på en tilgjengelig rute utenfor begge skiltenes rekkevidde.
        g.p.x = x;
        g.p.z = z;
        g.p.safe = at(rnd(x), rnd(z));
        g.foes.clear();
        g.got = g.F.need;
        const u32 floorSeed = g.F.spec.seed;
        const auto doors = g.F.doors;
        for (int i = 0; i < 6; ++i) g.tick(1. / 60, {});
        if (g.run.i != 0 || g.leaving >= 0) {
            ++forced;
            if (forced <= 4) std::printf("FEIL frø %u, etasjefrø %u: posisjon %.1f,%.1f, dører %.1f,%.1f og %.1f,%.1f, etasje %d, vei %d\n",
                        seed, floorSeed, x, z, doors[0].x(), doors[0].z(), doors[1].x(), doors[1].z(),
                        g.run.i + 1, int(g.run.plan[1].road));
        }
    }
    std::printf("Fjernutløsning på %d/100 etasjer, feil ved dør %d/200\n", remote, wrong);
    std::printf("Ufrivillige overganger: %d/100\n", forced);
    return remote || wrong || forced ? 1 : 0;
}
