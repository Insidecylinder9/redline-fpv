import * as T from 'three'
// Worn rail shoes, retaining straps and weathered joints follow the measured
// bridge rails. The scan remains the structural base and the source of paint.
export function bridge(kit){
 const {put,box,tile,iron,rust,basic}=kit
 const head=tile('metal',1,1,{roughness:.57,metalness:.58}),rim=tile('concrete',1,1,{roughness:.88})
 const bolt=new T.CylinderGeometry(1,1,1,6)
 let seed=4316
 const rand=()=> (seed=seed*16807%2147483647)/2147483647
 const patina=()=>[0x594030,0x674634,0x66412c,0x453834,0x493f38][Math.floor(rand()*5)]
 const step=Math.PI/24
 const missing=new Set([3,6,10,13,17,21,26,32,42,43,44,45])
 for(let i=0;i<48;i++){
   const a=i*step,x=Math.cos(a),z=Math.sin(a)
   const B=(r,y,t,w,h,d,col,mat=iron)=>box(x*r-z*t,y,z*r+x*t,w,h,d,col,mat,-a)
   // Short segmented cast curb at the back of the original steel pit rim.
   const bx=(i+.5)*step
   const sz=.72+.42*rand()
   const r=12.205
   const tr=(t,y,w,h,d,col,mat)=>box(r*Math.cos(bx)-t*Math.sin(bx),y,r*Math.sin(bx)+t*Math.cos(bx),w,h,d,col,mat,-bx)
   tr(0,-.06,.177,.257,1.43,0x716253,rim)
   tr(0,.062,.167,.025,1.438,0x684c35,iron)
   for(const s of [-1,1]){
     const t=s*.56
     put(bolt,basic,r*Math.cos(bx)-t*Math.sin(bx),.076,r*Math.sin(bx)+t*Math.cos(bx),.03,.03,.03,patina(),0,rand(),0)
     // Tapered switch throat on each radial road.
     const v=s*.755
     if(missing.has(i)){
       B(14.8,-.043,v,1.6,.11,.135,0x3c3027,rust)
       continue
     }
     B(13.955,-.038,v,3.29,.128,.147,patina(),rust)
     B(13.955,.033,v,3.29,.053,.072,0x83664d,head)
     B(13.955,.058,v,3.29,.008,.039,0xaaa49a,head)
     for(let j=0;j<4;j++){
       let u=12.7+j*.895
       B(u,-.002,v,.122,.07,.219,patina(),rust)
       for(const side of [-1,1]){
         const t=v+side*.086
         put(bolt,basic,u*x-z*t,.034,u*z+x*t,.018,.021,.018,0x55473b,0,rand(),0)
       }
     }
   }
 }
 for(const s of [-1,1]){
   const z=s*.755
   for(let k=0;k<4;k++){
     let x=-11.83+5.915*(k+.5)
     box(x,-.093,z,5.9,.116,.151,0x684934,rust)
     box(x,-.038,z,5.9,.147,.037,0x4b382b,iron)
     box(x,.038,z,5.904,.036,.072,0x87694b,head)
     box(x,.056,z,5.901,.008,.049,0xada599,head)
   }
   for(let i=0;i<28;i++){
     const x=-11.5+i*.852
     box(x,-.117,z,.15,.105,.313,patina(),rust)
     for(const t of [-1,1])put(bolt,basic,x,-.062,z+t*.095,.019,.041,.019,patina())
   }
 }
 // Dipped grating and cross-braces in the lost depth between the twin rails.
 for(let n=0;n<18;n++){
   const u=-11.08+n*1.303
   box(u,-.26,0,.09,.148,1.94,patina(),iron)
   box(u,-.187,0,.156,.026,1.94,patina(),iron)
   if(n<17)box(u+.65,-.30,0,2.07,.068,.06,patina(),iron,n%2?.882:-.882)
 }
 // Cope with irregular missing parts of the surveyed apron without filling the pit.
 for(let i=0;i<96;i++){
   const a=(i+.5)*Math.PI/48
   box(12.22*Math.cos(a),-.315,12.22*Math.sin(a),.285,.514,.834,0x5b493b,rim,-a)
 }
}
