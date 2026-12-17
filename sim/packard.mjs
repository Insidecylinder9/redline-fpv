import * as T from 'three'
import {street} from './packard-street.mjs'
import {packardDetail} from './packard-detail.mjs'
import {factory,bridge,perimeter,canopy} from './packard-data.mjs'

// Detroit in the USGS Wayne County survey. +X crosses the boulevard and -Z
// looks southwest. Only the roof envelopes are measured. All flyable gaps,
// floor heights, finishes, damage and paint are RedLine FPV interpretations.
export function packard(kit){
  const {block,box,beam,strut,incline,cylinder,solid,sign,floor,banner,metal,iron,slab,tile,basic,glass,brick,rust,canvasMap,put,spray}=kit
  const pi=Math.PI,sides=[-1,1]
  let seed=1903423
  const rand=()=> (seed=seed*16807%2147483647)/2147483647,pick=a=>a[Math.floor(rand()*a.length)]
  const sand=0xd1c4ae,black=0x211f21,smoke=0x514a47,oxide=0x83442e,brown=0x54352c,lead=0x766962
  const fired=()=>pick([0xdca88c,0xcb8d76,0xdeab9b,0xb58670,0xe9b59e,0xd4a894])
  const cement=()=>pick([0xbfb7aa,0xe5dfd2,0xdcd4c1,0xc5baad,0xd5cabe])
  const clinker=tile('brick',3,2), rubble=tile('broken'), cast=tile('concrete',1,2)
  const roof=tile('apron',7,4), roofEdge=tile('metal',3,1), damp=tile('floor',2,2)
  const tags=Array.from({length:16},(_,i)=>spray(i))
  const overlay=map=>new T.MeshLambertMaterial({map,transparent:true,depthWrite:false})
  const rain=Array.from({length:3},(_,i)=>overlay(canvasMap(512,384,(c,w,h)=>{
    const top=c.createLinearGradient(0,0,0,h)
    top.addColorStop(0,'rgba(27,20,15,.66)');top.addColorStop(.16,'rgba(60,34,23,.18)')
    top.addColorStop(.65,'rgba(23,17,14,.04)');top.addColorStop(1,'rgba(21,18,13,.46)')
    c.fillStyle=top;c.fillRect(0,0,w,h)
    for(let n=0;n<36;n++){
      const x=rand()*w, len=(.07+rand()**2)*h
      for(let j=0;j<24;j++){
        c.fillStyle=j%4?'rgba(25,19,16,.1)':'rgba(138,69,30,.12)'
        c.fillRect(x+16*(rand()-rand()),0,1+5*rand(),len*rand())
      }
    }
    for(let n=0;n<200;n++){
      const x=rand()*w,y=rand()*h
      c.fillStyle=rand()<.48?'rgba(15,15,12,.29)':'rgba(253,235,196,.24)'
      c.fillRect(x,y,3+rand()*8,1+rand()*4)
    }
  })))
  const pool=overlay(canvasMap(256,256,(c,w,h)=>{
    const g=c.createRadialGradient(w/2,h/2,1,w/2,h/2,125)
    g.addColorStop(0,'rgba(16,13,12,.9)');g.addColorStop(.45,'rgba(32,26,22,.44)');g.addColorStop(1,'rgba(45,30,20,0)')
    c.fillStyle=g;c.fillRect(0,0,w,h)
  }))
  street(kit)
  // The glazed grid repeats at a different phase for every blocked window.
  const sashes=Array.from({length:4},()=>new T.MeshStandardMaterial({
    map:canvasMap(512,256,(c,w,h)=>{
      c.fillStyle='#4d423b';c.fillRect(0,0,w,h)
      for(let row=0;row<5;row++)for(let col=0;col<10;col++){
        const x=col*51.2+2,y=row*51.2+2
        c.fillStyle=pick(['#252127','#343135','#3d3a39','#716b60','#18191d','#232126','#343130'])
        c.fillRect(x,y,48,48)
        if(rand()<.28){
          c.fillStyle=pick(['#aab5b8','#89939b','#545b60','#626464'])
          c.beginPath();c.moveTo(x,y);c.lineTo(x+48,y);c.lineTo(x+48,y+rand()*48)
          c.lineTo(x+31,y+15);c.lineTo(x+35,y+28);c.lineTo(x,y+rand()*48);c.fill()
        }
      }
      c.fillStyle='#372c27';c.fillRect(253,0,6,256);c.fillRect(0,152,512,5)
    }),roughness:.62,metalness:.16
  }))
  const skyline=canvasMap(512,512,(c,w,h)=>{
    c.fillStyle='#746257';c.fillRect(0,0,w,h)
    for(let row=0;row<4;row++)for(let col=0;col<5;col++){
      const x=col*w/5,y=row*h/4
      c.fillStyle=pick(['#b19479','#8b7762','#938470','#aa876b']);c.fillRect(x,y,102,125)
      for(let u=0;u<7;u++)for(let v=0;v<6;v++){
        c.fillStyle=pick(['#3d3735','#2e2929','#514c45','#403c3a','#858280'])
        c.fillRect(x+6+u*13,y+12+v*14,11,12)
      }
      c.fillStyle='#c4b7a4';c.fillRect(x,y,5,128);c.fillRect(x,y,102,6)
    }
  })
  skyline.wrapS=skyline.wrapT=T.RepeatWrapping
  const mass=new T.MeshStandardMaterial({map:skyline,roughness:.82})
  // Axis-local wall helpers make sure a visual brick and its physical surface
  // share a centre, even for a bay facing across the roadway.
  function wallKit(across,axis,middle,s){
    const draw=fn=>(u,y,v,w,h,d,c,m)=>across
      ?fn(axis+s*v,y,middle+u,d,h,w,c,m)
      :fn(middle+u,y,axis+s*v,w,h,d,c,m)
    return {wall:draw(block),edge:draw(box),
      art:(u,y,v,w,h,m)=>across
        ?sign(axis+s*v,y,middle+u,w,h,m,s*pi/2)
        :sign(middle+u,y,axis+s*v,w,h,m,s>0?0:pi)}
  }
  function facade(f,bottom,top,width,tier,important,open){
    const {wall,edge,art}=f, h=top-bottom-.46,w=width-.31
    const n=rand()
    edge(0,top-.3,0,width,.18,.45,cement(),slab)
    if(open || (tier===0&&n<.34)){
      if(tier===0)for(const s of sides){
        edge(s*(w/2-.06),bottom+1.46,.13,.12,2.9,.135,oxide,iron)
        for(let i=0;i<5;i++)edge(s*(w/2-.06),bottom+.18+i*.47,.208,.126,.25,.03,i%2?0xce9235:0x26262a)
      }
      return
    }
    const sealed=n>.85 || (tier===0&&n>.65)
    const ledge=sealed?h:Math.min(1.1,h*.3)
    wall(0,bottom+ledge/2,0,w,ledge,.34,fired(),clinker)
    if(important || sealed)art(0,bottom+ledge/2,.174,w,ledge,pick(rain))
    if(sealed){
      if(rand()<.8)art(0,bottom+Math.min(1.61,h/2),.185,w*.97,Math.min(h-.24,2.7),pick(tags))
      if(rand()<.54)art(0,bottom+h/2,-.176,w*.94,h*.8,pick(tags))
      return
    }
    edge(0,bottom+ledge,.035,w,.11,.42,cement(),cast)
    if(rand()<.21)art(0,bottom+ledge*.5,.188,w*.79,ledge*.94,pick(tags))
    const y=bottom+ledge+(h-ledge)/2, ht=h-ledge
    if(n<.19||(!important&&n<.39)){
      wall(0,y,0,w,ht,.083,0xfff6e3,pick(sashes))
      return
    }
    if(!important||rand()<.36)return
    const s=rand()<.5?1:-1
    const r=rand()<.5?1:2
    for(let i=0;i<r;i++){
      const u=s*(w/2-.68*i-.34)
      wall(u+s*.335,y,0,.047,ht,.082,brown)
      wall(u-s*.335,y,0,.047,ht,.082,smoke)
      for(let row=0;row<4;row++){
        edge(u,y-ht*.5+ht*row/4,0,.67,.042,.079,smoke)
        if(rand()<.56)wall(u,y-ht*.5+ht*(row+.5)/4,0,.63,ht/4-.03,.03,pick([0xcebda2,0x99a0a9,0xd6d8d8]),glass)
      }
    }
  }
  // Construct a hollow concrete frame. Deliberate multi-storey slab openings
  // connect floors without forcing a reset. Keep the principal column aisle
  // and the full centre of the bridge clear through both abutments.
  for(const [x0,x1,z0,z1,H,id] of factory){
    const w=x1-x0,d=z1-z0,X=(x1+x0)/2,Z=(z1+z0)/2
    const nx=Math.round(w/6.45),nz=Math.round(d/6.45),dx=w/nx,dz=d/nz
    const levels=H>20?[0,5.55,10.16,14.25,18.36,H]:[0,5.55,10.16,14.25,H]
    const main=id.endsWith('-drive'),north=id==='north-drive'
    const lx=i=>x0+i*dx,lz=j=>z0+j*dz
    const path=(x,z)=>main&&Math.abs(z)<5.6
    floor(X,Z,w,d,tile('floor',nx,nz),cement(),.048)
    for(let i=0;i<=nx;i++)for(let j=0;j<=nz;j++){
      const x=lx(i),z=lz(j)
      if(path(x,z)&&Math.abs(z)<3.35)continue
      block(x,H*.5,z,.41,H,.41,cement(),cast)
      if((i+j)%3===1){
        box(x,.58,z,.425,1.16,.425,pick([oxide,0x8d705b,0xbd884c]),iron)
        box(x,1.18,z,.428,.048,.428,sand)
      }
      if(rand()<.57)floor(x,z,2.6,2.6,pool,0xffffff,.055)
    }
    for(let l=0;l<levels.length-1;l++){
      const y=levels[l],t=levels[l+1],last=l===levels.length-2
      // One opening is vertically continuous. A second smaller hole steps
      // across the building. Use four collision slabs instead of hundreds.
      const hi=nx>4?2:1,hj=nz>5?Math.floor(nz*.56):1
      const xA=lx(hi),xB=lx(hi+1),zA=lz(hj),zB=lz(hj+1)
      const section=(a,b,c,e)=>{
        if(b-a<.03||e-c<.03)return
        block((a+b)/2,t-.135,(e+c)/2,b-a,.27,e-c,cement(),last?roof:slab)
      }
      section(x0,xA,z0,z1);section(xB,x1,z0,z1)
      section(xA,xB,z0,zA);section(xA,xB,zB,z1)
      for(const s of sides){
        for(let i=0;i<nx;i++){
          const x=lx(i+.5),z=s>0?z1:z0
          facade(wallKit(false,z,x,s),y,t,dx,l,Math.abs(z)<40||last,main&&i===1&&l===0)
        }
        for(let j=0;j<nz;j++){
          const x=s>0?x1:x0,z=lz(j+.5)
          facade(wallKit(true,x,z,s),y,t,dz,l,main&&Math.abs(z)<67,path(x,z)&&(l===1||l===0))
        }
      }
      for(let j=0;j<=nz;j++){
        const z=lz(j)
        block(X,t-.35,z,w,.32,.39,cement(),slab)
        if((j+l)%3===0)for(let i=0;i<=nx;i++){
          box(lx(i),t-.56,z,.81,.19,.81,cement(),cast)
        }
        if(j>1&&j<nz&&j!==hj&&rand()<.32){
          const lightX=lx(rand()<.5?.5:nx-.5)
          box(lightX,t-.72,z,2.42,.09,.28,smoke,iron)
          box(lightX,t-.775,z,2.25,.033,.175,0xe2cbb2)
          for(const s of sides)box(lightX+s*.86,t-.585,z,.026,.26,.026,black)
        }
      }
      for(let i=1;i<nx;i++)block(lx(i),t-.32,Z,.34,.27,d,cement(),slab)
      for(let k=0;k<9;k++){
        const r=rand(),x=xA+dx*r,z=rand()<.5?zA:zB
        box(x,t-.12,z,.24+rand()*.55,.25,.24+rand()*.43,cement(),rubble,rand()*.4)
        if(k%2===0)beam([x,t-.13,z],[x+.05,t-.53,z+(z===zA?.5:-.5)],.024,oxide)
      }
      if(last){
        for(const s of sides){
          block(X,t+.19,s>0?z1:z0,w,.38,.27,fired(),brick)
          block(s>0?x1:x0,t+.19,Z,.27,.38,d,fired(),brick)
          box(X,t+.41,s>0?z1:z0,w,.065,.38,lead,roofEdge)
          box(s>0?x1:x0,t+.41,Z,.38,.065,d,lead,roofEdge)
        }
        for(let j=2;j<nz;j+=4){
          const x=lx(.55),z=lz(j+.6)
          block(x,t+.35,z,1.46,.70,1.46,smoke,rust)
          cylinder(x,t+.91,z,.58,.49,smoke,iron)
          cylinder(x,t+1.19,z,.72,.08,lead,iron)
          solid(x,t+.93,z,1.4,.54,1.4,true)
        }
      }
      if(main){
        const x=north?x1-1.3:x0+1.3
        block(x,t-.72,Z,.15,.15,d,oxide,rust)
        box(x-.18,t-.65,Z,.063,.074,d,black)
        for(let j=1;j<nz;j+=3)box(x-.09,t-.58,lz(j),.51,.38,.07,smoke)
      }
    }
  }

  // Bridge. The lower surface is exposed near the north end of the scan.
  // The roof stops at x=14. Keep the revealed deck open for a vertical dive.
  const [a,b,c,d,h]=bridge,mid=(a+b)/2,zm=(c+d)/2,wide=d-c,span=b-a,topEnd=14,deck=5.55
  block(mid,deck-.17,zm,span,.34,wide,0xc8bdb3,slab)
  block((a+topEnd)/2,h-.14,zm,topEnd-a,.28,wide,cement(),roof)
  for(const s of sides){
    const z=s<0?c:d, wall=wallKit(false,z,mid,s)
    const brickBridge=tile('brick',22,2)
    wall.wall(0,deck+.56,0,span,1.12,.34,fired(),brickBridge)
    wall.edge(0,deck+1.14,0,span,.1,.49,sand,cast)
    const X=(a+topEnd)/2
    block(X,(h+deck+1.12)/2,z,topEnd-a,h-deck-1.12,.34,0xdf9e83,brickBridge)
    for(let j=0;j<3;j++)box(X,h-.18-j*.12,z+s*.17,topEnd-a,.095,.19-j*.022,cement(),cast)
    for(let i=0;i<8;i++){
      const x=a+(i+.5)*4.5
      sign(x,(h+deck)/2,z+s*.182,4.48,h-deck,pick(rain),s>0?0:pi)
      if(i<2||i>=6)sign(x,deck+1.45,z+s*.197,4.46,2.41,pick(tags),s>0?0:pi)
      if(i%2)sign(x,deck+1.6,z-s*.181,4.2,2.57,pick(tags),s<0?0:pi)
    }
    sign(X,deck+2.33,z+s*.21,16.75,2.48,banner('P A C K A R D','#81493a','#e2d0b1'),s>0?0:pi)
    sign(X,deck+2.33,z+s*.216,16.76,2.5,rain[1],s>0?0:pi)
    block(mid,deck-.58,z,span,.6,.35,brown,rust)
    for(const j of sides){
      const end=j<0?a:b
      for(let i=0;i<7;i++){
        const x=end-j*(i+.5)*1.05,drop=(1-i/7)**2*1.84
        block(x,deck-.87-drop*.5,z,1.05,drop,.41,oxide,rust)
        box(x,deck-.88-drop,z,1.08,.1,.59,smoke,iron)
      }
    }
    for(let k=0;k<22;k++){
      const x=topEnd+rand()*1.3
      box(x,deck+1.13+rand()*.23,z,.27,.16,.33,fired(),brick,rand()*.53)
    }
  }
  for(let i=0;i<=14;i++){
    const x=a+i*span/14
    block(x,deck-.53,zm,.18,.39,wide,smoke,rust)
    box(x,deck-.75,zm,.31,.06,wide,oxide,iron)
    if(x>topEnd)continue
    block(x,h-.37,zm,.16,.29,wide,lead,iron)
    for(const s of sides){
      const z=s<0?c+.25:d-.25
      block(x,(h+deck)/2,z,.16,h-deck,.15,brown,iron)
      strut([x,h-1.34,z],[x,h-.33,z-s*1.12],.096,oxide)
    }
  }
  // Surveyed outer shells and overhead transfers. Keep courtyards clear.
  for(const [x0,x1,z0,z1,H,kind,id] of perimeter){
    const x=(x0+x1)/2,z=(z0+z1)/2,w=x1-x0,d=z1-z0
    const bottom=kind==='bridge'?H-4:id==='high-monitor'?27.19:0
    const y=(H+bottom)/2,v=H-bottom
    block(x,y,z,w,v,d,kind==='support'?0xc7987c:cement(),kind==='support'?brick:mass)
    box(x,H+.03,z,w+.07,.12,d+.07,0x908a80,roof)
    if(Math.abs(x)>155||z< -160)continue
    for(const s of sides){
      const X=s<0?x0:x1,Z=s<0?z0:z1
      const count=Math.max(1,Math.round(v/4.6))
      for(let i=0;i<count;i++){
        box(x,H-v*i/count,Z,w,.23,.19,sand,cast)
        box(X,H-v*i/count,z,.19,.23,d,sand,cast)
      }
      for(let i=0;i<w;i+=6.4)box(x0+i,y,Z,.25,v,.22,cement(),cast)
      for(let i=0;i<d;i+=6.4)box(X,y,z0+i,.22,v,.25,cement(),cast)
      if(w>5.1&&bottom===0&&H>4)sign(x,1.74,Z+s*.136,5,2.6,pick(tags),s>0?0:pi)
    }
  }
  for(const [x,z,hgt] of canopy){
    const fork=hgt*.56
    // Sparse trees beyond the winter boulevard. The laser returns give
    // crown positions only, trunks and branch shapes are illustrative.
    const deep=pick([0x43372e,0x534337,0x423732,0x524034])
    block(x,fork/2,z,.25,fork,.25,deep)
    for(let i=0;i<5;i++){
      const theta=i*2.4+rand(),u=Math.cos(theta),v=Math.sin(theta),r=hgt*(.05+rand()*.26)
      const A=[x,fork*(.58+rand()*.36),z],B=[x+u*r,hgt*(.74+rand()*.24),z+v*r]
      if(i<2)strut(A,B,.104,deep);else beam(A,B,.09,deep)
      for(const s of sides)beam(B,[B[0]+u*.73+s*.41,B[1]+rand()*1.9,B[2]+v*.76+s*.44],.04,deep)
    }
  }
  // Loose brick, standing water and chipped loading-dock edges around the
  // courtyards. Never put rubble into the centre of flight corridors.
  const wet=tile('apron',1,1,{metalness:.59,roughness:.12})
  for(const x of [-57,49,91,-108])for(let i=0;i<19;i++){
    const z=-27-rand()*59,cx=x+rand()*9-4.5
    floor(cx,z,5.5,4.1,pool,0xffffff,.035)
    if(rand()<.2)floor(cx,z,1.1+rand()*1.7,.53+rand(),wet,0x767575,.042)
    for(let j=0;j<12;j++){
      box(cx+(rand()-rand())*2,.077,z+(rand()-rand())*2,.06+rand()*.42,.04+rand()*.13,.18+rand()*.29,pick([brown,lead,smoke,oxide,sand]),rubble,rand()*pi,rand()*.22)
    }
  }
  packardDetail(kit,factory,{rubble,cast,pool,rain})
}

