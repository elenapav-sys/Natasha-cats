const sources=ARTWORK;
const names=['Кружка','Клубок','Книга','Носок','Будильник','Рыбка','Утёнок','Яблоко','Ножницы','Нож','Кактус','Свеча','Спички','Утюг','Молоток','Гиря','Аквариум'];
const notes=[
 ['Поймай всё, кроме горячих','и колющих-режущих вещей!'],
 ['Теперь у тебя есть корзина!','Можно ловить острое, но бойся','горячего и тяжелого!'],
 ['В новой броне тебе все','по-плечу, кроме открытого огня!'],
 ['Теперь тебя ничто не остановит,','кроме короткого замыкания...']
];
const warnings=[[8,9,11,12],[11,12,13,14,15],[11,12],[16]];
const crops=[[0,0,617,577],[630,0,614,577],[0,584,617,670],[635,584,610,670]];
let engine,pixels,assets,view,held=0,target=-1,active=-1,clock=0,last=0,record=0;
try{record=Number(localStorage.natashaScore)||0}catch{}
const keys=new Set();
function upload(id,w,h,draw){
 const tmp=document.createElement('canvas');tmp.width=w;tmp.height=h;
 const main=g;g=tmp.getContext('2d',{willReadFrequently:true});g.lineCap=g.lineJoin='round';
 g.imageSmoothingQuality='high';draw();
 const dest=engine._image(id,w,h);
 engine.HEAPU8.set(g.getImageData(0,0,w,h).data,dest);g=main;
}
function loadArt(){
 const start=engine._image(-1,1080,720);
 pixels=new ImageData(new Uint8ClampedArray(engine.HEAPU8.buffer,start,1080*720*4),1080,720);
 upload(0,1080,720,()=>g.drawImage(assets.room,0,0,1080,681));
 for(let i=0;i<8;i++)upload(i+1,196,196,()=>{
    g.drawImage(assets.cats,444*(i%4),444*(i>>2),442,442,0,0,196,196)
 });
 crops.forEach((crop,i)=>{
   const h=[244,246,258,267][i],w=Math.round(crop[2]*h/crop[3]);
   for(let j=0;j<2;j++)upload(9+i*2+j,w,h,()=>{
    if(j){g.translate(w,0);g.scale(-1,1)}
    g.drawImage(assets.heroes,...crop,0,0,w,h)
   })
 });
 upload(18,180,15,()=>el(90,7,88,7,'#38203450'));
 names.forEach((name,i)=>{for(let j=0;j<2;j++)upload(20+i+17*j,80,80,()=>badge(name,40,40,1.07,j))});
}
function backdrop(im){g.drawImage(im,0,0,1080,720)}
function headline(str,x,y,size){
 g.textAlign='center';g.textBaseline='middle';
 g.font='italic 1000 '+size+'px Georgia,serif';
 g.strokeStyle='#63222b';g.lineWidth=size*.14;g.strokeText(str,x,y+6);
 g.strokeStyle='#b03d22';g.lineWidth=size*.1;g.strokeText(str,x,y);
 g.fillStyle='#fff1bf';g.fillText(str,x,y)
}
function card(x,y,w,h){
 box(x+3,y+9,w,h,38,'#47203366');box(x,y,w,h,38,'#fff3d8',ink,5);
 box(x+10,y+10,w-20,h-20,29,null,'#e9b578',2)
}
function button(str,x,y,w=300,ready=true){
 box(x-w/2,y-30,w,68,31,ready?'#104743':'#9c836b',ink,3);
 box(x-w/2,y-34,w,62,29,ready?'#1a8275':'#d6cec1',ink,3);
 txt(str,x,y-2,26,ready?'#fff8df':ink)
}
function opening(){
 backdrop(assets.title);
 group(540,434+3*sin(clock*2),-.035,1,()=>headline('Наташа, вставай!',0,0,82));
 box(277,493,526,61,30,'#512034ee');
 txt('Мы всё уронили, честно!',540,524,34,milk);
 button('Встать!',540,618,238)
}
function guide(){
 const l=view[1],age=view[2],ready=age>=2;
 backdrop(assets.room);box(0,0,1080,720,0,'#44223440');
 card(60,78,960,551);
 const rect=crops[l-1],h=l>=3?383:331,w=h*rect[2]/rect[3];
 el(275,524,137,13,'#b9683435');
 g.drawImage(assets.heroes,...rect,270-w/2,530-h+3*sin(clock*3),w,h);
 const x=719;
 headline('Уровень '+l+'.',x,168,58);
 const lines=notes[l-1];
 lines.forEach((str,i)=>txt(str,x,268+(i-(lines.length-1)/2)*36,28));
 const stop=warnings[l-1];
 txt(l===4?'Пропускай аквариумы':'Пропускай',x,357,22,'#ae3033');
 stop.forEach((n,i)=>badge(names[n],x+(i-(stop.length-1)/2)*86,416,1.02,engine._forbidden(l,n)));
 button(ready?'Начать':'Ещё '+Math.ceil(2-age)+' с',x,534,292,ready);
 if(!ready)box(x-118,552,236*age/2,4,2,mint);
 txt('←  →   или   A  D',270,575,23,mint);
 box(208,647,664,48,24,'#432532e0');txt('Стрелки или касание     •     +10 за поимку     •     −10 за ошибку',540,672,20,milk)
}
function playing(){
 const [state,l,age,score,penalty,done,amount,blink,feedback,fx,fy,x,y,r]=view;
 g.putImageData(pixels,0,0);
 // A small glowing guide shows the exact pickup zone, including when turning.
 box(x-r,y-3,2*r,6,3,'#fff1a9bf','#68392770',1.5);
 for(const i of [-1,1])el(x+i*r,y,5,5,gold,ink,1.5);
 if(blink>0){
   const a=.55-blink;
   g.save();g.globalAlpha=min(1,blink*5);
   const color=feedback>0?mint:red;
   for(let i=0;i<10;i++)el(fx+sin(i*PI/5)*(26+a*122),fy+cos(i*PI/5)*(26+a*122),3+blink*3,3+blink*3,i%2?color:milk);
   box(fx-44,fy-57-95*a,88,48,21,color,milk,3);txt(feedback>0?'+10':'−10',fx,fy-32-95*a,31,milk);g.restore();
 }
 box(0,649,1080,71,0,'#3e2530');box(0,649,1080,4,0,'#ffd27a');
 txt('Очки',78,686,25,'#b4f1d0');txt(score,163,686,34,milk);
 txt('Штрафы',292,686,25,'#ffb69d');txt(penalty,390,686,34,milk);
 line('M462 666V705','#805862',2);
 txt('Уровень '+l,558,686,25,milk);
 box(663,678,151,16,8,'#201720');
 if(done)box(663,678,151*done/amount,16,8,gold);
 txt(done+' / '+amount,882,686,24,milk);
 box(974,659,90,52,20,'#734859');box(1008,674,7,22,2,milk);box(1023,674,7,22,2,milk);
 if(state===3){
   box(0,0,1080,720,0,'#31173296');card(238,157,604,404);
   headline('Пауза',540,240,56);
   txt('Лови предметы с зелёной рамкой.',540,320,26);
   txt('Пропускай предметы с крестиком.',540,357,26);
   txt('←  →   •   A  D   •   Касание',540,410,23,mint);
   button('Продолжить',540,487)
 }
}
function ending(){
 backdrop(assets.end);card(604,89,440,545);
 headline('Общий счёт',824,177,48);
 const sum=view[3]-view[4];
 txt(sum,824,272,84,mint,900);
 txt('Очки за поимки',757,359,23);txt(view[3],960,359,26,mint);
 txt('Штрафы',716,404,23);txt(view[4]?'−'+view[4]:'0',960,404,26,red);
 line('M645 438H1000','#e9b578',2);
 txt('Рекорд  '+record,824,474,24,ink);
 button('Ещё раз',824,551)
}
function resetInput(){held=0;keys.clear();active=-1;target=-1}
function act(){
 if(!view)return;
 resetInput();
 if(view[0]===2)engine._pauseGame();else engine._advance();
}
function pause(){resetInput();if(engine)engine._pauseGame()}
window.addEventListener('blur',pause);
document.addEventListener('visibilitychange',()=>{if(document.hidden)pause()});
const moveKeys=['ArrowLeft','ArrowRight','KeyA','KeyD'];
addEventListener('keydown',e=>{
 if(moveKeys.includes(e.code)){keys.add(e.code);target=-1;e.preventDefault()}
 if(['Enter','Space','Escape','KeyP'].includes(e.code)){
   e.preventDefault();if(!e.repeat && (['Enter','Space'].includes(e.code)||view?.[0]===2||view?.[0]===3))act()
 }
});
addEventListener('keyup',e=>keys.delete(e.code));
function coords(e){const b=canvas.getBoundingClientRect();return [(e.clientX-b.left)*1080/b.width,(e.clientY-b.top)*720/b.height]}
canvas.onpointerdown=e=>{
 if(!view)return;
 e.preventDefault();const [x,y]=coords(e);
 if(view[0]!==2||x>956&&y>643){act();return}
 active=e.pointerId;canvas.setPointerCapture(active);target=x
};
canvas.onpointermove=e=>{if(active===e.pointerId)target=coords(e)[0]};
canvas.onpointerup=()=>{active=-1};
canvas.onpointercancel=()=>{target=active=-1};
document.querySelectorAll('button').forEach((b,i)=>{
 b.onpointerdown=e=>{e.preventDefault();b.setPointerCapture(e.pointerId);held=i?1:-1;target=-1};
 b.onlostpointercapture=()=>held=0
});
function loop(now){
 const dt=min(.1,max(0,(now-last)/1000));last=now;clock+=dt;
 const dir=held||Number(keys.has('ArrowRight')||keys.has('KeyD'))-Number(keys.has('ArrowLeft')||keys.has('KeyA'));
 const prev=view?.[0],prevX=view?.[11];
 const ptr=engine._frame(dt,dir,target);
 view=new Float32Array(engine.HEAPU8.buffer,ptr,15);
 if(view[0]!==prev){
   resetInput();
   if(view[0]===4){
     record=max(record,view[3]-view[4]);
     try{localStorage.natashaScore=record}catch{}
   }
 }
 if(view[0]===0)opening();
 else if(view[0]===1)guide();
 else if(view[0]===4)ending();
 else {
   playing();
   if(view[0]===2 && abs(view[11]-prevX)>1){
    for(let k=0;k<4;k++){
      const phase=(clock*3+k*.25)%1;
      g.globalAlpha=.9*(1-phase);
      el(view[11]-Math.sign(view[11]-prevX)*(54+80*phase),628-26*phase,5+7*phase,3+5*phase,milk);
    }
    g.globalAlpha=1
   }
 }
 requestAnimationFrame(loop)
}
async function boot(){
 box(0,0,1080,720,0,'#422832');txt('Коты занимают полки…',540,360,34,milk);
 assets={};
 await Promise.all(Object.entries(sources).map(async ([name,url])=>{
    const im=new Image();im.src=url;await im.decode();assets[name]=im
 }));
 engine=await ArcticGame();engine._startSeed(Date.now()|0);
 loadArt();last=performance.now();requestAnimationFrame(loop);
}
boot().catch(e=>{console.error(e);txt('Откройте файл в браузере с WebAssembly',540,430,26,milk)});

