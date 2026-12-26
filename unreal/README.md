# Det våkne tårnet i Unreal

Bygget med Unreal Engine 5.9. Krever Visual Studio med «Game development with C++».

1. Hent repoet med Git LFS (`git lfs install` én gang, så `git clone`).
2. Dobbeltklikk `Tower.uproject` og svar ja til å bygge modulen.
3. Trykk Play. I editoren stopper Esc spillet, så bruk P for pause der.

| Handling | Tastatur og mus | Kontroller |
|---|---|---|
| Gå | WASD eller piler | Venstre spak |
| Angrip | Venstre museknapp eller mellomrom | X |
| Rull | Shift eller høyre museknapp | A |
| Bruk dør, alter og stein, bytt helt | E eller Enter | Y |
| Kart og pause | Tab, M, Esc eller P | Start eller Back |

## Oppbygging

- `Source/Tower/Core/` er selve spillet i vanlig C++, uten Unreal: `Data.cpp` (tallverdier), `Gen.cpp` (etasjer), `Game.cpp` (kamp og lover), `Render.cpp` (pikselmotor), `Ui.cpp` (menyer) og `Audio.cpp` (lyd).
- `Source/Tower/TowerGameMode.*` er Unreal-laget. Det gir inn styring og tid, og viser bildet og spiller lyden som kommer ut.
- `Content/Tower/tower.bin` er figurer, fliser og skrift. Lag den på nytt med `python3 tools/unreal/pack.py` etter endringer i `assets/`.
- `Content/Tower/sound.bin` er alle lydene og musikken. Lag den på nytt med `python3 tools/sound/fetch.py` (første gang) og `python3 tools/sound/build.py`. Lydene står i `build.py`, musikken i `music.py`, og kildene i `src/CREDITS.md`.
- Figurene lages av `tools/pixel/export.py`.
- Lagring og statistikk ligger i `Saved/tower-save.txt`.

Start med `-TowerTest` i testkjøringer. Fremgangen lagres da i `Saved/tower-save-test.txt` i stedet for din egen fil.

Alt i spillet er kode og data, så prosjektet har ingen baner eller Blueprints å redigere i editoren.

## Test uten Unreal

Fra roten av repoet:

```
g++ -std=c++17 -O2 -Iunreal/Source/Tower/Core tests/core.cpp unreal/Source/Tower/Core/*.cpp -o core -pthread
./core input                                  # menyer, pause, død og lagring
./core bot warrior                            # spiller åtte runder bak The Bell Tower
./core bot warrior 0                          # den første døren
./core audio                                  # måler lydmiksen
./core listen hunter 1 lyd.wav                # lagrer lyden av en runde
./core gen                                    # bygger 3500 etasjer og sjekker at alt kan nås
```
