import * as T from 'three'
// Maintenance blocks, suspended transfer bridge and the old engine road.
export function mill({box:B,beam:L,put,slab,brick,iron,metal,basic,rust,glass,outArt,weather,grime}){
 let wearSeed=2921
 const age=()=> (wearSeed=wearSeed*48271%2147483647)/2147483647
 const wash=(x,y,z,w,h,a=0,m=weather[Math.floor(age()*4)])=>put(plane,m,x,y,z,w,h,1,0xdccdbd,0,a,0,false)
 const plane=new T.PlaneGeometry(),tube=new T.CylinderGeometry(.5,.5,1,14)
 const grey=0xb1a599,ip=0x44362e,dust=0x76665d,chalk=0xb8b1a2,brickred=0x94654d,oxide=0x904629
 let seed=2209; const r=()=> (seed=seed*16807%2147483647)/2147483647
 const steel=()=>[ip,0x715542,0x644334,0x774531][~~(r()*4)]
 const C=()=>[0x81766d,grey,0x797168,0x91867b][~~(r()*4)]
 const Rd=(x,z,w,d,h=0)=>B(x,-.058+h,z,w,.147,d,0x645d58,slab)
 const sign=(x,y,z,w,h,id,a=0)=>put(plane,outArt[id%16],x,y,z,w,h,1,0xe6d7c6,0,a,0,false)
 // The old engine road has a clear 12 m sightline through the loading arch.
 Rd(84,0,53,13);Rd(-105,0,96,9);Rd(1,-103,8,89);Rd(0,102,10,89)
 for(let i=0;i<28;i++){
  const a=i*Math.PI/14
  B(64.4*Math.cos(a),-.046,64.4*Math.sin(a),6.38,.096,14.88,0x736962,slab,-a)
 }
 function block(x,z,n,m,k,variant){
  const w=n*6,d=m*6,X=i=>x-w/2+6*i,Z=j=>z-d/2+6*j,E=k*4.8
  const bridge=x===87&&Math.abs(z)===20
  Rd(x,z,w+2,d+1,.011)
  for(let i=0;i<=n;i++)for(let j=0;j<=m;j++){
   const c=C()
   // Twin brick piers take the transfer bridge load either side of a
   // door, rather than a support through the flight line on level two.
   if(bridge&&X(i)===90&&Math.abs(Z(j))===8){
    B(90,2.5,Z(j),.5,5.1,.5,c,slab)
    B(90,(E+9.16)/2,Z(j),.5,E-9.09,.5,c,slab)
    for(const s of [-1,1]){
      B(89+s*2.46,4.8,Z(j),.4,9.7,.55,brickred,brick)
      B(89+s*2.46,.3,Z(j),.7,.72,.81,dust,slab)
    }
    B(89,9.414,Z(j),5.47,.52,.55,dust,slab)
   }else B(X(i),E/2,Z(j),.5,E+.14,.5,c,slab)
   if(i===0||i===n||j===0||j===m){
    for(const s of [-1,1])wash(X(i),2.18,Z(j)+s*.256,.48,3.49,s>0?0:Math.PI,grime)
    B(X(i),1.16,Z(j),.539,.141,.538,age()>.65?0x985030:0x706559,rust)
   }
   B(X(i),.32,Z(j),.88,.75,.87,dust,slab)
   B(X(i),E-.15,Z(j),.65,.53,.62,steel(),iron)
  }
  for(let f=0;f<k;f++){
   const top=(f+1)*4.8
   for(let i=0;i<=n;i++)B(X(i),top-.18,z,.32,.51,d+.5,steel(),iron)
   for(let j=0;j<=m;j++)B(x,top-.19,Z(j),w+.5,.54,.46,grey,slab)
   for(let i=0;i<n;i++)for(let j=0;j<m;j++){
    if((i===1&&j===1)||(f===k-1&&r()<.29))continue
    B(X(i)+3,top,Z(j)+3,5.99,.17,5.98,C(),variant?metal:slab)
   }
   for(const side of [-1,1]){
    const v=z+side*d/2
    for(let i=0;i<n;i++){
     const u=X(i)+3
     if((i+variant)%3===1||r()<.18)continue
     const color=r()<.66?brickred:0x735246
     const height=f?1.21:2.64
     // Keep the old seeded choices in the same order even at the two
     // reopened bridge doors. Both facing walls have the same opening.
     if(bridge&&f===1&&Math.abs(v)===8&&(u===87||u===93)){ C();r();continue }
     B(u,top-4.8+height/2,v,5.65,height,.29,color,brick)
     for(const s of [-1,1]){
      const a=s<0?Math.PI:0
      wash(u,top-4.8+height/2,v+s*.149,5.47,height-.06,a)
      wash(u,top-.77,v+s*.144,5.42,.71,a,grime)
      if(!f&&s!==side&&age()>.33)sign(u-.36,1.39,v+s*.157,4.56,1.98,Math.floor(age()*16),a)
     }
     const a=u-2.27+age()*4.54
     for(let j=0;j<5;j++){
      const t=age()*.072+.024
      B(a+.174*j,top-4.8+height+.056,v+.128*side,.159,t+.048,.169,0x78675a,slab,0,.16*side)
     }
     B(u,top-4.79+height,v,5.8,.15,.4,C(),slab)
     if(!f)sign(u,1.46,v+side*.154,5.25,2.3,~~(r()*16),side<0?Math.PI:0)
     B(u,top-.77,v,5.65,.78,.28,C(),slab)
     if(r()<.48)for(let j=-2;j<=2;j++)B(u+j*.94,top-2.32,v,.051,2.6,.052,ip,iron)
    }
    for(let j=0;j<m;j++)if((j+variant+f)%3!==0){
     const u=x+side*w/2
     B(u,top-.88,Z(j)+3,.29,1.07,5.67,r()<.5?C():brickred,brick)
     wash(u+side*.151,top-.88,Z(j)+3,5.445,1.03,side*Math.PI/2)
     if(f){
       B(u,top-4.17,Z(j)+3,.31,1.22,5.58,brickred,brick)
       wash(u+side*.161,top-4.17,Z(j)+3,5.41,1.135,side*Math.PI/2,grime)
       if(age()>.58)sign(u+side*.169,top-4.19,Z(j)+3,4.32,.93,Math.floor(age()*16),side*Math.PI/2)
     }
    }
   }
  }
  if(k>1){
   const cx=x-w*.26+1.3
   // Support roof ventilators on the two nearest beams even when the
   // adjacent deck was lost. Rails stay outside the central vertical void.
   const u=Math.floor((cx-X(0)-1.9)/6),v=Math.ceil((cx-X(0)+1.9)/6)
   for(const s of [-1,1])B((X(u)+X(v))*.5,E+.053,z-d*.33+s*.656,6*(v-u)+.19,.091,.132,ip,iron)
   for(let i=0;i<3;i++){
    const x0=cx+(i-1)*1.3
    B(x0,E+.291,z-d*.33,1.1,.4,1.7,steel(),metal)
    B(x0,E+.502,z-d*.33,1.162,.062,1.77,dust,iron)
   }
  }
 }
 block(87,-20,5,4,3,0);block(87,20,5,4,2,1)
 // Rusting transfer bridge. The open space below and its hollow middle are both routes.
 for(let side of [-1,1]){
  const x=89+side*2.36
  for(let h of [5.02,9.41])B(x,h,0,.25,.35,16.8,oxide,iron)
  for(let i=0;i<5;i++){
   const z=-8+4*i
   B(x,7.19,z,.16,4.47,.17,ip,iron)
   if(i<4)L([x,5.1,z],[x,9.34,z+4],.16,oxide)
   for(const y of [5.25,9.2]){
    B(x+side*.121,y,z,.084,.53,.49,0x75412e,rust)
    for(const t of [-1,1])for(const j of [-1,1])
     B(x+side*.175,y+t*.153,z+j*.157,.041,.053,.053,0xa58d70,iron)
   }
   if(i===4)continue
   B(x,6.25,z+2,.102,.085,4.1,0x805f41,iron)
   B(x,5.26,z+2,.174,.202,4.11,i%2?ip:oxide,rust)
   for(let j=0;j<4;j++){
    if(age()<.27)continue
    const h=.43+age()*.755
    B(x+side*.11,5.22+h*.5,z+.5+j,.054,h,.996,age()>.6?0x884226:0x82604e,metal)
   }
   if(side>0)B(89,4.86,z,.163,.204,4.92,0x624433,iron)
  }
 }
 B(89,5,0,4.78,.265,16.69,ip,metal)
 for(const s of [-1,1]){
  for(const z of [3.15,5.52,7.97])B(89,9.53,s*z,5.34,.132,.132,ip,iron)
  for(let j=0;j<11;j++){
   const len=j===2||j===9?2.92+age():5.13
   const x=86.57+.486*j
   B(x,9.638,s*(8.211-len/2),.489,.103,len,j%3?oxide:0x705449,metal)
   B(x+.22,9.698,s*(8.211-len/2),.051,.055,len,ip,rust)
  }
 }
 for(const side of [-1,1])for(let i=-5;i<=5;i++){
   let x=89+i*2.56
   B(x,.018,side*5.8,1.45,.011,.125,0xc9ab75,basic)
 }
 // Smaller repair bays turn toward the ring, with cut-outs between trusses.
 function garage(x,z,n,d,a){
  const c=Math.cos(a),s=Math.sin(a),w=5.7*n
  const p=(u,y,v)=>[x+c*u-s*v,y,z+c*v+s*u]
  const A=(u,y,v,w,h,d,col,mat=slab,rx=0)=>B(...p(u,y,v),w,h,d,col,mat,-a,rx)
  A(0,-.09,0,w+1.2,.25,d+1.4,dust)
  const h=5.1+r()*2.8
  for(let i=0;i<=n;i++){
   const u=5.7*i-w/2
   A(u,h-.16,0,.18,.31,d+.5,steel(),iron)
   for(let t of [-1,1]){
    const v=t*d*.5
    A(u,h*.5,v,.335,h,.34,C())
    L(p(u,h,v),p(u,h+2,0),.16,steel())
    if(i===n)continue
    A(u+2.85,h,v,5.8,.39,.39,steel(),iron)
    if(r()>.18)A(u+2.85,h+1.12,v*.5,5.69,.14,Math.hypot(d*.5,2)+.22,C(),metal,t*Math.atan(4/d))
    if(r()<.62){
     A(u+2.85,1.69,v,5.45,3.45,.24,brickred,brick)
     wash(...p(u+2.85,1.76,v+t*.124),5.32,3.29,-a+(t<0?Math.PI:0))
     wash(...p(u+2.85,1.76,v-t*.124),5.32,3.29,-a+(t>0?Math.PI:0))
     sign(...p(u+2.85,1.61,v+t*.132),5.02,2.56,~~(r()*16),-a+(t===-1?Math.PI:0))
    }
   }
  }
  A(0,h+1.98,0,w+.36,.19,.27,steel(),iron)
 }
 const H=Math.PI/2
 for(const q of [[-72,-25,4,13,H],[-45,-70,4,12,-.51],[-17,-122,5,13,.03],[4,-141,5,11,0],[42,-79,5,14,.2],[71,-55,5,13,.2],[78,47,5,14,-.17],[-25,78,5,16,.3],[17,91,6,12,.05],[-117,54,6,11,.025],[-119,77,5,13,H],[-139,17,4,10,0],[2,127,5,12,H]])garage(...q)
 block(45,-101,5,2,2,1);block(-117,-56,5,3,2,0)
 block(-84,16,3,3,2,0);block(-24,-91,3,3,2,1)
 block(-11,104,3,3,3,0);block(16,71,4,2,2,1)
 // Single disused loading lane between the crane and the clerestories.
 for(const s of [-1,1]){
  for(let i=0;i<4;i++){
   const x=-119+11*i
   B(x,3.34,s*5,.45,6.81,.46,steel(),iron)
   if(s===-1)B(x,6.53,0,.51,.42,10.95,steel(),iron)
   else steel() // keep seeded colours unchanged
   B(x,6.776,s*4.7,.385,.178,1.47,oxide,rust)
   L([x,4.35,s*5],[x,6.47,s*2.9],.21,steel())
  }
  for(let k=0;k<3;k++)put(tube,iron,-102.5,6.99,s*(4.24+.43*k),.35,34,.35,oxide,0,0,Math.PI/2)
 }
 // Simple distant silhouettes beyond the proposed playable radius.
 for(let i=0;i<53;i++){
  let a=i*2*Math.PI/53,d=175+8*r()
  const x=d*Math.cos(a),z=d*Math.sin(a),w=12+7*r(),h=4+8*r()
  if(i%6===1)continue
  B(x,h/2-.1,z,13,h,w,C(),r()<.5?brick:metal,-a)
  B(x,h,z,13.44,.28,w+.43,ip,iron,-a)
 }

}
