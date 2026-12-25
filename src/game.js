/* SPILLET: løkke, kamp, lover, kamera og grensesnitt. Tegningen skjer i render.js. */
{
const $=i=>document.getElementById(i), hyp=Math.hypot, clamp=(v,a,b)=>Math.max(a,Math.min(b,v)), lerp=(a,b,t)=>a+(b-a)*t;
const calm=matchMedia('(prefers-reduced-motion:reduce)').matches, touch=matchMedia('(pointer:coarse)').matches;
const canvas=R.canvas=$('c');

/* ---------- lagring: minne om forrige død, og statistikk ---------- */
let save={ghost:null,cls:'warrior',stats:{runs:0,wins:0,time:0,best:0,kills:{},deaths:{},byClass:{},log:[]}};
try{const s=JSON.parse(localStorage.getItem('tower-v1'));if(s)save={...save,...s,stats:{...save.stats,...s.stats}};}catch{}
if(!CLASSES[save.cls])save.cls='warrior'; if(save.ghost&&!CLASSES[save.ghost.cls])save.ghost=null;
const store=()=>{try{localStorage.setItem('tower-v1',JSON.stringify(save));}catch{}};
const inc=(o,k,n=1)=>o[k]=(o[k]||0)+n;

/* ---------- lyd ---------- */
let AC,mute=false; const tone=(f,d,type='sine',v=.15,to=f)=>{if(mute||!AC)return;const t=AC.currentTime,o=AC.createOscillator(),g=AC.createGain();o.type=type;o.frequency.setValueAtTime(f,t);o.frequency.exponentialRampToValueAtTime(Math.max(20,to),t+d);g.gain.setValueAtTime(v,t);g.gain.exponentialRampToValueAtTime(.001,t+d);o.connect(g).connect(AC.destination);o.start(t);o.stop(t+d);};
const noise=(d,v,f)=>{if(mute||!AC)return;const b=AC.createBuffer(1,AC.sampleRate*d,AC.sampleRate),a=b.getChannelData(0);for(let i=0;i<a.length;i++)a[i]=(Math.random()*2-1)*(1-i/a.length);const s=AC.createBufferSource(),l=AC.createBiquadFilter(),g=AC.createGain();s.buffer=b;l.type='bandpass';l.frequency.value=f;g.gain.value=v;s.connect(l).connect(g).connect(AC.destination);s.start();};
const SFX={swing:()=>noise(.12,.3,1400),hit:()=>{noise(.1,.6,500);tone(170,.1,'square',.08,60);},shot:()=>tone(700,.12,'triangle',.12,240),magic:()=>tone(320,.22,'sine',.2,760),dash:()=>noise(.18,.35,700),hurt:()=>{tone(130,.3,'sawtooth',.18,45);noise(.2,.5,300);},bone:()=>{for(let i=0;i<4;i++)setTimeout(()=>tone(500+Math.random()*700,.06,'triangle',.12),i*45);},soul:()=>{tone(620,.3,'sine',.1,940);},bell:()=>{for(const [m,v]of[[1,.25],[2.02,.12],[2.76,.09],[5.4,.03]])tone(98*m,2.6,'sine',v,96*m);},fall:()=>tone(420,.7,'sine',.1,60)};

/* ---------- tilstand ---------- */
const look={x:0,y:0,z:0};
const G=self.G={mode:'menu',run:null,F:null,p:null,foes:[],shots:[],souls:[],lights:[],rings:[],bits:[],fx:[],t:0,stop:0,shake:0,look};
const keys={}, stick={x:0,z:0,id:null}, mouse={x:0,y:0,down:false,used:false};
const cell=(x,z)=>{const n=at(Math.round(x),Math.round(z));return n<0?null:G.F.cells[n];};
const free=c=>!!c&&!c.solid&&!c.hole;
const stand=(x,z,r=.26)=>free(cell(x-r,z-r))&&free(cell(x+r,z-r))&&free(cell(x-r,z+r))&&free(cell(x+r,z+r));
const wallAt=(x,z)=>G.wallSet.has(at(Math.round(x),Math.round(z)))||!!cell(x,z)?.solid;
const has=r=>G.F.spec.rules.includes(r);

/* ---------- ny etasje ---------- */
function loadFloor(spec){ for(const k of['foes','shots','souls','rings','bits','fx'])G[k]=[]; const F=G.F=buildFloor(spec),T=F.T,r=RNG(spec.seed); Object.assign(G,{got:0,open:false,ft:0,key:null,tideN:0,win:0,dark:spec.rules.includes('morke'),water:spec.rules.includes('tidevann')?-1:null}); for(const c of F.cells)if(c){c.crack=0;c.hole=false;}
  G.wallSet=new Set(F.walls.map(w=>at(w.i,w.j))); R.build(F); G.lights=F.lights.map(q=>({x:q.i,z:q.j,h:q.h,v:0,on:false}));
  Object.assign(G.p,{x:F.start.i,z:F.start.j,y:F.start.h,safe:F.start,dash:0,inv:1.5,wet:0});
  for(const f of F.foes)spawn(f.type,f.c.i,f.c.j);
  if(save.ghost&&spec.run&&save.ghost.depth==spec.depth&&!T.boss){const l=F.cells.filter(q=>q&&q.room>=0&&q.room!=F.start.room&&free(q)&&!q.keep);const q=l[Math.floor(r()*l.length)];if(q)spawn('minne',q.i,q.j);}
  Object.assign(look,{x:G.p.x,y:0,z:G.p.z}); field(); hud(); }
function spawn(type,x,z,rise=false){ const D=FOES[type],cls=type=='minne'?(save.ghost?.cls||save.cls):null,ranged=cls&&CLASSES[cls].kind=='skudd';
  const hp=D.hp+(G.run?.loop||0)*(type=='minne'||type=='klokkeren'?8:1); const f={type,D,cls,ai:ranged?'skudd':D.ai,sheet:cls?'m_'+cls:type,x,z,y:0,hp,max:hp,st:rise?'rise':'idle',t:rise?.7:Math.random()*2,kx:0,kz:0,dir:Math.random()*6.28,safe:cell(x,z),ph:Math.random()*9,reach:ranged?6.5:D.reach,shot:D.shot||8,flash:0,sz:D.size||1,atk:0};
  G.foes.push(f); return f; }
const alive=f=>f.st!='dead'&&f.st!='fall';
let fieldT=0,dist; function field(){dist=flood(G.F.cells,cell(G.p.x,G.p.z)||G.p.safe);}

/* ---------- skade ---------- */
function burst(x,y,z,color,n=10,sp=3.5){n=Math.round(n*1.3);for(let i=0;i<n;i++){if(G.bits.length>=220)G.bits.shift();const a=Math.random()*6.28,s=Math.random()*sp;G.bits.push({x,y,z,vx:Math.cos(a)*s,vz:Math.sin(a)*s,vy:1+Math.random()*sp,l:.4+Math.random()*.4,c:color,s:.6+Math.random()*1.1});}}
const kick=(s,h)=>{if(!calm)G.shake=Math.max(G.shake,s);G.stop=Math.max(G.stop,h);};
function lit(f){return G.lights.some(l=>l.on&&hyp(l.x-f.x,l.z-f.z)<3.4);}
function hitFoe(f,dmg,dx,dz,knock){ if(!alive(f)||f.st=='rise')return; const l=hyp(dx,dz)||1; if(G.lights.length&&lit(f))dmg*=2;
  if(f.st=='pile'){f.hp=0;return kill(f);} f.hp-=dmg; f.flash=.12; const w=f.type=='klokkeren'?.08:f.sz>1.3?.35:f.type=='druknet'?.6:1; f.kx=dx/l*knock*w;f.kz=dz/l*knock*w;
  burst(f.x,f.y+.8*f.sz,f.z,f.type=='druknet'?'#8fe0b0':f.type=='gjenferd'?'#c4ceff':'#f4e8cc',dmg>1?14:8); SFX.hit(); kick(dmg>1?.2:.1,dmg>1?.075:.045); if(G.run)G.run.dealt=(G.run.dealt||0)+dmg;
  if(f.st=='idle')f.st='chase'; if(f.st=='wind'&&dmg>1&&f.type!='klokkeren'&&f.type!='vokter'){f.st='rest';f.t=.5;}
  if(f.hp<=0){ if(has('gjenreis')&&(f.type=='skjelett'||f.type=='bueskytter')){f.st='pile';f.t=4.5;SFX.bone();burst(f.x,f.y+.5,f.z,'#f4e8cc',16);} else kill(f); } }
function kill(f){ f.st='dead';f.t=f.type=='klokkeren'?1.5:.5;if(f.type!='klokkeren')burst(f.x,f.y+.6,f.z,'#f4e8cc',22,5);SFX.bone();dropped(f); }
function dropped(f){ if(G.run){inc(G.run.kills,f.type);} const at=f.safe||G.p.safe;
  if(f.type=='vokter'){G.souls.push({x:at.i,z:at.j,y:.6,key:true,t:0});}
  else if(f.type=='minne'){G.p.hp=G.p.max;save.ghost=null;store();say('Tårnet slipper minnet','Du får tilbake alt livet ditt.');SFX.bell();hud();}
  else if(f.type=='klokkeren'){G.boss=null;kick(.8,.25);SFX.bell();for(const e of G.foes)if(alive(e)&&e!=f)kill(e);burst(f.x,1.4,f.z,'#ffb14d',70,9);G.win=1.9;}
  else {G.souls.push({x:at.i+(Math.random()-.5)*.3,z:at.j+(Math.random()-.5)*.3,y:.6,t:0});} }
function hurt(n,why){ const p=G.p; if(p.inv>0||p.dash>0||G.mode!='play'||G.over||G.win)return false; p.hp-=n;p.inv=.9;SFX.hurt();kick(.35,.09);burst(p.x,p.y+.8,p.z,'#ff5038',14);G.red=1;hud(); if(p.hp<=0){G.over=1.1;G.cause=why;burst(p.x,p.y+.7,p.z,'#f4e8cc',50,6);SFX.bell();} return true; }

/* ---------- spilleren ---------- */
function aim(){ const p=G.p; if(mouse.used&&!touch){const [x,z]=R.toWorld(mouse.x*R.VW,mouse.y*R.VH,p.y+.6);return Math.atan2(x-p.x,z-p.z);}
  const RG=CLASSES[p.cls].kind=='hugg'?3:CLASSES[p.cls].range; let b=null,bd=1e9; for(const f of G.foes){if(!alive(f))continue;const d=hyp(f.x-p.x,f.z-p.z);if(d>RG)continue;const da=Math.abs(wrap(Math.atan2(f.x-p.x,f.z-p.z)-p.dir)),s=d+da*1.2;if(s<bd){bd=s;b=f;}} return b?Math.atan2(b.x-p.x,b.z-p.z):p.dir; }
const wrap=a=>Math.atan2(Math.sin(a),Math.cos(a));
function attack(){ const p=G.p,C=CLASSES[p.cls]; if(p.cd>0||p.dash>0||G.over)return; p.dir=aim(); p.combo=G.t-p.last<.95?(p.combo+1)%3:0; p.last=G.t; const heavy=C.kind=='hugg'&&p.combo==2; p.cd=C.cool*(heavy?1.45:1); p.hit=1; p.side=p.combo%2?-1:1; const dx=Math.sin(p.dir),dz=Math.cos(p.dir);
  if(C.kind=='hugg'){ SFX.swing(); p.lx=dx*(heavy?5:3);p.lz=dz*(heavy?5:3); slash(p,heavy);
    for(const f of G.foes){const x=f.x-p.x,z=f.z-p.z,d=hyp(x,z);if(d<C.reach+(f.sz-1)*.5+(heavy?.3:0)&&(d<.6||Math.abs(wrap(Math.atan2(x,z)-p.dir))<(heavy?1.7:C.arc)))hitFoe(f,heavy?C.heavy:C.dmg,x,z,heavy?C.heavyKnock:C.knock);}
  } else { p.cls=='wizard'?SFX.magic():SFX.shot(); shoot(p.x+dx*.55,p.z+dz*.55,p.dir,C.shot,{mine:true,dmg:C.dmg,pierce:C.pierce||0,splash:C.splash,knock:C.knock,life:C.range/C.shot,kind:p.cls}); p.lx=-dx*1.5;p.lz=-dz*1.5; } }
const slash=(p,heavy)=>G.fx.push({k:'slash',x:p.x,z:p.z,y:p.y+.95,dir:p.dir,side:p.side,heavy,t:0});
function shoot(x,z,dir,sp,o){ G.shots.push({x,z,y:(cell(x,z)?.h||0)+(o.kind=='wizard'?1.15:.95),dir,vx:Math.sin(dir)*sp,vz:Math.cos(dir)*sp,hitl:[],...o}); }
function dash(){ const p=G.p; if(p.dcd>0||p.dash>0||G.over)return; let [mx,mz]=move(); if(!mx&&!mz){mx=Math.sin(p.dir);mz=Math.cos(p.dir);} let best=0; for(let s=.15;s<=DASH.length;s+=.15){const x=p.x+mx*s,z=p.z+mz*s;if(wallAt(x,z))break;if(stand(x,z))best=s;} p.dash=DASH.time;p.dcd=DASH.cool;p.fx=p.x;p.fz=p.z;p.tx=p.x+mx*best;p.tz=p.z+mz*best;p.dir=Math.atan2(mx,mz);SFX.dash();burst(p.x,p.y+.2,p.z,CLASSES[p.cls].color,8,2); }
function move(){ let r=(keys.KeyD||keys.ArrowRight?1:0)-(keys.KeyA||keys.ArrowLeft?1:0),u=(keys.KeyW||keys.ArrowUp?1:0)-(keys.KeyS||keys.ArrowDown?1:0); if(G.bot){return G.bot;} if(stick.id!=null){r=stick.x;u=stick.z;} const l=hyp(r,u);if(l<.15)return[0,0];const k=1/Math.max(1,l)*.7071;return[(r-u)*k,(-r-u)*k]; }
function player(dt){ const p=G.p,C=CLASSES[p.cls]; p.cd-=dt;p.dcd-=dt;p.inv-=dt;p.hit=Math.max(0,p.hit-dt*(C.kind=='hugg'?5:4)); if(G.over)return;
  const [mx,mz]=move(),mv=hyp(mx,mz); let sp=C.speed*(p.wet?.55:1)*(p.hit>.3?.45:1);
  if(p.dash>0){p.dash-=dt;const k=clamp(1-p.dash/DASH.time,0,1);p.x=lerp(p.fx,p.tx,k);p.z=lerp(p.fz,p.tz,k);}
  else { const vx=mx*sp+(p.lx||0),vz=mz*sp+(p.lz||0); if(stand(p.x+vx*dt,p.z))p.x+=vx*dt; if(stand(p.x,p.z+vz*dt))p.z+=vz*dt; const q=Math.exp(-dt*12);p.lx=(p.lx||0)*q;p.lz=(p.lz||0)*q; if(mv&&p.hit<=.1)p.dir=Math.atan2(mx,mz); }
  if(keys.Space||mouse.down||keys.hit)attack();
  const c=cell(p.x,p.z); if(p.dash<=0){ if(!free(c)){SFX.fall();p.inv=0;const s=G.F.cells.filter(q=>free(q)&&!q.crack).sort((a,b)=>hyp(a.i-p.x,a.j-p.z)-hyp(b.i-p.x,b.j-p.z))[0]||G.F.start;burst(p.x,0,p.z,'#fff',10);p.x=s.i;p.z=s.j;p.safe=s;p.lx=p.lz=0;hurt(1,'Avgrunnen');p.inv=1.4;} else {if(c.keep||!has('rasgulv')||!c.crack)p.safe=c;
    if(has('rasgulv')&&!c.keep&&!c.crack)c.crack=1.5;} }
  p.y=lerp(p.y,(cell(p.x,p.z)?.h||0),1-Math.exp(-dt*14)); p.wet=G.water!==null&&G.water>p.y+.02; p.mv=lerp(p.mv||0,p.dash>0?1:mv,1-Math.exp(-dt*14)); }

/* ---------- fiender ---------- */
function foe(f,dt){ const p=G.p,D=f.D,dx=p.x-f.x,dz=p.z-f.z,d=hyp(dx,dz)||.01; f.flash-=dt; f.mv=0; f.atk=Math.max(0,f.atk-dt*4);
  if(f.st=='dead'){f.t-=dt;return;} if(f.st=='fall'){f.vy-=dt*22;f.y+=f.vy*dt;f.x+=f.kx*dt;f.z+=f.kz*dt;return;}
  // tilbakeslag, også utfor kanten
  const k=hyp(f.kx,f.kz); if(k>.4){ const nx=f.x+f.kx*dt,nz=f.z+f.kz*dt; if(wallAt(nx,nz)){f.kx=f.kz=0;} else {f.x=nx;f.z=nz;} const q=Math.exp(-dt*7);f.kx*=q;f.kz*=q; }
  const c=cell(f.x,f.z); if(!D.fly&&!free(c)){ if(f.type=='klokkeren'){f.x=f.safe.i;f.z=f.safe.j;}else if(c?.solid){f.x=f.safe.i;f.z=f.safe.j;}else{f.st='fall';f.vy=1;SFX.fall();if(G.run)inc(G.run,'pushed');dropped(f);return;} } else if(free(c)&&!c.crack)f.safe=c;
  f.y=lerp(f.y,c?.h||0,1-Math.exp(-dt*10)); f.t-=dt;
  if(f.st=='pile'){if(f.t<=0){f.st='rise';f.t=.7;f.hp=2;SFX.bone();}return;} if(f.st=='rise'){if(f.t<=0)f.st='chase';return;}
  if(G.over||G.mode!='play'){f.st='idle';return;}
  const n=at(Math.round(f.x),Math.round(f.z)),pd=dist[n]; const near=D.fly?d<8:pd>=0&&pd<9;
  if(f.st=='idle'){if(near||f.ai=='boss'&&d<9){f.st='chase';f.t=.3+Math.random()*.4;}else return;}
  const slow=G.lights.length&&lit(f)?.55:1, face=Math.atan2(dx,dz);
  if(f.st=='chase'){ f.dir+=wrap(face-f.dir)*(1-Math.exp(-dt*9)); let gx=dx/d,gz=dz/d,go=1;
    if(!D.fly&&(d>1.8)){ let b=pd,bi=null; const i=Math.round(f.x),j=Math.round(f.z); for(const [a,e]of[[1,0],[-1,0],[0,1],[0,-1]]){const m=at(i+a,j+e);if(m>=0&&dist[m]>=0&&dist[m]<b){b=dist[m];bi=[i+a,j+e];}} let clear=true;for(let s=.5;s<d;s+=.5)if(!stand(f.x+dx/d*s,f.z+dz/d*s,.2)){clear=false;break;} f.clear=clear; if(!clear&&bi){const l=hyp(bi[0]-f.x,bi[1]-f.z)||1;gx=(bi[0]-f.x)/l;gz=(bi[1]-f.z)/l;} } else f.clear=true;
    if(f.ai=='skudd'){ if(d<3.2&&f.clear)go=-.8; else if(d<f.reach&&f.clear)go=0; } else if(d<f.reach*.72)go=0;
    if(go){ let sx=gx*go,sz=gz*go; for(const e of G.foes)if(e!=f&&alive(e)&&e.st!='pile'){const x=f.x-e.x,z=f.z-e.z,l=hyp(x,z);if(l<.85&&l>.01){sx+=x/l*.7;sz+=z/l*.7;}} const v=D.speed*slow*dt*(G.water!==null&&G.water>f.y&&f.type=='druknet'?1.6:1); if(D.fly||stand(f.x+sx*v,f.z,.2))f.x+=sx*v; if(D.fly||stand(f.x,f.z+sz*v,.2))f.z+=sz*v; f.mv=1; }
    if(f.t<=0&&d<f.reach&&f.clear!==false){ if(f.ai=='boss')bossPick(f);else f.move=f.ai; f.st='wind';f.wl=(f.move=='bølge'?1.05:f.move=='vekk'?.8:D.wind)/(f.max>20&&f.hp<f.max/2?1.25:1);f.t=f.wl;f.dir=face; }
    return; }
  if(f.st=='wind'){ const w=1-f.t/f.wl; if(w<.6&&f.move!='hugg')f.dir+=wrap(face-f.dir)*(1-Math.exp(-dt*8)); if(f.t<=0){f.atk=1;strike(f,d,face);} return; }
  if(f.st=='leap'){ f.x+=Math.sin(f.dir)*8.5*dt;f.z+=Math.cos(f.dir)*8.5*dt; if(d<.75)hurt(1,D.name); if(f.t<=0){f.st='rest';f.t=D.rest;} return; }
  if(f.st=='rest'&&f.t<=0){f.st='chase';f.t=.15;} }
function strike(f,d,face){ const D=f.D,mv=f.move; f.st='rest';f.t=D.rest;
  if(mv=='hugg'){SFX.swing();if(d<f.reach+.3&&Math.abs(wrap(face-f.dir))<1.15)hurt(1,D.name);}
  else if(mv=='skudd'){SFX.shot();const k=f.cls||'bein';shoot(f.x+Math.sin(f.dir)*.5,f.z+Math.cos(f.dir)*.5,f.dir,f.shot,{dmg:1,life:2,kind:k,why:D.name});}
  else if(mv=='sprang'){f.st='leap';f.t=.42;SFX.dash();}
  else if(mv=='bølge'){SFX.bell();kick(.5,.05);burst(f.x+Math.sin(f.dir),.1,f.z+Math.cos(f.dir),'#e8a35a',26,5);if(d<2.2)hurt(1,D.name);const n=f.hp<f.max/2?2:1;for(let i=0;i<n;i++){G.rings.push({x:f.x,z:f.z,r:.6-i*3.2});}}
  else if(mv=='vifte'){SFX.shot();const n=f.hp<f.max/2?9:7;for(let i=0;i<n;i++)shoot(f.x+Math.sin(f.dir),f.z+Math.cos(f.dir),f.dir+(i-(n-1)/2)*.27,5.4,{dmg:1,life:2.4,kind:'bein',why:D.name});}
  else if(mv=='vekk'){SFX.bell();const l=G.F.cells.filter(q=>free(q)&&hyp(q.i-f.x,q.j-f.z)<4.5&&hyp(q.i-G.p.x,q.j-G.p.z)>2);for(let i=0;i<2;i++){const q=l[Math.floor(Math.random()*l.length)];if(q)spawn(Math.random()<.7?'skjelett':'bueskytter',q.i,q.j,true);}} }
function bossPick(f){ const o=['bølge','vifte','bølge']; if(G.foes.filter(alive).length<4)o.push('vekk','vekk'); if(hyp(f.x-G.p.x,f.z-G.p.z)<2.2)o.push('hugg'); let m;do m=o[Math.floor(Math.random()*o.length)];while(m==f.move&&m!='hugg'); f.move=m; }
FOES.klokkeren.reach=9;
/* ---------- verden ---------- */
function world(dt){ const F=G.F,p=G.p; G.ft+=dt;
  if(G.water!==null){const ph=(G.ft+9)%16; G.water=(ph<6?-.95:ph<8?lerp(-.95,-.04,(ph-6)/2):ph<14?-.04:lerp(-.04,-.95,(ph-14)/2))+Math.sin(G.t*1.4)*.015; const n=Math.floor((G.ft+9)/16); if(ph>8&&n>=G.tideN&&G.mode=='play'){G.tideN=n+1;const l=F.cells.filter(q=>free(q)&&q.h<0&&hyp(q.i-p.x,q.j-p.z)<8&&hyp(q.i-p.x,q.j-p.z)>2.5);if(G.foes.filter(alive).length<16&&l.length)spawn('druknet',...(q=>[q.i,q.j])(l[Math.floor(Math.random()*l.length)]),true);} }
  if(has('rasgulv'))for(const c of F.cells){if(!c||!c.crack)continue;if(!c.out)R.cell(c,true);c.crack-=dt;if(c.crack<=0)c.hole=true;if(c.crack<-5.1){c.crack=0;c.hole=false;R.cell(c,false);}}
  for(const l of G.lights){const near=hyp(l.x-p.x,l.z-p.z)<1.25&&!G.over; if(!l.on){l.v=clamp(l.v+(near?dt/1.1:-dt*.5),0,1);if(l.v>=1){l.on=true;R.addLight({x:l.x,y:l.h+1.9,z:l.z,i:1.05,r:5.6});burst(l.x,1.1,l.z,'#ffd36a',24,4);SFX.bell();got();}}}
  for(const s of G.souls){s.t+=dt;const d=hyp(s.x-p.x,s.z-p.z);if(s.t>.35&&(d<2.6||!s.key)&&!G.over){const v=dt*(s.key?6:3+s.t*4)/Math.max(d,.1);s.x+=(p.x-s.x)*Math.min(1,v);s.z+=(p.z-s.z)*Math.min(1,v);}if(d<.55&&!G.over){s.gone=true;SFX.soul();if(s.key){G.key=true;got();}else{if(F.spec.goal=='sjeler')got();p.soul=(p.soul||0)+1;if(p.soul>=9&&p.hp<p.max){p.soul=0;p.hp++;hud();}}}}
  drop(G.souls);
  for(const s of G.shots){s.life-=dt;s.x+=s.vx*dt;s.z+=s.vz*dt;let end=s.life<=0||wallAt(s.x,s.z);if(s.kind=='wizard'&&Math.random()<dt*40)G.bits.push({x:s.x,y:s.y,z:s.z,vx:(Math.random()-.5),vz:(Math.random()-.5),vy:.6,l:.35,c:s.mine?'#6ae0ee':'#8a9fcc',s:1,fly:1});
    if(s.mine){for(const f of G.foes)if(alive(f)&&!s.hitl.includes(f)&&hyp(f.x-s.x,f.z-s.z)<.5*Math.max(1,f.sz)){s.hitl.push(f);hitFoe(f,s.dmg,s.vx,s.vz,s.knock);if(s.pierce-->0)continue;end=true;break;}
      if(end&&s.splash){burst(s.x,s.y,s.z,'#6ae0ee',20,5);G.fx.push({k:'boom',x:s.x,z:s.z,y:s.y,t:0});noise(.2,.4,260);for(const f of G.foes)if(!s.hitl.includes(f)&&hyp(f.x-s.x,f.z-s.z)<s.splash)hitFoe(f,1,f.x-s.x,f.z-s.z,s.knock);}}
    else if(hyp(p.x-s.x,p.z-s.z)<.42&&hurt(s.dmg,s.why))end=true; if(end){s.gone=true;if(!s.splash)burst(s.x,s.y,s.z,'#e8d7ac',4,2);}} drop(G.shots);
  for(const r of G.rings){r.r+=dt*4.8;if(r.r>.6&&Math.abs(hyp(p.x-r.x,p.z-r.z)-r.r)<.3)hurt(1,'Klokkeren');if(r.r>11)r.gone=true;} drop(G.rings);
  for(const f of G.foes)if(f.st=='dead'&&f.t<=0||f.st=='fall'&&f.y<-9)f.gone=true; drop(G.foes);
  if(!G.open&&G.got>=F.need&&!F.T.boss){G.open=true;R.addLight({x:F.gate.i+.7,y:1.1,z:F.gate.j+.7,i:.95,r:4.6,s:1});say('Porten er åpen','');SFX.bell();hud();}
  if(G.open&&hyp(p.x-F.gate.i,p.z-F.gate.j)<.62&&!G.over&&G.mode=='play')finish(false); }
const drop=l=>{for(let i=l.length-1;i>=0;i--)if(l[i].gone)l.splice(i,1);};
function got(){G.got++;hud();}

/* ---------- bildet ---------- */
const C={}; const col=h=>C[h]||(C[h]=R.hex(h)); const FL=['#fffbe0','#ffd36a','#e0702c'].map(col), KEY=['.###.....','#...#....','#...#####','#...#.#.#','.###..#.#'];
function anim(f){ const s=f.sheet,t=G.t+f.ph; if(f.st=='pile')return R.frame(s,'die',f.dir,f.dt?Math.floor(f.dt*14):5); if(f.st=='rise'&&R.has(s,'die'))return R.frame(s,'die',f.dir,Math.floor(f.t/.7*6)); if(f.st=='dead'&&R.has(s,'die'))return R.frame(s,'die',f.dir,Math.floor((1-f.t/(f.type=='klokkeren'?1.5:.5))*7));
  if(f.st=='wind')return R.frame(s,'atk',f.dir,Math.min(3,Math.floor((1-f.t/f.wl)*4.6))); if(f.st=='leap')return R.frame(s,'atk',f.dir,5); if(f.atk>0)return R.frame(s,'atk',f.dir,4+Math.floor((1-f.atk)*4)); if(f.mv)return R.frame(s,'walk',f.dir,Math.floor(t*(f.type=='druknet'?5:7.5)*Math.max(.7,f.D.speed/2.2))%6); return R.frame(s,'idle',f.dir,Math.floor(t*3.2)%4); }
function panim(p){ const s=p.cls; if(p.dash>0)return R.frame(s,'roll',p.dir,Math.floor((1-p.dash/DASH.time)*8)); if(p.hit>0){const a=s=='warrior'&&p.combo?'atk'+p.combo:'atk';return R.frame(s,a,p.dir,3+Math.floor((1-p.hit)*7));} if(p.mv>.25)return R.frame(s,'walk',p.dir,Math.floor(G.t*10.5)%8); return R.frame(s,'idle',p.dir,Math.floor(G.t*3)%4); }
function tele(f){ const w=1-f.t/f.wl,m=f.move,h=f.safe?.h||0,c=Math.cos(f.dir),s=Math.sin(f.dir),red=R.RED,B=R.bay,ch=(X,Y,k)=>B[(Y&3)*4+(X&3)]+.47<k;
  if(m=='hugg'){const r=f.reach+.28;R.ground(f.x,f.z,h,r,(a,b,X,Y)=>{const d=hyp(a,b);if(d>r)return 0;const u=(a*s+b*c)/(d||1);if(u<.41)return 0;if(d>r-.06||u<.41+.05/Math.max(.3,d))return[red,2];return d<r*w?[red,1]:ch(X,Y,.3)?[red,1]:0;});}
  else if(m=='skudd'||m=='sprang'){const L=m=='skudd'?7:3.9,W=m=='skudd'?.07:.36;R.ground(f.x+s*L/2,f.z+c*L/2,h,L/2+.4,(a,b,X,Y)=>{a+=s*L/2;b+=c*L/2;const u=a*s+b*c,v=Math.abs(a*c-b*s);if(u<.35||u>L||v>W)return 0;if(m=='skudd')return u<L*w?[red,2]:ch(X,Y,.4)?[red,1]:0;return v>W-.05||u>L-.07?[red,2]:u<L*w?[red,1]:ch(X,Y,.3)?[red,1]:0;});}
  else{const r=m=='bølge'?2.3:1.4;R.ground(f.x,f.z,h,r,(a,b,X,Y)=>{const d=hyp(a,b);return d>r?0:d>r-.07?[red,2]:d<r*w?[red,1]:ch(X,Y,.3)?[red,1]:0;});} }
function effect(e,dt){ e.t+=dt; const q=e.t/(e.k=='boom'?.28:.2); if(q>=1){e.gone=true;return;}
  if(e.k=='boom'){const r=.3+q*1.2;R.ground(e.x,e.z,0,r,(a,b)=>{const d=hyp(a,b);return d>r?0:d>r-.12*(1.4-q)?[R.ramps.arc[q<.5?4:2],2]:q<.35?[R.ramps.arc[2],1]:0;});return;}
  const Rm=e.heavy?2.0:1.6,hd=lerp(-1.1,1.55,Math.min(1,q*1.7)),tl=1.9*(1-q*.6); R.ground(e.x,e.z,0,Rm,(a,b)=>{const r=hyp(a,b);if(r>Rm)return 0;let an=wrap(Math.atan2(a,b)-e.dir)*e.side;const k=(hd-an)/tl;if(k<0||k>1)return 0;const w=.72*Math.pow(1-k,.7)*(1-q*.6);if(r<Rm-w)return 0;return[r>Rm-.07||k<.15?FL[0]:r>Rm-.16?FL[1]:e.heavy?R.RED:FL[2],2];},e.y); }
function draw(dt){ const p=G.p,F=G.F,menu=G.mode=='menu',ts=G.t;
  const q=menu?1:1-Math.exp(-dt*7);let tx=p.x,tz=p.z;if(!menu&&mouse.used&&!touch){const mx=mouse.x*2-1,my=1-mouse.y*2;tx+=(mx-my)*.7;tz+=(-mx-my)*.7;} const B=G.bossF;if(B&&alive(B)&&hyp(B.x-p.x,B.z-p.z)<10){tx+=(B.x-p.x)*.3-.6;tz+=(B.z-p.z)*.3-.6;} look.x=lerp(look.x,tx,q);look.z=lerp(look.z,tz,q);look.y=lerp(look.y,p.y+.7,q);
  G.shake=Math.max(0,G.shake-dt*1.8);const sh=()=>Math.round((Math.random()-.5)*G.shake*22); R.begin(look.x,look.y,look.z,menu?(R.VW>R.VH?-R.VW*.21:0):sh(),menu?(R.VW>R.VH?-14:R.VH*.27):sh());
  for(const c of F.cells)if(c&&c.out){if(c.crack>0)R.fallTile(c,c.crack<1.1?Math.sin(ts*50+c.i*3)*1.1:0);else if(c.crack<-4.6)R.fallTile(c,(1-(-c.crack-4.6)/.5)*22);else R.fallTile(c,Math.pow(-c.crack*13,1.8));}
  const hy=x=>cell(x.x,x.z)?.h??0; if(!menu){ for(const f of G.foes)if(alive(f)&&f.st!='pile')R.shadow(f.x,f.z,hy(f),.36*f.sz);if(!G.over)R.shadow(p.x,p.z,hy(p),.36);
    for(const l of G.lights){if(l.on)continue;const r=1.25,pu=.05*Math.sin(ts*4);R.ground(l.x,l.z,l.h,r+.1,(a,b,X,Y)=>{const d=hyp(a,b);if(d<r+pu&&d>r-.07+pu)return[FL[1],2];return l.v>0&&d<r*l.v&&((X+Y)&1)?[FL[1],1]:0;});}
    for(const f of G.foes)if(f.st=='wind'&&!G.over)tele(f);
    for(const r of G.rings)if(r.r>.3)R.ground(r.x,r.z,0,r.r+.1,(a,b)=>{const d=hyp(a,b)-r.r;return d>.1||d<-.42?0:d>-.04?[FL[0],2]:d>-.18?[FL[1],2]:[FL[2],1];}); }
  if(!F.T.boss)R.portal(F.gate,ts,G.open||menu);
  if(!menu){ for(const f of G.foes){const g=f.type=='gjenferd',bone=R.has(f.sheet,'die');if(f.st=='pile')f.dt=(f.dt||0)+dt;else f.dt=0;let dis=0;if(f.st=='dead')dis=bone?(f.type=='klokkeren'?clamp(.6-f.t,0,1)*1.6:f.t<.12?.6:0):1-f.t/.5;else if(f.st=='rise'&&!bone)dis=f.t/.7;
      const w=f.st=='wind'?1-f.t/f.wl:0; R.actor(f.sheet,anim(f),f.x,f.y+(g?.12+Math.sin(ts*3+f.ph)*.05:0),f.z,{dis,flash:f.flash>0?R.WHITE:0,rim:w>.45&&Math.floor(ts*14)%2?R.RED:0,fade:g,ghost:f.type=='minne'}); if(f.type=='minne'&&alive(f)&&Math.random()<dt*9)G.bits.push({x:f.x+(Math.random()-.5)*.6,y:.3,z:f.z+(Math.random()-.5)*.6,vx:0,vz:0,vy:.9,l:.9,c:'#8df0cc',s:1,fly:1}); }
    if(!G.over){const cc=col(CLASSES[p.cls].color); if(p.dash>0)for(const k of[.55,.3])R.actor(p.cls,panim(p),lerp(p.x,p.fx,k),p.y,lerp(p.z,p.fz,k),{half:cc}); const bl=p.inv>0&&p.inv<.9&&Math.floor(ts*16)%2; R.actor(p.cls,panim(p),p.x,p.y+(p.dash>0?.12:0),p.z,bl&&p.inv<.78?{half:cc}:{xray:cc,flash:bl?R.WHITE:0});}
  }
  R.flames.forEach((f,i)=>{if(!(f.c&&f.c.out))R.flame(f.x,f.y,f.z,f.s,ts,i);}); for(const l of G.lights)if(l.on||l.v>.15)R.flame(l.x,l.h+.86,l.z,l.on?1.6:.4+l.v,ts,l.x);
  for(const s of G.souls){const y=(cell(s.x,s.z)?.h||0)+.5+Math.sin(ts*4+s.x)*.1;if(s.key){R.glow(s.x,y+.25,s.z,11,col('#f8dc72'));const [X,Y]=R.scr(s.x,y+.35,s.z);KEY.forEach((r,b)=>[...r].forEach((c,a)=>{if(c=='#'){R.px(X-4+a,Y-1+b,col('#7c4c26'));R.px(X-4+a,Y-2+b,col('#f8dc72'));}}));}else{R.glow(s.x,y+.12,s.z,6,col('#3cc4ae'));R.flame(s.x,y,s.z,.75,ts+s.x,2,'soul');}}
  for(const s of G.shots){ if(s.kind=='wizard'){R.glow(s.x,s.y,s.z,11,R.ramps[s.mine?'arc':'ghost'][2]);R.orb(s.x,s.y,s.z,s.mine?4:3,s.mine?'arc':'ghost');}
    else{const a=s.kind=='bein'?ts*16:0,l=s.kind=='bein'?.2:.36,A=[s.x+Math.sin(s.dir+a)*l,s.z+Math.cos(s.dir+a)*l],B=[s.x-Math.sin(s.dir+a)*l,s.z-Math.cos(s.dir+a)*l],z=R.zOf(s.x,s.y,s.z)-.3,a0=R.scr(B[0],s.y,B[1]),a1=R.scr(A[0],s.y,A[1]);if(!s.mine)R.glow(s.x,s.y,s.z,8,R.RED);R.line([a0[0],a0[1]+1],[a1[0],a1[1]+1],R.INK,z);const bo=s.kind=='bein';R.line(a0,a1,t=>bo?col(t<.15||t>.85?'#fbf3d6':'#cdb388'):t>.8?col('#fbf7e6'):t<.28?col('#db5033'):col('#c2955f'),z);} }
  for(const e of G.fx)effect(e,dt); drop(G.fx);
  G.bits=G.bits.filter(b=>(b.l-=dt)>0); for(const b of G.bits){if(!b.fly)b.vy-=dt*12;b.x+=b.vx*dt;b.y+=b.vy*dt;b.z+=b.vz*dt;if(!b.fly&&b.y<.03&&cell(b.x,b.z)&&b.y>-.4){b.y=.03;b.vy*=-.35;b.vx*=.7;b.vz*=.7;}const [X,Y]=R.scr(b.x,b.y,b.z),z=R.zOf(b.x,b.y,b.z)-.1,c=col(b.c);R.px(X,Y,c,z);if(b.s>1.1&&b.l>.15){R.px(X+1,Y,c,z);R.px(X,Y+1,R.half(c,R.INK),z);}}
  if(G.water!==null)R.water(G.water,ts);
  if(G.dark&&!menu)R.dark(p.x,p.y+.7,p.z,3.4,G.shots.filter(s=>s.kind=='wizard').slice(0,4).map(s=>[s.x,s.y,s.z,1.8]).concat(G.open?[[F.gate.i,1,F.gate.j,3]]:[]));
  R.eyes();
  motes(dt,F); const tg=!menu&&target(); if(G.mode=='play'&&tg&&!G.over&&hyp(tg[0]-p.x,tg[1]-p.z)>3.5){const a=Math.atan2(tg[0]-p.x,tg[1]-p.z),s=Math.sin(a),c=Math.cos(a),cx=p.x+s*1.0,cz=p.z+c*1.0,cc=G.open?R.ramps.soul[3]:FL[1];R.ground(cx,cz,hy(p),.26,(x,z)=>{const u=x*s+z*c,v=Math.abs(x*c-z*s);return u>-.13&&u<.2&&v<(.2-u)*.62?[v>(.2-u)*.62-.06||u<-.08?R.INK:cc,2]:0;});}
  if(menu){const wide=R.VW>R.VH;R.dim(5,wide);const X=wide?Math.round(R.VW*.71):R.VW>>1,Y=wide?Math.round(R.VH*.5+74):Math.round(R.VH*.36);R.portrait(save.cls,Math.floor(ts*5)%6,X,Y,ts);}
  G.red=Math.max(0,(G.red||0)-dt*2.5); R.vig(G.red); R.end(); }
const mo=[...Array(46)].map(()=>[Math.random(),Math.random(),.3+Math.random()]); function motes(dt,F){const c=col(F.T.mote),d=R.half(c,R.INK);mo.forEach((m,i)=>{m[1]-=dt*m[2]*.035;if(m[1]<0){m[1]=1;m[0]=Math.random();}const X=((Math.floor(m[0]*R.VW+Math.sin(G.t*.6+i)*4-look.x*24+look.z*24)%R.VW)+R.VW)%R.VW,Y=((Math.floor(m[1]*R.VH-(look.x+look.z)*12)%R.VH)+R.VH)%R.VH;R.px(X,Y,i%3?d:c);});}
function target(){ const F=G.F,p=G.p,by=l=>l.map(q=>[q.x,q.z,hyp(q.x-p.x,q.z-p.z)]).sort((a,b)=>a[2]-b[2])[0]; if(G.open)return[F.gate.i,F.gate.j]; const g=F.spec.goal; if(g=='lys')return by(G.lights.filter(l=>!l.on)); if(g=='nokkel')return by(G.foes.filter(f=>f.type=='vokter'&&alive(f)))||by(G.souls.filter(s=>s.key)); if(g=='boss')return by(G.foes.filter(f=>f.type=='klokkeren'&&alive(f))); return by(G.foes.filter(alive)); }
function step(dt){ if(G.mode=='pause')return; if(G.stop>0){G.stop-=dt;return;} G.t+=dt;
  if(G.mode=='play'){ if(G.run)G.run.time+=dt; if((fieldT-=dt)<0){fieldT=.25;field();} player(dt);for(const f of G.foes)foe(f,dt);world(dt);
    if(G.bossF){$('boss').querySelector('i').style.width=clamp(G.bossF.hp/G.bossF.max*100,0,100)+'%';}
    if(G.win&&!G.over&&(G.win-=dt)<=0){G.win=0;finish(true);return;}
    if(G.over){G.over-=dt;if(G.over<=0){G.over=0;die();}} }
  else if(G.mode=='menu'){G.p.hit=Math.max(0,G.p.hit-dt*3);G.p.y=G.F.start.h;if(G.t%4.2<dt){G.p.hit=1;G.p.side=-1;}for(const f of G.foes)f.t-=dt;} }
let lastT=0; function loop(t){ const dt=Math.min(.033,(t-lastT)/1000||.016);lastT=t; if(!G.auto){step(dt);draw(G.mode=='pause'?0:dt);} requestAnimationFrame(loop); }
function size(){ const d=devicePixelRatio||1,w=innerWidth*d,h=innerHeight*d,s=Math.max(1,Math.round((w>h?Math.min(w/500,h/280):Math.min(w/225,h/400))+.1));R.size(Math.ceil(w/s),Math.ceil(h/s));canvas.style.width=R.VW*s/d+'px';canvas.style.height=R.VH*s/d+'px';const u=Math.max(Math.ceil(s*.6),Math.round(1.9*d));document.documentElement.style.setProperty('--u',u/d+'px'); }
addEventListener('resize',()=>{size();if(G.ready)draw(0);});

/* ---------- runden ---------- */
function setHero(cls){ const C=CLASSES[cls]; G.p={...(G.p||{x:0,z:0,y:0}),cls,hp:C.hp,max:C.hp,cd:0,dcd:0,inv:0,dash:0,dir:Math.PI/4,combo:0,last:-9,hit:0,side:1,mv:0,soul:0,lx:0,lz:0}; }
function begin(run,hp){ AC=AC||(self.AudioContext?new AudioContext():null); $('menu').hidden=$('end').hidden=$('pause').hidden=true; $('hud').hidden=$('bPause').hidden=false; $('touch').hidden=!touch; setHero(run.cls); if(hp)G.p.hp=hp; G.run=run; G.over=0;G.mode='play'; $('tower').innerHTML=run.plan.map(()=>'<b></b>').join(''); enter(); }
function enter(){ const s=G.run.plan[G.run.i]; loadFloor({...s,run:!G.run.lab}); G.bossF=G.foes.find(f=>f.type=='klokkeren')||null; $('boss').hidden=!G.bossF; const T=THEMES[s.theme]; say(T.name,T.text); const g=G.foes.find(f=>f.type=='minne'); if(g)setTimeout(()=>G.mode=='play'&&g.st!='dead'&&say('Du døde her','Skjelettet ditt går fortsatt omkring. Slå det, så får du livet tilbake.'),4200); }
const newRun=(loop=0)=>({cls:save.cls,seed:Math.random()*1e9|0,loop,i:0,time:0,kills:{},dealt:0,plan:null}); const start=(loop=0)=>{const r=newRun(loop);r.plan=planRun(r.seed,loop);begin(r);};
function finish(boss){ const r=G.run; if(r.lab||boss){ if(!r.lab){record(true);} return over(true); } r.i++; G.p.hp=Math.min(G.p.max,G.p.hp+2); enter(); }
function record(win){ const r=G.run,s=save.stats; s.runs++;if(win)s.wins++;s.time+=r.time;const h=r.loop*5+r.i+1;s.best=Math.max(s.best,h);inc(s.byClass,r.cls);for(const k in r.kills)inc(s.kills,k,r.kills[k]);if(!win)inc(s.deaths,G.cause||'Ukjent');s.log=[{date:new Date().toISOString(),cls:r.cls,seed:r.seed,loop:r.loop,floor:r.i+1,theme:r.plan[r.i].theme,win,time:Math.round(r.time),kills:r.kills,dealt:r.dealt,pushed:r.pushed||0,cause:win?null:G.cause},...s.log].slice(0,100);store(); }
function die(){ if(!G.run.lab){save.ghost={depth:Math.min(3,G.run.i),cls:G.run.cls};record(false);} over(false); }
const mmss=t=>`${Math.floor(t/60)}:${String(Math.floor(t%60)).padStart(2,'0')}`, sum=o=>Object.values(o).reduce((a,b)=>a+b,0);
function over(win){ const r=G.run; G.mode='end'; $('card').classList.remove('on'); $('end').hidden=false;$('touch').hidden=$('bPause').hidden=true; const e=$('end'); e.querySelector('h1').textContent=r.lab?(win?'Etasjen er klar':'Du falt'):win?'Klokken tier':'Tårnet tok deg';
  e.querySelector('p').textContent=(win?(r.lab?'':'For et øyeblikk ser du morgenen. Så bygger tårnet seg om, og lovene bytter etasje. '):`Felt av ${G.cause} i ${THEMES[r.plan[r.i].theme].name}. `+(r.lab?'':'Skjelettet ditt blir igjen der. '))+`${sum(r.kills)} felt, ${mmss(r.time)}.`;
  $('bAgain').textContent=win&&!r.lab?'Stig videre':'Prøv igjen'; G.again=()=>r.lab?begin({...r,i:0,time:0,kills:{},plan:[{...r.plan[0],seed:Math.random()*1e9|0}]}):start(win?r.loop+1:0); $('bAgain').focus(); }
function menu(){ G.mode='menu';G.run=null;G.over=0;for(const i of['hud','end','pause','touch','bPause'])$(i).hidden=true;$('menu').hidden=false;$('card').classList.remove('on'); pick(save.cls); loadFloor({theme:'krypt',rules:[],goal:'sjeler',layout:'stjerne',seed:4,depth:0,loop:0}); G.p.dir=Math.PI/4+.25; stats(); }
function pick(c){ save.cls=c;store();setHero(c);if(G.F){G.p.x=G.F.start.i;G.p.z=G.F.start.j;} G.p.dir=Math.PI/4+.25;G.p.hit=1;G.p.side=-1; for(const b of $('cls').children)b.setAttribute('aria-checked',b.dataset.c==c); const C=CLASSES[c];$('cinfo').textContent=`${C.text} ${C.hp} liv.`; }
function stats(){ const s=save.stats,top=o=>Object.entries(o).sort((a,b)=>b[1]-a[1])[0]; const rows=[['Runder',s.runs],['Klokkeren felt',s.wins],['Høyeste etasje',s.best||'–'],['Fiender felt',sum(s.kills)],['Tid i tårnet',mmss(s.time)],['Vanligste død',top(s.deaths)?.[0]||'–'],['Mest brukt',top(s.byClass)?CLASSES[top(s.byClass)[0]].name:'–']]; $('stats').innerHTML='<table>'+rows.map(()=>'<tr><td></td><td></td></tr>').join('')+'</table>';[...$('stats').querySelectorAll('tr')].forEach((r,i)=>{r.cells[0].textContent=rows[i][0];r.cells[1].textContent=rows[i][1];}); }
let sayT; function say(a,b){ const c=$('card');c.children[0].textContent=a;c.children[1].textContent=b;c.classList.add('on');clearTimeout(sayT);sayT=setTimeout(()=>c.classList.remove('on'),b?3300:1500); }
function hud(){ const F=G.F,p=G.p,r=G.run; if(!r)return; $('fname').textContent=F.T.name; $('hp').innerHTML=[...Array(p.max)].map((_,i)=>`<i class="${i<p.hp?'':'off'}"></i>`).join(''); $('hp').setAttribute('aria-label',`${p.hp} av ${p.max} liv`);
  $('goal').textContent=G.open?'Gå gjennom porten':GOALS[F.spec.goal]+(F.need>1?` ${Math.min(G.got,F.need)}/${F.need}`:''); $('rule').textContent=F.spec.rules.map(k=>RULES[k].text).join(' '); [...$('tower').children].forEach((b,i)=>{b.className=i==r.i?'now':i<r.i?'done':'';b.style.setProperty('--c',THEMES[r.plan[i].theme].flame);}); }
function pause(on){ if(on&&G.mode=='play'){G.mode='pause';$('pause').hidden=false;$('bRes').focus();}else if(!on&&G.mode=='pause'){G.mode='play';$('pause').hidden=true;$('bRes').blur();} }

/* ---------- styring ---------- */
addEventListener('keydown',e=>{ if(e.target.tagName=='SELECT')return; if(e.code=='Escape'||e.code=='KeyP'){pause(G.mode=='play');return;} if(G.mode!='play')return; if(/^(Arrow|Space|Shift)/.test(e.code))e.preventDefault(); keys[e.code]=true;if(/^Arrow|Key[WASD]|Space/.test(e.code)&&e.code=='Space')mouse.used=false; if(e.code.startsWith('Shift')&&!e.repeat)dash(); });
addEventListener('keyup',e=>keys[e.code]=false); addEventListener('blur',()=>{for(const k in keys)keys[k]=false;mouse.down=false;pause(true);});
canvas.addEventListener('pointermove',e=>{ if(e.pointerType=='mouse'){mouse.x=e.clientX/innerWidth;mouse.y=e.clientY/innerHeight;mouse.used=true;} else if(e.pointerId==stick.id){let x=e.clientX-stick.ox,y=e.clientY-stick.oy;const l=Math.max(1,hyp(x,y)/46);x/=l;y/=l;stick.x=x/46;stick.z=-y/46;$('stick').firstChild.style.transform=`translate(${x}px,${y}px)`;} });
canvas.addEventListener('pointerdown',e=>{ if(e.pointerType=='mouse'){if(G.mode!='play')return;mouse.used=true;if(e.button==2)dash();else mouse.down=true;} else if(stick.id==null){stick.id=e.pointerId;stick.ox=e.clientX;stick.oy=e.clientY;stick.x=stick.z=0;canvas.setPointerCapture(e.pointerId);$('stick').hidden=false;$('stick').style.left=e.clientX+'px';$('stick').style.top=e.clientY+'px';$('stick').firstChild.style.transform='';} });
for(const n of['pointerup','pointercancel'])addEventListener(n,e=>{mouse.down=false;if(e.pointerId==stick.id){stick.id=null;$('stick').hidden=true;}}); addEventListener('contextmenu',e=>e.preventDefault());
$('bHit').addEventListener('pointerdown',()=>keys.hit=true);for(const n of['pointerup','pointercancel','pointerleave'])$('bHit').addEventListener(n,()=>keys.hit=false);$('bDash').addEventListener('pointerdown',dash);
$('cls').innerHTML=Object.entries(CLASSES).map(([k,c])=>`<button role="radio" data-c="${k}" style="--c:${c.color}">${c.name}<small>${c.weapon}</small></button>`).join('');$('cls').addEventListener('click',e=>{const b=e.target.closest('button');if(b)pick(b.dataset.c);});
$('bStart').onclick=()=>start(0);$('bAgain').onclick=()=>G.again();$('bHome').onclick=$('bQuit').onclick=menu;$('bRes').onclick=()=>pause(false);$('bPause').onclick=()=>pause(true);$('bMute').onclick=e=>{mute=!mute;e.target.textContent=mute?'Lyd av':'Lyd på';e.target.setAttribute('aria-pressed',mute);e.target.blur();};
const opt=(id,l)=>$(id).innerHTML=l.map(([v,n])=>`<option value="${v}">${n}</option>`).join(''); opt('sT',Object.entries(THEMES).filter(([k])=>k!='klokke').map(([k,t])=>[k,t.name]));opt('sR',[...Object.entries(RULES).map(([k,r])=>[k,r.name]),['','Ingen']]);opt('sO',Object.entries(GOALS).filter(([k])=>k!='boss'));opt('sL',[['','Tilfeldig'],...Object.entries(LAYOUTS).map(([k,l])=>[k,l.name])]);
$('bLab').onclick=()=>begin({cls:save.cls,lab:true,seed:0,loop:0,i:0,time:0,kills:{},plan:[{theme:$('sT').value,rules:$('sR').value?[$('sR').value]:[],goal:$('sO').value,layout:$('sL').value||undefined,seed:Math.random()*1e9|0,depth:1,loop:0}]});

Object.assign(G,{step,draw,begin,start,menu,enter,loadFloor,spawn,setHero,attack,dash,hitFoe,save,alive,target,flood:()=>dist,cell,free,stand,CLASSES});
const HEART=['.##.##.','#ab#aa#','#baaaa#','#aaaac#','.#aac#.','..#c#..','...#...'],icon=m=>{const c=document.createElement('canvas');c.width=c.height=7;const x=c.getContext('2d');HEART.forEach((l,b)=>[...l].forEach((k,a)=>{if(m[k]){x.fillStyle=m[k];x.fillRect(a,b,1,1);}}));return`url(${c.toDataURL()})`;};
document.documentElement.style.setProperty('--full',icon({'#':'#1a0710',a:'#d8322c',b:'#ffb08a',c:'#8c1828'}));document.documentElement.style.setProperty('--tom',icon({'#':'#6b5468',a:'#1a0f1c',b:'#1a0f1c',c:'#1a0f1c'}));
const boot=d=>{if(d&&d.run&&d.run.plan)begin(d.run,d.hp);}; const hot=self.claude&&self.claude.hot; if(hot&&hot.snapshot)hot.snapshot(()=>G.mode=='play'&&!G.over||G.mode=='pause'?{run:G.run,hp:G.p.hp}:{});
size(); R.load(k=>$('bar').style.width=k*100+'%').then(()=>{ $('load').hidden=true; menu(); G.ready=true; if(hot){if(hot.ready)hot.ready(boot);else boot(hot.data||{});} requestAnimationFrame(loop); });
}
