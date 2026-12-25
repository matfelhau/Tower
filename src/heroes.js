/* HOVEDPERSONENE. Glatte, dreide og ekstruderte former med eget våpen, hode og kappe. Ansiktet peker mot +z. */
const lat=(pts,seg=20,a=0,l=Math.PI*2)=>new THREE.LatheGeometry(pts.map(p=>new THREE.Vector2(p[0],p[1])),seg,a,l);
const ext=(pts,d=.05,b=.015)=>{const s=new THREE.Shape(pts.map(p=>new THREE.Vector2(p[0],p[1])));const g=new THREE.ExtrudeGeometry(s,{depth:d,bevelEnabled:true,bevelSize:b,bevelThickness:b,bevelSegments:2,curveSegments:8});g.translate(0,0,-d/2);return g;};
const tube=(pts,r,seg=20)=>new THREE.TubeGeometry(new THREE.CatmullRomCurve3(pts.map(p=>new THREE.Vector3(...p))),seg,r,7);
const ball=new THREE.SphereGeometry(.5,20,14), dome=new THREE.SphereGeometry(.5,20,10,0,Math.PI*2,0,Math.PI*.55), rod=new THREE.CylinderGeometry(.5,.5,1,14), ringG=new THREE.TorusGeometry(.5,.07,8,28);
const S1='#aeb9c6',S2='#7c8896',S3='#e6edf2',GO='#f2b84b',LE='#6d4027',LE2='#4a2a1b',SK='#e9b48c';
const boot=(c,c2)=>merge([[rod,c,[0,-.13,0],[.17,.26,.18]],[ball,c,[0,-.27,.05],[.2,.14,.32]],[rod,c2,[0,-.03,0],[.21,.06,.22]]]);
const HERO={
 warrior:()=>({
  body:merge([
   [lat([[.0,.36],[.27,.36],[.25,.5],[.21,.6],[.27,.76],[.29,.88],[.2,1.0],[.1,1.03]]),S1,[0,0,0],[1.08,1,.86]],
   [ext([[-.11,0],[.11,0],[.13,-.42],[0,-.5],[-.13,-.42]],.03),'#c62f2a',[0,.6,.225],[1,.9,1],[-.08,0,0]],
   [ext([[-.05,0],[.05,0],[0,-.1]],.02),GO,[0,.42,.27],[1.2,1.6,1]],
   [rod,LE,[0,.59,0],[.5,.08,.42]],[ball,GO,[0,.59,.21],[.13,.12,.06]],
   [ext([[0,.12],[.1,.05],[.07,-.08],[0,-.14],[-.07,-.08],[-.1,.05]],.02),GO,[0,.84,.235],[1,1,1],[.12,0,0]],
   ...[-1,1].flatMap(s=>[[ext([[-.1,0],[.1,0],[.12,-.2],[-.12,-.2]],.03),S2,[s*.23,.56,.04],[1,1,1],[0,s*1.25,s*.12]]]),
   [ringG,S3,[0,1.0,0],[.4,.36,1.4],[Math.PI/2,0,0]] ]),
  head:merge([[ball,'#1b1114',[0,.02,.02],[.4,.42,.4]],[ball,'#ffdf9a',[-.075,-.02,.2],[.085,.06,.06]],[ball,'#ffdf9a',[.075,-.02,.2],[.085,.06,.06]]]),
  gear:merge([
   [dome,S1,[0,.03,-.01],[.52,.56,.54]],
   [lat([[.17,-.27],[.215,-.24],[.25,-.1],[.262,.06],[.255,.1],[.235,.06],[.225,-.1],[.17,-.27]],30,.46,Math.PI*2-.92),S1,[0,0,0]],
   ...[-1,1].map(q=>[tube([[q*.075,-.25,.19],[q*.105,-.1,.232],[q*.115,.05,.24]],.02,10),GO]),
   [ext([[-.03,.12],[.03,.12],[.022,-.1],[0,-.15],[-.022,-.1]],.03),S3,[0,.03,.255]],[ringG,GO,[0,.1,0],[.55,.55,.9],[Math.PI/2,0,0]],
   [ext([[-.26,.02],[-.2,.2],[-.02,.3],[.17,.27],[.3,.12],[.33,-.12],[.24,-.02],[.12,.08],[-.05,.08]],.07,.03),'#e2382e',[0,.26,-.06],[1,1,1],[0,Math.PI/2,0]] ]),
  armR:merge([[ball,S1,[0,.02,0],[.32,.28,.32]],[ringG,GO,[0,-.03,0],[.31,.31,.9],[Math.PI/2,0,0]],[rod,'#3b2630',[0,-.16,0],[.14,.22,.14]],[lat([[.075,-.2],[.1,-.23],[.085,-.36],[.0,-.36]],12),S2,[0,0,0]],[ball,S2,[0,-.4,.02],[.17,.15,.18]]]),
  armL:merge([[ball,S1,[0,.02,0],[.32,.28,.32]],[ringG,GO,[0,-.03,0],[.31,.31,.9],[Math.PI/2,0,0]],[rod,'#3b2630',[0,-.18,0],[.14,.28,.14]],
   [lat([[0,.07],[.14,.055],[.25,.02],[.29,-.02],[.27,-.04],[0,-.03]],24),'#c62f2a',[.13,-.32,.06],[1,1,1],[0,0,-Math.PI/2]],[ringG,S3,[.125,-.32,.06],[.56,.56,.9],[0,Math.PI/2,0]],[ball,GO,[.19,-.32,.06],[.09,.17,.17]]]),
  leg:boot(S2,S3), weapon:merge([[ext([[-.055,.12],[-.05,.92],[0,1.1],[.05,.92],[.055,.12]],.022,.016),S3,[0,0,0],[1,1,1],[Math.PI/2,0,0]],[ext([[-.012,.12],[-.01,.8],[.01,.8],[.012,.12]],.05,.002),'#8aa3b8',[0,0,0],[1,1,1],[Math.PI/2,0,0]],[tube([[-.19,0,.14],[-.1,0,.11],[.1,0,.11],[.19,0,.14]],.028,10),GO],[rod,LE2,[0,0,0],[.055,.22,.055],[Math.PI/2,0,0]],[ball,GO,[0,0,-.13],[.1,.1,.1]]]),
  cape:'#a3201f', cw:.52, cl:.78 }),
 wizard:()=>({
  body:merge([
   [lat([[0,.06],[.36,.06],[.37,.1],[.3,.3],[.23,.52],[.2,.64],[.24,.8],[.23,.93],[.12,1.02]],24),'#27457f',[0,0,0],[1,1,.86]],
   [lat([[.36,.05],[.385,.09],[.355,.15],[.34,.14]],24),GO,[0,0,0],[1,1,.86]],
   [ext([[-.07,0],[.07,0],[.1,-.5],[-.1,-.5]],.02),'#e9dfc6',[0,.6,.2],[1,1,1],[-.23,0,0]],
   [rod,GO,[0,.6,0],[.45,.055,.39]],[ball,'#58d8ff',[0,.6,.2],[.11,.11,.07]],
   [rod,'#7a3f8f',[-.2,.5,.12],[.13,.18,.13],[.1,0,.2]],[rod,LE,[.21,.5,.1],[.1,.18,.16],[0,.6,-.1]],
   [lat([[.1,1.06],[.26,.95],[.31,.84],[.27,.86],[.1,.98]],24),'#1b3160',[0,0,0],[1.05,1,.95]],[ringG,GO,[0,.85,0],[.64,.58,.5],[Math.PI/2,0,0]] ]),
  head:merge([[ball,SK,[0,.0,.02],[.38,.4,.38]],[ball,'#dba078',[0,-.03,.22],[.1,.12,.12]],[ball,'#1a1220',[-.075,.035,.19],[.055,.065,.04]],[ball,'#1a1220',[.075,.035,.19],[.055,.065,.04]],
   [ext([[-.17,.02],[-.1,.06],[0,.03],[.1,.06],[.17,.02],[.15,-.2],[.07,-.42],[0,-.55],[-.08,-.4],[-.15,-.2]],.09,.04),'#f3efe6',[0,-.08,.15],[1,1,1],[.12,0,0]],
   ...[-1,1].flatMap(s=>[[ball,'#ffffff',[s*.075,-.085,.24],[.16,.07,.08],[0,0,s*-.35]],[ball,'#ffffff',[s*.08,.095,.19],[.12,.035,.06],[0,0,s*.25]]]) ]),
  gear:merge([[lat([[.0,.11],[.2,.1],[.36,.055],[.46,.075],[.45,.1],[.36,.09],[.22,.15]],28),'#27457f'],[lat([[.215,.12],[.225,.13],[.205,.22],[.19,.22]],24),GO],
   ...[[.2,.2,0,0],[.165,.32,-.02,0],[.125,.43,-.05,.01],[.09,.53,-.1,.025],[.06,.6,-.17,.04],[.035,.615,-.245,.05]].map(([r,y,z,x])=>[ball,'#27457f',[x,y,z],[r*2,r*2.1,r*2]]),[ball,GO,[.06,.6,-.31],[.08,.08,.08]],[ext([[0,.07],[.02,.02],[.07,0],[.02,-.02],[0,-.07],[-.02,-.02],[-.07,0],[-.02,.02]],.015,.004),'#ffe9a8',[0,.33,.15],[1,1,1],[-.35,0,0]]]),
  armR:merge([[lat([[.0,.08],[.1,.05],[.11,-.08],[.12,-.2],[.17,-.36],[.14,-.36],[0,-.25]],16),'#27457f'],[ringG,GO,[0,-.35,0],[.31,.31,.6],[Math.PI/2,0,0]],[ball,SK,[0,-.39,.02],[.13,.13,.14]]]),
  leg:boot('#4a2a1b','#6d4027'),
  weapon:merge([[tube([[0,0,-.72],[.02,.01,-.3],[-.015,0,.1],[.02,-.01,.45],[0,0,.66]],.032,24),'#7a4a2a'],[tube([[0,0,.62],[.13,0,.72],[.15,0,.88],[.05,0,1.0]],.026,14),'#8f5a35'],[tube([[0,0,.62],[-.13,0,.7],[-.16,0,.84],[-.09,0,.95]],.024,14),'#8f5a35'],[new THREE.OctahedronGeometry(.11),'#7fe9ff',[0,0,.84],[.9,.9,1.35]],[rod,GO,[0,0,.58],[.1,.05,.1],[Math.PI/2,0,0]],[rod,GO,[0,0,-.02],[.085,.16,.085],[Math.PI/2,0,0]]]),
  gem:[0,0,.84], tilt:.42, lift:.03, cape:null }),
 hunter:()=>({
  body:merge([
   [lat([[0,.3],[.25,.3],[.22,.48],[.18,.6],[.23,.78],[.24,.9],[.1,1.02]]),'#8a5a34',[0,0,0],[1.02,1,.84]],
   [lat([[.25,.28],[.265,.32],[.225,.5],[.21,.49]]),'#3f7040',[0,0,0],[1.04,1,.88]],
   [rod,LE2,[0,.59,0],[.41,.07,.35]],[ball,GO,[0,.59,.17],[.1,.1,.06]],
   [tube([[-.2,.95,.06],[-.05,.84,.215],[.1,.7,.2],[.19,.58,.08]],.024,14),LE2],
   [rod,'#e8dcc0',[.19,.48,.12],[.1,.13,.07],[0,.7,0]],
   [rod,LE,[.1,.86,-.24],[.19,.55,.19],[0,0,-.42]],[ringG,GO,[.2,1.1,-.24],[.2,.2,1],[Math.PI/2,-.42,0]],
   ...[[.2,1.2,-.2],[.27,1.18,-.27],[.23,1.24,-.29]].flatMap(([x,y,z],i)=>[[rod,'#d9c39a',[x,y,z],[.022,.22,.022],[0,0,-.42]],[ext([[0,-.07],[.05,-.03],[.05,.08],[0,.05],[-.05,.08],[-.05,-.03]],.008,.003),i==1?'#ffffff':'#ff7a4a',[x+.045,y+.1,z],[1,1,1],[0,0,-.42]]]),
   [lat([[.08,1.08],[.24,1.0],[.28,.9],[.22,.92],[.08,1.0]]),'#2f5a34',[0,0,0],[1.06,1,1]] ]),
  head:merge([[ball,SK,[0,.0,.02],[.38,.4,.36]],[ball,'#1a1220',[-.08,.035,.185],[.06,.075,.04]],[ball,'#1a1220',[.08,.035,.185],[.06,.075,.04]],[ball,'#fff',[-.07,.05,.205],[.018,.022,.015]],[ball,'#fff',[.09,.05,.205],[.018,.022,.015]],
   [lat([[.12,-.24],[.205,-.17],[.21,-.06],[.19,-.045],[.1,-.2]]),'#d8572f',[0,0,.02],[1,1,1]],[ext([[-.13,0],[0,.05],[.13,0],[.1,-.05],[-.1,-.05]],.03,.02),'#c08a4a',[0,.15,.17],[1,1,1],[-.4,0,0]]]),
  gear:merge([[new THREE.SphereGeometry(.5,22,14,Math.PI*.76,Math.PI*1.48,0,Math.PI*.78),'#3f7040',[0,.04,-.02],[.54,.56,.54]],[tube([[-.17,-.17,.15],[-.23,.03,.14],[-.15,.23,.13],[0,.31,.12],[.15,.23,.13],[.23,.03,.14],[.17,-.17,.15]],.038,26),'#5a9455'],
   [ball,'#3f7040',[0,.2,-.2],[.3,.28,.32],[.6,0,0]],[ball,'#3f7040',[0,.17,-.34],[.16,.15,.24],[.2,0,0]],[ext([[0,-.02],[.045,.08],[.03,.26],[0,.34],[-.03,.2]],.01,.004),'#ff7a4a',[.24,.18,-.05],[1,1,1],[-.5,0,-.35]]]),
  armR:merge([[ball,'#3f7040',[0,.0,0],[.21,.2,.21]],[rod,'#e8dcc0',[0,-.14,0],[.13,.24,.13]],[lat([[.07,-.2],[.085,-.22],[.07,-.35],[0,-.35]],12),LE],[ball,LE2,[0,-.39,.02],[.13,.13,.14]]]),
  leg:boot(LE,'#8a5a34'),
  weapon:merge([[tube([[0,.13,.68],[0,.06,.62],[0,-.1,.4],[0,-.13,.15],[0,-.09,0],[0,-.13,-.15],[0,-.1,-.4],[0,.06,-.62],[0,.13,-.68]],.03,40),'#a8642f'],[rod,LE2,[0,-.09,0],[.085,.2,.085],[Math.PI/2,0,0]],[ringG,GO,[0,-.12,.2],[.08,.08,1.4]],[ringG,GO,[0,-.12,-.2],[.08,.08,1.4]],[rod,'#fff8e0',[0,.12,0],[.012,1.34,.012],[Math.PI/2,0,0]]]),
  left:true, cape:'#2f5a34', cw:.5, cl:.66 })
};
const heroCache={}, heroDef=c=>{ if(!heroCache[c]){const d=heroCache[c]=HERO[c](); if(!d.armL)d.armL=d.armR;} return heroCache[c]; };
function actorMat(rim='#ffffff',op=1){ const m=new THREE.MeshStandardMaterial({vertexColors:true,roughness:.62,metalness:.05,transparent:op<1,opacity:op,side:THREE.DoubleSide}),u={value:new THREE.Color(rim).multiplyScalar(.55)}; m.userData.rim=u;
  m.onBeforeCompile=s=>{s.uniforms.uRim=u;s.fragmentShader='uniform vec3 uRim;\n'+s.fragmentShader.replace('#include <opaque_fragment>','outgoingLight+=pow(1.-saturate(abs(normal.z)),2.5)*uRim;\n#include <opaque_fragment>');}; m.customProgramCacheKey=()=>'rim'; m.userData.base=new THREE.Color(0); return m; }
function capeMesh(D,mat){ const g=new THREE.PlaneGeometry(D.cw,D.cl,6,6),n=g.attributes.position.count,c=new THREE.Color(D.cape),a=[]; for(let i=0;i<n;i++)a.push(c.r,c.g,c.b); g.setAttribute('color',new THREE.Float32BufferAttribute(a,3)); g.translate(0,-D.cl/2,0); g.userData.rest=g.attributes.position.array.slice();
  const m=new THREE.Mesh(g,mat);m.position.set(0,1.0,-.2);m.castShadow=true;return m; }
function waveCape(cape,t,sp){ const p=cape.geometry.attributes.position,r=cape.geometry.userData.rest; for(let i=0;i<p.count;i++){const x=r[i*3],y=r[i*3+1],k=-y; p.setXYZ(i,x*(1+k*.55),y+k*sp*.12,-k*(.16+sp*.55)-x*x*.9*(1-k)+Math.sin(t*7+k*5+x*3)*.045*k*(1+sp*1.5));} p.needsUpdate=true; cape.geometry.computeVertexNormals(); }
function makeHero(cls,dead=false){ const H=heroDef(cls), mat=actorMat(dead?'#7f9cff':CLASSES[cls].color), g=new THREE.Group();
  const add=(geo,x,y,p=g)=>{const m=new THREE.Mesh(geo,mat);m.position.set(x,y,0);m.castShadow=true;p.add(m);return m;};
  const K=dead?(cache.skjelett||(cache.skjelett=MODEL.skjelett())):null, bare=dead?(heroCache.bareArm||(heroCache.bareArm=merge(limb(.4)))):null;
  const o={g,mat,cls,body:add(dead?K.body:H.body,0,0),armR:add(dead?bare:H.armR,-.29,.93),armL:add(dead?bare:H.armL,.29,.93),legR:add(dead?K.leg:H.leg,-.12,dead?.5:.34),legL:add(dead?K.leg:H.leg,.12,dead?.5:.34)};
  o.head=add(dead?H.gear:H.head,0,1.2); if(!dead){const q=add(H.gear,0,0,o.head);if(H.tilt){q.rotation.x=-H.tilt;q.position.set(0,H.lift,-.05);}}
  o.hand=H.left?o.armL:o.armR; o.weapon=add(H.weapon,0,-.4,o.hand); if(H.cape&&!dead){o.cape=capeMesh(H,mat);g.add(o.cape);}
  if(H.gem){const s=glow('#58d8ff',.7,.75);s.position.set(...H.gem);o.weapon.add(s);o.gem=s;}
  return o; }
/* Positur. st: {t, move 0..1, wind 0..1, hit 0..1 (1 = akkurat slått), side ±1} */
function pose(o,st){ const {t,move=0,wind=0,hit=0,side=1}=st, w=Math.sin(t*11)*move, br=Math.sin(t*2.2)*.02;
  if(o.legR){o.legR.rotation.x=w*.85;o.legL.rotation.x=-w*.85;} o.body.position.y=Math.abs(w)*.05+br; if(o.head){o.head.position.y=1.2+Math.abs(w)*.06+br*1.4;o.head.rotation.x=0;}
  o.body.rotation.y=0; o.armR.position.y=o.armR.userData.y??(o.armR.userData.y=o.armR.position.y); o.armR.rotation.set(-w*.6-.1,0,-.12); o.armL.rotation.set(w*.6-.1,0,.12);
  if(!o.cls){ o.armR.rotation.x+=-2.5*wind-1.5*hit; if(o.ghost){o.body.position.y=.12+Math.sin(t*3)*.07;o.armL.rotation.x=o.armR.rotation.x=-1.1-wind*1.4;} else if(wind)o.armL.rotation.x-=wind*1.1; return; }
  const c=o.cls; let W=-1.25;
  if(c=='warrior'){ o.armL.rotation.x=-.45+w*.2; const a=hit?1:wind; if(a){ const y=hit?side*(1.5-3*(1-hit)):side*1.5*wind; o.body.rotation.y=y*.55; o.armR.rotation.set(-1.5,y,0,'YXZ'); W=-.1; o.weapon.rotation.x=1.5+W; } else {o.armR.rotation.x-=.35; o.weapon.rotation.x=W-o.armR.rotation.x;} }
  if(c=='wizard'){ const a=Math.max(wind,hit); o.armR.rotation.x=-.85-a*.75; o.armL.rotation.x-=a*1.2+.25; W=-1.5+a*.95; o.weapon.rotation.x=W-o.armR.rotation.x; if(o.gem)o.gem.scale.setScalar(.6+Math.sin(t*4)*.08+a*.9); }
  if(c=='hunter'){ const a=Math.max(wind,hit>.0?hit:0); o.armL.rotation.set(-.7-a*.85,-a*.15,0); o.armR.rotation.x=a?-1.5*a:o.armR.rotation.x; o.armR.rotation.y=a*.7; W=-1.5+(1-a)*.45; o.weapon.rotation.x=W-o.armL.rotation.x; } }
