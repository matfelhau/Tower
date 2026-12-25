# Plan for forbedring

Forslag til rekkefølge. Ikke noe her er låst.

## 0. Nytt uttrykk: detaljert pixel art
3D-stilen er forkastet. Kampen, lovene og etasjegeneratoren beholdes, men alt du ser byttes ut.
- Stilprøve: Warrior, skjelett og ett rom i krypten (`docs/pixelart`).
- Etter godkjent stil: Wizard, Hunter, alle fiender og Klokkeren i åtte retninger.
- Fliser, vegger og pynt til alle fem etasjene, så effekter, tekst og UI.
- 480×270 piksler, skalert i hele trinn, så pikslene alltid er skarpe.

## 1. Finn ut om det er gøy (nettleser)
- Spill 5 til 10 runder med hver klasse, og noter hva som er kjedelig, urettferdig eller uklart.
- Juster tallene i `src/data.js`.
- Avgjør hvilke etasjelover som beholdes.

**Ferdig når** du har lyst til å ta en runde til uten å måtte.

## 2. Mer variasjon (nettleser)
- Flere romtyper, planløsninger og spesialrom.
- En belønning å velge mellom etter hver etasje.
- Et første, lite forsøk med abilities. Skill-treet kommer etter det.
- Necromancer som fjerde klasse.

## 3. Unreal: ett rom
- Kamera, én klasse, én fiende og ett rom, med samme tallverdier.
- Figurene legges inn som spriteark (Paper2D) i stedet for riggede 3D-modeller. Lys og piksler må testes tidlig i Unreal.
- Git LFS før de første Unreal-filene legges inn i repoet.

**Ferdig når** kampen føles minst like god som her.

## 4. Unreal: hele tårnet
- Etasjegeneratoren bygges på nytt etter samme modell: tema, planløsning, rom, lov, mål og frø.
- Biomer per etasje, lagring mellom rundene, skill-tre, historie, lyd og musikk.

## 5. Steam
- Butikkside tidlig, så folk kan ønskeliste spillet. Deretter demo, testing på ulike PC-er og lansering.
