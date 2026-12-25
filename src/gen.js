/* ETASJEGENERATOREN. Ren logikk, ingen grafikk.
   En etasje = TEMA + PLANLØSNING + ROM + LOV + MÅL + frø.
   Nytt biom: legg til en oppføring i THEMES (data.js). Ny romtype: ROOMS. Ny lov: RULES (data.js, og oppførsel i game.js). */
// Rom: er rute (x,z), begge -7..7, gulv (1), søyle (2) eller tomrom (0)? Alle må ha gulv ut til 5 langs aksene, der gangene fester seg.
const A = Math.abs, ROOM=7, BOSS=11;
const ROOMS = {
  hall:(x,z)=>A(z)<=5?1:0,
  rund:(x,z)=>x*x+z*z<=54?1:0,
  soyler:(x,z)=>A(x)==4&&(A(z)==4||z==0)?2:1,
  kors:(x,z)=>A(x)<=2||A(z)<=2||(A(x)<=4&&A(z)<=4)?1:0,
  basseng:(x,z)=>A(x)<=2&&A(z)<=2?0:A(x)+A(z)<=11?1:0,
  brygge:(x,z)=>A(x)<=1||A(z)<=1||A(x)>=5&&A(z)<=6||A(z)>=5&&A(z)<=6?1:0,
  skip:(x,z)=>A(z)<=5?(A(z)==3&&A(x)%3==2&&A(x)<6?2:1):0,
  arena:(x,z)=>x*x+z*z<=126?(A(x)==7&&A(z)==5?2:1):0
};
const LAYOUTS = {
  slange:{ name:'Slange', make:r=>{ for(;;){ const p=[[1,1]]; while(p.length<6){ const [x,z]=p[p.length-1];
      const o=[[1,0],[-1,0],[0,1],[0,-1]].map(d=>[x+d[0],z+d[1]]).filter(q=>q[0]>=0&&q[1]>=0&&q[0]<4&&q[1]<4&&!p.some(s=>s[0]==q[0]&&s[1]==q[1]));
      if(!o.length)break; p.push(r.pick(o)); } if(p.length==6)return{p,e:p.slice(1).map((_,i)=>[i,i+1])}; } } },
  stjerne:{ name:'Stjerne', make:r=>{ const p=[[1,1],[2,1],[0,1],[1,2],[1,0]],e=[[0,1],[0,2],[0,3],[0,4]]; const k=r.int(1,4),[x,z]=p[k];
      p.push([1+(x-1)*2,1+(z-1)*2]); e.push([k,5]); return{p:p.map(q=>[q[0]+1,q[1]+1]),e}; } },
  ring:{ name:'Ring', make:r=>{ const p=[[0,0],[1,0],[2,0],[2,1],[1,1],[0,1]]; return{p:r()<.5?p:p.map(q=>[q[1],q[0]]),e:p.map((_,i)=>[i,(i+1)%6])}; } },
  floke:{ name:'Floke', make:r=>{ const p=[[1,1]],e=[]; while(p.length<7){ const a=r.int(0,p.length-1),d=r.pick([[1,0],[-1,0],[0,1],[0,-1]]),q=[p[a][0]+d[0],p[a][1]+d[1]];
      if(q[0]<0||q[1]<0||q[0]>3||q[1]>3)continue; const b=p.findIndex(s=>s[0]==q[0]&&s[1]==q[1]);
      if(b<0){p.push(q);e.push([a,p.length-1]);} } return{p,e}; } }
};
function RNG(seed){ let a=seed>>>0; const r=()=>{a=a+0x6D2B79F5|0;let t=Math.imul(a^a>>>15,1|a);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296;};
  r.int=(a,b)=>a+Math.floor(r()*(b-a+1)); r.pick=l=>l[Math.floor(r()*l.length)];
  r.shuffle=l=>{l=[...l];for(let i=l.length-1;i>0;i--){const j=Math.floor(r()*(i+1));[l[i],l[j]]=[l[j],l[i]];}return l;};
  r.weight=o=>{let s=0;for(const k in o)s+=o[k];s*=r();for(const k in o)if((s-=o[k])<=0)return k;return Object.keys(o)[0];}; return r; }
const N=96, PITCH=18, at=(i,j)=>i<0||j<0||i>=N||j>=N?-1:i*N+j;

/* spec: {theme, rules:[...], goal, layout?, seed, depth, loop} */
function buildFloor(spec){
  for(let k=0;k<60;k++){ const f=tryFloor(spec,RNG(spec.seed+k*7919)); if(f)return f; }
  throw Error('Fant ingen gyldig etasje');
}
function tryFloor(spec,r){
  const T=THEMES[spec.theme], cells=new Array(N*N).fill(null), rooms=[];
  const lk=T.boss?'arena':spec.layout||r.pick(Object.keys(LAYOUTS));
  const L=T.boss?{p:[[1.5,1.5]],e:[]}:LAYOUTS[lk].make(r);
  const put=(i,j,o)=>{const n=at(i,j);if(n>=0&&!cells[n])cells[n]=Object.assign({i,j,h:0,solid:false,room:-1},o);};
  L.p.forEach(([a,b],id)=>{
    const type=r.pick(T.rooms), cx=Math.round(11+a*PITCH), cz=Math.round(11+b*PITCH), flip=r()<.5, R=T.boss?BOSS:ROOM;
    const low=spec.rules.includes('tidevann')&&id>0&&r()<.7;
    const room={id,type,cx,cz,low,links:[]}; rooms.push(room);
    for(let x=-R;x<=R;x++)for(let z=-R;z<=R;z++){ const v=flip?ROOMS[type](z,x):ROOMS[type](x,z); if(v)put(cx+x,cz+z,{room:id,solid:v==2,h:low?-.34:0}); }
  });
  for(const [a,b] of L.e){ const A0=rooms[a],B=rooms[b]; A0.links.push(b);B.links.push(a);
    const dx=Math.sign(B.cx-A0.cx),dz=Math.sign(B.cz-A0.cz),w=r.pick([[0,1],[-1,0,1]]);
    for(let s=5;s<=PITCH-5;s++)for(const o of w)put(A0.cx+dx*s+dz*o,A0.cz+dz*s+dx*o,{corr:true}); }
  // Start og port: rommene lengst fra hverandre
  const hop=s=>{const d=Array(rooms.length).fill(99);d[s]=0;const q=[s];while(q.length){const a=q.shift();for(const b of rooms[a].links)if(d[b]==99){d[b]=d[a]+1;q.push(b);}}return d;};
  let sr=0,er=0; if(!T.boss){const d0=hop(0);sr=d0.indexOf(Math.max(...d0));const d=hop(sr);er=d.indexOf(Math.max(...d));}
  const used=new Set(), roomCells=id=>cells.filter(c=>c&&c.room==id&&!c.solid&&!used.has(c));
  const mid=(id,dx=0,dz=0)=>{const R=rooms[id];const c=roomCells(id).sort((p,q)=>Math.hypot(p.i-R.cx-dx,p.j-R.cz-dz)-Math.hypot(q.i-R.cx-dx,q.j-R.cz-dz))[0];used.add(c);c.keep=true;return c;};
  const start=T.boss?mid(0,6,6):mid(sr), gate=T.boss?mid(0,-5,-5):mid(er);
  for(const g of[start,gate])for(let x=-1;x<=1;x++)for(let z=-1;z<=1;z++){const c=cells[at(g.i+x,g.j+z)];if(c&&!c.solid){c.keep=true;used.add(c);}}
  // Kan alt nås?
  const dist=flood(cells,start); if(cells.some((c,n)=>c&&!c.solid&&dist[n]<0))return null;
  const foes=[],lights=[],others=rooms.map(q=>q.id).filter(q=>q!=sr);
  const take=id=>{const l=roomCells(id);if(!l.length)return null;const c=r.pick(l);used.add(c);return c;};
  if(T.boss)foes.push({type:'klokkeren',c:mid(0,-1,-1)});
  else{
    if(spec.goal=='lys')for(const id of r.shuffle(others.filter(q=>q!=er)).concat(er).slice(0,3)){const c=take(id);c.keep=true;lights.push(c);}
    if(spec.goal=='nokkel'){const c=take(r.pick(others.filter(q=>q!=er)));foes.push({type:'vokter',c});}
    for(const id of others){ const n=3+(r()<.35+spec.depth*.12?1:0)+Math.min(2,spec.loop);
      for(let i=0;i<n;i++){const c=take(id);if(c)foes.push({type:r.weight(T.foes),c});} }
  }
  // Tårnvegger på baksiden (−x og −z), så kameraet alltid ser inn
  const walls=[]; for(let i=0;i<N;i++)for(let j=0;j<N;j++){ if(cells[at(i,j)])continue; const a=at(i+1,j),b=at(i,j+1),d=at(i+1,j+1);
    const fx=a>=0&&cells[a]&&cells[a].room>=0, fz=b>=0&&cells[b]&&cells[b].room>=0, fd=d>=0&&cells[d]&&cells[d].room>=0&&!fx&&!fz;
    if(!fx&&!fz&&!fd)continue; const own=rooms[(fx?cells[a]:fz?cells[b]:cells[d]).room]; if(i>=own.cx-1&&j>=own.cz-1)continue;
    walls.push({i,j,fx,fz,h:1.5+r()*1.0}); }
  const decor=[]; for(const R of rooms)for(let i=0;i<(T.boss?20:13);i++){const l=roomCells(R.id);if(l.length){const c=r.pick(l);decor.push({c,v:r(),a:r()*6.28,x:r()*.6-.3,z:r()*.6-.3});}}
  return{spec,T,cells,rooms,start,gate,foes,lights,walls,decor,layout:lk,need:spec.goal=='sjeler'?Math.ceil(foes.length*.6):spec.goal=='lys'?lights.length:1};
}
function flood(cells,from){ const d=new Int16Array(N*N).fill(-1); if(!from)return d; const q=[at(from.i,from.j)];d[q[0]]=0;
  for(let h=0;h<q.length;h++){const n=q[h],i=n/N|0,j=n%N;for(const m of[at(i+1,j),at(i-1,j),at(i,j+1),at(i,j-1)])if(m>=0&&d[m]<0&&cells[m]&&!cells[m].solid&&!cells[m].hole){d[m]=d[n]+1;q.push(m);}} return d; }
/* En runde: fire temaer i tilfeldig rekkefølge, så bossen. Fra andre runde blandes lovene fritt mellom temaene. */
function planRun(seed,loop){ const r=RNG(seed); const t=r.shuffle(['krypt','druknet','kapell','galleri']); const mix=r.shuffle(Object.keys(RULES));
  return[...t,'klokke'].map((k,i)=>{const T=THEMES[k]; let rules=T.rule?[T.rule]:[]; if(loop&&T.rule)rules=[mix[i]]; if(loop&&T.boss)rules=[r.pick(['gjenreis','morke'])];
    return{theme:k,rules,goal:rules.includes('morke')&&!T.boss?'lys':r.pick(T.goals),seed:r.int(1,1e9),depth:i,loop};}); }
