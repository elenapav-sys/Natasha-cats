function flame(x,y){group(x,y,0,1,()=>{path('M0 3Q-14 1 -4 -12L0 -22Q13 -5 6 1Z','#ff582b',ink,2);el(0,-4,3,6,'#ffec5b')})}
function pic(name){
 const steel='#c4d9de',blue='#387dc3',pink='#f56a80',leaf='#4aa762';
 switch(name){
 case 'Ножницы':
  line('M-9 9L12 -17 M9 9L-12 -17',ink,7);line('M-9 9L12 -17 M9 9L-12 -17',steel,3.3);
  for(let i of [-1,1])el(i*9,11,7,7,pink,ink);el(0,-2,3,3,gold,ink,1);break;
 case 'Нож':group(0,0,.6,1,()=>{path('M-6 -3 V22 Q8 16 8 -3Z',steel,ink);box(-7,-22,11,20,3,'#c54d35',ink);el(-2,-15,2,2,gold)});break;
 case 'Свеча':box(-8,-1,16,20,4,'#ef6160',ink);line('M-12 18H12',ink,4);flame(0,-2);break;
 case 'Спички':box(-17,-6,23,27,3,'#fec451',ink);box(-16,-1,20,7,1,red);line('M9 16L12 -6',ink,6);line('M9 16L12 -6','#ffbd6a',2);flame(11,-5);break;
 case 'Кружка':el(12,0,9,9,null,ink,7);el(12,0,9,9,null,blue,3);box(-17,-13,30,31,7,blue,ink);el(-2,-12,15,5,milk,ink);el(-2,4,5,5,'#f5dd7b');break;
 case 'Клубок':el(0,0,18,18,pink,ink);line('M-15 -6Q4 -6 11 12M-10 -12Q7 -12 15 4 M-11 12L1 2M-16 5L-7 -1 M0 13L6 7','#a63058',2);break;
 case 'Книга':box(-18,-14,34,33,3,'#8657a4',ink);box(-18,8,34,10,4,milk,ink,2);line('M-10 -13V6',ink,2);line('M-3 -5H9',gold,4);break;
 case 'Носок':path('M-6 -17H12V8Q11 16 3 17H-14Q-25 12 -16 4L-6 1Z',pink,ink);box(-9,-19,24,8,2,milk,ink,2);line('M-4 -4H10',milk,4);break;
 case 'Будильник':line('M-10 11l-4 8M10 11l4 8',ink,5);for(let i of [-1,1])el(i*12,-13,8,6,gold,ink);el(0,1,16,16,red,ink);el(0,1,12,12,milk);line('M0 -6V1L6 5');break;
 case 'Рыбка':path('M-9 0L-21 -11V11Z',blue,ink);el(4,0,16,11,'#58b3cb',ink);el(11,-2,3,3,ink);line('M2 -6Q-3 0 2 6',blue,2);break;
 case 'Утёнок':path('M-19 -4Q-5 2 12 -3Q22 16 0 16Q-19 18 -19 -4',gold,ink);el(7,-7,11,11,gold,ink);el(16,-4,6,3,'#fa7738',ink,2);el(9,-10,2.6,3,ink);break;
 case 'Яблоко':el(0,3,16,16,'#ef4c4f',ink);line('M0 -8L-3 -19');el(6,-14,8,4,leaf,ink,2);el(-6,-3,3,4,milk);break;
 case 'Кактус':line('M-14 -6Q-16 3 0 1Q14 2 13 -11 M0 9V-16',ink,13);line('M-14 -6Q-16 3 0 1Q14 2 13 -11 M0 9V-16',leaf,8);box(-12,6,24,14,3,'#ed8851',ink);break;
 case 'Утюг':line('M-8 0V-9H14V3',ink,6);path('M-21 12Q-16 0 14 0L18 12Z','#ff7451',ink);line('M-20 14H18',ink,5);line('M-16 -3q-6 -6 1 -11M0 -12l2 -7',red,3);break;
 case 'Варенье':box(-14,-12,28,31,7,'#d14372',ink);box(-16,-18,32,9,3,pink,ink);box(-12,-2,24,13,2,milk);el(0,4,5,5,red);break;
 case 'Гиря':el(0,-10,10,10,null,ink,6);el(0,6,17,15,'#586778',ink);txt('8',0,7,17,milk);break;
 case 'Молоток':group(0,0,.55,1,()=>{box(-5,-10,10,32,3,'#ed9249',ink);box(-18,-16,36,13,3,steel,ink)});break;
 }
}

function tank(){
 box(-22,-17,44,34,4,'#83e3f8',ink);path('M-20 -14H20V-7Q9 -12 0 -7Q-10 -4 -20 -7Z',milk);
 path('M-4 4L-14 -2V10Z',gold,ink,2);el(4,4,10,7,'#f89731',ink,2);el(9,3,2,2,ink);
 box(-24,-20,48,6,2,'#5281ae',ink,2);line('M-21 17H21',ink,4)
}
function badge(name,x,y,k=1,bad=false){
 group(x,y,0,k,()=>{

 el(1,4,32,32,'#3d233248');el(0,0,32,32,milk,ink,3);
 el(0,0,28,28,bad?'#ffdfcf':'#e2fff3',bad?red:'#35ab8f',4);
 group(0,0,0,1,()=>name==='Аквариум'?tank():pic(name));
 if(bad){el(22,-22,13,13,red,milk,2);txt('×',22,-21,24,'#fff')}
 })
}
