/* FORMER. Alt er bygget av enkle klosser, og kan byttes med ferdige modeller senere. */
const GEO={ box:new THREE.BoxGeometry(1,1,1), sph:new THREE.SphereGeometry(.5,9,7), cyl:new THREE.CylinderGeometry(.5,.5,1,8), cone:new THREE.ConeGeometry(.5,1,8), tap:new THREE.CylinderGeometry(.32,.5,1,8), tor:new THREE.TorusGeometry(.5,.09,5,14) };
// parts: [form, farge, [x,y,z], [sx,sy,sz], [rx,ry,rz]]
function merge(parts){ const pos=[],nor=[],col=[],m=new THREE.Matrix4(),q=new THREE.Quaternion(),e=new THREE.Euler(),c=new THREE.Color();
  for(const [g,color,p=[0,0,0],s=[1,1,1],r=[0,0,0]] of parts){ const G0=typeof g=='string'?GEO[g]:g, G=G0.index?G0.toNonIndexed():G0.clone(); m.compose(new THREE.Vector3(...p),q.setFromEuler(e.set(...r)),new THREE.Vector3(...s)); G.applyMatrix4(m); c.set(color);
    pos.push(...G.attributes.position.array); nor.push(...G.attributes.normal.array); for(let i=0;i<G.attributes.position.count;i++)col.push(c.r,c.g,c.b); }
  const G=new THREE.BufferGeometry(); G.setAttribute('position',new THREE.Float32BufferAttribute(pos,3));G.setAttribute('normal',new THREE.Float32BufferAttribute(nor,3));G.setAttribute('color',new THREE.Float32BufferAttribute(col,3)); return G; }
const B='#f0e4c8',B2='#cdb994',K='#160c10';
const skull=(y,s=1,x=0,z=0)=>[['sph',B,[x,y,z],[.42*s,.4*s,.44*s]],['box',B2,[x,y-.19*s,z+.07*s],[.23*s,.13*s,.24*s]],['sph',K,[x-.09*s,y-.01*s,z+.17*s],[.12*s,.14*s,.12*s]],['sph',K,[x+.09*s,y-.01*s,z+.17*s],[.12*s,.14*s,.12*s]]];
const bone=(x,y,z,l,ry)=>[['cyl',B,[x,y,z],[.06,l,.06],[Math.PI/2,0,ry]],['sph',B,[x+Math.sin(ry)*-l/2,y,z+Math.cos(ry)*l/2],[.13,.1,.13]],['sph',B,[x-Math.sin(ry)*-l/2,y,z-Math.cos(ry)*l/2],[.13,.1,.13]]];
const limb=(l,c=B)=>[['cyl',c,[0,-l*.5,0],[.08,l,.08]],['sph',c,[0,0,0],[.13,.13,.13]],['sph',c,[0,-l,0],[.14,.1,.18]]];
const MODEL={
  skjelett:()=>({ body:merge([...skull(1.2),['cyl',B2,[0,.78,0],[.08,.52,.08]],['tor',B,[0,.93,0],[.42,.3,.9],[Math.PI/2,0,0]],['tor',B,[0,.8,0],[.38,.27,.9],[Math.PI/2,0,0]],['tor',B,[0,.68,0],[.32,.24,.9],[Math.PI/2,0,0]],['box',B2,[0,.52,0],[.3,.11,.18]]]),
    armR:merge([...limb(.42),['box','#8e9299',[0,-.42,.34],[.05,.09,.75]],['box','#5b3a2a',[0,-.42,.02],[.07,.2,.07]]]), armL:merge(limb(.42)), leg:merge(limb(.48)), sh:.98,aw:.27,lw:.11,hip:.5 }),
  bueskytter:()=>({ body:merge([...skull(1.18),['cone','#7d2338',[0,1.32,-.04],[.56,.5,.56]],['cyl',B2,[0,.75,0],[.08,.5,.08]],['tap','#7d2338',[0,.76,-.02],[.48,.5,.34]],['box',B2,[0,.5,0],[.3,.11,.18]]]),
    armR:merge(limb(.42)), armL:merge([...limb(.42),['tor','#6b3f22',[0,-.42,.1],[.95,.95,.6],[0,Math.PI/2,0]]]), leg:merge(limb(.48)), sh:.95,aw:.27,lw:.11,hip:.5 }),
  druknet:()=>({ body:merge([['sph','#4e8f7c',[0,.75,0],[.85,.95,.75]],['sph','#79b59a',[0,1.22,.08],[.46,.42,.44]],['sph','#eaff9e',[-.1,1.25,.27],[.1,.1,.08]],['sph','#eaff9e',[.1,1.25,.27],[.1,.1,.08]],['box',K,[0,1.11,.27],[.2,.05,.06]],['cone','#1f4a3c',[-.25,.75,.28],[.16,.7,.1],[Math.PI,0,.2]],['cone','#1f4a3c',[.2,.8,.32],[.14,.6,.1],[Math.PI,0,-.2]],['tor','#a8763b',[0,.62,0],[.95,.85,1.2],[Math.PI/2,0,0]]]),
    armR:merge([['tap','#4e8f7c',[0,-.28,0],[.24,.66,.24],[Math.PI,0,0]],['sph','#79b59a',[0,-.62,.05],[.32,.26,.34]]]), armL:merge([['tap','#4e8f7c',[0,-.28,0],[.24,.66,.24],[Math.PI,0,0]],['sph','#79b59a',[0,-.62,.05],[.3,.26,.32]]]), leg:merge([['cyl','#2f6355',[0,-.18,0],[.24,.4,.24]]]), sh:1.02,aw:.44,lw:.2,hip:.38 }),
  gjenferd:()=>({ body:merge([['cone','#b8c4ff',[0,.72,0],[.72,1.2,.6]],['sph','#dfe4ff',[0,1.22,0],[.5,.52,.5]],['sph','#0b0a1c',[0,1.2,.13],[.34,.38,.3]],['sph','#ffffff',[-.07,1.23,.27],[.07,.09,.05]],['sph','#ffffff',[.07,1.23,.27],[.07,.09,.05]],['cone','#b8c4ff',[-.18,.2,-.05],[.25,.5,.2],[Math.PI,0,.3]],['cone','#b8c4ff',[.16,.17,.04],[.25,.55,.2],[Math.PI,0,-.2]]]),
    armR:merge([['cone','#dfe4ff',[0,-.25,.05],[.2,.6,.2]],['box',B,[0,-.55,.1],[.12,.05,.2]]]), armL:merge([['cone','#dfe4ff',[0,-.25,.05],[.2,.6,.2]],['box',B,[0,-.55,.1],[.12,.05,.2]]]), leg:null, sh:1.0,aw:.3,lw:0,hip:0,ghost:true }),
  klokkeren:()=>({ body:merge([['cone','#5b0f18',[0,.62,0],[1.15,1.25,.95]],['box','#3a0a10',[0,1.02,0],[.72,.2,.4]],...skull(1.28,1.05),['tap','#c78a3a',[0,1.68,-.1],[.54,.4,.54],[-.25,0,0]],['cyl','#e0aa55',[0,1.49,-.06],[.6,.07,.6],[-.25,0,0]],['sph','#e0aa55',[0,1.9,-.16],[.15,.15,.15]],['box','#e0aa55',[0,.72,.36],[.16,.5,.03],[-.45,0,0]]]),
    armR:merge([...limb(.5),['cyl','#4d2b1a',[0,-.5,.25],[.07,1.3,.07],[Math.PI/2,0,0]],['tap','#c78a3a',[0,-.5,.95],[.46,.5,.46],[Math.PI/2,0,0]]]), armL:merge(limb(.5)), leg:merge(limb(.4)), sh:1.06,aw:.4,lw:.16,hip:.42 })
};
MODEL.vokter=MODEL.skjelett;
const cache={};
function makeActor(type,scale=1){ const D=cache[type]||(cache[type]=MODEL[type]()); const ghost=D.ghost, mat=actorMat(ghost?'#8fa0ff':'#ffe6c8',ghost?.82:1); if(ghost){mat.userData.base.set('#26264d');mat.emissive.copy(mat.userData.base);}
  const g=new THREE.Group(),add=(geo,x,y)=>{if(!geo)return null;const m=new THREE.Mesh(geo,mat);m.position.set(x,y,0);m.castShadow=!ghost;g.add(m);return m;};
  const o={g,mat,body:add(D.body,0,0),armR:add(D.armR,-D.aw,D.sh),armL:add(D.armL,D.aw,D.sh),legR:add(D.leg,-D.lw,D.hip),legL:add(D.leg,D.lw,D.hip),ghost};
  g.scale.setScalar(scale); return o; }
const glowTex=(()=>{const c=document.createElement('canvas');c.width=c.height=64;const x=c.getContext('2d'),g=x.createRadialGradient(32,32,0,32,32,32);g.addColorStop(0,'#fff');g.addColorStop(.25,'#fff9');g.addColorStop(1,'#fff0');x.fillStyle=g;x.fillRect(0,0,64,64);return new THREE.CanvasTexture(c);})();
function glow(color,size,op=.8){const s=new THREE.Sprite(new THREE.SpriteMaterial({map:glowTex,color,transparent:true,opacity:op,blending:THREE.AdditiveBlending,depthWrite:false}));s.scale.setScalar(size);return s;}
// Blokker toner ut i tårnets dyp
// Felles for vegger og søyler: prikker bort det som står mellom kameraet og spilleren
const uHero={value:new THREE.Vector3()}, CAM=new THREE.Vector3(10,11.5,10).normalize();
const SEE_V='varying vec3 vWp;\n', SEE_F=`varying vec3 vWp;uniform vec3 uHero;
void see(){vec3 r=vWp-uHero;vec3 c=vec3(${CAM.x.toFixed(4)},${CAM.y.toFixed(4)},${CAM.z.toFixed(4)});float d=dot(r,c);float l=length(r-c*d);if(d>.5&&l<1.25&&vWp.y>uHero.y-.35){vec2 q=mod(floor(gl_FragCoord.xy),3.);if(l<1.05||mod(q.x+q.y,2.)>.5){if(q.x+q.y>.5)discard;}}}
`;
function deepMat(bg,extra={},see=false){ const m=new THREE.MeshLambertMaterial({color:'#fff',...extra}),h=parseInt(bg.slice(1),16),v=new THREE.Vector3((h>>16)/255,(h>>8&255)/255,(h&255)/255);
  m.onBeforeCompile=s=>{s.uniforms.uBg={value:v};s.uniforms.uHero=uHero;
    s.vertexShader='varying float vHt;'+SEE_V+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nvec4 hp=vec4(transformed,1.);\n#ifdef USE_INSTANCING\nhp=instanceMatrix*hp;\n#endif\nhp=modelMatrix*hp;vHt=hp.y;vWp=hp.xyz;');
    s.fragmentShader='varying float vHt;uniform vec3 uBg;'+SEE_F+s.fragmentShader.replace('#include <fog_fragment>','gl_FragColor.rgb=mix(uBg,gl_FragColor.rgb,smoothstep(-4.6,-.2,vHt));');if(see)s.fragmentShader=s.fragmentShader.replace('void main() {','void main() {\nsee();');}; m.customProgramCacheKey=()=>'deep'+see; return m; }
function inst(group,geo,mat,list,shadow=true){ if(!list.length)return; const m=new THREE.InstancedMesh(geo,mat,list.length),o=new THREE.Object3D(); m.frustumCulled=false;
  list.forEach((l,i)=>{o.position.set(...l.p);o.rotation.set(0,l.a||0,0);o.scale.setScalar(l.s||1);if(l.sy)o.scale.y=l.sy;o.updateMatrix();m.setMatrixAt(i,o.matrix);}); m.castShadow=shadow;m.receiveShadow=true;group.add(m); return m; }
const DECOR={
  krypt:{ wall:()=>merge([['box','#2a1216',[0,1,.01],[.6,.62,.06]],...skull(.93,1.05,0,.1),['box','#a98a68',[0,.63,.1],[.72,.08,.22]]]), every:2,
    floor:[()=>merge([...skull(.16,.8),...bone(.3,.06,.05,.5,.7)]),()=>merge([...bone(0,.06,0,.55,.3),...bone(.1,.13,.05,.5,1.6)]),()=>merge([['cyl','#f4e3c0',[0,.14,0],[.13,.28,.13]],['cyl','#f4e3c0',[.17,.08,.08],[.11,.16,.11]],['cone','#ffb050',[0,.35,0],[.08,.16,.08]]])],
    pillar:()=>merge([['box','#7a5648',[0,.15,0],[.86,.3,.86]],['cyl','#5c3c34',[0,1.1,0],[.5,1.8,.5]],...[0,1,2,3,4,5,6,7].flatMap(i=>skull(.55+(i>>2)*.5,.75,Math.sin(i*1.57+(i>>2)*.78)*.27,Math.cos(i*1.57+(i>>2)*.78)*.27)),['box','#7a5648',[0,1.95,0],[.8,.22,.8]]]) },
  druknet:{ wall:()=>merge([['cone','#1f5a45',[-.2,.95,.08],[.2,1.1,.1],[Math.PI,0,0]],['cone','#2f7d58',[.08,1.1,.08],[.17,.8,.1],[Math.PI,0,0]],['cone','#1f5a45',[.3,.9,.08],[.18,1.2,.1],[Math.PI,0,0]]]), every:2,
    floor:[()=>merge([['cone','#ff8f7a',[0,.22,0],[.1,.5,.1],[0,0,.3]],['cone','#ff8f7a',[.12,.2,0],[.09,.45,.09],[0,0,-.4]],['cone','#ffb39c',[0,.17,.1],[.09,.4,.09],[.4,0,0]]]),()=>merge([['box','#8a5d35',[0,.16,0],[.55,.32,.4]],['box','#c79a4d',[0,.17,0],[.1,.35,.43]]]),()=>merge([['cone','#2f7d58',[0,.35,0],[.14,.7,.08]],['cone','#1f5a45',[.14,.25,.05],[.12,.5,.08]]])],
    pillar:()=>merge([['box','#2c5f5f',[0,.12,0],[.88,.24,.88]],['cyl','#8fbfae',[0,.85,0],[.56,1.3,.56]],['tor','#d8f0c8',[0,.55,0],[.66,.66,1],[Math.PI/2,0,0]],['cone','#8fbfae',[.06,1.6,0],[.5,.35,.5],[0,0,.25]],['cone','#1f5a45',[.2,1.05,.2],[.2,.9,.12],[Math.PI,.8,0]]]) },
  kapell:{ wall:()=>merge([['box','#221f45',[0,1.05,.0],[.62,1.2,.06]],['box','#5d8cff',[-.14,.9,.03],[.22,.7,.05]],['box','#e0508c',[.14,.9,.03],[.22,.7,.05]],['cone','#ffc85a',[0,1.42,.03],[.5,.34,.05]]]), every:3,
    floor:[()=>merge([['box','#5e3b34',[0,.24,0],[1.1,.08,.32]],['box','#4a2c28',[0,.45,-.16],[1.1,.4,.06]],['box','#4a2c28',[-.48,.12,0],[.08,.24,.3]],['box','#4a2c28',[.48,.12,0],[.08,.24,.3]]]),()=>merge([['box','#b03a4c',[0,.05,0],[.34,.08,.44],[0,.4,0]],['box','#f4ead0',[0,.1,0],[.3,.03,.4],[0,.4,0]]]),()=>merge([['cyl','#8d89b8',[0,.14,0],[.12,.28,.12]],['cyl','#8d89b8',[.18,.09,.05],[.1,.18,.1]]])],
    pillar:()=>merge([['box','#3b3768',[0,.15,0],[.9,.3,.9]],['cyl','#8b86c0',[0,1.2,0],[.34,2,.34]],['cyl','#7a75b0',[.18,1.15,.18],[.2,1.9,.2]],['cyl','#7a75b0',[-.18,1.15,.18],[.2,1.9,.2]],['cyl','#7a75b0',[.18,1.15,-.18],[.2,1.9,.2]],['box','#3b3768',[0,2.2,0],[.84,.2,.84]]]) },
  galleri:{ wall:()=>merge([['box','#d9a441',[0,1.05,.0],[.72,.92,.08]],['box','#1f5f6b',[0,1.05,.04],[.54,.74,.04]],['sph','#f6d9c8',[0,1.12,.07],[.22,.28,.04]],['cone','#a8304a',[0,.84,.07],[.4,.34,.04]]]), every:2,
    floor:[()=>merge([['box','#8fd8d0',[0,.03,0],[.4,.04,.16],[0,.5,0]],['box','#c8fff6',[.2,.04,.18],[.2,.04,.28],[0,1,0]]]),()=>merge([['sph','#fff6ee',[0,.2,0],[.36,.42,.38]],['box','#e6cfc4',[.03,.09,.14],[.09,.12,.12]]]),()=>merge([['tap','#a8304a',[0,.2,0],[.3,.4,.3]],['cyl','#d9a441',[0,.42,0],[.22,.06,.22]]])],
    pillar:()=>merge([['box','#d9a441',[0,.08,0],[.86,.16,.86]],['box','#fff6ee',[0,.35,0],[.7,.42,.7]],['cone','#fff6ee',[0,1.05,0],[.6,1.1,.5]],['sph','#fff6ee',[0,1.35,0],[.42,.36,.36]],['cyl','#fff6ee',[.25,1.45,0],[.13,.5,.13],[0,0,-.8]]]) },
  klokke:{ wall:()=>merge([['box','#a8182a',[0,1.0,.03],[.52,1.3,.05]],['cone','#a8182a',[0,.27,.03],[.52,.3,.05],[Math.PI,0,0]],['tap','#e0aa55',[0,1.1,.07],[.28,.3,.05]]]), every:2,
    floor:[()=>merge([...skull(.16,.8),...bone(.3,.06,.05,.5,.7)]),()=>merge([['tap','#c78a3a',[0,.18,0],[.36,.34,.36],[0,0,1.3]]])],
    pillar:()=>merge([['box','#42252b',[0,.15,0],[.9,.3,.9]],['cyl','#7a5a5e',[0,1.2,0],[.44,2,.44]],['tap','#c78a3a',[0,2.35,0],[.7,.6,.7]],['sph','#e0aa55',[0,2.05,0],[.2,.2,.2]]]) }
};
