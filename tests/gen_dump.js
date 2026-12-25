// Samme signaturer som «core gen», fra nettleserversjonen.
const fs=require('fs');const c=['data','gen'].map(f=>fs.readFileSync(`${__dirname}/../src/${f}.js`,'utf8')).join('\n');
new Function(c+`;const out=[];for(let s=1;s<=200;s++)for(const loop of[0,1])for(const sp of planRun(s*31+loop*1e6,loop)){const f=buildFloor(sp);let h=2166136261;const m=v=>h=Math.imul(h^v,16777619)>>>0;
f.cells.forEach((c,n)=>{if(c){m(n);m((c.solid?1:0)+(c.keep?2:0)+(c.h<0?4:0));m(c.room);}});m(at(f.start.i,f.start.j));m(at(f.gate.i,f.gate.j));m(f.need);
for(const q of f.foes){m(q.type.charCodeAt(0));m(at(q.c.i,q.c.j));}for(const q of f.lights)m(at(q.i,q.j));for(const w of f.walls)m(at(w.i,w.j)*4+(w.fx?2:0)+(w.fz?1:0));for(const d of f.decor){m(at(d.c.i,d.c.j));m(Math.floor(d.x*1000));}out.push(h);}console.log(out.join('\\n'));`)();
