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

I noen få runder (høyst 4 av 200) kom boten ikke videre. De teller som tap. Én er sporet, og der vinglet boten mellom to like nære mål. Resten er ikke undersøkt.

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
