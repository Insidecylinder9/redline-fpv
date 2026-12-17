import * as T from 'three'
// Reclaimed loading yards. All solids rest on measured slabs. Fine leaves use
// masked double-sided material, while trunks and heavy debris stay physical.
export function reclaim(k){
 const {put,box,beam,tile,canvasMap,thicket,slab,brick,rust,iron,basic}=k
 let state=8219
 const rnd=()=> (state=state*48271%2147483647)/2147483647
 const range=(a,b)=>a+(b-a)*rnd(),pick=a=>a[~~(rnd()*a.length)]
 const tau=2*Math.PI,plane=new T.PlaneGeometry(),twig=new T.CylinderGeometry(.31,.5,1,7),rubble=new T.IcosahedronGeometry(.5)
 const rock=tile('broken',.32,.33,{roughness:.86}),cement=tile('crack',1,1,{roughness:.83})
 const foliage=[0x7a7445,0x847a48,0xa38f52,0x877944,0x696d45,0x756547,0x635b37,0x84643e]
 const gravel=[0x584739,0x947965,0x71665c,0x847768,0xbbb1a2,0x564b41]
 const grass=Array.from({length:4},(_,p)=>new T.MeshStandardMaterial({map:canvasMap(512,512,(c,w,h)=>{
  for(let i=0;i<175;i++){
   let base=256+(rnd()-rnd())*175,dx=(rnd()-rnd())*163,height=36+Math.pow(rnd(),1.45)*408,fall=rnd()*46
   let col=pick(p%2?['#776435','#b79b63','#96864e','#52502e','#ceb272']:['#786737','#8c834b','#5b602f','#4e4e27','#b49c63'])
   c.fillStyle=col;c.beginPath();c.moveTo(base-3,514)
   c.quadraticCurveTo(base+dx*.24,519-height*.72,base+dx,512-height+fall)
   c.quadraticCurveTo(base+dx*.29,519-height*.65,base+3,514);c.fill()
   if(i%17===0){
    c.strokeStyle=col;c.lineWidth=1.8
    c.beginPath();c.moveTo(base,512);c.lineTo(base+dx*.57,467-height);c.stroke()
    for(let j=0;j<16;j++){
     c.beginPath();c.ellipse(base+dx*.57+(rnd()-.5)*10,467-height+j*2.5,2,5,j%2?.45:-.45,0,tau);c.fill()
    }
   }
  }
 }),roughness:.95,side:T.DoubleSide,alphaTest:.38}))
 function tuft(x,z,h,y=-.04){
  const a=rnd()*tau
  for(let i=0;i<3;i++)put(plane,pick(grass),x,y+h*.46,z,h*range(1,1.8),h,1,0xded6bf,0,a+i*1.047,0)
 }
 function shrub(x,z,h,y=-.04){
  const a=rnd()*tau
  for(let i=0;i<4;i++){
   const s=h*range(.73,1.27)
   put(plane,pick(thicket),x,y+s*.46,z,s*range(.81,1.32),s,1,pick([0x969560,0xb2a271,0x88865e,0xb8aa82]),(i-1.5)*.135,a+i*.79,0)
  }
  for(let i=0;i<4;i++)tuft(x+rnd()-.5,z+rnd()-.5,h*.36,y)
 }
 function heap(x,z,size,y=-.04){
  // Loose aggregate is embedded by its lowest facet. Brick faces carry their
  // own rotation and broken pieces are kept below the lowest window.
  const a=rnd()*tau
  for(let i=0;i<15;i++){
   const u=range(-1,1)*size,v=range(-.37,.37)*size,s=range(.07,.36)*size
   const xx=x+u*Math.cos(a)-v*Math.sin(a),zz=z+u*Math.sin(a)+v*Math.cos(a)
   if(i%4===0)box(xx,y+s*.16,zz,s*1.33,s*.44,s*.68,pick([0x885039,0x633b32,0x98523b,0x854233]),brick,a+i*.78,.11,.24)
   else put(rubble,rock,xx,y+s*.06,zz,s,s*.66,s*range(.6,1.45),pick(gravel),rnd(),rnd()*tau,rnd())
  }
 }
 // Incidental debris flanks the chosen approaches. No barriers across an opening.
 const edges=[[69,-7,97,-7],[72,7,97,7],[104,-12,104,-40],[104,10,104,51],[-122,-6,-87,-6],[-130,6,-98,6],[-110,20,-140,20],[-126,-15,-96,-15],[-143,-16,-143,-8],[-128,-42,-100,-42],[-9,-69,-2,-69],[7,-70,20,-70],[-13,-81,-13,-107],[24,-78,24,-107],[30,91,28,67],[57,54,83,56],[-68,76,-77,107],[101,-49,88,-58],[100,49,91,66],[122,-16,122,-55],[123,14,123,49],[80,82,90,78],[-90,10,-109,13],[-70,-46,-60,-74],[-83,-48,-104,-48],[-89,-86,-80,-103],[106,78,93,92],[15,-111,29,-111],[22,108,64,108],[12,-109,58,-109],[4,85,3,77],[-46,87,-32,92]]
 for(const [a,b,c,d] of edges){
  const count=Math.floor(Math.hypot(c-a,d-b)*.76)
  for(let i=0;i<count;i++){
   const t=rnd(),x=a+(c-a)*t+rnd()-.5,z=b+(d-b)*t+rnd()-.5
   const h=range(.19,1.01)
   if(i%7===0)shrub(x,z,h*1.8)
   else if(i%4===0)heap(x,z,range(.48,1.26))
   else tuft(x,z,h)
  }
 }
 for(let i=0;i<255;i++){
  let a=tau*rnd(),r=range(58.7,62.8),x=r*Math.cos(a),z=r*Math.sin(a)
  if(Math.abs(x)<7||Math.abs(z)<7||Math.abs(Math.sin(a*24))<.62)continue
  if(i%5===0)heap(x,z,.9)
  else tuft(x,z,range(.23,.82))
 }
 // Fractured loading pads, discarded ties and lengths of rusty reinforcing bar.
 for(const [x,z,a] of [[81,-6.98,.017],[74,7.5,.24],[-103,-6,.1],[-122,19,.023],[78,56,1.03],[-8,-70,.02],[12,-69,-.1],[128,-4,.93],[-87,45,.19]]){
  for(let i=0;i<3;i++){
   box(x,z===19?.07:.06,z+i*.31,range(2.1,3.9),.174,.23,0x6b5443,iron,a+.06*i)
  }
  for(let j=0;j<7;j++)box(x-1.65+j*.39,.147,z+.31,.032,.032,1.2,0x653d24,rust,a+.23)
  heap(x+1.62,z+.28,1.13);tuft(x-1.5,z,.74)
 }
 // Keep tall growth out of the flight corridors. Open patches between the
 // fields of poplars break the old continuous strip of distant tree cards.
 function poplar(x,z,h){
  const bark=0x413329
  put(twig,basic,x,h*.255-.08,z,h*.042,h*.52,h*.041,bark)
  for(let i=0;i<8;i++){
   const t=i*2.4,b=i*.064
   const d=h*(.095+.042*rnd())*(1.-.41*b)
   const tip=[x+Math.cos(t)*d,h*(.35+b),z+Math.sin(t)*d]
   beam([x,Math.min(.47,.14+b*.74)*h,z],tip,.022*h,bark)
   const size=h*range(.31,.49)
   for(let j=0;j<3;j++)put(plane,pick(thicket),tip[0],tip[1]+.088*h,tip[2],size*.98,size,1,pick([0x93966b,0x948e5b,0x807649,0xb7ae72]),j*.37-.26,t+j*1.047,0)
  }
  shrub(x,z,h*.18)
 }
 for(const [x,z,s] of [[-106,8,7],[-68,-11,9],[64,29,6],[-24,-68,7],[105,47,7],[64,-41,5],[66,61,6],[-74,86,8],[95,-49,8],[27,-98,7],[117,55,6],[-99,-46,9],[-126,-41,7],[98,67,6],[-51,94,8],[-29,121,7],[-72,109,9],[17,105,7]]){
  poplar(x,z,s);shrub(x+1,z+1,s*.36)
 }
 for(let i=0;i<152;i++){
  const a=tau*(i+rnd())/152,h=range(4,14),d=range(165,174)
  if(i%11!==0)poplar(d*Math.cos(a),d*Math.sin(a),h)
 }
 for(let i=0;i<1520;i++){
  const a=tau*rnd(),h=range(2.7,13)+2.6*Math.sin(5*a),d=range(189,248)
  let s=Math.max(3,h)
  for(let j=0;j<2;j++)put(plane,pick(thicket),d*Math.cos(a),s*.5-.81,d*Math.sin(a),s*.94,s,1,pick([0x9b8e61,0x857859,0x6c7358,0x85806a]),j*.19,a+j*1.57+.7,0)
 }
 // Wide soil bed covers the former abrupt terrain edge on steep climbs.
 const ground=new T.PlaneGeometry(2700,2700)
 ground.userData.horizon=true
 put(ground,tile('scrub',158,158),0,-.7,0,1,1,1,0x645e57,-Math.PI/2)
}
