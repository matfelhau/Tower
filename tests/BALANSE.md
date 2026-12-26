# Vanskelighetsgrad, målt med en bot

**En bot er ikke et menneske.** Den ser alle angrep i det de starter, fordi den leser spillets tilstand og ikke bildet. Derfor sier tallene ikke hvor vanskelig spillet føles, og de viser ikke hva det betyr at angrepsstrekene er borte i 0.0.5. De kan bare sammenligne utgaver, helter og dører.

Målt 2026-12-26 med `tests/balanse.sh 40`, 40 runder per rad. «Alle» er alle tjue ferdighetene, «ingen» er en helt ny spiller. 40 runder er lite: forskjeller under omtrent 20 prosentpoeng kan være tilfeldige.

## Det som er tydelig
- Med alle ferdigheter vinner boten hver runde bak alle dørene, i begge utgavene. Uten vinner den 5 til 38 % bak dør 3.
- Dør 1 vinnes alltid, også uten ferdigheter.
- The Bell Ringer er den klart vanligste dødsårsaken bak dør 2 og 3.
- Uten ferdigheter bak dør 3 har Wizard og Warrior høyere andel seire enn Hunter i begge utgavene.

## Er Hunter blitt svakere i 0.0.5?
Ikke vist. Tabellen gikk fra 68 til 38 % bak dør 2 uten ferdigheter, så raden ble målt på nytt med 200 runder (de 40 første er de samme som i tabellen):

| Dør 2, ingen ferdigheter, 200 runder | 0.0.4 | 0.0.5 |
|---|---|---|
| hunter | 58 % | 47 % |
| warrior | 71 % | 77 % |
| wizard | 84 % | 85 % |

Regnes de 40 første bort, står Hunter igjen med omtrent 56 mot 49 %, og det er innenfor det tilfeldige. Buen som spennes før skuddet kan ha gjort Hunter litt svakere, men det er en gjetning.

I noen få runder (høyst 4 av 200) kom boten ikke videre. De teller som tap. Boten vinglet mellom to like nære mål. Det er rettet i målingen av 0.0.7.

## Hvor mange sjeler gir en runde?
Boten får omtrent 50 til 65 sjeler bak dør 1, 90 til 130 bak dør 2 og 85 til 155 bak dør 3. Den knuser bare det som står i veien, så noen som knuser alt, får mer.

Alle tjue ferdighetene koster 668 sjeler til sammen. Det er omtrent fem til sju runder bak dør 2, og med alle ferdigheter vinner boten nesten hver runde. Derfor blir spillet trolig for lett etter få runder, men det må prøves av et menneske.

Kistene i The Drowned Hall gjør lite i 0.0.6 (b5464fc): Knuser man alt bak dør 2 eller 3, gir de i snitt 3 sjeler per runde, og krukkene gir 1 færre enn før. Det er regnet ut fra 300 frø per dør. Tabellen for 0.0.6 er målt før kistene ble færre og fikk én sjel i stedet for to, og boten knuser få av dem.

## The Endless Cells i 0.0.9 (98734b2) mot 0.0.8 (436def1)
Målt med 100 runder per rad, uten ferdigheter, med samme bot. Boten åpner porter, men slipper ikke ut fanger.

- Omtrent like vanskelig som før. Forskjellene i seire kan være tilfeldige.
- Dør 1, og alle dørene med alle ferdighetene, vinnes alltid.
- Bare The Endless Cells, som første etasje på den vanskeligste graden, 100 runder per helt: boten mister 0,4 til 1 hjerte. Slipper den ut alle fangene, mister den omtrent like mange, bruker 11 til 15 sekunder mer og får rundt en tredel flere sjeler.
- En venn plukker opp omtrent hver fjerde sjel (sak 144).

| Dør | Helt | Utgave | Seire | Etasje nådd | Hjerter mistet | Sjeler | Tid | Døde oftest av |
|---|---|---|---|---|---|---|---|---|
| 2 | hunter | 0.0.8 | 43 % | 5.0 av 5 | 9.2 | 104.3 | 3:53 | The Bell Ringer 50, Bone Archer 7 |
| 2 | hunter | 0.0.9 | 36 % | 4.9 av 5 | 9.4 | 99.2 | 3:55 | The Bell Ringer 53, Bone Archer 8, Ghoul 2 |
| 2 | warrior | 0.0.8 | 81 % | 5.0 av 5 | 8.9 | 87.5 | 2:56 | The Bell Ringer 16, Burning Skull 2, Ghoul 1 |
| 2 | warrior | 0.0.9 | 82 % | 5.0 av 5 | 8.8 | 89.7 | 3:00 | The Bell Ringer 16, Bone Archer 2 |
| 2 | wizard | 0.0.8 | 81 % | 5.0 av 5 | 5.9 | 111.7 | 3:50 | The Bell Ringer 17, Bone Archer 2 |
| 2 | wizard | 0.0.9 | 91 % | 5.0 av 5 | 5.8 | 113.2 | 3:53 | The Bell Ringer 9 |
| 3 | hunter | 0.0.8 | 3 % | 4.4 av 5 | 12.7 | 94.5 | 4:23 | The Bell Ringer 61, Bone Archer 18, Burning Skull 6 |
| 3 | hunter | 0.0.9 | 2 % | 4.3 av 5 | 12.7 | 90.7 | 4:13 | The Bell Ringer 68, Bone Archer 9, Grave Caller 8 |
| 3 | warrior | 0.0.8 | 34 % | 4.9 av 5 | 13.6 | 86.2 | 3:24 | The Bell Ringer 56, Bone Archer 5, Grave Caller 3 |
| 3 | warrior | 0.0.9 | 49 % | 5.0 av 5 | 12.5 | 91.9 | 3:25 | The Bell Ringer 44, Bone Archer 5, Grave Caller 1 |
| 3 | wizard | 0.0.8 | 37 % | 5.0 av 5 | 10.1 | 117.5 | 4:36 | The Bell Ringer 57, Bone Archer 6 |
| 3 | wizard | 0.0.9 | 43 % | 5.0 av 5 | 9.6 | 119.8 | 4:41 | The Bell Ringer 50, Bone Archer 7 |

## Etasjer bygget av rom i 0.0.8 (436def1) mot 0.0.7 (5ceed96)
Målt med 100 runder per rad, uten ferdigheter, med samme bot.

- Bak dør 2 er det like vanskelig som før. Bak dør 3 vinner alle litt sjeldnere, men forskjellene kan være tilfeldige.
- Det blir 8 til 15 % færre sjeler per runde, fordi det rolige rommet ikke har fiender.
- Dør 1 uten ferdigheter og dør 3 med alle ferdigheter vinnes alltid (40 runder per rad).
- I én runde bak dør 3 kom Hunter ikke videre: to Tomb Guards ble holdt unna av skudd uten stopp (sak 114).

| Dør | Helt | Utgave | Seire | Etasje nådd | Hjerter mistet | Sjeler | Tid | Døde oftest av |
|---|---|---|---|---|---|---|---|---|
| 2 | hunter | 0.0.7 | 44 % | 5.0 av 5 | 9.4 | 113.2 | 4:03 | The Bell Ringer 46, Bone Archer 7, Burning Skull 1 |
| 2 | hunter | 0.0.8 | 43 % | 5.0 av 5 | 9.2 | 104.3 | 3:53 | The Bell Ringer 50, Bone Archer 7 |
| 2 | warrior | 0.0.7 | 84 % | 5.0 av 5 | 9.0 | 96.0 | 3:08 | The Bell Ringer 14, Bone Archer 1, Ghoul 1 |
| 2 | warrior | 0.0.8 | 81 % | 5.0 av 5 | 8.9 | 87.5 | 2:56 | The Bell Ringer 16, Burning Skull 2, Ghoul 1 |
| 2 | wizard | 0.0.7 | 83 % | 5.0 av 5 | 6.0 | 122.9 | 4:04 | The Bell Ringer 16, Ghoul 1 |
| 2 | wizard | 0.0.8 | 81 % | 5.0 av 5 | 5.9 | 111.7 | 3:50 | The Bell Ringer 17, Bone Archer 2 |
| 3 | hunter | 0.0.7 | 4 % | 4.3 av 5 | 14.1 | 105.5 | 4:31 | The Bell Ringer 62, Bone Archer 13, Wraith 7 |
| 3 | hunter | 0.0.8 | 3 % | 4.4 av 5 | 12.7 | 94.5 | 4:23 | The Bell Ringer 61, Bone Archer 18, Burning Skull 6 |
| 3 | warrior | 0.0.7 | 44 % | 4.9 av 5 | 14.6 | 101.2 | 3:35 | The Bell Ringer 45, Bone Archer 4, Grave Caller 3 |
| 3 | warrior | 0.0.8 | 34 % | 4.9 av 5 | 13.6 | 86.2 | 3:24 | The Bell Ringer 56, Bone Archer 5, Grave Caller 3 |
| 3 | wizard | 0.0.7 | 44 % | 4.9 av 5 | 9.6 | 133.9 | 4:49 | The Bell Ringer 46, Bone Archer 8, Ghoul 1 |
| 3 | wizard | 0.0.8 | 37 % | 5.0 av 5 | 10.1 | 117.5 | 4:36 | The Bell Ringer 57, Bone Archer 6 |

## Lettere nærkamp i 0.0.7 (5ceed96) mot 0.0.6 (5fe9f3c)
Målt med 100 runder per rad, uten ferdigheter. Boten går nå til det målet som er nærmest å gå til, og ingen runder satt fast. Den vinglet før mellom to like nære mål. Tabellene under er målt med den gamle boten, så de kan ikke sammenlignes helt med denne.

- Warrior mister omtrent 2 færre hjerter per runde bak begge dørene. Seirene er også litt flere, men forskjellen i seire kan være tilfeldig.
- Hunter og Wizard er helt uendret.
- Hunter er klart svakest bak dør 3, og dør oftest mot The Bell Ringer.

| Dør | Helt | Utgave | Seire | Etasje nådd | Hjerter mistet | Sjeler | Tid | Døde oftest av |
|---|---|---|---|---|---|---|---|---|
| 2 | hunter | 0.0.6 | 44 % | 5.0 av 5 | 9.4 | 113.2 | 4:03 | The Bell Ringer 46, Bone Archer 7, Burning Skull 1 |
| 2 | hunter | 0.0.7 | 44 % | 5.0 av 5 | 9.4 | 113.2 | 4:03 | The Bell Ringer 46, Bone Archer 7, Burning Skull 1 |
| 2 | warrior | 0.0.6 | 76 % | 5.0 av 5 | 11.1 | 93.3 | 3:10 | The Bell Ringer 18, Bone Archer 3, Skeleton 3 |
| 2 | warrior | 0.0.7 | 84 % | 5.0 av 5 | 9.0 | 96.0 | 3:08 | The Bell Ringer 14, Bone Archer 1, Ghoul 1 |
| 2 | wizard | 0.0.6 | 83 % | 5.0 av 5 | 6.0 | 122.9 | 4:04 | The Bell Ringer 16, Ghoul 1 |
| 2 | wizard | 0.0.7 | 83 % | 5.0 av 5 | 6.0 | 122.9 | 4:04 | The Bell Ringer 16, Ghoul 1 |
| 3 | hunter | 0.0.6 | 4 % | 4.3 av 5 | 14.1 | 105.5 | 4:31 | The Bell Ringer 62, Bone Archer 13, Wraith 7 |
| 3 | hunter | 0.0.7 | 4 % | 4.3 av 5 | 14.1 | 105.5 | 4:31 | The Bell Ringer 62, Bone Archer 13, Wraith 7 |
| 3 | warrior | 0.0.6 | 34 % | 4.7 av 5 | 16.6 | 91.8 | 3:28 | The Bell Ringer 50, Bone Archer 4, Ghoul 4 |
| 3 | warrior | 0.0.7 | 44 % | 4.9 av 5 | 14.6 | 101.2 | 3:35 | The Bell Ringer 45, Bone Archer 4, Grave Caller 3 |
| 3 | wizard | 0.0.6 | 44 % | 4.9 av 5 | 9.6 | 133.9 | 4:49 | The Bell Ringer 46, Bone Archer 8, Ghoul 1 |
| 3 | wizard | 0.0.7 | 44 % | 4.9 av 5 | 9.6 | 133.9 | 4:49 | The Bell Ringer 46, Bone Archer 8, Ghoul 1 |

## 0.0.4 (5f7aea3)
| Dør | Helt | Ferdigheter | Seire | Etasje nådd | Hjerter mistet | Tid | Døde oftest av |
|---|---|---|---|---|---|---|---|
| 1 | hunter | alle | 100 % | 4.0 av 4 | 0.2 | 1:08 | - |
| 1 | hunter | ingen | 100 % | 4.0 av 4 | 1.0 | 1:22 | - |
| 1 | warrior | alle | 100 % | 4.0 av 4 | 0.8 | 1:08 | - |
| 1 | warrior | ingen | 100 % | 4.0 av 4 | 3.5 | 1:22 | - |
| 1 | wizard | alle | 100 % | 4.0 av 4 | 0.2 | 1:20 | - |
| 1 | wizard | ingen | 100 % | 4.0 av 4 | 0.8 | 1:32 | - |
| 2 | hunter | alle | 100 % | 5.0 av 5 | 1.4 | 2:29 | - |
| 2 | hunter | ingen | 68 % | 5.0 av 5 | 8.6 | 3:56 | The Bell Ringer 10, Bone Archer 2, Ghoul 1 |
| 2 | warrior | alle | 100 % | 5.0 av 5 | 4.2 | 2:17 | - |
| 2 | warrior | ingen | 63 % | 5.0 av 5 | 12.0 | 3:06 | The Bell Ringer 11, Bone Archer 3, Skeleton 1 |
| 2 | wizard | alle | 100 % | 5.0 av 5 | 1.7 | 3:00 | - |
| 2 | wizard | ingen | 80 % | 5.0 av 5 | 6.5 | 4:05 | The Bell Ringer 6, Bone Archer 2 |
| 3 | hunter | alle | 100 % | 5.0 av 5 | 3.0 | 2:53 | - |
| 3 | hunter | ingen | 10 % | 4.2 av 5 | 12.9 | 4:10 | The Bell Ringer 20, Bone Archer 5, Wraith 5 |
| 3 | warrior | alle | 100 % | 5.0 av 5 | 6.9 | 2:34 | - |
| 3 | warrior | ingen | 20 % | 4.0 av 5 | 15.1 | 2:59 | The Bell Ringer 15, Burning Skull 7, Bone Archer 5 |
| 3 | wizard | alle | 100 % | 5.0 av 5 | 2.9 | 3:31 | - |
| 3 | wizard | ingen | 38 % | 4.9 av 5 | 10.8 | 4:55 | The Bell Ringer 19, Ghoul 3, Bone Archer 2 |

## 0.0.5 før utgivelse (58e1673)
| Dør | Helt | Ferdigheter | Seire | Etasje nådd | Hjerter mistet | Tid | Døde oftest av |
|---|---|---|---|---|---|---|---|
| 1 | hunter | alle | 100 % | 4.0 av 4 | 0.2 | 1:10 | - |
| 1 | hunter | ingen | 100 % | 4.0 av 4 | 0.6 | 1:27 | - |
| 1 | warrior | alle | 100 % | 4.0 av 4 | 0.8 | 1:07 | - |
| 1 | warrior | ingen | 100 % | 4.0 av 4 | 3.1 | 1:21 | - |
| 1 | wizard | alle | 100 % | 4.0 av 4 | 0.2 | 1:21 | - |
| 1 | wizard | ingen | 100 % | 4.0 av 4 | 0.4 | 1:33 | - |
| 2 | hunter | alle | 100 % | 5.0 av 5 | 1.7 | 2:34 | - |
| 2 | hunter | ingen | 38 % | 5.0 av 5 | 9.4 | 4:07 | The Bell Ringer 25 |
| 2 | warrior | alle | 100 % | 5.0 av 5 | 3.7 | 2:19 | - |
| 2 | warrior | ingen | 73 % | 5.0 av 5 | 10.7 | 3:08 | The Bell Ringer 8, Bone Archer 1, Ghoul 1 |
| 2 | wizard | alle | 100 % | 5.0 av 5 | 1.3 | 3:01 | - |
| 2 | wizard | ingen | 90 % | 5.0 av 5 | 5.6 | 4:06 | The Bell Ringer 4 |
| 3 | hunter | alle | 100 % | 5.0 av 5 | 2.7 | 3:03 | - |
| 3 | hunter | ingen | 5 % | 4.3 av 5 | 14.3 | 5:01 | The Bell Ringer 23, Wraith 4, Bone Archer 3 |
| 3 | warrior | alle | 100 % | 5.0 av 5 | 5.8 | 2:36 | - |
| 3 | warrior | ingen | 30 % | 4.7 av 5 | 17.2 | 3:31 | The Bell Ringer 20, Wraith 2, Bone Archer 1 |
| 3 | wizard | alle | 100 % | 5.0 av 5 | 2.2 | 3:32 | - |
| 3 | wizard | ingen | 33 % | 4.9 av 5 | 10.2 | 4:58 | The Bell Ringer 22, Bone Archer 5 |

I raden for dør 3, hunter, ingen ferdigheter kom boten ikke videre i 1 av rundene. Steglyden ble fjernet etter denne målingen.

## 0.0.5 (7f8d435), med sjeler
| Dør | Helt | Ferdigheter | Seire | Etasje nådd | Hjerter mistet | Sjeler | Tid | Døde oftest av |
|---|---|---|---|---|---|---|---|---|
| 1 | hunter | alle | 100 % | 4.0 av 4 | 0.2 | 63.4 | 1:10 | - |
| 1 | hunter | ingen | 100 % | 4.0 av 4 | 0.6 | 61.1 | 1:27 | - |
| 1 | warrior | alle | 100 % | 4.0 av 4 | 0.8 | 53.8 | 1:07 | - |
| 1 | warrior | ingen | 100 % | 4.0 av 4 | 3.1 | 52.2 | 1:21 | - |
| 1 | wizard | alle | 100 % | 4.0 av 4 | 0.2 | 62.8 | 1:21 | - |
| 1 | wizard | ingen | 100 % | 4.0 av 4 | 0.4 | 61.3 | 1:33 | - |
| 2 | hunter | alle | 100 % | 5.0 av 5 | 1.7 | 128.7 | 2:34 | - |
| 2 | hunter | ingen | 38 % | 5.0 av 5 | 9.4 | 111.5 | 4:07 | The Bell Ringer 25 |
| 2 | warrior | alle | 100 % | 5.0 av 5 | 3.7 | 99.3 | 2:19 | - |
| 2 | warrior | ingen | 73 % | 5.0 av 5 | 10.7 | 89.8 | 3:08 | The Bell Ringer 8, Bone Archer 1, Ghoul 1 |
| 2 | wizard | alle | 100 % | 5.0 av 5 | 1.3 | 127.4 | 3:01 | - |
| 2 | wizard | ingen | 90 % | 5.0 av 5 | 5.6 | 125.0 | 4:06 | The Bell Ringer 4 |
| 3 | hunter | alle | 100 % | 5.0 av 5 | 2.7 | 153.9 | 3:03 | - |
| 3 | hunter | ingen | 5 % | 4.3 av 5 | 14.3 | 108.0 | 5:01 | The Bell Ringer 23, Wraith 4, Bone Archer 3 |
| 3 | warrior | alle | 100 % | 5.0 av 5 | 5.8 | 120.1 | 2:36 | - |
| 3 | warrior | ingen | 30 % | 4.7 av 5 | 17.2 | 93.0 | 3:31 | The Bell Ringer 20, Wraith 2, Bone Archer 1 |
| 3 | wizard | alle | 100 % | 5.0 av 5 | 2.2 | 153.5 | 3:32 | - |
| 3 | wizard | ingen | 33 % | 4.9 av 5 | 10.2 | 132.7 | 4:58 | The Bell Ringer 22, Bone Archer 5 |

Bak dør 3 uten ferdigheter kom Hunter ikke videre i 1 av rundene.

## 0.0.6 under arbeid (cd7ae6a), med sjeler
| Dør | Helt | Ferdigheter | Seire | Etasje nådd | Hjerter mistet | Sjeler | Tid | Døde oftest av |
|---|---|---|---|---|---|---|---|---|
| 1 | hunter | alle | 100 % | 4.0 av 4 | 0.3 | 63.5 | 1:10 | - |
| 1 | hunter | ingen | 98 % | 4.0 av 4 | 0.8 | 61.0 | 1:27 | Burning Skull 1 |
| 1 | warrior | alle | 100 % | 4.0 av 4 | 0.8 | 53.8 | 1:07 | - |
| 1 | warrior | ingen | 100 % | 4.0 av 4 | 3.0 | 52.8 | 1:22 | - |
| 1 | wizard | alle | 100 % | 4.0 av 4 | 0.3 | 62.9 | 1:21 | - |
| 1 | wizard | ingen | 100 % | 4.0 av 4 | 0.3 | 61.1 | 1:33 | - |
| 2 | hunter | alle | 100 % | 5.0 av 5 | 1.7 | 130.3 | 2:33 | - |
| 2 | hunter | ingen | 45 % | 5.0 av 5 | 9.2 | 115.5 | 4:08 | The Bell Ringer 18, Bone Archer 4 |
| 2 | warrior | alle | 100 % | 5.0 av 5 | 3.4 | 96.8 | 2:17 | - |
| 2 | warrior | ingen | 75 % | 5.0 av 5 | 10.7 | 91.5 | 3:08 | The Bell Ringer 6, Bone Archer 2, Ghoul 1 |
| 2 | wizard | alle | 100 % | 5.0 av 5 | 1.2 | 129.8 | 3:00 | - |
| 2 | wizard | ingen | 73 % | 5.0 av 5 | 6.0 | 119.8 | 4:04 | The Bell Ringer 10, Bone Archer 1 |
| 3 | hunter | alle | 98 % | 5.0 av 5 | 2.8 | 154.6 | 3:18 | - |
| 3 | hunter | ingen | 3 % | 4.3 av 5 | 14.2 | 112.2 | 5:05 | The Bell Ringer 22, Burning Skull 4, Ghoul 4 |
| 3 | warrior | alle | 100 % | 5.0 av 5 | 5.8 | 118.2 | 2:36 | - |
| 3 | warrior | ingen | 20 % | 4.5 av 5 | 16.6 | 85.2 | 3:18 | The Bell Ringer 18, Bone Archer 3, Burning Skull 3 |
| 3 | wizard | alle | 100 % | 5.0 av 5 | 2.4 | 154.8 | 3:31 | - |
| 3 | wizard | ingen | 33 % | 5.0 av 5 | 10.0 | 134.8 | 4:59 | The Bell Ringer 22, Bone Archer 4, Ghoul 1 |

Bak dør 3 kom Hunter ikke videre i 1 av rundene, både med og uten ferdigheter.
