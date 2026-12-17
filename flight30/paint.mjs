// Painted for the RedLine yard. Each field includes an older set of faint tags,
// a primary layer and a partly erased overpaint. The in-game material adds
// world-registered rain, salt, lime and flakes so repeats weather differently.
import {chrome} from './chrome.mjs'
import {burner} from './burner.mjs'
function noise2(x,y,seed){
 const i=Math.floor(x),j=Math.floor(y);let u=x-i,v=y-j
 u=u*u*(3-2*u);v=v*v*(3-2*v)
 function hash(a,b){let k=Math.imul(a,1327217885)^Math.imul(b,15485863)^seed;k=Math.imul(k^(k>>>16),0x45d9f3b);return ((k^(k>>>16))>>>0)/4294967296}
 return (hash(i,j)*(1-u)+hash(i+1,j)*u)*(1-v)+(hash(i,j+1)*(1-u)+hash(i+1,j+1)*u)*v
}
function hand(c,r,x,y,w,h,col,weight){
 const path=new Path2D()
 const pts=[];let steps=4+Math.floor(r()*3)
 const l=w/(steps+1)
 path.moveTo(x-l*.13,y+h*.62)
 for(let i=0;i<steps;i++){
  let left=x+i*l,high=y+(.25*r()-.13)*h,base=y+h*(.69+r()*.26)
  path.lineTo(left+l*.15,base)
  if(r()>.5)path.bezierCurveTo(left-l*.25,high-9,left+1.25*l,high,left+.83*l,high+.18*h)
  else path.lineTo(left+l*.82,high)
  path.lineTo(left+.26*l,base-.035*h)
  path.quadraticCurveTo(left+l*(1.37+r()*.34),high+.2*h,left+.66*l,base+.1*h)
  if(i%2===0){path.moveTo(left-.12*l,high+.61*h);path.lineTo(left+1.05*l,high+.36*h)}
  path.moveTo(left+.68*l,base)
 }
 path.quadraticCurveTo(x+w*1.15,y+h*.62,x+w*.15,y+h*1.16)
 if(r()>.42){path.moveTo(x,y+h*.85);path.bezierCurveTo(x-w*.1,y-h*.3,x+w*1.04,y-h*.06,x+w*.68,y+h*.37)}
 c.lineJoin='round';c.lineCap='round'
 c.strokeStyle=col
 c.save();c.globalAlpha*=.31;c.lineWidth=weight*2.1;c.stroke(path);c.restore()
 c.lineWidth=weight;c.stroke(path)
}
function liner(c,i,r){
 // A hand-drawn single-weight writer with a loose secondary strike. No typesetting.
 const palettes=[['#322c29','#c8b69e','#87513e'],['#423532','#a3a5a2','#54433d'],['#773f32','#cebba0','#4d3635'],['#252624','#aaa894','#5a5450'],['#51433c','#c2c4bf','#57433f']]
 const [dark,pale,rust]=palettes[Math.floor(i/3)%5]
 c.save()
 c.translate(114,54);c.transform(1.01,-.035,-.086,1,0,0)
 const pts=[]
 let x=0
 for(let j=0;j<7;j++){
   let h=r()*64,y=180+r()*49
   let p=new Path2D();p.moveTo(x-18,y);p.lineTo(x+71,h-7)
   const tip=x+114
   if(r()<.55)p.bezierCurveTo(tip+51,h-38,tip+34,h+72,x+22,132)
   else p.lineTo(x-32,91)
   p.quadraticCurveTo(tip+19,45,x+42,y+9)
   p.lineTo(tip+24,117+r()*97)
   if(j%2){p.moveTo(x-38,139);p.lineTo(tip+17,87)}
   pts.push(p);x+=103+r()*14
 }
 c.lineJoin='round';c.lineCap='round'
 for(let [col,weight,dx,dy] of [[rust,56,14,8],[dark,44,4,2],[pale,26,0,0],[dark,4,-4,-3]]){
   if(i===5&&weight===4)continue
   c.save();c.translate(dx,dy)
   c.strokeStyle=col;c.lineWidth=weight
   for(const p of pts)c.stroke(p)
   c.restore()
 }
 c.strokeStyle=dark;c.lineWidth=8;c.beginPath();c.moveTo(67,247);c.quadraticCurveTo(543,222,860,233);c.lineTo(714,269);c.stroke()
 c.restore()
}
export function paint(i){
 let s=108179+i*29879
 const r=()=> (s=s*16807%2147483647)/2147483647, pick=a=>a[Math.floor(r()*a.length)]
 const t=document.createElement('canvas');t.width=2048;t.height=1024
 const c=t.getContext('2d',{willReadFrequently:true});c.scale(2,1024/384)
 c.save()
 for(let j=0;j<5;j++){
  c.globalAlpha=.22+r()*.27
  hand(c,r,46+r()*607,67+r()*137,100+r()*275,46+r()*110,pick(['#392f29','#81715c','#ab8c72','#463634','#60625a']),2+r()*7)
 }
 for(let j=0;j<2;j++){
  const x=60+r()*667
  c.globalAlpha=.18+r()*.13;c.fillStyle=pick(['#8f8477','#736759','#908274'])
  for(let m=0;m<6;m++)c.fillRect(x+r()*47,107+m*22,130+r()*80,18+r()*23)
 }
 c.restore()
 c.save()
 if(i%3===0)burner(c,i,r)
 else if(i%3===1)chrome(c,i,r)
 else liner(c,i,r)
 c.restore()
 for(let j=0;j<42;j++){
   const x=57+r()*911,y=67+r()*235
   const ink=c.getImageData(Math.floor(x*2),Math.floor(y*1024/384),1,1).data
   if(ink[3]<142)continue
   const h=Math.min(353-y,60+r()**2*161)
   c.strokeStyle='rgba('+ink[0]+','+ink[1]+','+ink[2]+',.49)'
   c.lineWidth=.58+r()*1.8;c.beginPath();c.moveTo(x,y);c.lineTo(x+r()*3,y+h);c.stroke()
 }
 for(let j=0;j<2;j++){
   c.globalAlpha=.57+.34*r()
   hand(c,r,(j?638:28)+r()*88,175+45*r(),115+r()*94,45+r()*80,pick(['#181b19','#7c3429','#c3b9a0','#2a2724']),2+r()*4)
 }
 c.globalAlpha=1
 // Multi-scale loss of pigment with age, overspray, lime pits, drips and windborne dust.
 const raster=c.getImageData(0,0,t.width,t.height),d=raster.data
 const age=[.91,.77,.8,.86,.65,.76,.88,.94,.68,.83,.76,.94,.79,.75,.89,.74,.69][i]
 const seed=17507+i*8191
 for(let y=0;y<t.height;y++){
  const v=y/t.height
  for(let x=0;x<t.width;x++){
   const at=(y*t.width+x)*4
   if(d[at+3]===0)continue
   const u=x/t.width
   const edge=Math.min(1,u*22,(1-u)*22,v*12,(1-v)*12)
   const erosion=noise2(u*6,v*3,seed)*.45+noise2(u*22,v*13,seed+1)*.30+noise2(u*81,v*42,seed+2)*.16+r()*.09
   const flake=noise2(u*156,v*88,seed+3)*.65+r()*.35
   const dust=noise2(u*82,v*1.39,seed+4)
   const salt=Math.max(0,Math.min(1, (erosion-.50)*3.4 + (flake-.52)*1.3 + Math.max(0,dust-.62)*.68))
   const intensity=(.87+r()*.21),grey=.28*d[at]+.57*d[at+1]+.15*d[at+2]
   for(let a=0;a<3;a++)d[at+a]=Math.min(225,(d[at+a]*.71+grey*.29)*intensity*.89+8+salt*16)
   d[at+3]*=edge*age*(1-.91*salt)*(r()>.017?1:.07)
  }
 }
 c.putImageData(raster,0,0)
 return t
}
