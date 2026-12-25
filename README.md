# Det våkne tårnet

Isometrisk roguelite i detaljert pixel art, i et mystisk dødstårn. Repoet har to utgaver: spillet i **Unreal Engine** ([unreal/](unreal/README.md)), som skal til Steam, og **nettleserprototypen**, der de første ideene ble prøvd. Nye endringer gjøres i Unreal-utgaven.

![Startklassene](docs/klasser.png)

## Spill i nettleseren

Åpne `index.html` i en nettleser. Ingenting må installeres.

| Handling | Tast |
|---|---|
| Gå | WASD eller piltaster |
| Angrip | Venstre museknapp eller mellomrom |
| Rull | Shift eller høyre museknapp |
| Pause | Esc |

På mobil: dra til venstre, knapper til høyre.

## Innhold

- **Tre startklasser:** Warrior (sverd), Wizard (stav), Hunter (bue).
- **Fem etasjer per runde:** fire temaer i tilfeldig rekkefølge, så bossen Klokkeren.
- **Tårnet husker deg:** Dør du, venter skjelettet ditt med våpenet ditt på samme etasjenummer neste gang (dør du hos bossen, venter det i etasjen før).
- **Andre runde og videre:** Lovene bytter tema, og fiendene blir flere og seigere.
- **Etasjeverksted** i menyen: sett sammen tema, lov, mål og planløsning selv.
- **Statistikk** lagres i nettleseren, med de siste 100 rundene (`localStorage`, nøkkel `tower-v1`).

![Etasjene](docs/etasjer.png)

## Etasjesystemet

En etasje = **tema + planløsning + romtyper + lov + mål + frø**. Samme frø gir samme planløsning og fiender. Et tillegg i én liste kan kombineres med resten.

| Vil du legge til | Fil |
|---|---|
| Tema/biom, lov eller mål | `src/data.js` (farger og lys i `LOOK` i `src/render.js`, fliser og pynt i `tools/pixel/env.py`, oppførsel i `src/game.js`) |
| Romtype eller planløsning | `ROOMS` og `LAYOUTS` i `src/gen.js` |
| Klasse eller fiende, tallverdier | `src/data.js` |
| Figurer og animasjoner | `tools/pixel/chars.py` og `tools/pixel/cast.py` |

## Grafikken

Alt er tegnet i ekte piksler: 48×24 per flis, faste fargeramper og en konturlinje på én piksel. Bildet forstørres bare i hele trinn. `src/render.js` legger på lys, vann og mørke med de samme fargene.

Figurene kommer fra `tools/pixel` (Python med numpy og Pillow). Lag dem på nytt slik:

```
cd tools/pixel
python3 export.py            # alle figurer, eller f.eks. export.py warrior
python3 env.py               # gulv, vegger og pynt
```

Skriften er Jersey 10 (SIL Open Font License).

## Plan

Se [PLAN.md](PLAN.md).
