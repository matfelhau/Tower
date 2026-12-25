/* SPILLET: løkke, kamp, lover, kamera og grensesnitt. */
{
const $=i=>document.getElementById(i), V=THREE.Vector3, hyp=Math.hypot, clamp=(v,a,b)=>Math.max(a,Math.min(b,v)), lerp=(a,b,t)=>a+(b-a)*t;
const calm=matchMedia('(prefers-reduced-motion:reduce)').matches, touch=matchMedia('(pointer:coarse)').matches;
const canvas=$('c'), ren=new THREE.WebGLRenderer({canvas,antialias:true,preserveDrawingBuffer:!!self.__test}); ren.shadowMap.enabled=true; ren.shadowMap.type=THREE.PCFSoftShadowMap;
const scene=new THREE.Scene(), cam=new THREE.OrthographicCamera(-1,1,1,-1,.1,90), look=new V();
const hemi=new THREE.HemisphereLight('#fff','#000',1), sun=new THREE.DirectionalLight('#fff',1), pool=[...Array(5)].map(()=>new THREE.PointLight('#fff',0,7,1.4)), pl=new THREE.PointLight('#ffd9a0',0,6,1.3);
sun.castShadow=true; sun.shadow.mapSize.set(1536,1536); Object.assign(sun.shadow.camera,{left:-13,right:13,top:13,bottom:-13,near:1,far:50}); sun.shadow.bias=-.0008; sun.shadow.normalBias=.03;
scene.add(hemi,sun,sun.target,pl,...pool);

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
const G=self.G={mode:'menu',run:null,F:null,p:null,foes:[],shots:[],souls:[],lights:[],rings:[],bits:[],t:0,stop:0,shake:0,view:7,look};
const keys={}, stick={x:0,z:0,id:null}, mouse={x:0,y:0,down:false,used:false}, ray=new THREE.Raycaster(), plane=new THREE.Plane(new V(0,1,0),-.6);
const cell=(x,z)=>{const n=at(Math.round(x),Math.round(z));return n<0?null:G.F.cells[n];};
const free=c=>!!c&&!c.solid&&!c.hole;
const stand=(x,z,r=.26)=>free(cell(x-r,z-r))&&free(cell(x+r,z-r))&&free(cell(x-r,z+r))&&free(cell(x+r,z+r));
const wallAt=(x,z)=>G.wallSet.has(at(Math.round(x),Math.round(z)))||!!cell(x,z)?.solid;
const has=r=>G.F.spec.rules.includes(r);

/* ---------- bygg etasjen ---------- */
const o3=new THREE.Object3D(); let floorG=null, blocks, water, flames=[], emitters=[], compass, motes;
const sectorG=(arc)=>{const g=new THREE.CircleGeometry(1,24,-arc,arc*2);g.rotateX(-Math.PI/2);g.rotateY(-Math.PI/2);return g;};
const TEL={hugg:sectorG(1.05),ring:sectorG(Math.PI),linje:(()=>{const g=new THREE.PlaneGeometry(1,1);g.rotateX(-Math.PI/2);g.translate(0,0,.5);return g;})()};
const cubeG=new THREE.BoxGeometry(.1,.1,.1), sparks=new THREE.InstancedMesh(cubeG,new THREE.MeshBasicMaterial(),220); sparks.frustumCulled=false; sparks.setColorAt(0,new THREE.Color()); scene.add(sparks);
const flat=(geo,color,op)=>{const m=new THREE.Mesh(geo,new THREE.MeshBasicMaterial({color,transparent:true,opacity:op,depthWrite:false,side:THREE.DoubleSide}));m.renderOrder=2;return m;};
function clearFloor(){ for(const f of G.foes)scene.remove(f.o.g,f.tel); for(const s of [...G.shots,...G.souls,...G.rings])scene.remove(s.m); if(floorG){scene.remove(floorG);floorG.traverse(m=>{if(m.isInstancedMesh)m.dispose();});} G.foes=[];G.shots=[];G.souls=[];G.rings=[];G.bits=[];emitters=[];flames=[]; }
function loadFloor(spec){ clearFloor(); const F=G.F=buildFloor(spec),T=F.T; floorG=new THREE.Group();scene.add(floorG); G.got=0;G.open=false;G.ft=0;G.key=null;G.tideN=0;G.win=0;
  scene.background=new THREE.Color(T.bg); const dark=spec.rules.includes('morke');
  hemi.color.set(T.sky);hemi.groundColor.set(T.ground);hemi.intensity=T.amb*(dark?.42:1)*1.5;sun.color.set(T.sun);sun.intensity=T.sunI*(dark?.3:1)*1.25;pl.intensity=dark?9:4; G.dark=dark;
  const mat=deepMat(T.bg),wmat=deepMat(T.bg,{},true),pmat=deepMat(T.bg,{vertexColors:true,side:THREE.DoubleSide},true),dmat=deepMat(T.bg,{vertexColors:true,side:THREE.DoubleSide}); const box=new THREE.BoxGeometry(.965,6,.965);
  const list=F.cells.filter(Boolean); blocks=new THREE.InstancedMesh(box,mat,list.length); blocks.frustumCulled=false;blocks.receiveShadow=true;blocks.castShadow=false; const c=new THREE.Color(),R=RNG(spec.seed);
  list.forEach((q,i)=>{q.n=i;q.y=q.h+(R()-.5)*.045;o3.position.set(q.i,q.y-3,q.j);o3.rotation.set(0,0,0);o3.scale.setScalar(1);o3.updateMatrix();blocks.setMatrixAt(i,o3.matrix);c.set(R.pick(T.floor)).multiplyScalar(.9+R()*.16);if(q.corr)c.multiplyScalar(.86);blocks.setColorAt(i,c);}); floorG.add(blocks);
  G.wallSet=new Set(F.walls.map(w=>at(w.i,w.j))); const wl=new THREE.InstancedMesh(box,wmat,F.walls.length||1); wl.count=F.walls.length;wl.frustumCulled=false;wl.receiveShadow=true;
  F.walls.forEach((w,i)=>{o3.position.set(w.i,w.h-4.2,w.j);o3.scale.set(1.03,1.4,1.03);o3.updateMatrix();wl.setMatrixAt(i,o3.matrix);c.set(T.wall).multiplyScalar(.88+R()*.24);wl.setColorAt(i,c);}); floorG.add(wl);
  const D=DECOR[T.decor], wd=[]; let k=0; for(const w of F.walls){ if(w.fx==w.fz)continue; k++; const p=w.fx?[w.i+.5,0,w.j]:[w.i,0,w.j+.5],a=w.fx?Math.PI/2:0;
    if(k%9==4){ const f=glow(T.flame,1.25,.95);f.position.set(p[0]+(w.fx?.16:0),1.25,p[2]+(w.fz?.16:0));floorG.add(f);flames.push(f);emitters.push({x:f.position.x,y:1.4,z:f.position.z,c:T.flame,i:dark?2:7}); wd.t=wd.t||[];wd.t.push({p:[p[0],0,p[2]],a}); }
    else if(k%D.every==0&&w.h>1.6)wd.push({p,a}); }
  inst(floorG,D.wall(),pmat,wd,false); inst(floorG,merge([['box','#2b1a18',[0,.95,.1],[.08,.34,.08],[.35,0,0]],['tap','#c08a4a',[0,1.12,.16],[.2,.12,.2],[Math.PI,0,0]]]),pmat,wd.t||[],false);
  inst(floorG,D.pillar(),pmat,list.filter(q=>q.solid).map(q=>({p:[q.i,q.h,q.j],a:R.int(0,3)*Math.PI/2})));
  D.floor.forEach((mk,i)=>inst(floorG,mk(),dmat,F.decor.filter(d=>Math.floor(d.v*D.floor.length)==i&&!(spec.rules.includes('rasgulv')&&!d.c.keep)).map(d=>({p:[d.c.i+d.x,d.c.h,d.c.j+d.z],a:d.a}))));
  water=null; if(spec.rules.includes('tidevann')){water=new THREE.Mesh(new THREE.PlaneGeometry(120,120),new THREE.MeshLambertMaterial({color:'#1fa39b',transparent:true,opacity:.62,emissive:'#07504f'}));water.rotation.x=-Math.PI/2;water.position.set(24,-1,24);floorG.add(water);}
  // porten
  const g=F.gate, a=new THREE.Group(); const stone=merge([['box',T.wall,[-.72,.9,0],[.3,1.8,.36]],['box',T.wall,[.72,.9,0],[.3,1.8,.36]],['box',T.wall,[0,1.95,0],[1.95,.34,.42]],...skull(2.25,1.3,0,.08)]); const sm=new THREE.Mesh(stone,actorMat(T.flame));sm.castShadow=true;a.add(sm);
  G.portal=flat(new THREE.PlaneGeometry(1.16,1.8),T.flame,.12);G.portal.position.y=.9;a.add(G.portal);G.pglow=glow(T.flame,3.4,0);G.pglow.position.y=1;a.add(G.pglow); a.position.set(g.i,g.h,g.j);a.rotation.y=Math.PI/4;floorG.add(a); G.gateA=a; a.visible=!T.boss;
  // sjelelys
  G.lights=F.lights.map(q=>{const l=new THREE.Group();const m=new THREE.Mesh(merge([['cyl',T.wall,[0,.14,0],[.75,.28,.75]],['tap',T.wall,[0,.5,0],[.42,.5,.42]],['tap','#d9b26a',[0,.82,0],[.62,.2,.62],[Math.PI,0,0]]]),actorMat(T.flame));m.castShadow=true;l.add(m);const f=glow(T.flame,1.9,0);f.position.y=1.15;l.add(f);
    const r=flat(new THREE.RingGeometry(.95,1.05,40),T.flame,.75);r.rotation.x=-Math.PI/2;r.position.y=.04;l.add(r);l.position.set(q.i,q.h,q.j);floorG.add(l);return{x:q.i,z:q.j,l,f,r,v:0,on:false};});
  // spiller
  G.p.x=F.start.i;G.p.z=F.start.j;G.p.y=F.start.h;G.p.safe=F.start;G.p.dash=0;G.p.inv=1.5;G.p.wet=0;G.p.o.g.rotation.y=Math.PI/4;
  for(const f of F.foes)spawn(f.type,f.c.i,f.c.j);
  if(save.ghost&&spec.run&&save.ghost.depth==spec.depth&&!T.boss){const l=F.cells.filter(q=>q&&q.room>=0&&q.room!=F.start.room&&free(q)&&!q.keep);const q=l[Math.floor(R()*l.length)];if(q)spawn('minne',q.i,q.j);}
  if(!compass){compass=flat(new THREE.CircleGeometry(.17,3),'#fff',.9);compass.rotation.order='YXZ';compass.rotation.x=-Math.PI/2;scene.add(compass);}
  if(!motes){const b=new THREE.BufferGeometry(),a=new Float32Array(420);for(let i=0;i<420;i++)a[i]=Math.random()*20-10;b.setAttribute('position',new THREE.BufferAttribute(a,3));motes=new THREE.Points(b,new THREE.PointsMaterial({size:3,sizeAttenuation:false,transparent:true,opacity:.55,map:glowTex,depthWrite:false}));motes.frustumCulled=false;scene.add(motes);} motes.material.color.set(T.mote);
  look.set(G.p.x,0,G.p.z); field(); hud(true); }

function spawn(type,x,z,rise=false){ const D=FOES[type], sz=D.size||1, gc=type=='minne'?(save.ghost?.cls||save.cls):null; const C=gc&&CLASSES[gc];
  const o=gc?makeHero(gc,true):makeActor(type,1); o.g.scale.setScalar(sz); const ranged=C&&C.kind=='skudd', ai=ranged?'skudd':D.ai;
  const tel=flat(ai=='hugg'?TEL.hugg:ai=='boss'?TEL.ring:TEL.linje,'#ff2a1c',0); scene.add(o.g,tel);
  const hp=type=='minne'||type=='klokkeren'?D.hp+(G.run?.loop||0)*8:D.hp+(G.run?.loop||0);
  const f={type,D,ai,o,tel,x,z,y:0,hp,max:hp,st:rise?'rise':'idle',t:rise?.7:Math.random()*2,kx:0,kz:0,dir:Math.random()*6.28,safe:cell(x,z),ph:Math.random()*9,reach:ranged?6.5:D.reach,shot:D.shot||8,flash:0,sz,atk:0};
  if(type=='vokter'){const k=glow('#ffd34d',.9,.95);k.position.y=1.95;o.g.add(k);f.key=k;} if(type=='minne'){const k=glow('#7f9cff',2.4,.45);k.position.y=.8;o.g.add(k);}
  G.foes.push(f); return f; }
const alive=f=>f.st!='dead'&&f.st!='fall';
let fieldT=0,dist; function field(){dist=flood(G.F.cells,cell(G.p.x,G.p.z)||G.p.safe);}

/* ---------- skade ---------- */
const col=new THREE.Color();
function burst(x,y,z,color,n=10,sp=3.5){for(let i=0;i<n;i++){if(G.bits.length>=220)G.bits.shift();const a=Math.random()*6.28,s=Math.random()*sp;G.bits.push({x,y,z,vx:Math.cos(a)*s,vz:Math.sin(a)*s,vy:1+Math.random()*sp,l:.4+Math.random()*.4,c:color,s:.6+Math.random()*1.1});}}
const kick=(s,h)=>{if(!calm)G.shake=Math.max(G.shake,s);G.stop=Math.max(G.stop,h);};
function lit(f){return G.lights.some(l=>l.on&&hyp(l.x-f.x,l.z-f.z)<3.4);}
function hitFoe(f,dmg,dx,dz,knock){ if(!alive(f)||f.st=='rise')return; const l=hyp(dx,dz)||1; if(G.lights.length&&lit(f))dmg*=2;
  if(f.st=='pile'){f.hp=0;return kill(f);} f.hp-=dmg; f.flash=.12; const w=f.type=='klokkeren'?.08:f.sz>1.3?.35:f.type=='druknet'?.6:1; f.kx=dx/l*knock*w;f.kz=dz/l*knock*w;
  burst(f.x,f.y+.8*f.sz,f.z,f.type=='druknet'?'#8fe0b0':f.type=='gjenferd'?'#c4ceff':'#f4e8cc',dmg>1?14:8); SFX.hit(); kick(dmg>1?.2:.1,dmg>1?.075:.045); if(G.run)G.run.dealt=(G.run.dealt||0)+dmg;
  if(f.st=='idle')f.st='chase'; if(f.st=='wind'&&dmg>1&&f.type!='klokkeren'&&f.type!='vokter'){f.st='rest';f.t=.5;}
  if(f.hp<=0){ if(has('gjenreis')&&(f.type=='skjelett'||f.type=='bueskytter')){f.st='pile';f.t=4.5;SFX.bone();burst(f.x,f.y+.5,f.z,'#f4e8cc',16);} else kill(f); } }
function kill(f){ f.st='dead';f.t=.35;f.tel.material.opacity=0;if(f.type!='klokkeren')burst(f.x,f.y+.6,f.z,'#f4e8cc',22,5);SFX.bone();dropped(f); }
function dropped(f){ if(G.run){inc(G.run.kills,f.type);} const at=f.safe||G.p.safe;
  if(f.type=='vokter'){const m=glow('#ffd34d',1.3,1);scene.add(m);G.souls.push({m,x:at.i,z:at.j,y:.6,key:true,t:0});}
  else if(f.type=='minne'){G.p.hp=G.p.max;save.ghost=null;store();say('Tårnet slipper minnet','Du får tilbake alt livet ditt.');SFX.bell();hud();}
  else if(f.type=='klokkeren'){G.boss=null;kick(.8,.25);SFX.bell();for(const e of G.foes)if(alive(e)&&e!=f)kill(e);burst(f.x,1.4,f.z,'#ffb14d',70,9);G.win=1.9;}
  else {const m=glow('#9ffcff',.75,.95);scene.add(m);G.souls.push({m,x:at.i+(Math.random()-.5)*.3,z:at.j+(Math.random()-.5)*.3,y:.6,t:0});} }
function hurt(n,why){ const p=G.p; if(p.inv>0||p.dash>0||G.mode!='play'||G.over||G.win)return false; p.hp-=n;p.inv=.9;SFX.hurt();kick(.35,.09);burst(p.x,p.y+.8,p.z,'#ff5038',14);$('hurt').style.opacity=.9;hud(); if(p.hp<=0){G.over=1.1;G.cause=why;p.o.g.visible=false;burst(p.x,p.y+.7,p.z,'#f4e8cc',50,6);SFX.bell();} return true; }

/* ---------- spilleren ---------- */
function aim(){ const p=G.p; if(mouse.used&&!touch){ray.setFromCamera({x:mouse.x,y:mouse.y},cam);const v=new V();if(ray.ray.intersectPlane(plane,v))return Math.atan2(v.x-p.x,v.z-p.z);}
  const R=CLASSES[p.cls].kind=='hugg'?3:CLASSES[p.cls].range; let b=null,bd=1e9; for(const f of G.foes){if(!alive(f))continue;const d=hyp(f.x-p.x,f.z-p.z);if(d>R)continue;const da=Math.abs(wrap(Math.atan2(f.x-p.x,f.z-p.z)-p.dir)),s=d+da*1.2;if(s<bd){bd=s;b=f;}} return b?Math.atan2(b.x-p.x,b.z-p.z):p.dir; }
const wrap=a=>Math.atan2(Math.sin(a),Math.cos(a));
function attack(){ const p=G.p,C=CLASSES[p.cls]; if(p.cd>0||p.dash>0||G.over)return; p.dir=aim(); p.combo=G.t-p.last<.95?(p.combo+1)%3:0; p.last=G.t; const heavy=C.kind=='hugg'&&p.combo==2; p.cd=C.cool*(heavy?1.45:1); p.hit=1; p.side=p.combo%2?-1:1; const dx=Math.sin(p.dir),dz=Math.cos(p.dir);
  if(C.kind=='hugg'){ SFX.swing(); p.lx=dx*(heavy?5:3);p.lz=dz*(heavy?5:3); slash(p,heavy);
    for(const f of G.foes){const x=f.x-p.x,z=f.z-p.z,d=hyp(x,z);if(d<C.reach+(f.sz-1)*.5+(heavy?.3:0)&&(d<.6||Math.abs(wrap(Math.atan2(x,z)-p.dir))<(heavy?1.7:C.arc)))hitFoe(f,heavy?C.heavy:C.dmg,x,z,heavy?C.heavyKnock:C.knock);}
  } else { p.cls=='wizard'?SFX.magic():SFX.shot(); shoot(p.x+dx*.55,p.z+dz*.55,p.dir,C.shot,{mine:true,dmg:C.dmg,pierce:C.pierce||0,splash:C.splash,knock:C.knock,life:C.range/C.shot,kind:p.cls}); p.lx=-dx*1.5;p.lz=-dz*1.5; } }
let slashM; function slash(p,heavy){ if(!slashM){slashM=flat(new THREE.RingGeometry(.75,1,32,1,-1.2,2.4),'#fff2d0',0);slashM.geometry.rotateX(-Math.PI/2);slashM.geometry.rotateY(-Math.PI/2);scene.add(slashM);} slashM.userData.t=1;slashM.position.set(p.x,p.y+.75,p.z);slashM.rotation.y=p.dir;slashM.scale.setScalar(heavy?2.4:2);slashM.material.color.set(heavy?'#ffb14d':'#fff2d0'); }
const arrowG=merge([['cyl','#e8d2a0',[0,0,0],[.045,.8,.045],[Math.PI/2,0,0]],['cone','#eef4f8',[0,0,.46],[.13,.2,.13],[Math.PI/2,0,0]],['box','#ff7a4a',[0,0,-.36],[.16,.02,.16]],['box','#ff7a4a',[0,0,-.36],[.02,.16,.16]]]), boneG=merge([...bone(0,0,0,.42,0)]), bmat=new THREE.MeshBasicMaterial({vertexColors:true});
function shoot(x,z,dir,sp,o){ const m=new THREE.Group(); if(o.kind=='wizard'){m.add(glow(o.mine?'#58d8ff':'#8a7dff',1.25,1),glow('#ffffff',.5,1));}else m.add(new THREE.Mesh(o.kind=='hunter'?arrowG:boneG,bmat)); if(!o.mine)m.add(glow('#ff4a30',.95,.75)); m.rotation.y=dir; scene.add(m); const y=(cell(x,z)?.h||0)+.72; m.position.set(x,y,z); G.shots.push({m,x,z,y,vx:Math.sin(dir)*sp,vz:Math.cos(dir)*sp,hitl:[],spin:o.kind=='bein',...o}); }
function dash(){ const p=G.p; if(p.dcd>0||p.dash>0||G.over)return; let [mx,mz]=move(); if(!mx&&!mz){mx=Math.sin(p.dir);mz=Math.cos(p.dir);} let best=0; for(let s=.15;s<=DASH.length;s+=.15){const x=p.x+mx*s,z=p.z+mz*s;if(wallAt(x,z))break;if(stand(x,z))best=s;} p.dash=DASH.time;p.dcd=DASH.cool;p.fx=p.x;p.fz=p.z;p.tx=p.x+mx*best;p.tz=p.z+mz*best;p.dir=Math.atan2(mx,mz);SFX.dash();burst(p.x,p.y+.2,p.z,CLASSES[p.cls].color,8,2); }
function move(){ let r=(keys.KeyD||keys.ArrowRight?1:0)-(keys.KeyA||keys.ArrowLeft?1:0),u=(keys.KeyW||keys.ArrowUp?1:0)-(keys.KeyS||keys.ArrowDown?1:0); if(G.bot){return G.bot;} if(stick.id!=null){r=stick.x;u=stick.z;} const l=hyp(r,u);if(l<.15)return[0,0];const k=1/Math.max(1,l)*.7071;return[(r-u)*k,(-r-u)*k]; }
function player(dt){ const p=G.p,C=CLASSES[p.cls]; p.cd-=dt;p.dcd-=dt;p.inv-=dt;p.hit=Math.max(0,p.hit-dt*(C.kind=='hugg'?5:4)); if(G.over)return;
  const [mx,mz]=move(),mv=hyp(mx,mz); let sp=C.speed*(p.wet?.55:1)*(p.hit>.3?.45:1);
  if(p.dash>0){p.dash-=dt;const k=clamp(1-p.dash/DASH.time,0,1);p.x=lerp(p.fx,p.tx,k);p.z=lerp(p.fz,p.tz,k);}
  else { const vx=mx*sp+(p.lx||0),vz=mz*sp+(p.lz||0); if(stand(p.x+vx*dt,p.z))p.x+=vx*dt; if(stand(p.x,p.z+vz*dt))p.z+=vz*dt; const q=Math.exp(-dt*12);p.lx=(p.lx||0)*q;p.lz=(p.lz||0)*q; if(mv&&p.hit<=.1)p.dir=Math.atan2(mx,mz); }
  if(keys.Space||mouse.down||keys.hit)attack();
  const c=cell(p.x,p.z); if(p.dash<=0){ if(!free(c)){SFX.fall();p.inv=0;const s=G.F.cells.filter(q=>free(q)&&!q.crack).sort((a,b)=>hyp(a.i-p.x,a.j-p.z)-hyp(b.i-p.x,b.j-p.z))[0]||G.F.start;burst(p.x,0,p.z,'#fff',10);p.x=s.i;p.z=s.j;p.safe=s;p.lx=p.lz=0;hurt(1,'Avgrunnen');p.inv=1.4;} else {if(c.keep||!has('rasgulv')||!c.crack)p.safe=c;
    if(has('rasgulv')&&!c.keep&&!c.crack)c.crack=1.5;} }
  p.y=lerp(p.y,(cell(p.x,p.z)?.h||0),1-Math.exp(-dt*14)); p.wet=water&&water.position.y>p.y+.02; p.mv=lerp(p.mv||0,p.dash>0?1:mv,1-Math.exp(-dt*14)); }
function drawPlayer(dt){ const p=G.p,o=p.o; o.g.position.set(p.x,p.y,p.z); o.g.rotation.y+=wrap(p.dir-o.g.rotation.y)*(1-Math.exp(-dt*22)); pose(o,{t:G.t,move:p.mv||0,hit:p.hit,side:p.side}); if(o.cape)waveCape(o.cape,G.t,p.dash>0?2:p.mv||0);
  if(p.dash>0){o.g.rotation.x=0;o.g.scale.set(1,.72,1.15);}else o.g.scale.setScalar(1); if(!G.over)o.g.visible=!(p.inv>0&&p.inv<.9&&Math.floor(G.t*16)%2); uHero.value.set(p.x,p.y+.7,p.z); }

/* ---------- fiender ---------- */
function foe(f,dt){ const p=G.p,D=f.D,dx=p.x-f.x,dz=p.z-f.z,d=hyp(dx,dz)||.01; f.flash-=dt; f.mv=0; f.atk=Math.max(0,f.atk-dt*4);
  if(f.st=='dead'){f.t-=dt;return;} if(f.st=='fall'){f.vy-=dt*22;f.y+=f.vy*dt;f.x+=f.kx*dt;f.z+=f.kz*dt;return;}
  // tilbakeslag, også utfor kanten
  const k=hyp(f.kx,f.kz); if(k>.4){ const nx=f.x+f.kx*dt,nz=f.z+f.kz*dt; if(wallAt(nx,nz)){f.kx=f.kz=0;} else {f.x=nx;f.z=nz;} const q=Math.exp(-dt*7);f.kx*=q;f.kz*=q; }
  const c=cell(f.x,f.z); if(!D.fly&&!free(c)){ if(f.type=='klokkeren'){f.x=f.safe.i;f.z=f.safe.j;}else if(c?.solid){f.x=f.safe.i;f.z=f.safe.j;}else{f.st='fall';f.vy=1;f.tel.material.opacity=0;SFX.fall();if(G.run)inc(G.run,'pushed');dropped(f);return;} } else if(free(c)&&!c.crack)f.safe=c;
  f.y=lerp(f.y,c?.h||0,1-Math.exp(-dt*10)); f.t-=dt;
  if(f.st=='pile'){if(f.t<=0){f.st='rise';f.t=.7;f.hp=2;SFX.bone();}return;} if(f.st=='rise'){if(f.t<=0)f.st='chase';return;}
  if(G.over||G.mode!='play'){f.tel.material.opacity=0;f.st='idle';return;}
  const n=at(Math.round(f.x),Math.round(f.z)),pd=dist[n]; const near=D.fly?d<8:pd>=0&&pd<9;
  if(f.st=='idle'){if(near||f.ai=='boss'&&d<9){f.st='chase';f.t=.3+Math.random()*.4;}else return;}
  const slow=G.lights.length&&lit(f)?.55:1, face=Math.atan2(dx,dz);
  if(f.st=='chase'){ f.dir+=wrap(face-f.dir)*(1-Math.exp(-dt*9)); let gx=dx/d,gz=dz/d,go=1;
    if(!D.fly&&(d>1.8)){ let b=pd,bi=null; const i=Math.round(f.x),j=Math.round(f.z); for(const [a,e]of[[1,0],[-1,0],[0,1],[0,-1]]){const m=at(i+a,j+e);if(m>=0&&dist[m]>=0&&dist[m]<b){b=dist[m];bi=[i+a,j+e];}} let clear=true;for(let s=.5;s<d;s+=.5)if(!stand(f.x+dx/d*s,f.z+dz/d*s,.2)){clear=false;break;} f.clear=clear; if(!clear&&bi){const l=hyp(bi[0]-f.x,bi[1]-f.z)||1;gx=(bi[0]-f.x)/l;gz=(bi[1]-f.z)/l;} } else f.clear=true;
    if(f.ai=='skudd'){ if(d<3.2&&f.clear)go=-.8; else if(d<f.reach&&f.clear)go=0; } else if(d<f.reach*.72)go=0;
    if(go){ let sx=gx*go,sz=gz*go; for(const e of G.foes)if(e!=f&&alive(e)&&e.st!='pile'){const x=f.x-e.x,z=f.z-e.z,l=hyp(x,z);if(l<.85&&l>.01){sx+=x/l*.7;sz+=z/l*.7;}} const v=D.speed*slow*dt*(water&&water.position.y>f.y&&f.type=='druknet'?1.6:1); if(D.fly||stand(f.x+sx*v,f.z,.2))f.x+=sx*v; if(D.fly||stand(f.x,f.z+sz*v,.2))f.z+=sz*v; f.mv=1; }
    if(f.t<=0&&d<f.reach&&f.clear!==false){ if(f.ai=='boss')bossPick(f);else f.move=f.ai; f.st='wind';f.wl=(f.move=='bølge'?1.05:f.move=='vekk'?.8:D.wind)/(f.max>20&&f.hp<f.max/2?1.25:1);f.t=f.wl;f.dir=face; }
    return; }
  if(f.st=='wind'){ const w=1-f.t/f.wl; if(w<.6&&f.move!='hugg')f.dir+=wrap(face-f.dir)*(1-Math.exp(-dt*8)); tele(f,w); if(f.t<=0){f.tel.material.opacity=0;f.atk=1;strike(f,d,face);} return; }
  if(f.st=='leap'){ f.x+=Math.sin(f.dir)*8.5*dt;f.z+=Math.cos(f.dir)*8.5*dt; if(d<.75)hurt(1,D.name); if(f.t<=0){f.st='rest';f.t=D.rest;} return; }
  if(f.st=='rest'&&f.t<=0){f.st='chase';f.t=.15;} }
function tele(f,w){ const m=f.tel; m.position.set(f.x,f.y+.05,f.z);m.rotation.y=f.dir;m.material.opacity=.18+w*.42; const mv=f.move; if(mv=='hugg')m.scale.setScalar((f.reach+.25)*(.55+.45*w)); else if(mv=='skudd')m.scale.set(.2,1,7*w); else if(mv=='sprang')m.scale.set(.8,1,3.9*w); else if(mv=='bølge')m.scale.setScalar(2.4*w); else m.scale.setScalar(1.3*w); }
function strike(f,d,face){ const D=f.D,mv=f.move; f.st='rest';f.t=D.rest;
  if(mv=='hugg'){SFX.swing();if(d<f.reach+.3&&Math.abs(wrap(face-f.dir))<1.15)hurt(1,D.name);}
  else if(mv=='skudd'){SFX.shot();const k=f.o.cls||'bein';shoot(f.x+Math.sin(f.dir)*.5,f.z+Math.cos(f.dir)*.5,f.dir,f.shot,{dmg:1,life:2,kind:k,why:D.name});}
  else if(mv=='sprang'){f.st='leap';f.t=.42;SFX.dash();}
  else if(mv=='bølge'){SFX.bell();kick(.4,.05);if(d<2.2)hurt(1,D.name);const n=f.hp<f.max/2?2:1;for(let i=0;i<n;i++){const m=flat(new THREE.RingGeometry(.93,1,64),'#ff7a3a',.95);m.rotation.x=-Math.PI/2;scene.add(m);m.position.set(f.x,.08,f.z);G.rings.push({m,x:f.x,z:f.z,r:.6-i*3.2});}}
  else if(mv=='vifte'){SFX.shot();const n=f.hp<f.max/2?9:7;for(let i=0;i<n;i++)shoot(f.x+Math.sin(f.dir),f.z+Math.cos(f.dir),f.dir+(i-(n-1)/2)*.27,5.4,{dmg:1,life:2.4,kind:'bein',why:D.name});}
  else if(mv=='vekk'){SFX.bell();const l=G.F.cells.filter(q=>free(q)&&hyp(q.i-f.x,q.j-f.z)<4.5&&hyp(q.i-G.p.x,q.j-G.p.z)>2);for(let i=0;i<2;i++){const q=l[Math.floor(Math.random()*l.length)];if(q)spawn(Math.random()<.7?'skjelett':'bueskytter',q.i,q.j,true);}} }
function bossPick(f){ const o=['bølge','vifte','bølge']; if(G.foes.filter(alive).length<4)o.push('vekk','vekk'); if(hyp(f.x-G.p.x,f.z-G.p.z)<2.2)o.push('hugg'); let m;do m=o[Math.floor(Math.random()*o.length)];while(m==f.move&&m!='hugg'); f.move=m; f.tel.geometry=m=='hugg'?TEL.hugg:TEL.ring; }
FOES.klokkeren.reach=9;
function drawFoe(f,dt){ const o=f.o; o.g.position.set(f.x,f.y,f.z); o.g.rotation.set(0,f.dir,0); const w=f.st=='wind'?1-f.t/f.wl:0; pose(o,{t:G.t+f.ph,move:f.mv*.8,wind:Math.min(1,w*1.6),hit:f.atk,side:1}); let s=f.sz,sy=1;
  if(f.st=='pile'){sy=.16;s*=1.1;} if(f.st=='rise')sy=1-f.t/.7*.85; if(f.st=='dead')sy=Math.max(.02,f.t/.35); o.g.scale.set(s,s*sy,s);
  o.mat.emissive.copy(o.mat.userData.base); if(f.flash>0)o.mat.emissive.set('#ffffff'); else if(w>.55)o.mat.emissive.set('#7a1408'); }

/* ---------- verden ---------- */
function world(dt){ const F=G.F,p=G.p; G.ft+=dt;
  if(water){const ph=(G.ft+9)%16, y=ph<6?-.95:ph<8?lerp(-.95,-.04,(ph-6)/2):ph<14?-.04:lerp(-.04,-.95,(ph-14)/2); water.position.y=y+Math.sin(G.t*1.4)*.015; const n=Math.floor((G.ft+9)/16); if(ph>8&&n>=G.tideN&&G.mode=='play'){G.tideN=n+1;const l=F.cells.filter(q=>free(q)&&q.h<0&&hyp(q.i-p.x,q.j-p.z)<8&&hyp(q.i-p.x,q.j-p.z)>2.5);if(G.foes.filter(alive).length<16&&l.length)spawn('druknet',...(q=>[q.i,q.j])(l[Math.floor(Math.random()*l.length)]),true).st='rise';} }
  if(has('rasgulv')){let ch=false;for(const c of F.cells){if(!c||!c.crack)continue;c.crack-=dt;ch=true;let y=c.y;if(c.crack>0)y+=Math.sin(G.t*50+c.i)*.03;else{c.hole=true;y-=Math.pow(-c.crack*3.2,2);if(c.crack<-4.5){y=lerp(-3,c.y,clamp((-4.5-c.crack)/.6,0,1));if(c.crack<-5.1){c.crack=0;c.hole=false;y=c.y;}}}
    o3.position.set(c.i,Math.max(-14,y)-3,c.j);o3.rotation.set(0,0,0);o3.scale.setScalar(1);o3.updateMatrix();blocks.setMatrixAt(c.n,o3.matrix);} if(ch)blocks.instanceMatrix.needsUpdate=true;}
  for(const l of G.lights){const near=hyp(l.x-p.x,l.z-p.z)<1.25&&!G.over; if(!l.on){l.v=clamp(l.v+(near?dt/1.1:-dt*.5),0,1);l.f.material.opacity=l.v*.6;l.r.scale.setScalar(1+Math.sin(G.t*3)*.05);if(l.v>=1){l.on=true;l.f.material.opacity=1;l.f.scale.setScalar(2.6);l.r.scale.setScalar(3.3);l.r.material.opacity=.4;emitters.push({x:l.x,y:1.7,z:l.z,c:F.T.flame,i:26,big:1});SFX.bell();got();}}}
  for(const s of G.souls){s.t+=dt;const d=hyp(s.x-p.x,s.z-p.z);if(s.t>.35&&(d<2.6||!s.key)&&!G.over){const v=dt*(s.key?6:3+s.t*4)/Math.max(d,.1);s.x+=(p.x-s.x)*Math.min(1,v);s.z+=(p.z-s.z)*Math.min(1,v);}if(d<.55&&!G.over){s.gone=true;SFX.soul();if(s.key){G.key=true;got();}else{if(F.spec.goal=='sjeler')got();p.soul=(p.soul||0)+1;if(p.soul>=9&&p.hp<p.max){p.soul=0;p.hp++;hud();}}}s.m.position.set(s.x,p.y+.7+Math.sin(G.t*4+s.t)*.1,s.z);}
  drop(G.souls);
  for(const s of G.shots){s.life-=dt;s.x+=s.vx*dt;s.z+=s.vz*dt;s.m.position.set(s.x,s.y,s.z);if(s.spin)s.m.children[0].rotation.y+=dt*14;let end=s.life<=0||wallAt(s.x,s.z);
    if(s.mine){for(const f of G.foes)if(alive(f)&&!s.hitl.includes(f)&&hyp(f.x-s.x,f.z-s.z)<.5*Math.max(1,f.sz)){s.hitl.push(f);hitFoe(f,s.dmg,s.vx,s.vz,s.knock);if(s.pierce-->0)continue;end=true;break;}
      if(end&&s.splash){burst(s.x,s.y,s.z,'#7fe9ff',20,5);noise(.2,.4,260);for(const f of G.foes)if(!s.hitl.includes(f)&&hyp(f.x-s.x,f.z-s.z)<s.splash)hitFoe(f,1,f.x-s.x,f.z-s.z,s.knock);}}
    else if(hyp(p.x-s.x,p.z-s.z)<.42&&hurt(s.dmg,s.why))end=true; if(end)s.gone=true;} drop(G.shots);
  for(const r of G.rings){r.r+=dt*4.8;r.m.scale.setScalar(Math.max(.01,r.r));r.m.material.opacity=clamp((11-r.r)/3,0,.95);if(r.r>.6&&Math.abs(hyp(p.x-r.x,p.z-r.z)-r.r)<.3)hurt(1,'Klokkeren');if(r.r>11)r.gone=true;} drop(G.rings);
  for(const f of G.foes)if(f.st=='dead'&&f.t<=0||f.st=='fall'&&f.y<-9){f.gone=true;scene.remove(f.tel);f.m=f.o.g;} drop(G.foes);
  if(!G.open&&G.got>=F.need&&!F.T.boss){G.open=true;say('Porten er åpen','');SFX.bell();emitters.push({x:F.gate.i,y:1.3,z:F.gate.j,c:F.T.flame,i:22,big:1});hud();}
  if(G.open&&hyp(p.x-F.gate.i,p.z-F.gate.j)<.62&&!G.over&&G.mode=='play')finish(false); }
const drop=l=>{for(let i=l.length-1;i>=0;i--)if(l[i].gone){scene.remove(l[i].m);l.splice(i,1);}};
function got(){G.got++;hud();}

/* ---------- løkke og bilde ---------- */
let lightT=0; function draw(dt){ const p=G.p,F=G.F; G.t+=0;
  drawPlayer(dt); for(const f of G.foes)drawFoe(f,dt);
  if(slashM){slashM.userData.t-=dt*6;slashM.material.opacity=Math.max(0,slashM.userData.t)*.85;}
  G.bits=G.bits.filter(b=>(b.l-=dt)>0); G.bits.forEach((b,i)=>{b.vy-=dt*12;b.x+=b.vx*dt;b.y+=b.vy*dt;b.z+=b.vz*dt;if(b.y<.04&&cell(b.x,b.z)){b.y=.04;b.vy*=-.35;b.vx*=.7;b.vz*=.7;}o3.position.set(b.x,b.y,b.z);o3.rotation.set(b.x*3,b.z*3,0);o3.scale.setScalar(b.s*Math.min(1,b.l*3));o3.updateMatrix();sparks.setMatrixAt(i,o3.matrix);sparks.setColorAt(i,col.set(b.c));}); sparks.count=G.bits.length;sparks.instanceMatrix.needsUpdate=true;sparks.instanceColor.needsUpdate=true;
  for(const f of flames)f.scale.setScalar(1.2+Math.sin(G.t*9+f.position.x*3)*.12+Math.sin(G.t*23+f.position.z)*.06);
  G.portal.material.opacity=G.open?.65+Math.sin(G.t*4)*.15:.1;G.pglow.material.opacity=G.open?.6:0;
  const menu=G.mode=='menu'; let tx=p.x,tz=p.z; if(!menu&&mouse.used&&!touch){tx+=(mouse.x-mouse.y)*.9;tz+=(-mouse.x-mouse.y)*.9;} const q=menu?1:1-Math.exp(-dt*6);look.x=lerp(look.x,tx,q);look.z=lerp(look.z,tz,q);look.y=lerp(look.y,p.y+(menu?.85:.5),q);
  const as=innerWidth/innerHeight, H=G.zoom||(menu?(as<1?3.3:2.0):as<1?8.2:G.view), W=H*as; let ox=0,oy=0; if(menu){ox=as<1?0:-W*.42;oy=as<1?-H*.52:.02;} if(G.offset){[ox,oy]=G.offset;}
  if(cam.right-cam.left!=2*W||cam.userData.ox!=ox||cam.userData.oy!=oy){cam.left=-W+ox;cam.right=W+ox;cam.top=H+oy;cam.bottom=-H+oy;cam.userData={ox,oy};cam.updateProjectionMatrix();}
  G.shake=Math.max(0,G.shake-dt*1.8); const sx=(Math.random()-.5)*G.shake*.5,sy=(Math.random()-.5)*G.shake*.5; cam.position.set(look.x+CAM.x*32+sx,look.y+CAM.y*32+sy,look.z+CAM.z*32-sx);cam.lookAt(look.x+sx,look.y+sy,look.z-sx);
  sun.target.position.set(Math.round(look.x),0,Math.round(look.z));sun.position.copy(sun.target.position).add(new V(5,15,11));pl.position.set(p.x+.6,p.y+1.9,p.z+.6);
  if((lightT-=dt)<0){lightT=.2;const l=emitters.slice().sort((a,b)=>hyp(a.x-p.x,a.z-p.z)-(a.big?3:0)-hyp(b.x-p.x,b.z-p.z)+(b.big?3:0));pool.forEach((L,i)=>{const e=l[i];L.intensity=e?e.i:0;if(e){L.position.set(e.x,e.y,e.z);L.color.set(e.c);L.distance=e.big?9:6;}});}
  const a=motes.geometry.attributes.position;for(let i=0;i<a.count;i++){let y=a.getY(i)+dt*(.25+i%5*.07);if(y>7)y-=9;a.setXYZ(i,a.getX(i)+Math.sin(G.t*.5+i)*dt*.2,y,a.getZ(i));}a.needsUpdate=true;motes.position.set(look.x,0,look.z);
  const tg=target();compass.visible=G.mode=='play'&&!!tg&&!G.over&&hyp(tg[0]-p.x,tg[1]-p.z)>3.5;if(compass.visible){const an=Math.atan2(tg[0]-p.x,tg[1]-p.z);compass.position.set(p.x+Math.sin(an)*1.05,p.y+.07,p.z+Math.cos(an)*1.05);compass.rotation.y=an-Math.PI/2;compass.material.color.set(F.T.flame);}
  $('hurt').style.opacity=Math.max(0,+$('hurt').style.opacity-dt*2.5); ren.render(scene,cam); }
function target(){ const F=G.F,p=G.p,by=l=>l.map(q=>[q.x,q.z,hyp(q.x-p.x,q.z-p.z)]).sort((a,b)=>a[2]-b[2])[0]; if(G.open)return[F.gate.i,F.gate.j]; const g=F.spec.goal; if(g=='lys')return by(G.lights.filter(l=>!l.on)); if(g=='nokkel')return by(G.foes.filter(f=>f.type=='vokter'&&alive(f)))||by(G.souls.filter(s=>s.key)); if(g=='boss')return by(G.foes.filter(f=>f.type=='klokkeren'&&alive(f))); return by(G.foes.filter(alive)); }
function step(dt){ if(G.mode=='pause')return; $('hurt'); if(G.stop>0){G.stop-=dt;return;} G.t+=dt;
  if(G.mode=='play'){ if(G.run)G.run.time+=dt; if((fieldT-=dt)<0){fieldT=.25;field();} player(dt);for(const f of G.foes)foe(f,dt);world(dt);
    if(G.bossF){$('boss').querySelector('i').style.width=clamp(G.bossF.hp/G.bossF.max*100,0,100)+'%';}
    if(G.win&&!G.over&&(G.win-=dt)<=0){G.win=0;finish(true);return;}
    if(G.over){G.over-=dt;if(G.over<=0){G.over=0;die();}} }
  else if(G.mode=='menu'){G.p.hit=Math.max(0,G.p.hit-dt*3);G.p.y=G.F.start.h;if(G.t%4.2<dt){G.p.hit=1;G.p.side=-1;}for(const f of G.foes)f.t-=dt;} }
let lastT=0; function loop(t){ const dt=Math.min(.033,(t-lastT)/1000||.016);lastT=t; if(!G.auto){step(dt);draw(G.mode=='pause'?0:dt);} requestAnimationFrame(loop); }
function size(){ren.setPixelRatio(Math.min(devicePixelRatio,touch?1.6:2));ren.setSize(innerWidth,innerHeight,false);cam.userData={};}
addEventListener('resize',size);

/* ---------- runden ---------- */
function setHero(cls){ if(G.p)scene.remove(G.p.o.g); const C=CLASSES[cls]; G.p={...(G.p||{x:0,z:0,y:0}),cls,o:makeHero(cls),hp:C.hp,max:C.hp,cd:0,dcd:0,inv:0,dash:0,dir:Math.PI/4,combo:0,last:-9,hit:0,side:1,mv:0,soul:0,lx:0,lz:0}; scene.add(G.p.o.g); }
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
function pick(c){ save.cls=c;store();setHero(c);if(G.F){G.p.x=G.F.start.i;G.p.z=G.F.start.j;} G.p.dir=Math.PI/4+.25;G.p.o.g.rotation.y=G.p.dir;G.p.hit=1;G.p.side=-1; for(const b of $('cls').children)b.setAttribute('aria-checked',b.dataset.c==c); const C=CLASSES[c];$('cinfo').textContent=`${C.text} ${C.hp} liv.`; }
function stats(){ const s=save.stats,top=o=>Object.entries(o).sort((a,b)=>b[1]-a[1])[0]; const rows=[['Runder',s.runs],['Klokkeren felt',s.wins],['Høyeste etasje',s.best||'–'],['Fiender felt',sum(s.kills)],['Tid i tårnet',mmss(s.time)],['Vanligste død',top(s.deaths)?.[0]||'–'],['Mest brukt',top(s.byClass)?CLASSES[top(s.byClass)[0]].name:'–']]; $('stats').innerHTML='<table>'+rows.map(()=>'<tr><td></td><td></td></tr>').join('')+'</table>';[...$('stats').querySelectorAll('tr')].forEach((r,i)=>{r.cells[0].textContent=rows[i][0];r.cells[1].textContent=rows[i][1];}); }
let sayT; function say(a,b){ const c=$('card');c.children[0].textContent=a;c.children[1].textContent=b;c.classList.add('on');clearTimeout(sayT);sayT=setTimeout(()=>c.classList.remove('on'),b?3300:1500); }
function hud(){ const F=G.F,p=G.p,r=G.run; if(!r)return; $('fname').textContent=F.T.name; $('hp').innerHTML=[...Array(p.max)].map((_,i)=>`<i class="${i<p.hp?'':'off'}"></i>`).join(''); $('hp').setAttribute('aria-label',`${p.hp} av ${p.max} liv`);
  $('goal').textContent=G.open?'Gå gjennom porten':GOALS[F.spec.goal]+(F.need>1?` ${Math.min(G.got,F.need)}/${F.need}`:''); $('rule').textContent=F.spec.rules.map(k=>RULES[k].text).join(' '); [...$('tower').children].forEach((b,i)=>{b.className=i==r.i?'now':i<r.i?'done':'';b.style.background=THEMES[r.plan[i].theme].flame;}); }
function pause(on){ if(on&&G.mode=='play'){G.mode='pause';$('pause').hidden=false;$('bRes').focus();}else if(!on&&G.mode=='pause'){G.mode='play';$('pause').hidden=true;$('bRes').blur();} }

/* ---------- styring ---------- */
addEventListener('keydown',e=>{ if(e.target.tagName=='SELECT')return; if(e.code=='Escape'||e.code=='KeyP'){pause(G.mode=='play');return;} if(G.mode!='play')return; if(/^(Arrow|Space|Shift)/.test(e.code))e.preventDefault(); keys[e.code]=true;if(/^Arrow|Key[WASD]|Space/.test(e.code)&&e.code=='Space')mouse.used=false; if(e.code.startsWith('Shift')&&!e.repeat)dash(); });
addEventListener('keyup',e=>keys[e.code]=false); addEventListener('blur',()=>{for(const k in keys)keys[k]=false;mouse.down=false;pause(true);});
canvas.addEventListener('pointermove',e=>{ if(e.pointerType=='mouse'){mouse.x=e.clientX/innerWidth*2-1;mouse.y=1-e.clientY/innerHeight*2;mouse.used=true;} else if(e.pointerId==stick.id){let x=e.clientX-stick.ox,y=e.clientY-stick.oy;const l=Math.max(1,hyp(x,y)/46);x/=l;y/=l;stick.x=x/46;stick.z=-y/46;$('stick').firstChild.style.transform=`translate(${x}px,${y}px)`;} });
canvas.addEventListener('pointerdown',e=>{ if(e.pointerType=='mouse'){if(G.mode!='play')return;mouse.used=true;if(e.button==2)dash();else mouse.down=true;} else if(stick.id==null){stick.id=e.pointerId;stick.ox=e.clientX;stick.oy=e.clientY;stick.x=stick.z=0;canvas.setPointerCapture(e.pointerId);$('stick').hidden=false;$('stick').style.left=e.clientX+'px';$('stick').style.top=e.clientY+'px';$('stick').firstChild.style.transform='';} });
for(const n of['pointerup','pointercancel'])addEventListener(n,e=>{mouse.down=false;if(e.pointerId==stick.id){stick.id=null;$('stick').hidden=true;}}); addEventListener('contextmenu',e=>e.preventDefault());
$('bHit').addEventListener('pointerdown',()=>keys.hit=true);for(const n of['pointerup','pointercancel','pointerleave'])$('bHit').addEventListener(n,()=>keys.hit=false);$('bDash').addEventListener('pointerdown',dash);
$('cls').innerHTML=Object.entries(CLASSES).map(([k,c])=>`<button role="radio" data-c="${k}" style="--c:${c.color}">${c.name}<small>${c.weapon}</small></button>`).join('');$('cls').addEventListener('click',e=>{const b=e.target.closest('button');if(b)pick(b.dataset.c);});
$('bStart').onclick=()=>start(0);$('bAgain').onclick=()=>G.again();$('bHome').onclick=$('bQuit').onclick=menu;$('bRes').onclick=()=>pause(false);$('bPause').onclick=()=>pause(true);$('bMute').onclick=e=>{mute=!mute;e.target.textContent=mute?'Lyd av':'Lyd på';e.target.setAttribute('aria-pressed',mute);e.target.blur();};
const opt=(id,l)=>$(id).innerHTML=l.map(([v,n])=>`<option value="${v}">${n}</option>`).join(''); opt('sT',Object.entries(THEMES).filter(([k])=>k!='klokke').map(([k,t])=>[k,t.name]));opt('sR',[...Object.entries(RULES).map(([k,r])=>[k,r.name]),['','Ingen']]);opt('sO',Object.entries(GOALS).filter(([k])=>k!='boss'));opt('sL',[['','Tilfeldig'],...Object.entries(LAYOUTS).map(([k,l])=>[k,l.name])]);
$('bLab').onclick=()=>begin({cls:save.cls,lab:true,seed:0,loop:0,i:0,time:0,kills:{},plan:[{theme:$('sT').value,rules:$('sR').value?[$('sR').value]:[],goal:$('sO').value,layout:$('sL').value||undefined,seed:Math.random()*1e9|0,depth:1,loop:0}]});

Object.assign(G,{step,draw,begin,start,menu,enter,loadFloor,spawn,setHero,attack,dash,hitFoe,scene,cam,ren,sun,hemi,save,alive,target,flood:()=>dist,cell,free,stand,CLASSES});
size(); menu();
const boot=d=>{if(d&&d.run&&d.run.plan)begin(d.run,d.hp);}; const hot=self.claude&&self.claude.hot; if(hot){if(hot.ready)hot.ready(boot);else boot(hot.data||{});hot.snapshot&&hot.snapshot(()=>G.mode=='play'&&!G.over||G.mode=='pause'?{run:G.run,hp:G.p.hp}:{});}
requestAnimationFrame(loop);
}
