// Dimensions in millimetres, masses in grams. Only the five-inch has a
// dedicated bench curve. Other drive scales are game estimates (docs/v1.md).
export const fleet={
  micro:{name:'Pocket',size:'3.5″',base:155,prop:3.5,pitch:2.8,mass:250,min:205,max:320,pack:'4S',label:'850 mAh   14.8 V   LiPo',tau:.016,power:.292,accent:0x4298ff,colors:['#2348be','#529dff','#3d87ff','#1836a4']},
  five:{name:'Bando Thrasher',size:'5″',base:239,prop:5.1,pitch:3.5,mass:750,min:550,max:950,pack:'6S',label:'1480 mAh   22.2 V   LiPo',tau:.025,power:1,accent:0xff5018,colors:['#e73f0e','#ff591e','#f84a0b','#dd3906']},
  heavy:{name:'Long Range',size:'7.5″',base:327,prop:7.5,pitch:3.7,mass:1275,min:1100,max:1650,pack:'6S',label:'3300 mAh   22.2 V   LiPo',tau:.039,power:1.44,accent:0xffac24,colors:['#c98212','#ffca46','#ffb514','#b5780c']}
}
export const radiusFor=airframe=>(airframe.base+25.4*airframe.prop)/2000
export function grams(frame,mass){
  return Math.round(Math.max(frame.min,Math.min(frame.max,Number(mass)||frame.mass)))
}
