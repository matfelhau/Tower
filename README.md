# Det våkne tårnet

Isometrisk roguelite i et mystisk dødstårn. Dette er en **nettleserprototype** for å teste kamp, klasser og etasjer før spillet bygges i Unreal Engine.

![Startklassene](docs/klasser.png)

## Spill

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
| Tema/biom, lov eller mål | `src/data.js` (pynt til temaet i `DECOR` i `src/art.js`, oppførsel i `src/game.js`) |
| Romtype eller planløsning | `ROOMS` og `LAYOUTS` i `src/gen.js` |
| Klasse eller fiende, tallverdier | `src/data.js` |
| Modeller | `src/heroes.js` og `src/art.js` |

`models/*.glb` er de tre hovedpersonene som statiske modeller uten skjelettrigg. Fargene ligger i hjørnepunktene, så materialet må lese *Vertex Color*.

## Plan

Se [PLAN.md](PLAN.md).
