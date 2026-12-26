// The Horde stenger portene mens The Grave Robber allerede har valgt portal.
#include "TowerCore.h"
#include <cstdio>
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
    constexpr double dt = 1. / 60;
    int tried = 0, jumps = 0, stuck = 0;
    for (u32 seed = 1; seed <= 400; ++seed) {
        g.save = Save();
        Run r = g.runFor(1, seed);
        const auto floor = std::find_if(r.plan.begin(), r.plan.end(), [](const FloorSpec& s) { return s.horde; });
        if (floor == r.plan.end()) continue;
        r.i = int(floor - r.plan.begin());
        g.begin(r);
        const auto it = std::find_if(g.foes.begin(), g.foes.end(), [](const Actor& f) { return f.type == Foe::Tyv; });
        if (it == g.foes.end() || g.F.horde < 0) continue;
        const Actor thief = *it;
        g.foes.assign(1, thief);
        Actor& f = g.foes.front();
        f.st = St::Chase;
        for (int i = 0; i < 60 && g.heist.cell < 0; ++i) g.foe(f, dt);
        if (g.heist.cell < 0) continue;
        // Sett helten i bølgerommet. Spillet stenger selv portene.
        const Room& room = g.F.rooms[g.F.horde];
        g.p.x = room.cx;
        g.p.z = room.cz;
        g.p.safe = at(room.cx, room.cz);
        if (!g.stand(g.p.x, g.p.z)) continue;
        g.p.inv = 60;
        g.hordes(dt);
        if (!g.horde.shut) continue;
        ++tried;
        // La bølgene og flukten gå samtidig, uten at helten angriper.
        auto findThief = [&] {
            return std::find_if(g.foes.begin(), g.foes.end(),
                                [](const Actor& e) { return e.type == Foe::Tyv && e.alive(); });
        };
        for (int i = 0; i < 1200; ++i) {
            const auto before = findThief();
            if (before == g.foes.end()) break;
            const double x = before->x, z = before->z;
            g.step(dt);
            const auto after = findThief();
            if (after == g.foes.end()) break;
            if (hyp(after->x - x, after->z - z) > 1.5) {
                ++jumps;
                const auto path = flood(g.F.cells, at(rnd(x), rnd(z)));
                const int distance = path[at(rnd(after->x), rnd(after->z))];
                std::printf("FEIL frø %u etasje %d frø %u: (%.2f,%.2f) -> (%.2f,%.2f) på ett trinn, gangavstand %d\n",
                            seed, r.i + 1, floor->seed, x, z, after->x, after->z, distance);
                break;
            }
            if (i == 1199) {
                ++stuck;
                std::printf("FEIL frø %u: fortsatt i rommet etter 20 sekunder\n", seed);
            }
        }
    }
    std::printf("%d prøvd, %d hopp, %d fast\n", tried, jumps, stuck);
    return !tried || jumps || stuck ? 1 : 0;
}
