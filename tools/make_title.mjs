// 題名の画面の絵を、奥行きごとに4枚（空、洋館と丘、門と柵、手前の木と土手）に分けて、assets/title.bin を作る。Node.js と ffmpeg が必要。
//
//   node tools/make_title.mjs 原画.jpg [確認用の画像を保存するフォルダ]
//
// 切り分ける線は assets/img/mansion.jpg の絵に合わせて決めてある。別の絵に替えるときは、下の poly() の座標（1280×960）を描き直す。
// 隠れていたところは、まわりの色から滑らかに埋める。
//
// 形式: 絵4枚（大きさ4バイト＋JPEG、奥から順）、続けて透け具合3枚（空の分はない）。透け具合は1バイトに「値 0-15」「続く数-1」を4ビットずつ
import fs from "fs";
import { execFileSync } from "child_process";
import { fileURLToPath } from "url";
const W = 1280, H = 960;   // 切り分けるときの大きさ
const w = 344, h = 258;    // できる絵の大きさ。画面のまわりに、ずらすための余白が左右12、上下9ある
const [input, preview] = process.argv.slice(2);
const pixels = Float32Array.from(execFileSync("ffmpeg", ["-loglevel", "error", "-i", input, "-vf", `scale=${W}:${H}:flags=area`, "-pix_fmt", "rgb24", "-f", "rawvideo", "-"], { maxBuffer: 1e8 }));
const jpeg = (a, w, h, q) => execFileSync("ffmpeg", ["-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", `${w}x${h}`, "-i", "-", "-map_metadata", "-1", "-fflags", "+bitexact", "-flags:v", "+bitexact", "-pix_fmt", "yuvj420p", "-q:v", String(q), "-f", "mjpeg", "-"],
  { input: Buffer.from(Uint8ClampedArray.from(a)), maxBuffer: 1e8 });

const N=W*H, src=pixels;
const lum=a=>{const o=new Float32Array(N);for(let i=0;i<N;i++)o[i]=.3*a[i*3]+.59*a[i*3+1]+.11*a[i*3+2];return o};
const inside=(P,x,y)=>{let c=false;for(let i=0,j=P.length-1;i<P.length;j=i++){const[a,b]=P[i],[d,e]=P[j];if((b>y)!==(e>y)&&x<(d-a)*(y-b)/(e-b)+a)c=!c}return c};
const poly=(...Ps)=>{const m=new Float32Array(N);for(const P of Ps){const ys=P.map(p=>p[1]),xs=P.map(p=>p[0]);for(let y=Math.max(0,Math.min(...ys)|0);y<=Math.min(H-1,Math.max(...ys));y++)for(let x=Math.max(0,Math.min(...xs)|0);x<=Math.min(W-1,Math.max(...xs));x++)if(inside(P,x+.5,y+.5))m[y*W+x]=1}return m};
// 四角い窓の最大・最小
const run=(a,r,f)=>{const t=new Float32Array(N),o=new Float32Array(N);
 for(let y=0;y<H;y++)for(let x=0;x<W;x++){let v=a[y*W+x];for(let k=Math.max(0,x-r);k<=Math.min(W-1,x+r);k++)v=f(v,a[y*W+k]);t[y*W+x]=v}
 for(let x=0;x<W;x++)for(let y=0;y<H;y++){let v=t[y*W+x];for(let k=Math.max(0,y-r);k<=Math.min(H-1,y+r);k++)v=f(v,t[k*W+x]);o[y*W+x]=v}return o};
const mx=(a,b)=>a>b?a:b,mn=(a,b)=>a<b?a:b;
const dil=(a,r)=>run(a,r,mx),ero=(a,r)=>run(a,r,mn),close=(a,r)=>ero(dil(a,r),r);
const blur=(a,r)=>{let o=a;for(let p=0;p<2;p++){const t=new Float32Array(N),u=new Float32Array(N);for(let y=0;y<H;y++){let s=0,c=0;for(let x=-r;x<W;x++){if(x+r<W){s+=o[y*W+x+r];c++}if(x-r-1>=0){s-=o[y*W+x-r-1];c--}if(x>=0)t[y*W+x]=s/c}}for(let x=0;x<W;x++){let s=0,c=0;for(let y=-r;y<H;y++){if(y+r<H){s+=t[(y+r)*W+x];c++}if(y-r-1>=0){s-=t[(y-r-1)*W+x];c--}if(y>=0)u[y*W+x]=s/c}}o=u}return o};
// known=1 の画素だけから、残りを滑らかに埋める（縮小と拡大を重ねる）
const fill=(img,known)=>{const rec=(a,k,w,h)=>{if(w<=2||h<=2){let s=[0,0,0],c=0;for(let i=0;i<w*h;i++){c+=k[i];for(let j=0;j<3;j++)s[j]+=a[i*3+j]*k[i]}const o=new Float32Array(w*h*3);for(let i=0;i<w*h;i++)for(let j=0;j<3;j++)o[i*3+j]=c?s[j]/c:0;return o}
  const W2=(w+1)>>1,H2=(h+1)>>1,b=new Float32Array(W2*H2*3),q=new Float32Array(W2*H2);
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){const i=y*w+x,o=(y>>1)*W2+(x>>1);q[o]+=k[i];for(let j=0;j<3;j++)b[o*3+j]+=a[i*3+j]*k[i]}
  for(let i=0;i<W2*H2;i++)if(q[i]>0){for(let j=0;j<3;j++)b[i*3+j]/=q[i];q[i]=Math.min(1,q[i]/1)}
  const lo=rec(b,q,W2,H2),o=new Float32Array(w*h*3);
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){const i=y*w+x,fx=Math.max(0,Math.min(W2-1,(x-.5)/2)),fy=Math.max(0,Math.min(H2-1,(y-.5)/2)),x0=fx|0,y0=fy|0,x1=Math.min(W2-1,x0+1),y1=Math.min(H2-1,y0+1),u=fx-x0,v=fy-y0;
   for(let j=0;j<3;j++){const l=(lo[(y0*W2+x0)*3+j]*(1-u)+lo[(y0*W2+x1)*3+j]*u)*(1-v)+(lo[(y1*W2+x0)*3+j]*(1-u)+lo[(y1*W2+x1)*3+j]*u)*v;o[i*3+j]=a[i*3+j]*k[i]+l*(1-k[i])}}
  return o};return rec(img,known,W,H)};
const map=(f)=>{const o=new Float32Array(N);for(let i=0;i<N;i++)o[i]=f(i,i%W,(i/W)|0);return o};

// つながった塊のうち、小さすぎるものを捨てる
const big=(m,min)=>{const id=new Int32Array(N),o=new Float32Array(N),st=[];for(let s=0;s<N;s++){if(!m[s]||id[s])continue;const c=[s];id[s]=1;st.push(s);while(st.length){const i=st.pop(),x=i%W;for(const d of [-1,1,-W,W,-W-1,-W+1,W-1,W+1]){const k=i+d;if(k<0||k>=N||Math.abs(k%W-x)>1||!m[k]||id[k])continue;id[k]=1;c.push(k);st.push(k)}}if(c.length>=min)for(const i of c)o[i]=1}return o};
const ramp=(v,a,b)=>{const t=Math.max(0,Math.min(1,(v-a)/(b-a)));return t*t*(3-2*t)};
// ---- 手前の木と土手 ----
const zoneF=poly([[0,0],[475,0],[475,150],[340,170],[340,300],[235,335],[215,420],[300,500],[330,560],[0,560]],[[1280,0],[895,0],[895,110],[930,110],[940,220],[1005,330],[1080,360],[1085,470],[990,500],[960,560],[1280,560]]);
const solidF0=poly(
 [[62,180],[75,175],[150,180],[150,210],[142,300],[118,330],[112,420],[128,470],[175,500],[225,522],[255,540],[300,552],[322,572],[345,612],[372,632],[430,655],[500,672],[520,700],[520,960],[0,960],[0,470],[25,440],[45,390],[70,290],[78,230]],
 [[116,0],[150,0],[158,90],[152,190],[95,200],[108,110]],
 [[1160,60],[1185,60],[1215,200],[1222,330],[1235,400],[1262,450],[1280,470],[1280,960],[780,960],[780,705],[850,690],[905,650],[925,625],[985,575],[1015,545],[1060,510],[1110,490],[1160,460],[1188,420],[1196,360],[1170,310],[1160,220],[1150,130]]);
const L0=lum(src);const solidF=map((i,x,y)=>solidF0[i]&&(y>430||L0[i]<32||(L0[i]<70&&src[i*3]>src[i*3+2]+2))?1:0);
let core=map(i=>solidF[i]||(zoneF[i]&&L0[i]<30)?1:0);
core=map(i=>core[i]);const cc=close(core,3);core=map(i=>core[i]||(cc[i]&&zoneF[i]&&L0[i]<62)?1:0);
// 1〜2点だけの黒い点は、手前の木ではない
const dens=blur(core,5);core=big(map(i=>core[i]&&dens[i]>.12?1:0),420);
const nearF=dil(core,4);
const back1=fill(src,map(i=>nearF[i]?0:1));
const Lb=lum(back1);
let aF=map(i=>solidF[i]?1:core[i]?1:nearF[i]?Math.max(0,Math.min(1,(Lb[i]-L0[i])/(Lb[i]-12)*1.05-.05)):0);
const soft=blur(aF,1);aF=map((i,x,y)=>Math.max(solidF[i]?soft[i]:aF[i],ramp(y,705,765)));
const colF=fill(src,map(i=>aF[i]>.97?1:0));

// ---- 門と柵 ----
const clean1=new Float32Array(N*3);for(let i=0;i<N;i++){const k=nearF[i]?1:0;for(let j=0;j<3;j++)clean1[i*3+j]=k?back1[i*3+j]:src[i*3+j]}
const zoneG=poly([[322,532],[505,532],[505,655],[430,655],[345,612]],[[500,528],[545,528],[590,498],[600,490],[612,490],[612,655],[500,655]],[[700,486],[805,486],[805,660],[700,660]],[[795,528],[985,524],[985,578],[925,628],[905,652],[795,655]]);
const pillar=poly([[506,528],[524,516],[550,526],[548,652],[508,652]],[[757,526],[778,513],[801,526],[799,652],[760,652]]);
const L1=lum(clean1),bg=close(L1,9);
let coreG=map(i=>pillar[i]||(zoneG[i]&&L1[i]<bg[i]*(i%W>800?.8:.74)&&L1[i]<54)?1:0);
const dg=blur(coreG,4);coreG=big(map(i=>coreG[i]&&dg[i]>.14?1:0),160);
const nearG=dil(coreG,3),back2=fill(clean1,map(i=>nearG[i]?0:1)),L2b=lum(back2);
const aG=map(i=>coreG[i]?1:nearG[i]&&zoneG[i]?Math.max(0,Math.min(1,(L2b[i]-L1[i])/Math.max(8,L2b[i]-20))):0);
const colG=fill(clean1,map(i=>aG[i]>.95?1:0));
const clean2=new Float32Array(N*3);for(let i=0;i<N;i++)for(let j=0;j<3;j++)clean2[i*3+j]=nearG[i]?back2[i*3+j]:clean1[i*3+j];

// ---- 洋館と丘、奥の木 ／ 空 ----
const house=poly([[402,298],[414,300],[458,202],[458,178],[461,202],[507,243],[518,238],[516,198],[524,188],[541,190],[544,205],[543,236],[552,224],[606,222],[606,176],[592,172],[628,96],[628,72],[632,80],[684,80],[686,72],[688,98],[719,186],[709,192],[708,206],[784,207],[783,166],[790,152],[806,154],[808,196],[842,196],[845,172],[848,196],[862,234],[864,232],[880,232],[882,262],[920,260],[923,246],[926,262],[939,330],[930,334],[932,394],[962,416],[958,470],[1000,490],[1060,500],[1280,520],[1280,960],[0,960],[0,500],[240,505],[320,487],[372,478],[372,400],[368,394],[416,376],[414,302]]);
const Lc=lum(clean2),sk=close(Lc,16);
const zoneT=map((i,x,y)=>y<500&&!house[i]?1:0);
let coreT=map(i=>house[i]||(zoneT[i]&&Lc[i]<sk[i]*.74)?1:0);
const dt=blur(coreT,5);coreT=big(map(i=>coreT[i]&&dt[i]>.1?1:0),150);
const nearT=dil(coreT,4);
const known=map((i,x,y)=>nearT[i]?0:1);
let sky=fill(clean2,known);
for(let j=0;j<3;j++){const c=blur(map(i=>sky[i*3+j]),4);for(let i=0;i<N;i++)sky[i*3+j]=c[i]}
const Ls=lum(sky);
let aM=map((i)=>house[i]?1:nearT[i]&&zoneT[i]?Math.max(0,Math.min(1,(Ls[i]-Lc[i]-4)/(Ls[i]*.42))):0);
const sm=blur(aM,1);aM=map((i,x,y)=>{return house[i]?(y<480&&x>360&&x<965?sm[i]:Math.max(ramp(y,484,540),Math.min(ramp(x,330,410),1-ramp(x,900,985)))*sm[i]):aM[i]});
const colM=fill(clean2,map((i,x,y)=>house[i]?1:aM[i]>.9?1:0));

// ---- 縮めて書き出す ----
const box = (a, c) => {
  const o = new Float32Array(w * h * c);
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const x0 = x * W / w, x1 = (x + 1) * W / w, y0 = y * H / h, y1 = (y + 1) * H / h, s = new Array(c).fill(0);
    let n = 0;
    for (let v = y0 | 0; v < y1; v++) for (let u = x0 | 0; u < x1; u++) {
      const k = (Math.min(x1, u + 1) - Math.max(x0, u)) * (Math.min(y1, v + 1) - Math.max(y0, v));
      n += k;
      for (let j = 0; j < c; j++) s[j] += a[(v * W + u) * c + j] * k;
    }
    for (let j = 0; j < c; j++) o[(y * w + x) * c + j] = s[j] / n;
  }
  return o;
};
const parts = [];
for (const c of [sky, colM, colG, colF]) {
  const j = jpeg(box(c, 3), w, h, 2), size = Buffer.alloc(4);
  size.writeUInt32LE(j.length);
  parts.push(size, j);
}
for (const a of [aM, aG, aF]) {
  const v = Array.from(box(a, 1), x => Math.round(Math.max(0, Math.min(1, x)) * 15)), o = [];
  for (let i = 0; i < v.length;) {
    let n = 1;
    while (n < 16 && i + n < v.length && v[i + n] === v[i]) n++;
    o.push(v[i] << 4 | n - 1);
    i += n;
  }
  parts.push(Buffer.from(o));
}
const out = fileURLToPath(new URL("../assets/title.bin", import.meta.url));
fs.writeFileSync(out, Buffer.concat(parts));
console.log(out, fs.statSync(out).size, parts.map(p => p.length).join(" "));
if (preview) {
  const show = (name, c, a) => {
    const o = new Float32Array(N * 3);
    for (let i = 0; i < N; i++) for (let j = 0; j < 3; j++) o[i * 3 + j] = c[i * 3 + j] * a[i] + [200, 0, 200][j] * (1 - a[i]);
    fs.writeFileSync(`${preview}/${name}.jpg`, jpeg(o, W, H, 3));
  };
  show("1_sky", sky, new Float32Array(N).fill(1)), show("2_mansion", colM, aM), show("3_gate", colG, aG), show("4_trees", colF, aF);
}
