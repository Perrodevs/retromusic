const $=id=>document.getElementById(id);
const audio=$("audio"),canvas=$("upper"),ctx=canvas.getContext("2d");
const tracks=[{name:"Moonrise",artist:"RetroMusic",album:"Midnight Studies",src:"Moonrise.mp3"}];
const themes={"Lavanda":"#b7a6ef","Crimson Night":"#f1a3ae","Forest Night":"#94c7a9","Moonlight":"#a7cafa"};
const modes=["Álbum","Buddy","Vinilo","Visualizador"];
let index=0,tab="Inicio",mode="Álbum",accent=themes.Lavanda,theme="Lavanda",analyser,bins,context;
let search="",previousFrame=0,angle=0;
const cat=new Image();cat.src="/branding/mooncat.png";
const favorites=new Set();
const art=document.createElement("canvas");art.width=art.height=384;
function cover(){
  const g=art.getContext("2d"),s=art.width;
  if(tracks[index].cover){
    const img=tracks[index].cover,scale=Math.min(s/img.width,s/img.height);
    g.fillStyle="#11121a";g.fillRect(0,0,s,s);
    g.drawImage(img,(s-img.width*scale)/2,(s-img.height*scale)/2,img.width*scale,img.height*scale);
  }else{
    let seed=43;
    const rand=()=>{seed=(seed*1664525+1013904223)>>>0;return seed/4294967296;};
    const sky=g.createLinearGradient(0,0,0,s);
    sky.addColorStop(0,"#0e1025");sky.addColorStop(.55,"#655b86");sky.addColorStop(1,"#e6ae94");
    g.fillStyle=sky;g.fillRect(0,0,s,s);
    for(let i=0;i<230;i++){g.fillStyle="rgba(234,226,248,"+(.24+rand()*.65)+")";g.fillRect(rand()*s,rand()*s*.69,rand()*2+.4,1.3);}
    const disc=g.createLinearGradient(0,62,0,220);disc.addColorStop(0,"#fff1d5");disc.addColorStop(1,"#d2aaa6");
    g.fillStyle=disc;g.beginPath();g.arc(222,129,64,0,Math.PI*2);g.fill();
    g.save();g.clip();
    for(let i=0;i<130;i++){g.fillStyle="rgba(135,111,151,"+rand()*.16+")";g.beginPath();g.ellipse(160+rand()*133,68+rand()*127,1+rand()*7,1+rand()*4,0,0,Math.PI*2);g.fill();}
    g.restore();
    for(let layer=0;layer<6;layer++){
      const colors=["#8a809f","#776883","#655977","#4c405c","#343046","#212132"];
      g.fillStyle=colors[layer];g.beginPath();g.moveTo(-1,s);
      for(let x=-1;x<=s+4;x+=4){
        const y=188+layer*25+Math.sin(x/52+layer*2.5)*(20-layer)+Math.cos(x/27+layer*1.5)*8+rand()*2;
        g.lineTo(x,y);
      }
      g.lineTo(s+4,s);g.fill();
    }
    for(let i=0;i<14500;i++){g.fillStyle=i%2?"#221b3010":"#f8dfed0a";g.fillRect(rand()*s,rand()*s,1,1);}
    g.fillStyle="#efe4df";g.font="italic 30px Georgia";g.fillText("Midnight Studies",19,351);
    g.font="9px monospace";g.fillText("R E T R O M U S I C",20,368);
  }
  $("thumb").getContext("2d").drawImage(art,0,0,60,60);
}
function addButton(parent,name,action,cls){
  const b=document.createElement("button");b.textContent=name;b.onclick=action;
  if(cls)b.className=cls;parent.append(b);return b;
}
function controls(){
  $("modes").replaceChildren();
  for(const name of modes)addButton($("modes"),name,()=>{mode=name;controls();}).setAttribute("aria-pressed",mode===name);
  $("themes").replaceChildren();
  for(const [name,color] of Object.entries(themes)){
    const b=addButton($("themes"),"",()=>{theme=name;accent=color;controls();},"swatch");
    b.title=name;b.setAttribute("aria-label",name);b.setAttribute("aria-pressed",theme===name);
    const chip=document.createElement("i");chip.style.background=color;b.append(chip);
  }
  $("lower").style.setProperty("--screenaccent",accent);
}
async function play(){
  try{
    if(!context){
      context=new AudioContext();analyser=context.createAnalyser();analyser.fftSize=256;
      context.createMediaElementSource(audio).connect(analyser);analyser.connect(context.destination);
      bins=new Uint8Array(analyser.frequencyBinCount);
    }
    await context.resume();await audio.play();
  }catch{alert("No se pudo reproducir este audio.");}
}
function select(i,start=true){
  index=i;audio.src=tracks[i].src;cover();page();
  if(start)play();
}
function transport(){
  $("play").textContent=audio.paused?"▶":"Ⅱ";$("play").setAttribute("aria-label",audio.paused?"Reproducir":"Pausar");
  $("minititle").textContent=tracks[index].name;$("miniartist").textContent=tracks[index].artist;
  $("favorite").textContent=favorites.has(index)?"♥":"♡";$("favorite").setAttribute("aria-pressed",favorites.has(index));
}
function page(){
  const box=$("page");box.replaceChildren();
  const ribbon=document.createElement("div");ribbon.className="label";
  ribbon.textContent=tab==="Inicio"?"MIDNIGHT EDITION":"RETROMUSIC";box.append(ribbon);
  const h=document.createElement("h2");h.textContent={Inicio:"Tu sesión",Buscar:"Buscar",Biblioteca:"Biblioteca",Buddy:"Music Buddy"}[tab];box.append(h);
  const rows=document.createElement("div");
  function list(){
    rows.replaceChildren();let shown=0;
    tracks.forEach((t,i)=>{
      if(tab==="Buscar"&&!([t.name,t.artist,t.album].join(" ").toLowerCase().includes(search.toLowerCase())))return;
      const b=addButton(rows,"",()=>select(i),"track"+(i===index?" active":""));
      const num=document.createElement("small");num.textContent=String(i+1).padStart(2,"0");
      const label=document.createElement("span");label.textContent=t.name;
      const by=document.createElement("small");by.textContent=t.artist;label.append(by);b.append(num,label);
      b.append(document.createTextNode(i===index?"♪":"›"));shown++;
    });
    if(!shown)rows.textContent="Sin coincidencias";
  }
  if(tab==="Buddy"){
    const row=document.createElement("div");row.className="buddyrow";
    const img=new Image();img.src=cat.src;img.alt="Propuesta de mascota";
    const p=document.createElement("p");p.textContent="Mascota de marca en revisión.";
    const a=document.createElement("a");a.className="button";a.href="/gallery/";a.textContent="Elegir Buddy ↗";
    row.append(img,p);box.append(row,a);
  }else{
    if(tab==="Buscar"){
      const input=document.createElement("input");input.type="search";input.placeholder="Pista, artista o álbum";input.value=search;input.setAttribute("aria-label",input.placeholder);input.oninput=()=>{search=input.value;list();};box.append(input);
    }
    box.append(rows);list();
  }
  $("tabs").replaceChildren();
  for(const name of ["Inicio","Buscar","Biblioteca","Buddy"])addButton($("tabs"),name,()=>{tab=name;page();}).setAttribute("aria-pressed",tab===name);
  transport();
}
function txt(text,x,y,size,color="#f4f5ff",weight=500,width=400){
  ctx.fillStyle=color;ctx.font=weight+" "+size+"px -apple-system, sans-serif";
  let clipped=text;while(clipped.length&&ctx.measureText(clipped+"…").width>width)clipped=clipped.slice(0,-1);
  ctx.fillText(clipped+(clipped===text?"":"…"),x,y);
}
function waveform(x,y,w,h){
  ctx.fillStyle=accent;
  if(analyser)analyser.getByteFrequencyData(bins);
  for(let i=0;i<42;i++){
    const j=Math.min(127,Math.round(Math.pow(i/41,1.6)*100));
    const v=bins&&!audio.paused?bins[j]/255:0;
    const amp=Math.max(1,v*h);
    ctx.fillRect(x+i*w/42,y-amp/2,w/42*.55,amp);
  }
}
const time=t=>Math.floor((t||0)/60)+":"+String(Math.floor((t||0)%60)).padStart(2,"0");
function draw(now){
  requestAnimationFrame(draw);
  if(now-previousFrame<32)return;
  const dt=Math.min(100,now-previousFrame);previousFrame=now;
  if(!audio.paused)angle+=dt/3500;
  const t=tracks[index];
  ctx.setTransform(2,0,0,2,0,0);
  const g=ctx.createLinearGradient(0,0,400,240);
  g.addColorStop(0,"#171623");g.addColorStop(.7,"#0a0c14");g.addColorStop(1,accent+"24");
  ctx.fillStyle="#080a10";ctx.fillRect(0,0,400,240);ctx.fillStyle=g;ctx.fillRect(0,0,400,240);
  txt("RetroMusic",15,24,14,"#f4f5ff",700);txt("MIDNIGHT",324,23,9,accent,650);
  const state=audio.paused?"EN PAUSA":"REPRODUCIENDO";
  if(mode==="Álbum"){
    ctx.save();ctx.beginPath();ctx.roundRect(15,42,144,144,7);ctx.clip();ctx.drawImage(art,15,42,144,144);ctx.restore();
    txt(state,176,68,8,accent,700);txt(t.name,175,99,23,undefined,650,209);
    txt(t.artist,176,120,12);txt(t.album,176,140,10,"#a9a7be",500,208);waveform(176,169,199,25);
  }else if(mode==="Vinilo"){
    ctx.save();ctx.translate(90,116);ctx.rotate(angle);
    ctx.fillStyle="#272531";ctx.beginPath();ctx.arc(0,0,71,0,Math.PI*2);ctx.fill();
    for(let r=32;r<70;r+=3){ctx.strokeStyle=r%2?"#45404b":"#36303d";ctx.beginPath();ctx.arc(0,0,r,0,Math.PI*2);ctx.stroke();}
    ctx.beginPath();ctx.arc(0,0,28,0,Math.PI*2);ctx.clip();ctx.drawImage(art,-28,-28,56,56);ctx.restore();
    txt(state,175,80,9,accent);txt(t.name,175,110,22,undefined,650,208);txt(t.artist,175,132,12);waveform(176,161,194,22);
  }else if(mode==="Buddy"){
    if(cat.complete&&cat.naturalWidth)ctx.drawImage(cat,5,28,170,170);
    txt("ESTUDIO DE MASCOTA",176,78,9,accent);txt(t.name,176,112,23,undefined,650,209);txt(t.artist,176,134,12);
  }else{
    txt(state,15,55,9,accent);txt(t.name,15,84,23,undefined,650,360);waveform(15,145,372,89);
  }
  const duration=Number.isFinite(audio.duration)?audio.duration:0;
  ctx.fillStyle="#353143";ctx.fillRect(15,203,370,2);ctx.fillStyle=accent;ctx.fillRect(15,203,duration?370*audio.currentTime/duration:0,2);
  txt(time(audio.currentTime),15,225,10,"#aaa7bb");txt(time(duration),353,225,10,"#aaa7bb");
}
$("play").onclick=()=>audio.paused?play():audio.pause();
$("favorite").onclick=()=>{if(favorites.has(index))favorites.delete(index);else favorites.add(index);transport();};
audio.onplay=audio.onpause=transport;
audio.onended=()=>{if(index+1<tracks.length)select(index+1);};
$("music").onchange=e=>{for(const f of e.target.files)tracks.push({name:f.name.replace(/\.[^.]+$/,""),artist:"Archivo local",album:"",src:URL.createObjectURL(f)});tab="Biblioteca";page();};
$("art").onchange=e=>{
  const file=e.target.files[0];if(!file)return;
  const i=index,img=new Image(),url=URL.createObjectURL(file);
  img.onload=()=>{
    tracks[i].cover=img;
    if(i===index){
      cover();const data=art.getContext("2d").getImageData(0,0,384,384).data;
      let sums=[0,0,0],n=0;
      for(let j=0;j<data.length;j+=64){for(let k=0;k<3;k++)sums[k]+=data[j+k];n++;}
      accent="#"+sums.map(v=>Math.round(120+.49*v/n).toString(16).padStart(2,"0")).join("");theme="Carátula";controls();
    }
    URL.revokeObjectURL(url);
  };img.onerror=()=>URL.revokeObjectURL(url);img.src=url;
};
canvas.onclick=e=>{
  const r=canvas.getBoundingClientRect(),y=(e.clientY-r.top)/r.height*240;
  if(y>=194&&y<=214&&Number.isFinite(audio.duration))audio.currentTime=Math.max(0,Math.min(1,((e.clientX-r.left)/r.width*400-15)/370))*audio.duration;
};
cover();controls();page();requestAnimationFrame(draw);

