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
 // Continuous cast annulus behind the scan. True wedge ends avoid the
 // saw-tooth gaps of rotated rectangular blocks. The outer bevel sits on
 // the 15.15 m slab and the inner lip hides the buried photogrammetry.
 const wedge=new T.BoxGeometry(),p=wedge.attributes.position,uv=wedge.attributes.uv
 const half=Math.PI/96
 for(let j=0;j<p.count;j++){
   const outer=p.getX(j)>0,d=outer?15.23:12.98
   const h=outer?-.038:.021
   const t=p.getZ(j)>0?1:-1
   p.setXYZ(j,d*Math.cos(half),p.getY(j)>0?h:-.211,d*Math.sin(half)*t)
   uv.setXY(j,uv.getX(j)*.73,uv.getY(j)*.35)
 }
 wedge.computeVertexNormals()
 for(let j=0;j<96;j++){
   const a=(2*j+1)*half,cs=Math.cos(a),sn=Math.sin(a)
   put(wedge,rim,0,0,0,1,1,1,[0x978b7b,0x958979,0x92887c,0x9b9181][(j*7+(j%3))%4],0,-a,0)
   const P=(d,y,w,h,l,c,m)=>box(d*cs,y,d*sn,w,h,l,c,m,-a)
   // The existing scan occasionally has pinholes behind the pit rail.
   // Return the curb down to the pit floor with a recessed shadow line.
   P(12.133,-1.095,.207,1.81,.81,0x594d43,rim)
   P(12.018,-.277,.102,.136,.794,patina(),rust)
   P(12.001,-.362,.089,.045,.796,0x403832,iron)
   if(j%2===0)P(12.022,-.809,.114,1.193,.082,0x5b5147,rust)
 }
 // Plate girders support the two service walks. Flanges and fishplates
 // sit on the scan edge, with each bolt captive in its plate.
 for(const s of [-1,1]){
   const side=s*1.996
   box(0,-.362,side,22.99,.51,.08,0x564334,rust)
   for(const h of [-.607,-.127])box(0,h,side,23.02,.052,.182,0x48392e,iron)
   for(let j=0;j<15;j++){
     const x=(j-7)*1.52
     box(x,-.34,side+s*.048,.142,.424,.053,patina(),rust)
     for(const h of [-.19,-.493])put(bolt,basic,x,h,side+s*.078,.023,.031,.023,0x695849,Math.PI/2)
     // Short tread plates at the foot of the original walkway.
     box(x,-.157,s*1.455,1.507,.087,1.046,j%3?0x685c4e:0x53483d,head)
     box(x,-.099,s*1.95,1.512,.059,.054,patina(),rust)
   }
 }
 // Reinstate only the two surviving spans of the handrail. The ladder
 // gaps at either end and the central route stay open.
 for(const [x0,x1,z,h] of [[-6.31,-2.09,1.96,.784],[-10.52,-6.99,-1.966,.34]]){
   const len=x1-x0
   box((x0+x1)/2,h,z,len+.044,.045,.05,0x795036,rust)
   for(let i=0;i<=3;i++){
     const x=x0+len*i/3
     box(x,(h-.14)/2,z,.056,h+.164,.056,0x735139,rust)
     box(x,-.081,z,.124,.118,.091,0x564834,iron)
   }
 }
 // Measured booth footprint 9.59..11.66 / -3.35..-1.97. Keep the paint
 // and openings visible. Tuck the corner angles under a folded roof cap,
 // wrap the plinth and retain the vent fragment through its flashing.
 const xc=10.621,zc=-2.664
 box(xc,-.151,zc,2.299,.22,1.669,0x413830,iron)
 box(xc,2.052,zc,2.313,.081,1.602,0x685547,head)
 for(const s of [-1,1]){
   const x=xc+s*1.035,z=zc+s*.694
   box(xc,2.021,zc+s*.792,2.321,.133,.046,patina(),rust)
   box(xc,.041,z,2.148,.143,.078,0x524332,rust)
   box(xc+s*1.142,2.026,zc,.049,.127,1.59,0x504035,iron)
   box(x,.041,zc,.073,.143,1.437,0x584837,rust)
   for(const k of [-1,1]){
     box(x,.969,zc+k*.694,.093,2.137,.092,0x695241,iron)
     box(x,1.908,zc+k*.694,.141,.192,.129,0x5f4837,rust)
     box(x,.087,zc+k*.694,.137,.299,.128,0x47392d,iron)
   }
 }
 box(9.816,2.108,-2.399,.282,.058,.614,0x473a2e,rust)

}
