// Copia en JavaScript de Source/ReverbEngine.h, para medir el sonido sin compilar.
const N=16,TAU=6.2831853,STEP=[23,47,79];
const LINE=[31.3,34.7,37.9,41.1,44.9,48.7,52.3,56.9,60.7,65.3,69.1,74.3,79.7,84.1,90.1,96.7];
class Delay{constructor(s){let n=16;while(n<s+4)n*=2;this.b=new Float32Array(n);this.m=n-1;this.w=0}
 push(v){this.w=(this.w+1)&this.m;this.b[this.w]=v}
 read(d){const i=d|0,f=d-i,w=this.w,m=this.m,B=this.b,a=B[(w-i+1)&m],b=B[(w-i)&m],c=B[(w-i-1)&m],e=B[(w-i-2)&m];
  return(((.5*(e-a)+1.5*(b-c))*f+(a-2.5*b+2*c-.5*e))*f+.5*(c-a))*f+b}}
function had(v){for(let h=1;h<N;h*=2)for(let i=0;i<N;i+=2*h)for(let j=i;j<i+h;j++){const a=v[j],b=v[j+h];v[j]=a+b;v[j+h]=a-b}for(let i=0;i<N;i++)v[i]*=.25}
const DEF={decay:2.5,size:.55,preDelayMs:15,warmth:.5,motion:.5,lowCutHz:120,width:1};
const sc=s=>.35+1.15*s;
class Suave{constructor(fs,p={}){this.fs=fs;this.t={...DEF,...p};this.c={...this.t};let r=12345;
  const rnd=()=>{r=(Math.imul(r,1664525)+1013904223)>>>0;return(r>>>8)/16777216};
  this.db=[];this.ds=[];this.d=[];for(let s=0;s<3;s++){this.db[s]=[];this.ds[s]=[];this.d[s]=[];for(let c=0;c<N;c++){const b=STEP[s]*.001*fs*(c+rnd())/N;this.db[s][c]=b;this.ds[s][c]=rnd()<.5?-1:1;this.d[s][c]=new Delay((b*1.5|0)+8)}}
  this.lb=LINE.map(x=>x*.001*fs);this.l=this.lb.map(b=>new Delay((b*1.5+.0016*fs|0)+8));
  this.w=this.lb.map((_,c)=>TAU*(.13+.6*((c*7)%N)/N)/fs);this.ph=this.lb.map((_,c)=>TAU*c/N);
  this.pre=[0,1].map(()=>new Delay((.2*fs|0)+8));this.lp=new Float64Array(N);this.g=new Float64Array(N);this.a=new Float64Array(N);
  this.hp=[0,0];this.to=[0,0];this.scale=sc(this.t.size);this.ps=this.t.preDelayMs*.001*fs;this.k=0;this.fz=+!!this.t.freeze;
  this.sl=1-Math.exp(-1/(.25*fs));this.cs=1-Math.exp(-16/(.05*fs));this.x=new Float64Array(N);this.y=new Float64Array(N);this.f=new Float64Array(N)}
 upd(){const c=this.c,fs=this.fs,ratio=1-.85*c.warmth,cr=Math.cos(TAU*6000/fs);
  for(let i=0;i<N;i++){this.g[i]=10**(-3*this.lb[i]*this.scale/fs/c.decay);const rr=this.g[i]**(2*(1/ratio-1)),q=1-rr,p=1-rr*cr;this.a[i]=q<1e-5?0:(p-Math.sqrt(Math.max(0,p*p-q*q)))/q}const g=this.g[8];for(let i=0;i<N;i++){this.g[i]+=this.fz*(.99995-this.g[i]);this.a[i]*=1-this.fz}
  this.md=c.motion*.5*.0016*fs;this.og=.8*(1-g*g)**.35;this.hc=1-Math.exp(-TAU*c.lowCutHz/fs);this.tc=1-Math.exp(-TAU*Math.min(.45*fs,18000-12000*c.warmth)/fs)}
 tone(v,i){this.hp[i]+=this.hc*(v-this.hp[i]);this.to[i]+=this.tc*(v-this.hp[i]-this.to[i]);return this.to[i]}
 process(L,R){const{x,y,f}=this;if(this.k===0){for(const n of['decay','warmth','motion','lowCutHz','width'])this.c[n]+=this.cs*(this.t[n]-this.c[n]);this.fz+=this.cs*(+!!this.t.freeze-this.fz);this.upd()}this.k=(this.k+1)%16;
  this.scale+=this.sl*(sc(this.t.size)-this.scale);this.ps+=this.sl*(this.t.preDelayMs*.001*this.fs-this.ps);
  this.pre[0].push(L);this.pre[1].push(R);const l=(1-this.fz)*this.pre[0].read(1+this.ps),r=(1-this.fz)*this.pre[1].read(1+this.ps);
  for(let c=0;c<N;c++)x[c]=(c&1?r:l)*.35355339;
  for(let s=0;s<3;s++){for(let c=0;c<N;c++){const d=this.d[s][c];d.push(x[c]);x[c]=this.ds[s][c]*d.read(1+this.db[s][c]*this.scale)}had(x)}
  for(let c=0;c<N;c++){this.ph[c]+=this.w[c];const v=this.l[c].read(this.lb[c]*this.scale+this.md*(1+Math.sin(this.ph[c])));this.lp[c]=v+this.a[c]*(this.lp[c]-v);y[c]=f[c]=this.g[c]*this.lp[c]}
  had(f);for(let c=0;c<N;c++)this.l[c].push(x[c]+f[c]);
  let a=0,b=0;for(let c=0;c<N;c+=2){const g=c&4?-1:1;a+=g*(y[c]+.4*x[c]);b+=g*(y[c+1]+.4*x[c+1])}
  a=this.tone(a*this.og,0);b=this.tone(b*this.og,1);const m=.5*(a+b),s=.5*(a-b)*this.c.width;return[m+s,m-s]}}
// Reverb digital antigua (4 peines + 2 pasa-todo, Schroeder): la referencia "metalica".
class Clasica{constructor(fs,p={}){const T=p.decay||2.5;this.ch=[0,23].map(o=>({c:[1116,1188,1277,1356].map(n=>{n=Math.round((n+o)*fs/44100);return{b:new Float32Array(n),i:0,g:10**(-3*n/fs/T)}}),a:[556,225].map(n=>({b:new Float32Array(Math.round((n+o)*fs/44100)),i:0}))}))}
 process(L,R){return this.ch.map((h,k)=>{const x=(k?R:L)*.25;let s=0;for(const c of h.c){const o=c.b[c.i];c.b[c.i]=x+c.g*o;c.i=(c.i+1)%c.b.length;s+=o}for(const a of h.a){const o=a.b[a.i],v=s+.5*o;a.b[a.i]=v;a.i=(a.i+1)%a.b.length;s=o-.5*v}return s})}}
module.exports={Suave,Clasica,Delay};
