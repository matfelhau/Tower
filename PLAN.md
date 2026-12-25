# Plan for forbedring

Forslag til rekkefølge. Ikke noe her er låst.

## 0. Nytt uttrykk: detaljert pixel art (ferdig)
Klasser, fiender, Klokkeren, fem etasjer, effekter og menyer er tegnet om. Neste løft her er flere animasjonsbilder per slag og flere varianter av pynt.

## 1. Spillet i Unreal (pågår)
- Kamp, etasjegenerator, pikselmotor, lyd og menyer er skrevet om til C++ i `unreal/`, med større rom.
- Unreal viser bildet og tar imot styringen. Kjernen er uavhengig av Unreal og kan testes for seg.

**Ferdig når** det er bygget og spilt på PC-en i Unreal.

## 2. Finn ut om det er gøy
- Spill 5 til 10 runder med hver klasse, og noter hva som er kjedelig, urettferdig eller uklart.
- Juster tallene i `unreal/Source/Tower/Core/Data.cpp`.
- Avgjør hvilke etasjelover som beholdes.

**Ferdig når** du har lyst til å ta en runde til uten å måtte.

## 3. Mer variasjon
- Flere romtyper, planløsninger og spesialrom.
- En belønning å velge mellom etter hver etasje.
- Et første, lite forsøk med abilities. Skill-treet kommer etter det.
- Necromancer som fjerde klasse.

## 4. Mot et helt spill
- Biomer per etasje, historie, musikk og flere animasjonsbilder.
- Innstillinger for lyd, skjerm og taster.

## 5. Steam
- Butikkside tidlig, så folk kan ønskeliste spillet. Deretter demo, testing på ulike PC-er og lansering.
