/* TALLVERDIER. Bare data, ingen logikk, så de kan flyttes til en datatabell i Unreal. Lengder i ruter, tid i sekunder. */
const CLASSES = {
  warrior:{ name:'Warrior', weapon:'Sverd', text:'Tåler mest. Hvert tredje hugg slår fienden bakover, gjerne utfor kanten.', hp:6, speed:4.1, cool:.36, kind:'hugg', dmg:1, heavy:2, reach:1.9, arc:1.15, knock:4.5, heavyKnock:10, color:'#ff5a3c' },
  wizard: { name:'Wizard', weapon:'Stav', text:'Skjør og treg, men kulene eksploderer og treffer flere.', hp:5, speed:3.9, cool:.66, kind:'skudd', dmg:2, splash:1.4, splashDmg:1, shot:8.5, range:9, knock:4, color:'#58d8ff' },
  hunter: { name:'Hunter', weapon:'Bue', text:'Raskest. Pilene går langt og rett gjennom den første fienden.', hp:5, speed:4.6, cool:.44, kind:'skudd', dmg:1, pierce:1, shot:16, range:12, knock:5, color:'#a8e05a' }
};
const DASH = { length:3.3, time:.18, cool:.65 };
const FOES = {
  skjelett:   { name:'Skjelett', hp:3, speed:2.2, reach:1.25, wind:.55, rest:.7, ai:'hugg' },
  vokter:     { name:'Nøkkelvokteren', hp:9, speed:2.0, reach:1.8, wind:.75, rest:.8, ai:'hugg', size:1.5 },
  druknet:    { name:'Druknet', hp:5, speed:1.35, reach:1.45, wind:.8, rest:.9, ai:'hugg' },
  bueskytter: { name:'Beinskytter', hp:2, speed:1.9, reach:6.5, wind:.8, rest:1.3, ai:'skudd', shot:6.5 },
  gjenferd:   { name:'Gjenferd', hp:3, speed:1.8, reach:3.6, wind:.7, rest:1.1, ai:'sprang', fly:true },
  minne:      { name:'Ditt forrige jeg', hp:8, speed:2.9, reach:1.5, wind:.5, rest:.6, ai:'hugg', size:1.12 },
  klokkeren:  { name:'Klokkeren', hp:48, speed:1.5, reach:2.4, wind:.9, rest:1.2, ai:'boss', size:1.75 }
};
const THEMES = {
  krypt: { name:'Beinkrypten', text:'De døde her nekter å ligge stille.', rule:'gjenreis', goals:['sjeler','nokkel'],
    rooms:['hall','rund','soyler','kors'], foes:{skjelett:4,bueskytter:1.5}, decor:'krypt',
    bg:'#260d13', floor:['#b39b7d','#9c8468','#a88f70'], wall:'#7a5648', flame:'#ff9040', sky:'#d9a58e', ground:'#4a1c22', amb:1.5, sun:'#ffd9b0', sunI:1.7, mote:'#e0b48c' },
  druknet: { name:'Den druknede salen', text:'Havet husker veien inn.', rule:'tidevann', goals:['lys','sjeler','nokkel'],
    rooms:['hall','brygge','basseng','rund'], foes:{druknet:3,skjelett:1.5,bueskytter:1}, decor:'druknet',
    bg:'#07333a', floor:['#7fae9c','#6a9a8c','#74a391'], wall:'#33706d', flame:'#c9ff7d', sky:'#8fe0d0', ground:'#0b3a44', amb:1.5, sun:'#d8fff0', sunI:1.5, mote:'#b8ffe0' },
  kapell: { name:'Det lysløse kapellet', text:'Noen har blåst ut alle lysene.', rule:'morke', goals:['lys'],
    rooms:['hall','soyler','kors','skip'], foes:{gjenferd:4,skjelett:1.5}, decor:'kapell',
    bg:'#0c0b20', floor:['#7672a8','#666299','#6e6aa0'], wall:'#48437a', flame:'#ffc85a', sky:'#8f8ce0', ground:'#15122e', amb:1.5, sun:'#b9c4ff', sunI:1.3, mote:'#c8c4ff' },
  galleri: { name:'Det knuste galleriet', text:'Gulvet glemmer deg idet du går.', rule:'rasgulv', goals:['nokkel','sjeler'],
    rooms:['rund','basseng','hall','kors'], foes:{gjenferd:2,bueskytter:2.5,skjelett:1.5}, decor:'galleri',
    bg:'#93495c', floor:['#f3e6dc','#e6d2c8','#eddcd2'], wall:'#dcb3ad', flame:'#7ff5e2', sky:'#ffe9e2', ground:'#a3566a', amb:1.45, sun:'#fff4e0', sunI:1.6, mote:'#ffffff' },
  klokke: { name:'Klokkerommet', text:'Han ringer for alle som dør. Han har ringt for deg før.', rule:null, goals:['boss'], boss:true,
    rooms:['arena'], foes:{skjelett:1}, decor:'klokke',
    bg:'#3d070b', floor:['#6d5d62','#5c4d53','#65555a'], wall:'#42252b', flame:'#ff4326', sky:'#ff9d86', ground:'#4a0a10', amb:1.4, sun:'#ffc9a8', sunI:1.7, mote:'#ff8860' }
};
const RULES = {
  gjenreis:{ name:'Urolige bein', text:'Skjeletter reiser seg igjen. Knus beinhaugen.' },
  tidevann:{ name:'Tidevann', text:'Når vannet stiger, blir du treg, og druknede kommer opp.' },
  morke:{ name:'Mørke', text:'Tente lys svekker alt som er dødt.' },
  rasgulv:{ name:'Gulvet raser', text:'Stå aldri stille. Rull over hullene.' }
};
const GOALS = { sjeler:'Samle sjeler', nokkel:'Ta nøkkelen fra vokteren', lys:'Tenn sjelelysene', boss:'Fell Klokkeren' };
