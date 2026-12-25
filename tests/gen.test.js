const fs=require('fs');const c=['data','gen'].map(f=>fs.readFileSync(`${__dirname}/../src/${f}.js`,'utf8')).join('\n');
new Function(c+`;let n=0,sig=new Set(),lay={},bad=0;for(let s=1;s<=600;s++)for(const loop of[0,1])for(const sp of planRun(s*31+loop*1e6,loop)){const f=buildFloor(sp);n++;const d=flood(f.cells,f.start);
if(f.cells.some((c,i)=>c&&!c.solid&&d[i]<0)||(!f.T.boss&&d[at(f.gate.i,f.gate.j)]<12)||(sp.goal=='lys'&&f.lights.length!=3)||(sp.goal=='nokkel'&&!f.foes.some(q=>q.type=='vokter'))||f.need<1||f.foes.some(q=>!q.c||q.c.solid))bad++;
if(!f.T.boss)sig.add(f.cells.map((c,i)=>c?i+(c.solid?'s':''):'').join());lay[f.layout]=(lay[f.layout]||0)+1;}console.log({n,ulike:sig.size,bad,lay});`)();
