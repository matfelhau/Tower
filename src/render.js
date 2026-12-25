/* PIKSELMOTOREN. Tegner alt i lav oppløsning i ett bilde, med dybde, og fargelegger fra faste fargeramper.
   Verden (gulv, vegger, pynt) lyssettes én gang per etasje. Figurer, effekter og vann tegnes hvert bilde. */
const R={}; {
const A=self.ASSETS, KY=29.394, DX=-.612372, DY=-.5, WH=84, TL=192, INF=1e9;
const MN=Object.keys(A.pal), MI={}; MN.forEach((n,i)=>MI[n]=i);
const EMI=new Uint8Array(256); for(const n of['eye','fire','soul','arc','slime','fr','fg'])EMI[MI[n]]=1;
const RL=MN.map(n=>A.pal[n].length), BAY=[0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5].map(v=>v/16-.47);
const rgb=(r,g,b)=>(255<<24|b<<16|g<<8|r)>>>0, hex=h=>rgb(parseInt(h.slice(1,3),16),parseInt(h.slice(3,5),16),parseInt(h.slice(5,7),16)), ramp=n=>A.pal[n].map(v=>(v|0xff000000)>>>0);
const INK=hex('#0b0610'), hyp=Math.hypot, cl=(v,a,b)=>v<a?a:v>b?b:v, fl=Math.floor;
/* Farger per tema: [bakgrunn, grunnlys, hovedtone (gange, pluss), flammerampe] */
const LOOK={ krypt:['#09060f',.19,[1.16,1,.80],[10,2,-4],'fire','stone'], druknet:['#041114',.22,[1.0,1.10,.78],[4,8,-6],'fg','w_d'], kapell:['#06050f',.20,[1.26,1.04,.66],[14,6,-8],'fire','w_c'],
  galleri:['#2a1022',.23,[.90,1.08,1.04],[0,6,6],'soul','f_g'], klokke:['#0d0306',.20,[1.24,.88,.76],[12,-2,-6],'fr','w_b'] };
let LUT,BG,TH,AMB,REMAP; const SOUL=[[.62,1.10,1.12],[-6,10,10]];
function theme(k){ TH=k; const L=LOOK[k]; BG=hex(L[0]);AMB=L[1];REMAP=MI[L[5]]; LUT=new Uint32Array(MN.length*256);
  MN.forEach((n,m)=>A.pal[n].forEach((c,i)=>{for(let w=0;w<4;w++)for(let s=0;s<4;s++){const o=[c&255,c>>8&255,c>>16&255].map((v,q)=>{v=v*(1+(L[2][q]-1)*w/3)+L[3][q]*w/3;v=v*(1+(SOUL[0][q]-1)*s/3)+SOUL[1][q]*s/3;return cl(Math.round(v),0,255);});LUT[((m*16+i)*4+w)*4+s]=rgb(...o);}})); }
/* ---------- innlasting ---------- */
const SH={}; async function sheet(n){ const a=A[n],im=new Image();im.src=a.png;await im.decode();const c=document.createElement('canvas');c.width=im.width;c.height=im.height;const x=c.getContext('2d',{willReadFrequently:true});x.drawImage(im,0,0);const d=x.getImageData(0,0,c.width,c.height).data,N=c.width*c.height,r=new Uint8Array(N),g=new Uint8Array(N),b=new Uint8Array(N);for(let i=0;i<N;i++){r[i]=d[i*4];g[i]=d[i*4+1];b[i]=d[i*4+2];} a.png=null;SH[n]={...a,W:c.width,r,g,b}; }
R.load=async step=>{const l=Object.keys(A).filter(n=>A[n].png);for(let i=0;i<l.length;i++){await sheet(l[i]);step((i+1)/l.length);}};
/* ---------- verden ---------- */
let WX,WY,WW,WHt,WC,WZ,WL,F,lights=[],c0,c1,r0,r1; // bakt bilde med forskyvning (WX,WY)
const DIA=[]; for(let y=0;y<24;y++)for(let x=-24;x<24;x++){const a=((y+.5)/12+(x+.5)/24)/2,b=((y+.5)/12-(x+.5)/24)/2;if(a>=0&&a<1&&b>=0&&b<1)DIA.push([x,y,fl(a*24),fl(b*24),a,b]);}
const zOf=(x,y,z)=>DX*(x+z)+DY*y;
let near=[]; function pick(x,z,r=1.2){near=lights.filter(l=>hyp(l.x-x,l.z-z)<l.r+r);}
function put(X,Y,z,mt,tn,x,y,zz,nx,ny,nz,mul,fade){ if(X<c0||X>=c1||Y<r0||Y>=r1)return; const p=(Y-WY)*WW+X-WX; if(z>=WZ[p])return; WZ[p]=z; const b=BAY[(Y&3)*4+(X&3)];
  if(EMI[mt]){WC[p]=LUT[(mt*16+cl(fl(tn/255*RL[mt]),0,RL[mt]-1))*16];WL[p]=255;return;}
  let v=AMB+AMB*.5*ny,w=0,s=0; for(const l of near){const a=l.x-x,e=l.y-y,c=l.z-zz,d=Math.sqrt(a*a+e*e+c*c);if(d>=l.r)continue;const lm=(nx*a+ny*e+nz*c)/d*.85+.15;if(lm<=0)continue;const f=l.i*Math.pow(1-d/l.r,1.4)*lm;v+=TH=='galleri'?f*.72:f;if(l.s)s+=f;else w+=f;}
  WL[p]=cl((w+s)*430*mul,0,255); v*=mul; const t=tn/110-1; v+=t*cl(.35+v,.3,1.1); const n=RL[mt],i=cl(fl(cl(v,0,.999)*n+b*.42),0,n-1); w=cl(fl(w*2.6+b*.5),0,3);s=cl(fl(s*2.8+b*.5),0,3); WC[p]=fade&&fade<=b+.5?BG:LUT[((mt*16+i)*4+w)*4+s]; }
const texRow=()=>A.tex.k.indexOf(TH);
function floorTex(u,v){const T=SH.tex,p=(texRow()*TL+v)*T.W+u;return[T.r[p],T.g[p]];}
function wallTex(u,v,dc){const T=SH.tex,o=(5*TL+texRow()*WH+v)*T.W;if(dc>=0){const p=o+TL+dc*24+((u%24)+24)%24;if(T.r[p]!=255)return[T.r[p],T.g[p]];}const p=o+((u%TL)+TL)%TL;return[T.r[p],T.g[p]];}
function faceX(x1,z0,z1,ya,yb,dc=-1,uo=0){ const n=Math.round((z1-z0)*24),X0=Math.round((x1-z1)*24); for(let c=0;c<n;c++){const z=z1-(c+.5)/24,X=X0+c;if(X<c0||X>=c1)continue;const s=(x1+z)*12,Y0=Math.ceil(s-yb*KY-.5),Y1=Math.ceil(s-ya*KY-.5);col(X,Y0,Y1,s,x1,z,1,0,fl(z*24-uo),dc,true);} }
function faceZ(z1,x0,x1,ya,yb,dc=-1,uo=0){ const n=Math.round((x1-x0)*24),X0=Math.round((x0-z1)*24); for(let c=0;c<n;c++){const x=x0+(c+.5)/24,X=X0+c;if(X<c0||X>=c1)continue;const s=(x+z1)*12,Y0=Math.ceil(s-yb*KY-.5),Y1=Math.ceil(s-ya*KY-.5);col(X,Y0,Y1,s,x,z1,0,1,fl(x*24-uo),dc,false);} }
function col(X,Y0,Y1,s,x,z,nx,nz,u,dc,mir){ for(let Y=Math.max(Y0,r0);Y<Math.min(Y1,r1);Y++){const y=(s-Y-.5)/KY; let v=fl(y*KY),mul=1,fade=0; if(v<0){fade=cl(1+y/2.3,.001,1);mul=Math.min(1,fade*.9);v=WH-1-((-v)%WH);if(fade>.75)fade=0;} else v=Math.min(v,WH-1); const uu=mir&&dc>=0?fl(u/24)*24+23-(((u%24)+24)%24):u,t=wallTex(uu,v,y>=0?dc:-1); put(X,Y,zOf(x,y,z),t[0],t[1],x,y,z,nx,0,nz,mul,fade);} }
function boxTop(x0,x1,z0,z1,y){ const X0=fl((x0-z1)*24),X1=Math.ceil((x1-z0)*24),Y0=fl((x0+z0)*12-y*KY),Y1=Math.ceil((x1+z1)*12-y*KY); for(let Y=Y0;Y<Y1;Y++)for(let X=X0;X<X1;X++){const s=(Y+.5+y*KY)/12,d=(X+.5)/24,x=(s+d)/2,z=(s-d)/2;if(x<x0||x>=x1||z<z0||z>=z1)continue;const u=fl(x*24),v=fl(z*24),e=((u%11)+11)%11==0||((v%13)+13)%13==0; put(X,Y,zOf(x,y,z),MI[LOOK[TH][5]],e?80:122,x,y,z,0,1,0,1,0);} }
const gone=c=>!c||c.out;
function tile(c){ const i=c.i,j=c.j,h=c.h,X0=(i-j)*24,Y0=(i+j-1)*12-Math.round(h*KY); if(X0+24<c0||X0-24>=c1||Y0>=r1||Y0+110<r0)return; pick(i,j); const u0=((i%8)+8)%8*24,v0=((j%8)+8)%8*24,wa=R.walls.has(at(i-1,j)),wb=R.walls.has(at(i,j-1));
  for(const [dx,dy,u,v,a,b] of DIA){const X=X0+dx,Y=Y0+dy;if(X<c0||X>=c1||Y<r0||Y>=r1)continue;const t=floorTex(u0+u,v0+v),x=i-.5+a,z=j-.5+b;let m=1;if((wa&&a+BAY[(Y&3)*4+(X&3)]*.2<.28)||(wb&&b+BAY[(Y&3)*4+(X&3)]*.2<.28))m=.7;put(X,Y,zOf(x,h,z),t[0],t[1],x,h,z,0,1,0,m,0);}
  const nx=F.cells[at(i+1,j)],nz=F.cells[at(i,j+1)]; if(gone(nx)||nx.h<h)faceX(i+.5,j-.5,j+.5,gone(nx)?-2.4:nx.h,h); if(gone(nz)||nz.h<h)faceZ(j+.5,i-.5,i+.5,gone(nz)?-2.4:nz.h,h); }
function wall(w){ const {i,j}=w,X=(i-j)*24,Y=(i+j)*12;if(X+30<c0||X-30>=c1||Y+90<r0||Y-100>=r1)return; pick(i+.4,j+.4,1.6); const H=w.H,B=(x0,x1,z0,z1)=>{boxTop(x0,x1,z0,z1,H);faceX(x1,z0,z1,-2.4,H,w.fx&&x1==i+.5&&z1-z0==1?w.dc:-1,-12);faceZ(z1,x0,x1,-2.4,H,w.fz&&z1==j+.5&&x1-x0==1?w.dc:-1,-12);};
  if(w.fx)B(i+2/24,i+.5,j-.5,j+.5); if(w.fz)B(i-.5,i+.5,j+2/24,j+.5); if(!w.fx&&!w.fz)B(i+2/24,i+.5,j+2/24,j+.5); }
const NX=new Float32Array(256),NY=new Float32Array(256),NZ=new Float32Array(256); for(let i=0;i<256;i++){const x=(i>>4)/7.5-1,z=(i&15)/7.5-1;NX[i]=x;NZ[i]=z;NY[i]=Math.sqrt(Math.max(0,1-x*x-z*z));}
const TV=new Float32Array(256),TW=new Uint8Array(256); let tk;
function table(x,y,z,fill=1){ const L=lights.filter(l=>hyp(l.x-x,l.z-z)<l.r).map(l=>{const a=l.x-x,e=l.y-y,c=l.z-z,d=hyp(a,e,c)||1;return d<l.r?[a/d,e/d,c/d,l.i*Math.pow(1-d/l.r,1.4),l.s]:null;}).filter(Boolean);
  for(let i=0;i<256;i++){let v=AMB*(1+.5*NY[i])+fill*(.07+.20*Math.max(0,NX[i]*.45+NY[i]*.5+NZ[i]*.74)),w=0,s=0;const r=-.55*NX[i]+.6*NY[i]+.1*NZ[i];if(r>0)v+=.22*r*r;for(const l of L){const m=(l[0]*NX[i]+l[1]*NY[i]+l[2]*NZ[i])*.85+.15;if(m>0){const f=m*l[3];v+=f;l[4]?s+=f:w+=f;}}TV[i]=v;TW[i]=Math.min(3,fl(w*2.6))*4+Math.min(3,fl(s*2.8));} }
function pcol(m,g,b){ if(m==MI.stone&&REMAP>=0)m=REMAP; const n=RL[m]; if(EMI[m])return LUT[(m*16+Math.min(n-1,fl(g/256*n)))*16]; const t=g/110-1; let v=TV[b];v+=t*cl(.35+v,.3,1.1);return LUT[(m*16+cl(fl(cl(v,0,.999)*n),0,n-1))*16+TW[b]]; }
const ecol=(m)=>{if(m==MI.stone)m=REMAP;return LUT[(m*16+(RL[m]>6?1:0))*16];};
function propIn(n,x,y,z){ const S=SH.props,f=S.f[n],[sx,sy,w,h,ox,oy]=f,X0=Math.round((x-z)*24)+ox,Y0=Math.round((x+z)*12-y*KY)+oy,zf=zOf(x,y,z); if(X0+w<c0||X0>=c1||Y0+h<r0||Y0>=r1)return; table(x+.15,y+.8,z+.15,.6);
  for(let b=0;b<h;b++)for(let a=0;a<w;a++){const p=(sy+b)*S.W+sx+a,q=S.r[p];if(q==255)continue;const X=X0+a,Y=Y0+b;if(X<c0||X>=c1||Y<r0||Y>=r1)continue;const d=zf+S.g[p+512]/55-2.2-.02,o=(Y-WY)*WW+X-WX;if(d>=WZ[o])continue;WZ[o]=d;WC[o]=q==250?INK:q>=64?ecol(q-64):pcol(q,S.g[p],S.b[p]);} }
function bake(x0,y0,x1,y1){ [x0,y0,x1,y1]=[x0,y0,x1,y1].map(fl); c0=Math.max(WX,x0);c1=Math.min(WX+WW,x1);r0=Math.max(WY,y0);r1=Math.min(WY+WHt,y1); for(let Y=r0;Y<r1;Y++){const p=(Y-WY)*WW-WX;WC.fill(BG,p+c0,p+c1);WZ.fill(INF,p+c0,p+c1);WL.fill(0,p+c0,p+c1);}
  for(const c of F.cells)if(c&&!c.out)tile(c); for(const w of F.walls)wall(w); for(const q of R.props)if(!(q.c&&q.c.out))propIn(q.n,q.x,q.y,q.z); }
R.addLight=l=>{lights.push(l);const X=Math.round((l.x-l.z)*24),Y=Math.round((l.x+l.z)*12);bake(X-l.r*34-24,Y-l.r*17-100,X+l.r*34+24,Y+l.r*17+90);};
R.cell=(c,out)=>{ const X=(c.i-c.j)*24,Y=(c.i+c.j-1)*12; if(out&&!c.spr)c.spr=grab(c); c.out=out; bake(X-24,Y-12,X+24,Y+100); };
function grab(c){ const s=[WX,WY,WW,WHt,WC,WZ,WL];WX=(c.i-c.j)*24-24;WY=(c.i+c.j-1)*12-12;WW=48;WHt=84;WC=new Uint32Array(48*84);WZ=new Float32Array(48*84).fill(INF);WL=new Uint8Array(48*84);[c0,c1,r0,r1]=[WX,WX+48,WY,WY+84];const n=[at(c.i+1,c.j),at(c.i,c.j+1)].map(k=>[k,F.cells[k]]);n.forEach(([k])=>F.cells[k]=null);tile(c);n.forEach(([k,v])=>F.cells[k]=v);const o={X:WX,Y:WY,c:WC,z:WZ};[WX,WY,WW,WHt,WC,WZ,WL]=s;return o; }
R.build=f=>{ F=f; theme(f.T.decor); const r=RNG(f.spec.seed+5),dark=f.spec.rules.includes('morke'),k=TH; lights=[];R.props=[];R.flames=[];R.walls=new Set(f.walls.map(w=>at(w.i,w.j)));if(dark)AMB*=.85;
  let a=1e9,b=1e9,c=-1e9,d=-1e9; for(const q of[...f.cells.filter(Boolean),...f.walls]){const X=(q.i-q.j)*24,Y=(q.i+q.j)*12;a=Math.min(a,X);c=Math.max(c,X);b=Math.min(b,Y);d=Math.max(d,Y);} WX=a-40;WY=b-120;WW=c-a+80;WHt=d-b+240; WC=new Uint32Array(WW*WHt);WZ=new Float32Array(WW*WHt);WL=new Uint8Array(WW*WHt);
  const add=(n,x,y,z,c)=>{R.props.push({n,x,y,z,c});for(const q of SH.props.fl[n]||[]){R.flames.push({x:x+q[0],y:y+q[1],z:z+q[2],s:q[3],c});if(q[3]<1&&!lights.some(l=>hyp(l.x-x,l.z-z)<.8))lights.push({x:x+q[0],y:y+.7,z:z+q[2],i:.4,r:2.4});}};
  let n=0; for(const w of f.walls){ w.H=[58,66,74,84][fl(r()*4)]/KY;w.dc=-1; if(w.fx==w.fz)continue; n++; const px=w.fx?w.i+.5:w.i,pz=w.fz?w.j+.5:w.j; if(n%7==3){add(w.fx?'brX':'brZ',px,0,pz);w.H=84/KY;lights.push({x:px+(w.fx?.45:0),y:1.9,z:pz+(w.fz?.45:0),i:dark?.55:.95,r:dark?3.4:5});}
    else if(n%(k=='kapell'||k=='galleri'?2:3)==0){w.dc=fl(r()*3);w.H=84/KY;if(k=='krypt'&&w.dc!=1)add(w.fx?'niX':'niZ',px,0,pz);if(k=='klokke'&&w.dc==1)lights.push({x:px+(w.fx?.4:0),y:1,z:pz+(w.fz?.4:0),i:.5,r:3});} }
  for(const q of f.cells)if(q&&q.solid)add(k+'_s'+fl(r()*3),q.i,q.h,q.j);
  const cr=f.spec.rules.includes('rasgulv'); for(const q of f.decor){if(cr&&!q.c.keep)continue;add(k+'_d'+fl(q.v*4),q.c.i+q.x,q.c.h,q.c.j+q.z);}
  if(!f.T.boss)add('port',f.gate.i,f.gate.h,f.gate.j); for(const q of f.lights)add('lys',q.i,q.h,q.j);
  for(const q of f.cells)if(q){q.out=false;q.spr=null;} bake(-1e9,-1e9,1e9,1e9); };
/* ---------- bildet ---------- */
let VG,VW=480,VH=270,FB,ZB,img,ctx,cxp=0,cyp=0,eyes=[]; const cv=()=>R.canvas;
R.size=(w,h)=>{VW=w;VH=h;const c=cv();c.width=w;c.height=h;ctx=c.getContext('2d');img=ctx.createImageData(w,h);FB=new Uint32Array(img.data.buffer);ZB=new Float32Array(w*h);R.VW=w;R.VH=h;VG=new Float32Array(w*h);for(let y=0;y<h;y++)for(let x=0;x<w;x++){const a=(x/w-.5)*2,b=(y/h-.5)*2;VG[y*w+x]=Math.max(0,Math.pow(Math.abs(a),3.2)+Math.pow(Math.abs(b),3.2)-.35)*.75+BAY[(y&3)*4+(x&3)]*.5;}};
const scr=(x,y,z)=>[Math.round((x-z)*24)-cxp,Math.round((x+z)*12-y*KY)-cyp]; R.scr=scr;
R.toWorld=(X,Y,y)=>{const s=(Y+cyp+y*KY)/12,d=(X+cxp)/24;return[(s+d)/2,(s-d)/2];};
R.begin=(x,y,z,ox=0,oy=0)=>{ cxp=Math.round((x-z)*24-VW/2+ox);cyp=Math.round((x+z)*12-y*KY-VH/2+oy);eyes=[]; for(let Y=0;Y<VH;Y++){const wy=Y+cyp-WY,p=Y*VW;let a=Math.max(0,WX-cxp),b=Math.min(VW,WX+WW-cxp);if(wy<0||wy>=WHt||a>=b){FB.fill(BG,p,p+VW);ZB.fill(INF,p,p+VW);continue;}if(a>0){FB.fill(BG,p,p+a);ZB.fill(INF,p,p+a);}if(b<VW){FB.fill(BG,p+b,p+VW);ZB.fill(INF,p+b,p+VW);}const q=wy*WW+cxp-WX;FB.set(WC.subarray(q+a,q+b),p+a);ZB.set(WZ.subarray(q+a,q+b),p+a);} };
const half=(a,b)=>(((a&0xfefefe)>>>1)+((b&0xfefefe)>>>1)|0xff000000)>>>0;
const px=(X,Y,c,z)=>{if(X<0||Y<0||X>=VW||Y>=VH)return;const p=Y*VW+X;if(z===undefined||z<ZB[p])FB[p]=c;}; R.px=px;
/* form på gulvet: fn(dx,dz) gir 0, eller [farge, blanding 1=halv 2=hel 3=mørk] */
R.ground=(x,z,h,r,fn,lift=0)=>{ const y=h+lift,X0=Math.max(0,fl((x-z)*24-cxp-r*34)),X1=Math.min(VW,Math.ceil((x-z)*24-cxp+r*34)),Y0=Math.max(0,fl((x+z)*12-y*KY-cyp-r*17)),Y1=Math.min(VH,Math.ceil((x+z)*12-y*KY-cyp+r*17)); for(let Y=Y0;Y<Y1;Y++)for(let X=X0;X<X1;X++){const s=(Y+.5+cyp+y*KY)/12,d=(X+.5+cxp)/24,a=(s+d)/2-x,b=(s-d)/2-z,zz=DX*s+DY*y,p=Y*VW+X;if(lift?zz>ZB[p]:Math.abs(ZB[p]-zz)>.07)continue;const c=fn(a,b,X+cxp,Y+cyp);if(c)FB[p]=c[1]==1?half(FB[p],c[0]):c[1]==3?half(FB[p],INK):c[0];} };
R.shadow=(x,z,h,r)=>R.ground(x+.08,z+.08,h,r,(a,b,X,Y)=>hyp(a,b)<r-.06+BAY[(Y&3)*4+(X&3)]*.12?[0,3]:0);
const WHITE=hex('#fff6dc'),RED=hex('#ff2a1c'),GH=ramp('ghost');
R.actor=(n,fi,x,y,z,o={})=>{ const S=SH[n],f=S.f[fi];if(!f)return; const [sx,sy,w,h,ox,oy]=f,[fx,fy]=scr(x,y,z),X0=fx+ox,Y0=fy+oy,zf=zOf(x,y,z)-.36; if(X0+w<0||X0>=VW||Y0+h<0||Y0>=VH)return; const rm=REMAP;REMAP=-1; if(!o.keep)table(x,y+1,z); const dis=o.dis||0;
  for(let b=Math.max(0,-Y0);b<h&&Y0+b<VH;b++){const Y=Y0+b,zz=zf-.5*Math.max(0,fy-Y)/KY;for(let a=Math.max(0,-X0);a<w&&X0+a<VW;a++){const q=(sy+b)*S.W+sx+a,m=S.r[q];if(m==255)continue;const X=X0+a,p=Y*VW+X;if(dis&&BAY[((Y>>1)&3)*4+((X>>1)&3)]+.5<dis+(b/h-.5)*.3)continue;
    if(o.fade&&b>h*.62&&((X+Y)&1))continue;
    if(zz>ZB[p]){if(o.xray&&((X+Y)&1))FB[p]=m==250?INK:half(o.xray,FB[p]);continue;}
    let c; if(m==250)c=o.rim||INK; else if(o.flash)c=o.flash; else if(o.solid)c=o.solid; else if(m>=64)c=ecol(m-64); else c=pcol(m,S.g[q],S.b[q]); if(o.ghost&&m!=250&&!EMI[m])c=half(c,GH[4+(S.g[q]>110?1:0)]); if(o.half){if((X+Y)&1)continue;c=half(c,o.half);} else ZB[p]=zz; FB[p]=c; if(m<64&&EMI[m]&&!o.flash)eyes.push(p,c); } } REMAP=rm; };
R.frame=(n,an,d,i)=>{const a=SH[n].a[an],k=a[2],dd=((Math.round(d/(2*Math.PI/k))%k)+k)%k;return a[0]+dd*a[1]+cl(i,0,a[1]-1);};
R.has=(n,an)=>!!SH[n].a[an]; R.len=(n,an)=>SH[n].a[an][1];
const RAMPS={fire:ramp('fire'),fg:ramp('fg'),soul:ramp('soul').slice(1),fr:ramp('fr'),arc:ramp('arc'),ghost:GH.slice(2)}; R.ramps=RAMPS; R.hex=hex;R.ramp=ramp;
R.flame=(x,y,z,s,t,i,rn)=>{ const F_=RAMPS[rn||LOOK[TH][4]],[fx,fy]=scr(x,y,z);if(fx<-9||fy<-30||fx>VW+9||fy>VH+30)return; const zz=zOf(x,y,z)-.15,big=s>=1,H=big?13*s:5,w=big?4.2*s:1.6,ph=t*4; for(let b=-2;b<H+3;b++)for(let a=-8;a<9;a++){const h=b/H,sw=(1.3*Math.sin(ph*2+i*1.7+b*.55)+.6*Math.sin(ph*4+i+b*.9))*Math.max(h,0)*(big?1:.45),r=Math.abs(a-sw)/w/(Math.pow(Math.max(.03,1-h),.75)*(h>.12?1.15:.75)),q=1-Math.max(r,h/(1+.13*Math.sin(ph*3+i*2.1)));if(q>0){const X=fx+a,Y=fy-b;if(X>=0&&Y>=0&&X<VW&&Y<VH){const p=Y*VW+X;if(zz<ZB[p]){FB[p]=F_[Math.min(5,fl(1.2+q*(big?5.6:6.5)*(1-.45*Math.max(h,0))))];eyes.push(p,FB[p]);}}}} };
R.portal=(g,t,open)=>{ const [fx,fy]=scr(g.i,g.h,g.j),S=RAMPS.soul,zz=zOf(g.i,g.h,g.j); for(let b=0;b<57;b++)for(let a=-19;a<=19;a++){const y=b;if(y>40&&hyp(a,(y-40)*1.15)>19)continue;const X=fx+a,Y=fy-b;if(X<0||Y<0||X>=VW||Y>=VH)continue;const p=Y*VW+X;if(zz-.5*b/KY>ZB[p])continue;const r=hyp(a*1.3,(b-28)*.85),an=Math.atan2(b-28,a),v=1.02-r/27+.2*Math.sin(an*3+r*.42-t*3); if(!open){if(v>.9&&((X+Y)&1))FB[p]=S[0];else FB[p]=INK;}else{FB[p]=S[cl(fl(v*6),0,5)];eyes.push(p,FB[p]);}ZB[p]=zz-.5*b/KY;} };
R.glow=(x,y,z,r,c)=>{const [fx,fy]=scr(x,y,z);for(let b=-r;b<=r;b++)for(let a=-r;a<=r;a++){const d=hyp(a,b)/r;if(d>1)continue;const X=fx+a,Y=fy+b;if(X<0||Y<0||X>=VW||Y>=VH)continue;if(BAY[((Y+cyp)&3)*4+((X+cxp)&3)]+.47>(1-d)*.8)continue;const p=Y*VW+X;FB[p]=half(FB[p],c);eyes.push(p,FB[p]);}};
R.orb=(x,y,z,r,rn)=>{const [fx,fy]=scr(x,y,z),S=RAMPS[rn],zz=zOf(x,y,z)-.4;for(let b=-r;b<=r;b++)for(let a=-r;a<=r;a++){const d=hyp(a,b)/(r+.4);if(d>1)continue;const X=fx+a,Y=fy+b;if(X<0||Y<0||X>=VW||Y>=VH)continue;const p=Y*VW+X;if(zz>ZB[p])continue;FB[p]=S[cl(5-fl(d*d*4.6),0,5)];eyes.push(p,FB[p]);}};
R.line=(a,b,c,z)=>{let [x0,y0]=a,[x1,y1]=b;const n=Math.max(Math.abs(x1-x0),Math.abs(y1-y0),1);for(let i=0;i<=n;i++)px(Math.round(x0+(x1-x0)*i/n),Math.round(y0+(y1-y0)*i/n),typeof c=='function'?c(i/n):c,z);};
R.fallTile=(c,dy)=>{const s=c.spr;if(!s)return;const d=Math.round(dy);const zo=-DY*0;for(let b=0;b<84;b++)for(let a=0;a<48;a++){const k=b*48+a;if(s.z[k]>1e8)continue;const X=s.X+a-cxp,Y=s.Y+b+d-cyp;if(X<0||Y<0||X>=VW||Y>=VH)continue;const p=Y*VW+X,z=s.z[k]+d/KY*.5+(d>3?.02:0);if(z<ZB[p]){const f=d>14&&BAY[(Y&3)*4+(X&3)]+.5<(d-14)/110;if(f)continue;FB[p]=s.c[k];ZB[p]=z;}}};
const sinT=new Int8Array(256);for(let i=0;i<256;i++)sinT[i]=Math.sin(i/128*Math.PI)*100;
const WS=ramp('w_d'),AL=[hex('#0a4a52'),hex('#062c36'),hex('#2f9a92'),hex('#9fe8c8')];
R.water=(wy,t)=>{ const t1=fl(t*22),t2=fl(t*31); for(let Y=0;Y<VH;Y++){const s=(Y+.5+cyp+wy*KY)/12,zw=DX*s+DY*wy;for(let X=0;X<VW;X++){const p=Y*VW+X,df=ZB[p]-zw;if(df<=0)continue;const d=(X+cxp)/24,a=(s+d)*30|0,b=(s-d)*30|0,v=sinT[(a+t1)&255]+sinT[(b*2-t2)&255]+sinT[(a*3+b*2+t1)&255]; let c;if(df<.05)c=((X+Y+t1)&3)?AL[3]:AL[2];else if(v>205)c=v>250?AL[3]:AL[2];else if(df<.5)c=half(FB[p],AL[0]);else if(df<1.1)c=half(half(FB[p],AL[1]),AL[0]);else c=((X+Y)&1)&&v<-120?AL[1]:half(AL[0],AL[1]);FB[p]=c;}} };
R.dark=(x,y,z,rad,spots)=>{ const [fx,fy]=scr(x,y,z);const S=[[fx,fy,rad*34],...spots.map(q=>[...scr(q[0],q[1],q[2]),q[3]*34])]; for(let Y=0;Y<VH;Y++){const wy=Y+cyp-WY;for(let X=0;X<VW;X++){const p=Y*VW+X;let L=0;const wx=X+cxp-WX;if(wy>=0&&wy<WHt&&wx>=0&&wx<WW)L=WL[wy*WW+wx]/255;for(let i=0;i<S.length;i++){const q=S[i],a=X-q[0],b=(Y-q[1])*1.6,d=(a*a+b*b)/(q[2]*q[2]);if(d<1)L=Math.max(L,1.25-d*1.25);}
  const f=cl(fl(L*6.5+BAY[((Y+cyp)&3)*4+((X+cxp)&3)]*.9+1.9),1,8);if(f>=6)continue;const c=FB[p],k=[0,1,2,3,5,7][f];FB[p]=(0xff000000|(((c&0xff00ff)*k>>>3)&0xff00ff)|(((c>>>8&255)*k>>>3)<<8))>>>0;}} };
R.dim=(d,left)=>{for(let p=0;p<FB.length;p++){const c=FB[p],k=left&&(p%VW)/VW+BAY[((p/VW|0)&3)*4+(p%VW&3)]*.12<.47?2:d;FB[p]=(0xff000000|(((c&0xff00ff)*k>>>3)&0xff00ff)|(((c>>>8&255)*k>>>3)<<8))>>>0;}};
R.eyes=()=>{for(let i=0;i<eyes.length;i+=2)FB[eyes[i]]=eyes[i+1];eyes=[];};
R.portrait=(cls,i,X,Y,t)=>{ const S=SH.portrett,f=S.f[['warrior','wizard','hunter'].indexOf(cls)*6+i],[sx,sy,w,h,ox,oy]=f,rm=REMAP;REMAP=-1; const L=lights,am=AMB;AMB=.17;lights=[{x:1.5,y:2.4,z:1.2,i:.56,r:7},{x:-2,y:1.6,z:.2,i:.75+.05*Math.sin(t*3),r:4.6,s:1}];table(0,1,0);lights=L;AMB=am; for(let b=0;b<h;b++)for(let a=0;a<w;a++){const q=(sy+b)*S.W+sx+a,m=S.r[q];if(m==255)continue;px(X+ox+a,Y+oy+b,m==250?INK:m>=64?ecol(m-64):pcol(m,S.g[q],S.b[q]));} REMAP=rm; };
/* mørk kant, og rødt når spilleren blir truffet */
R.vig=k=>{const e=half(RED,INK);for(let p=0;p<FB.length;p++){const v=VG[p];if(k>0&&v+k*.4>.72)FB[p]=half(FB[p],v+k*.35>1.15?RED:e);else if(v>.45)FB[p]=half(FB[p],INK);}};
R.end=()=>ctx.putImageData(img,0,0);
R.bay=BAY;R.zOf=zOf;R.half=half;R.INK=INK;R.WHITE=WHITE;R.RED=RED;R.lights=()=>lights;R.look=()=>LOOK[TH];R.bufs=()=>[FB,ZB];
}
