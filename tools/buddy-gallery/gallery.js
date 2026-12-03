const $ = id => document.getElementById(id);
const get = async url => {
  const r = await fetch(url);
  if (!r.ok) throw Error("No se pudo cargar el catálogo");
  return r.json();
};
function element(tag, text, cls) {
  const el = document.createElement(tag);
  if (text !== undefined) el.textContent = text;
  if (cls) el.className = cls;
  return el;
}
let catalog = [], votes = {}, db, current;
const dialog = $("dialog");
function database() {
  return new Promise((resolve,reject) => {
    const req = indexedDB.open("retro-buddy-imports",1);
    req.onupgradeneeded = () => req.result.createObjectStore("media",{keyPath:"id"});
    req.onsuccess = () => resolve(req.result);
    req.onerror = () => reject(req.error);
  });
}
function readImports() {
  return new Promise((resolve,reject) => {
    const r=db.transaction("media").objectStore("media").getAll();
    r.onsuccess=()=>resolve(r.result); r.onerror=()=>reject(r.error);
  });
}
function unpack(item) {
  const src=URL.createObjectURL(item.file);
  return {...item,src,thumb:src,source:"Importación local",author:"Archivo del usuario",
    license:"Verificar derechos antes de distribuir",format:item.file.type,
    size:(item.file.size/1024).toFixed(1)+" KiB",group:"Chill",compat:"Evaluar tras la conversión local."};
}
function poster(c) {
  const video=c.file?.type.startsWith("video/");
  const img=element(video?"video":"img",undefined,"poster");
  img.src=c.thumb; img.title=c.name;
  if(video){img.muted=true; img.preload="metadata";}
  else {img.alt=c.name; img.loading="lazy";}
  return img;
}
function draw(){
  const grid=$("grid"); grid.replaceChildren();
  const visible=catalog.filter(c=>(!$("status").value||(votes[c.id]||"Unreviewed")===$("status").value)
    && (!$("group").value||c.group===$("group").value));
  $("count").textContent=visible.length+" de "+catalog.length+" candidatos · "+Object.values(votes).filter(x=>x==="Approved").length+" aprobados";
  for(const c of visible){
    const card=element("button",undefined,"card");card.append(poster(c));
    const body=element("div",undefined,"body");
    body.append(element("span",c.group+" / "+c.source,"label"),element("h3",c.name),element("small",c.license));
    if(votes[c.id])body.append(element("div",votes[c.id],"vote"));
    card.append(body);card.onclick=()=>openCandidate(c);grid.append(card);
  }
  if(!visible.length)grid.append(element("p","Sin candidatos para este filtro.","muted"));
}
function openCandidate(c){
  current=c;
  $("title").textContent=c.name;
  const media=element(c.src?(c.file.type.startsWith("video/")?"video":"img"):"iframe");
  media.src=c.src||c.embed;
  media.title=c.name;
  if(media.tagName==="IFRAME"){media.allow="autoplay; fullscreen";media.allowFullscreen=true;}
  if(media.tagName==="VIDEO"){media.loop=true;media.controls=true;media.autoplay=true;media.muted=true;}
  $("viewer").replaceChildren(media);
  $("facts").replaceChildren();
  for(const [label,value] of Object.entries({Autor:c.author,Licencia:c.license,Formato:c.format,Resolución:c.resolution,Duración:c.time,FPS:c.fps,Tamaño:c.size})){
    const el=element("div");el.append(element("small",label),element("span",value||"Sin verificar"));$("facts").append(el);
  }
  $("fit").textContent=c.compat;
  $("actions").replaceChildren();
  for(const [choice,label] of [["Approved","Approve"],["Maybe","Maybe"],["Rejected","Reject"]]){
    const b=element("button",label);b.setAttribute("aria-pressed",votes[c.id]===choice);b.onclick=async()=>{
      try{
        const r=await fetch("/selections",{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify({id:c.id,choice:votes[c.id]===choice?"Unreviewed":choice})});
        if(!r.ok)throw Error();
        votes=await r.json();for(const btn of $("actions").querySelectorAll("button"))btn.setAttribute("aria-pressed",btn.dataset.choice===votes[c.id]);draw();$("feedback").textContent="Selección guardada en este equipo";
      }catch{$("feedback").textContent="Error al guardar";alert("No se pudo guardar la elección.");}
    };b.dataset.choice=choice;$("actions").append(b);
  }
  const a=element("a","Ver original ↗","button");a.href=c.url||c.src;a.target="_blank";a.rel="noopener noreferrer";$("actions").append(a);
  dialog.showModal();
}
$("status").onchange=$("group").onchange=draw;
$("close").onclick=()=>dialog.close();
dialog.onclose=()=>{$("viewer").replaceChildren();current=null;};
$("import").onchange=async e=>{
  const file=e.target.files[0];if(!file)return;
  if(!["video/mp4","video/webm","image/gif"].includes(file.type)){alert("Elige MP4, WebM o GIF.");return;}
  try{
    const item={id:crypto.randomUUID(),name:file.name,file};
    await new Promise((resolve,reject)=>{const tx=db.transaction("media","readwrite");tx.objectStore("media").add(item);tx.oncomplete=resolve;tx.onerror=()=>reject(tx.error);});
    catalog.unshift(unpack(item));$("status").value=$("group").value="";draw();openCandidate(catalog[0]);
  }catch{alert("Error al guardar el archivo en este navegador.");}
  e.target.value="";
};
try{
  [catalog,votes,db]=await Promise.all([get("catalog.json"),get("/selections"),database()]);
  catalog.unshift(...(await readImports()).map(unpack));draw();
}catch(e){$("count").textContent=String(e);}

