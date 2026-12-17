import * as T from 'three'

// Detroit Motor Works. Each wing uses a 7.2 m column grid, with the street
// on x=18. Floor numbers below are zero based. See docs/detroit-sources.md.
export function detroit({block,box,beam,strut,incline,cylinder,solid,sign,floor,
                        banner,metal,iron,slab,tile,basic,glass,brick,rust,canvasMap,put,spray}){
  const pi=Math.PI, sides=[-1,1]
  const coal=0x292729, oxide=0x794331, umber=0x553d32, putty=0xc7b89f
  const yellow=0xe5ae4b, sand=0xe4d7c6, soot=0x494241, rail=0x72493a
  const spall=tile('broken'), cement=tile('concrete')
  let state=407193
  const rand=()=> (state=state*48271%2147483647)/2147483647
  const pick=arr=>arr[Math.floor(rand()*arr.length)]
  const cast=()=>pick([0xd8caba,0xe9e0ce,0xc8beb3,0xe1d6c3,0xe0d8d3])
  const fired=()=>pick([0xd5a08c,0xc59a81,0xedc5a7,0xc69173,0xdcb7a0])
  const tags=Array.from({length:16},(_,i)=>spray(i))
  const decal=map=>new T.MeshLambertMaterial({map,transparent:true,depthWrite:false})
  const streak=decal(canvasMap(512,256,(c,w,h)=>{
    for(let i=0;i<26;i++){
      const x=rand()*w,length=h*(.15+.85*rand()**2)
      for(let j=0;j<18;j++){
        c.fillStyle=j%6?'rgba(49,29,18,.13)':'rgba(195,141,91,.25)'
        c.fillRect(x+(rand()+rand()-1)*34,0,rand()*5+2,length*rand())
      }
    }
  }))
  const spot=decal(canvasMap(128,128,(c,w,h)=>{
    const grad=c.createRadialGradient(64,64,2,64,64,64)
    grad.addColorStop(0,'rgba(16,10,6,.75)')
    grad.addColorStop(.58,'rgba(26,19,12,.3)')
    grad.addColorStop(1,'rgba(33,22,12,0)')
    c.fillStyle=grad;c.fillRect(0,0,w,h)
  }))
  // Street, sidewalks, old industrial rail spur and short surviving paint.
  floor(18,0,201,210,tile('grit',30,31),0xd6c8b6,.012)
  floor(18,0,90,114,tile('apron',9,12),0xdbcfc0,.021)
  floor(18,0,18,282,tile('apron',2.5,39),0xdad5ce,.031)
  for(const s of sides){
    for(let z=-130;z<130;z+=5){
      const length=rand()*2.4+2.48
      floor(18+s*.114,z,.108,length,basic,rand()<.24?0xb09664:0xdeae56,.043)
      if(Math.abs(z)<61){
        floor(18+10.49*s,z,2.95,4.97,cement,cast(),.053)
        box(18+9.04*s,.054,z,.26,.11,4.99,putty,slab)
      }
    }
    for(let z=-96;z<96;z+=12){
      box(-40+s*.77,.077,z,.076,.106,11.98,rail)
      box(-40+s*.77,.141,z,.105,.031,11.98,soot)
    }
  }
  for(let z=-102;z<91;z+=.76)box(-40,.033,z,2.6,.064,.25,umber,basic,rand()*.045)

  // Work locally on each wall. Positive offset always points outdoors.
  function face(side,axis,center,s){
    const draw=fn=>(u,y,v,w,h,d,col,mat)=>side
      ?fn(axis+s*v,y,center+u,d,h,w,col,mat)
      :fn(center+u,y,axis+s*v,w,h,d,col,mat)
    const art=(u,y,v,w,h,mat)=>side
      ?sign(axis+s*v,y,center+u,w,h,mat,s*pi/2)
      :sign(center+u,y,axis+s*v,w,h,mat,s>0?0:pi)
    return {wall:draw(block),trim:draw(box),art}
  }

  // A surviving strip of steel sash. Broken lights are open and flyable.
  // Horizontal bars share a span. Tiny perimeter caulking is decorative.
  function sash(f,base,start,count,rows=3,height=.99){
    if(!count)return
    const {wall,trim}=f
    const x=start+count*.414, w=count*.828, h=height*rows
    for(let j=0;j<=count;j++)
      wall(start+j*.828,base+h/2,0,j%3?.039:.073,h,.082,j%2?umber:coal)
    for(let j=0;j<=rows;j++)wall(x,base+j*height,0,w,.05,.092,soot)
    for(let j=0;j<rows;j++)for(let k=0;k<count;k++){
      const u=start+(k+.5)*.828, y=base+(j+.5)*height
      if(rand()<.41){
        wall(u,y,0,.8,height-.032,.021,pick([0x829199,0xe8d8b5,0xc6d3d7,0x707a7e,0xb1a598]),glass)
      }else if(rand()<.2){
        trim(u,y-height*.5+.07,0,.75,.093,.024,0xa1acaa,glass)
      }
    }
  }
  const boilers=banner('P O W E R    H O U S E','#743824','#e2ceb0')
  function facade(f,level,mode){
    const {wall,trim,art}=f, y=4.5*level
    if(mode==='door'){
      trim(0,y+3.78,.14,6.7,.18,.36,oxide)
      for(const s of sides){
        trim(3.24*s,y+1.88,.11,.12,3.76,.15,coal)
        for(let j=0;j<5;j++)trim(3.24*s,y+.23+j*.46,.2,.14,.45,.041,j%2?coal:yellow)
      }
      return
    }
    if(mode==='brick'){
      wall(0,y+1.95,0,6.66,3.9,.34,fired(),brick)
      art(0,y+2.04,.182,6.56,3.69,streak)
      art(-.04,y+1.38,.193,6.47,2.56,pick(tags))
      return
    }
    if(mode==='torn'){
      const s=rand()<.5?-1:1
      wall(s*2.31,y+.36,0,2,.72,.33,fired(),brick)
      for(let j=0;j<7;j++)trim(s*(1.5+j*.26),y+.74+rand()*.12,0,.245,.22,.36,fired(),brick)
      sash(f,y+.89,s<0?-3.312:2.484,1)
      return
    }
    wall(0,y+.408,0,6.69,.816,.32,fired(),brick)
    trim(0,y+.847,0,6.73,.106,.46,cast(),slab)
    art(0,y+.414,.17,6.6,.79,streak)
    if(rand()<.22)art(0,y+.39,.18,3.42,.77,tags[Math.floor(rand()*8)])
    if(mode==='open')return
    const left=mode==='grid'?8:Math.floor(rand()*4)
    const right=mode==='grid'?0:1+Math.floor(rand()*2)
    sash(f,y+.92,-3.312,left)
    sash(f,y+.92,3.312-right*.828,right)
  }
  function randomBay(level){
    const k=rand()
    if(!level&&k<.32)return 'door'
    return k<.14?'torn':k<.27||!level&&k<.67?'brick':k<.48?'grid':'window'
  }

  // Two assembly wings. The open elevator well passes through every slab.
  // The rear corner has shed successively larger sections of its top floors.
  for(const s of sides){
    const x=i=>18+s*(12+7.2*i), z=j=>j*7.2, shaft=s*3
    const lost=(level,i,j)=>level>=2&&i===2&&s*j>=8-level-.01
    for(let j=-7.5;j<=7.5;j++)for(let i=0;i<=3;i++){
      const xx=x(i),zz=z(j),levels=i===3&&s*j>5?2:i===3&&s*j>4?3:4
      block(xx,levels*2.25,zz,.56,levels*4.5,.56,cast(),slab)
      floor(xx,zz,2.78,2.78,spot,0xffffff,.039)
      box(xx,.72,zz,.579,1.44,.579,rand()<.64?0xaa6246:0xad8c52,spall)
      if(i===0){
        box(xx-s*.28,9,zz,.15,18,.68,cast(),cement)
        for(let k=0;k<4;k++)sign(xx-s*.363,4.5*k+2.1,zz,.65,4.12,streak,-s*pi/2)
      }
      for(let l=1;l<=levels;l++){
        box(xx,4.5*l-.56,zz,.91,.34,.92,cast(),cement)
        box(xx,4.5*l-.36,zz,1.29,.21,1.24,cast(),slab)
      }
    }
    for(let l=0;l<4;l++){
      const y=(l+1)*4.5
      for(let j=-7;j<=7;j++){
        const zz=z(j)
        for(let i=0;i<3;i++){
          const xx=x(i+.5)
          if(lost(l,i,j))continue
          if(i===1&&j===shaft){
            for(const d of sides){
              block(xx+3.38*d,y-.18,zz,.44,.36,7.2,cast(),spall)
              for(let k=-3;k<=3;k++)
                beam([xx+3.21*d,y-.2,zz+k],[xx+(2.58+rand()*.5)*d,y-.4*rand(),zz+k+.1],.037,oxide)
            }
          }else{
            block(xx,y-.155,zz,7.2,.31,7.2,cast(),slab)
            if(rand()<.32)floor(xx+rand()*3-1.5,zz,4.2,3.3,spot,0xffffff,y+.013)
          }
          if(l===0||i===0||j%3===1){
            box(xx,y-.365,zz+3.6,7.2,.27,.36,cast(),cement)
            if(j%2===0){
              box(xx,y-.5,zz+3.6,2.04,.093,.31,soot)
              box(xx,y-.55,zz+3.6,1.94,.052,.23,0xdcc9b1)
            }
          }
        }
        for(const i of [0,3]){
          if(i===3&&lost(l,2,j))continue
          const outward=i===0?-s:s,xx=x(i),f=face(true,xx,zz,outward)
          f.wall(0,y-.326,0,7.2,.63,.52,cast(),cement)
          f.art(0,y-.33,.267,6.56,.58,streak)
          if(l===3){
            f.wall(0,y+.22,0,7.2,.44,.31,fired(),brick)
            f.trim(0,y+.46,0,7.2,.086,.47,putty,slab)
          }
          if(j===0&&l===2){facade(f,l,'door');continue}
          const mode=(j===4||j===-4)?'open':randomBay(l)
          facade(f,l,mode)
        }
      }
      for(const d of sides)for(let i=0;i<3;i++){
        if(lost(l,i,7*d))continue
        const f=face(false,54*d,x(i+.5),d)
        f.wall(0,y-.315,0,7.2,.61,.48,cast(),slab)
        if(i===1)facade(f,l,l<2?'door':'open')
        else facade(f,l,(l+i+(s===d?1:0))%3?'grid':'brick')
      }
    }
    // Dropped concrete and exposed reinforcement above the loading court.
    for(const [level,j] of [[2,6],[3,5]]){
      const y=(level+1)*4.5
      incline(x(2.49),y-1.84,z(s*j)-.31*s,7,.37,7.08,cast(),spall,0,s*.51)
      for(let k=0;k<10;k++){
        const a=x(2.08+k*.093),b=z(s*j)+2.62*s
        beam([a,y-3.49,b],[a+rand()*.3,y-3.62-rand(),b+rand()*s],.036,oxide)
      }
    }
    // Rooftop lift motor house. Two broken-open doors make another pass.
    const zz=-s*35.9,xx=x(1.5)
    for(const t of sides){
      block(xx,19.93,zz+3.3*t,8,3.86,.38,fired(),brick)
      sign(xx,19.72,zz+3.51*t,7.5,3.06,t>0?tags[6]:tags[7],t>0?0:pi)
      block(xx+3.8*t,21.07,zz,.39,1.42,6.5,0x9e7e65,metal)
      box(xx+3.8*t,20.3,zz,.68,.2,6.65,coal)
    }
    block(xx,21.98,zz,8.49,.33,7.42,cast(),slab)
    for(let k=-1;k<=1;k++){
      const xx2=xx+k*1.86
      cylinder(xx2,22.67,zz,.39,1.05,soot,iron)
      cylinder(xx2,23.2,zz,.57,.14,oxide,rust)
      solid(xx2,22.73,zz,.87,1.17,.87,true)
    }
  }
  // Clock bridge. A boxed girder underneath and staggered brick piers
  // carry the two signs. Leave the centre of the crossing clear at 11 m.
  const tube=new T.CylinderGeometry(.5,.5,1,40)
  const dial=new T.MeshStandardMaterial({map:canvasMap(512,512,c=>{
    c.translate(256,256)
    c.fillStyle='#d8c39b';c.beginPath();c.arc(0,0,254,0,2*pi);c.fill()
    c.strokeStyle='#594537';c.lineWidth=4
    for(const r of [134,212,244]){
      c.beginPath();c.arc(0,0,r,0,2*pi);c.stroke()
    }
    for(let j=0;j<60;j++){
      c.fillStyle='#302a28'
      c.fillRect(j%5?-2:-6,-238,j%5?4:12,j%5?15:36)
      c.rotate(pi/30)
    }
    c.font='800 48px barlow-condensed';c.textBaseline='middle';c.textAlign='center'
    for(let j=1;j<=12;j++)c.fillText(String(j),169*Math.sin(j*pi/6),-169*Math.cos(j*pi/6))
    for(const [angle,len,width] of [[-.94,126,17],[1.96,191,10]]){
      c.save();c.rotate(angle);c.fillRect(-width/2,-len,width,len+30);c.restore()
    }
    c.beginPath();c.arc(0,0,17,0,pi*2);c.fill()
    for(let j=0;j<2100;j++){
      c.fillStyle='rgba(70,38,21,.24)'
      c.fillRect(rand()*512-256,rand()*512-256,rand()*4,rand()**4*38)
    }
  }),alphaTest:.47})
  const names=['M O T O R','W O R K S'].map(word=>new T.MeshStandardMaterial({
    map:canvasMap(1024,200,(c,w,h)=>{
      c.font='800 192px barlow-condensed';c.textAlign='center';c.textBaseline='middle'
      for(const [d,ink] of [[10,'#3e2518'],[5,'#97744e'],[0,'#efdeae']]){
        c.fillStyle=ink;c.fillText(word,507+d,86+d,w-36)
      }
      c.globalCompositeOperation='destination-out'
      for(let i=0;i<4200;i++)c.fillRect(rand()*w,rand()*h,rand()**2*6,rand()**2*5)
    }),alphaTest:.4
  }))
  // Cracked concrete over the riveted steel girders. Keep the walking
  // surface at exactly y=9, continuous with the two assembly floors.
  block(18,8.76,0,24,.48,6.96,0xf7f1eb,slab)
  block(18,13.31,0,24,.38,7.04,cast(),cement)
  for(let x=6;x<=30;x+=2){
    box(x,8.41,0,.122,.33,6.88,oxide)
    box(x,8.23,0,.28,.047,6.89,soot)
    box(x,13.02,0,.09,.2,6.86,coal)
    if(x%4===0){
      box(x,12.879,0,.29,.12,2.18,0x888079)
      for(const s of sides)box(x,12.805,s*.069,.069,.06,2.04,s===1?sand:putty)
    }
  }
  for(const s of sides){
    const f=face(false,s*3.4,18,s)
    f.wall(0,8.42,0,24,.99,.21,0x8e5d48,rust)
    f.wall(0,9.37,0,24,.85,.39,0xdeb395,brick)
    f.wall(0,9.82,0,24,.16,.6,cast(),slab)
    f.wall(0,12.99,0,24,2.08,.5,0xdca381,brick)
    f.trim(0,13.97,0,24,.146,.71,putty,slab)
    f.trim(0,12.03,0,24,.164,.66,putty,slab)
    f.art(0,13,.259,23.9,1.85,streak)
    for(const h of [7.93,8.94])f.trim(0,h,0,24,.112,.44,coal)
    for(let x=-11.85;x<=11.9;x+=1.185){
      f.trim(x,8.45,.146,.092,.97,.14,soot)
      for(const h of [8.11,8.78])f.trim(x,h,.235,.056,.056,.038,0xba9376)
    }
    for(const d of sides){
      f.wall(d*11.13,11.58,0,1.48,5.46,.79,0xba917b,brick)
      f.wall(d*11.13,14.32,0,1.64,.28,.91,putty,slab)
      f.wall(d*6.13,10.94,0,.44,2.14,.52,0xcb9d86,brick)
      f.art(d*6.12,13,.285,7.76,1.57,names[d===s?1:0])
      const offset=d===1?2.26:-9.95
      sash(f,9.93,offset,2,2,.999)
      sash(f,9.93,offset+6.02,2,2,.999)
      // Steel corbel descends to the column cap below the bridge.
      strut([18+d*11.78,5.43,s*3.41],[18+d*8.53,8.25,s*3.41],.36,oxide)
      strut([18+d*11.78,6.83,s*3.41],[18+d*10.11,8.25,s*3.41],.21,coal)
      f.wall(d*11.71,6.89,0,.37,3.56,.65,soot)
      f.trim(d*11.71,5.13,0,.56,.23,.88,oxide)
      f.art(d*5.11,9.36,.205,4.06,.81,tags[d===s?1:3])
    }
    f.wall(0,11.94,0,4.24,5.96,.68,0xc38f70,brick)
    f.wall(0,14.97,0,4.51,.24,.9,cast(),cement)
    f.wall(0,15.24,0,3.31,.33,.77,cast(),slab)
    for(const [r,depth,v,col] of [[1.95,.18,.4,coal],[1.84,.14,.54,0xa68857],[1.72,.1,.66,soot]]){
      put(tube,basic,18,12.62,s*(3.4+v),2*r,depth,2*r,col,pi/2)
    }
    solid(18,12.62,s*3.91,3.72,3.72,.4)
    f.art(0,12.62,.723,3.27,3.27,dial)
    f.art(0,9.85,.36,3.89,1.36,tags[s>0?4:2])
    sign(18,10.83,s*3.049,4.19,1.94,tags[s>0?10:13],s>0?pi:0)
    // The two doorway jambs carry the remains of the original enamel
    // hazard bands. Keep paint and fittings behind the existing opening.
    for(const end of sides)for(let j=0;j<9;j++){
      box(18+end*11.7,9.19+j*.314,s*2.988,.46,.31,.054,j%2?soot:yellow)
    }
  }

  // Street-side fire stairs and their landings. Deep enough to orbit or
  // dive the stringers. Thin handrails cast a second diagonal shadow.
  for(const s of sides){
    const x=18+s*10.49, z=s*22.04
    for(let k=0;k<=4;k++){
      const y=4.5*k, d=k%2?-1:1
      for(const t of sides){
        if(k>0)block(x,y-.11,z+t*4.26,3.02,.22,1.9,0xc1a188,rust)
        if(k<4)block(x-s*1.41,y+2.25,z+t*4.91,.17,4.5,.16,umber)
        if(k>0){
          block(x-s*1.41,y+.53,z+t*4.26,.066,1.06,1.91,oxide)
          for(const a of sides)box(x,y+.71+a*.29,z+t*5.14,2.87,.056,.066,oxide)
        }
      }
      if(k===4)continue
      const xx=x+s*d*.71
      const stair=t=>[xx,y+4.5*t,z+d*(t-.5)*6.69]
      for(let j=1;j<=21;j++){
        const [px,py,pz]=stair((j-.5)/21)
        box(px,py,pz,1.35,.072,.33,j%5?0x755143:0xb26e3c)
        if(j%5===1)box(px-s*.64,py+.51,pz,.05,1.06,.05,umber)
      }
      const [a,b]=[stair(0),stair(1)]
      strut([a[0]-s*.64,a[1]+1,a[2]],[b[0]-s*.64,b[1]+1,b[2]],.072,oxide)
      for(const edge of sides)beam([a[0]+edge*.64,a[1]-.07,a[2]],[b[0]+edge*.64,b[1]-.07,b[2]],.155,coal)
      incline(xx,y+2.13,z,1.29,.161,8.06,soot,iron,0,-d*Math.atan2(4.5,6.69))
    }
  }

  // The tank sits above an open, cross-braced four-legged frame. The air
  // between the braces and gravity feed stays open to the other side.
  const tankX=-29,tankZ=29
  const tankPoint=(a,b,y)=>[tankX+a*(4.39-.07*y),y,tankZ+b*(4.39-.07*y)]
  for(const a of sides)for(const b of sides){
    const point=y=>tankPoint(a,b,y)
    const [x,,z]=point(0)
    block(x,.56,z,1.31,1.12,1.31,cast(),cement)
    strut(point(1),point(27),.37,oxide)
    for(const y of [1,7.5,14,20.5,27]){
      const p=point(y)
      box(p[0],y,p[2],.55,.64,.56,umber)
      const across=h=>tankPoint(a===b?-a:a,a===b?b:-b,h)
      if(y>1)strut(p,across(y),.204,rail)
      if(y<27){
        strut(p,across(y+6.5),.101,oxide)
        strut(point(y+6.5),across(y),.101,rail)
      }
    }
  }
  const drum=tile('rust',7,2,{roughness:.82,metalness:.23})
  const tank=(y,r,h,col,mat=basic)=>cylinder(tankX,y,tankZ,r,h,col,mat)
  tank(12.17,.47,24.33,0xae8269,drum)
  solid(tankX,12.17,tankZ,.94,24.33,.94,true)
  for(let i=0;i<10;i++)tank(1.2+i*2.28,.544,.11,umber)
  function taper(x,z,base,height,bottom,top,mat,col){
    put(new T.CylinderGeometry(top,bottom,height,36),mat,x,base+height/2,z,1,1,1,col)
    // Four height bands approximate the circular taper for collision.
    for(let i=0;i<4;i++){
      const diameter=2*(bottom+(top-bottom)*(i+.5)/4)
      solid(x,base+height*(i+.5)/4,z,diameter,height/4,diameter,true)
    }
  }
  taper(tankX,tankZ,24.17,2.9,.51,4.21,drum,0xa4745a)
  tank(30.3,4.21,6.54,0xb89d88,drum)
  solid(tankX,30.29,tankZ,8.52,6.63,8.52,true)
  tank(27.04,4.99,.21,soot)
  solid(tankX,27.04,tankZ,9.97,.2,9.97,true)
  tank(31,4.231,1.74,0xdabca3,metal)
  for(const y of [27.24,28.56,30.11,31.9,33.5])tank(y,4.3,.109,umber)
  taper(tankX,tankZ,33.52,1.5,4.42,.36,drum,0xbd8871)
  tank(35.15,.46,.28,soot)
  for(let i=0;i<24;i++){
    const p=(a,y)=>[tankX+4.87*Math.cos(a*pi/12),y,tankZ+4.87*Math.sin(a*pi/12)]
    beam(p(i,27),p(i,28.21),.06,coal)
    if(i!==6)for(const y of [27.59,28.21])beam(p(i,y),p(i+1,y),.056,coal)
  }
  for(const s of sides)box(-29+s*.3,14,33.92,.072,28,.074,umber)
  for(let i=0;i<77;i++)box(-29,.5+.36*i,33.92,.66,.042,.055,rail)

  // Stamping shed. The north-light teeth alternate long corrugated slopes
  // and short vertical banks of glass, with a collapsed tooth in one bay.
  const stamp=banner('B O D Y     /     P R E S S','#462e25','#e8d0a5')
  const south=-65.4,west=-14.4
  for(let i=0;i<=9;i++){
    const x=west+7.2*i
    for(let j=0;j<=4;j++){
      const z=south-j*8
      block(x,4.08,z,.37,8.16,.37,soot)
      box(x,.88,z,.44,1.74,.44,oxide)
      if(j===4)continue
      block(x,8.09,z-4,.23,.3,8.1,rail)
      strut([x,8.21,z],[x,11.21,z-8],.199,oxide)
      block(x,9.62,z-8,.22,3.15,.23,soot)
      for(let k=0;k<4;k++){
        const a=z-2*k
        beam([x,8.11,a-2],[x,8.13+.75*k,a-2],.116,oxide)
        strut([x,8.11,a],[x,8.2+.75*(k+1),a-2],.126,umber)
      }
      if(i===9)continue
      block(x+3.6,8.07,z,7.26,.29,.26,rail)
      if((i===1||i===6)&&j===1||i===7&&j===2)continue
      incline(x+3.6,9.81,z-4,7.2,.14,8.53,rand()<.48?0xc0b4a4:0x95918c,
              rand()<.6?metal:rust,0,.35877)
      const faceNorth=face(false,z-8,x+3.6,-1)
      sash(faceNorth,8.2,-3.31,rand()<.6?8:3,2,1.47)
      faceNorth.trim(0,11.3,0,7.2,.103,.24,soot)
    }
  }
  for(const s of sides){
    const z=s>0?south:south-32
    block(18,7.45,z,65.54,1.44,.34,fired(),brick)
    block(18,8.21,z,65.67,.16,.49,putty,slab)
    sign(18,7.5,z+s*.187,9.12,1.18,stamp,s>0?0:pi)
    for(let k=0;k<9;k++)if(k%3!==1){
      const f=face(false,z,west+3.6+k*7.2,s)
      f.wall(0,1.37,0,7.04,2.74,.33,fired(),brick)
      f.art(0,1.36,.189,6.66,2.61,tags[(k+(s+1)*2)%8])
      sash(f,2.86,-3.312,rand()<.45?8:3,4,.96)
    }
    for(let j=0;j<4;j++){
      const f=face(true,18+32.4*s,south-4-8*j,s)
      if(j!==2)f.wall(0,2.66,0,8,5.32,.3,fired(),brick)
      f.wall(0,7.03,0,8,2.05,.36,0xa68871,rust)
      if(j!==2)f.art(0,2.67,.16,7.91,5.31,streak)
    }
  }
  // Old die presses. The unused throat is large enough for a power loop.
  for(const x of [-3.6,3.6,39.6,46.8])for(const z of [-74,-86]){
    block(x,.55,z,5.6,1.1,3.85,0x79695b,iron)
    block(x,5.64,z,5.55,2.05,3.8,0xd68c57,rust)
    block(x,4.38,z,3.41,.51,3.33,0x8e7a6a,iron)
    for(const s of sides){
      block(x+s*2.28,2.96,z,.77,3.95,3.5,0xa89674,metal)
      for(let j=0;j<7;j++)box(x+s*2.29,1.37+j*.43,z+1.762,.56,.429,.047,j%2?coal:yellow)
      put(tube,iron,x+s*2.88,5.75,z,2.1,.54,2.1,0x71554b,0,0,pi/2)
    }
    for(let j=0;j<3;j++)box(x,5.38+j*.22,z+1.91,2.61,.099,.046,coal)
    floor(x,z,8,7,spot,0xffffff,.041)
  }

  // Boiler house, twin banded exhaust stacks and parallel steam lines.
  const stacks=tile('brick',12,22)
  for(const z of [-37,-20]){
    solid(85,20,z,4.35,40,4.35,true)
    cylinder(85,20,z,2.17,40,0xbc8c79,stacks)
    cylinder(85,2.15,z,2.66,4.3,0xbc9784,brick)
    solid(85,2.15,z,5.32,4.3,5.32,true)
    for(let i=0;i<12;i++)cylinder(85,4.69+i*3.13,z,2.227,.129,umber)
    for(const y of [34.3,38.2])cylinder(85,y,z,2.19,1.73,0xe6ccab,cement)
    cylinder(85,40,z,2.37,.43,soot)
    cylinder(85,40.22,z,1.93,.029,0x1c1916)
  }
  for(const s of sides){
    const x=71.3+s*7.2
    for(let j=0;j<6;j++){
      const z=-46.5+j*7.2
      const f=face(true,x,z,s)
      f.wall(0,11.18,0,7.2,1.6,.56,fired(),brick)
      f.wall(0,12.02,0,7.2,.168,.86,putty,slab)
      f.wall(-3.59,5.93,0,.68,11.86,.82,fired(),brick)
      if(j!==2&&j!==5){
        f.wall(0,2.38,0,7.2,4.76,.47,fired(),brick)
        f.art(0,1.58,.248,6.64,2.92,pick(tags))
      }
      sash(f,4.86,-3.31,j%2?8:2,5,1.089)
    }
    const z=-28.5+s*21.6
    for(const d of sides){
      block(71.3+d*5.81,5.87,z,2.94,11.74,.81,fired(),brick)
      block(71.3+d*6.2,6.23,-28.5,.18,.32,43,oxide)
    }
    block(71.3,10.73,z,14.4,2.52,.71,fired(),brick)
    sign(71.3,10.77,z+s*.37,7.61,1.1,boilers,s>0?0:pi)
  }
  for(let i=0;i<=6;i++){
    const z=-50.1+i*7.2
    for(const s of sides){
      strut([71.3,14.4,z],[71.3+s*7.25,11.78,z],.26,oxide)
      strut([71.3,11.52,z],[71.3+s*4.17,12.88,z],.2,rail)
      if(i<6&&(s>0||i!==2&&i!==3))incline(71.3+s*3.66,13.28,z+3.6,7.83,.149,7.2,0xcbb295,rust,0,0,-s*.3467)
    }
    block(71.3,11.55,z,14.45,.24,.26,oxide)
  }
  for(const s of sides){
    const z=-24+s*.68
    put(tube,drum,57.82,6.5,z,.87,12.89,.87,0xb7a39c,0,0,pi/2)
    solid(57.82,6.5,z,12.89,.87,.87)
    for(let i=0;i<5;i++)put(tube,basic,52.42+i*2.65,6.5,z,1.12,.103,1.12,soot,0,0,pi/2)
  }

  // Stone chips, clinker, split masonry and self-seeded scrub. The road
  // centre stays low and clear, with larger heaps on the broken rear edges.
  const shard=new T.OctahedronGeometry(.5)
  const brush=new T.PlaneGeometry()
  const twigs=new T.MeshLambertMaterial({alphaTest:.49,side:T.DoubleSide,
    map:canvasMap(512,512,(c,w,h)=>{
      c.lineCap='round'
      function branch(x,y,a,len,depth){
        const u=x+Math.sin(a)*len,v=y-Math.cos(a)*len
        c.strokeStyle=depth>1?'#594638':'#887147';c.lineWidth=1.5+depth**1.58
        c.beginPath();c.moveTo(x,y);c.lineTo(u,v);c.stroke()
        if(depth)for(let j=-1;j<=1;j++)
          branch(u,v,a+j*(.28+.53*rand()),len*(.42+.46*rand()),depth-1)
        else for(let j=0;j<19;j++){
          c.fillStyle=pick(['#665836','#8f783d','#a79354','#b49442','#c4ae71','#494734'])
          c.fillRect(u+rand()*62-31,v+rand()*48-24,rand()*11+2,rand()*9+2)
        }
      }
      for(let j=0;j<6;j++)branch(w/2+(rand()-.5)*50,h,rand()*1.69-.845,76+72*rand(),4)
    })
  })
  function weeds(x,z,h){
    const a=rand()*pi
    for(let j=0;j<3;j++)put(brush,twigs,x,h*.49,z,h*(.87+.34*rand()),h,1,
      pick([0xe7dcd2,0xb89c80,0x998e81,0xf8dfbf]),0,a+j*pi/3,0,false)
  }
  function fragments(x,z,r,n,y=.04){
    floor(x,z,r*2.71,r*2.23,spot,0xffffff,y+.019)
    for(let j=0;j<n;j++){
      const a=rand()*2*pi,d=rand()*r,k=(.085+.31*rand()**2)*(1.18-d/r*.62)
      put(shard,spall,x+Math.sin(a)*d,y+.17*k,z+Math.cos(a)*d,k,k*.57,k*.93,
        pick([0xd8b59b,0xcdb9aa,0x864d38,0x7e695e,0xba8267]),rand()*.5,a,rand()*.51,false)
    }
  }
  for(const s of sides){
    for(let j=0;j<68;j++){
      const x=18+s*pick([11.12,9.49,34.43]),z=rand()*107-53.5
      fragments(x,z,rand()*.97+.76,11,.047)
      if(rand()<.55)weeds(x,z,.26+rand()**3*1.52)
    }
    for(let j=0;j<20;j++){
      const x=18+s*(34.27+rand()*3.9),z=s*(30+rand()*22)
      incline(x,.17,z,.69+rand()*1.35,.35+rand()*.21,rand()*.75+.48,cast(),spall,rand()*pi,rand()*.36,rand()*.43)
      fragments(x,z,2.31,24)
    }
    for(let j=0;j<36;j++){
      const x=18+s*(12.8+rand()*19.76),z=rand()*105-52.5
      fragments(x,z,rand()*1.5+1,10,4.5*(1+Math.floor(rand()*2)))
    }
    for(let i=0;i<5;i++){
      // Recessed rainwater leaders with bands and one broken drop.
      const x=18+s*11.44,z=(i-2)*21.6-3.6,low=i===2?5.76:.26
      cylinder(x,9.1+low/2,z,.093,18.2-low,umber)
      solid(x,9.1+low/2,z,.186,18.2-low,.186,true)
      for(let y=low+.31;y<18;y+=2.4)box(x+s*.08,y,z,.41,.089,.23,coal)
    }
  }
  for(let i=0;i<135;i++){
    const x=-40+pick([-1,1])*(1.41+4.29*rand()),z=rand()*179-94
    weeds(x,z,.28+1.53*rand()**2)
  }
  for(const [cx,cz,w,d] of [[-26,-24,8,33],[-24,52,11,22],[-32,21,4,13],
     [59,42,7,41],[56,-47,5,26],[-14,62,16,6],[53,78,35,13],[11,-103,63,4],
     [-45,71,9,27],[92,-16,10,56],[-78,-19,31,61],[94,43,15,36]]){
    for(let i=0;i<18;i++){
      const x=cx+(rand()-.5)*w,z=cz+(rand()-.5)*d,h=.63+rand()**3*6.81
      floor(x,z,1.16*h,1.16*h,spot,0xffffff,.058)
      weeds(x,z,h)
    }
  }

  // Bake the small surface marks once. Generate them after all structural
  // geometry so adjusting the paint cannot shift an opening or a collider.
  function scuffs(c,w,h,n){
    for(let j=0;j<n;j++){
      c.save()
      c.translate(w*rand(),h*rand());c.rotate(rand()*pi)
      c.scale(.3+rand()*1.5,.38+rand()*.6)
      for(let k=0;k<10;k++){
        const r=k?rand()**3*21:48
        const x=k?(rand()-.5)*115:0,y=k?(rand()-.5)*90:0
        const stain=c.createRadialGradient(x,y,0,x,y,r+.1)
        stain.addColorStop(0,'#26170dc2');stain.addColorStop(.63,'#26190966');stain.addColorStop(1,'#26190900')
        c.fillStyle=stain;c.fillRect(x-r,y-r,2*r,2*r)
      }
      c.restore()
    }
  }
  const deckWear=decal(canvasMap(1536,416,(c,w,h)=>{
    // Metered expansion joints, abraded safety paint and dark tracks from
    // wheeled parts carts, on the same plane as a continuous concrete deck.
    for(const s of sides){
      const edge=h/2+s*129
      c.fillStyle='#d19c29ec';c.fillRect(0,edge-5,w,10)
      c.fillStyle='#dfb659cb';c.fillRect(0,edge+s*12,w,3)
      for(let j=0;j<36;j++){
        c.fillStyle='rgba(53,31,12,.06)'
        c.fillRect(rand()*w*.35,h/2+s*57+rand()*15,rand()*w*.93,rand()*5+2)
      }
      for(let i=0;i<2;i++){
        c.save();c.translate(i?w-70:24,edge+s*27)
        c.transform(1,-s*.37,0,1,0,0)
        for(let k=0;k<4;k++){
          c.fillStyle=k%2?'#242222d2':'#ecb344e6';c.fillRect(k*12,-21,12,48)
        }
        c.restore()
      }
    }
    c.globalCompositeOperation='destination-out'
    for(let j=0;j<3600;j++)c.fillRect(rand()*w,rand()*h,2+rand()**3*27,1+rand()*4)
    c.globalCompositeOperation='source-over'
    for(let x=7;x<w;x+=128){
      c.fillStyle='#483629b0';c.fillRect(x,0,2,h)
      c.fillStyle='#f5e4c87a';c.fillRect(x+2,0,1,h)
    }
    scuffs(c,w,h,15)
  }))
  floor(18,0,24,6.41,deckWear,0xffffff,9.008)
  for(const s of sides){
    for(const x of [7.86,11.62,17.67,23.1,27.79])
      fragments(x+rand()*.73,s*2.64,.64,8,9.012)
  }

  const streetWear=decal(canvasMap(768,2048,(c,w,h)=>{
    // This strip occupies 18 × 48 m. Pale stone around the cavities
    // catches the light before the darker, crumbled asphalt inside.
    function damage(x,y,r){
      c.save();c.translate(x,y);c.rotate(rand()*pi);c.scale(.6+rand()*.43,1)
      const rim=Array.from({length:47},(_,i)=>{
        const a=i*2*pi/47,k=r*(.64+rand()*.36)
        return [k*Math.cos(a),k*Math.sin(a)]
      })
      for(const [scale,ink] of [[1.15,'#c6b39191'],[1,'#332820c5'],[.83,'#191919bf']]){
        c.fillStyle=ink;c.beginPath()
        for(const [dx,dy] of rim)c.lineTo(dx*scale,dy*scale)
        c.fill()
      }
      for(let i=0;i<86;i++){
        const [dx,dy]=pick(rim),k=.18+rand()*1.45
        c.fillStyle=i%3?'#21191296':'#e3c19985'
        c.fillRect(k*dx,k*dy,1+rand()*3,1+rand()*3)
      }
      c.restore()
    }
    for(let i=0;i<17;i++)damage(rand()*w,rand()*h,8+rand()**2*35)
    for(let j=0;j<70;j++){
      const angle=rand()*pi
      let x=rand()*w,y=rand()*h
      c.beginPath();c.moveTo(x,y)
      for(let i=0,n=rand()*30+6;i<n;i++){
        const a=angle+rand()*1.7-.85
        x+=Math.cos(a)*8;y+=Math.sin(a)*8;c.lineTo(x,y)
        if(rand()<.22){
          c.lineTo(x+rand()*31-16,y-8);c.lineTo(x+rand()*42-13,y-14);c.moveTo(x,y)
        }
      }
      c.strokeStyle='#b9a8936e';c.lineWidth=3.4;c.stroke()
      c.strokeStyle='#221b17d4';c.lineWidth=1.63;c.stroke()
    }
    // Broken tire arcs, aggregate scattered along the gutters and tiny
    // asphalt flecks interrupt the clean edges of the double yellow line.
    for(const s of sides){
      for(let i=0;i<3400;i++){
        c.fillStyle=i%4?'#c7ac8699':'#231d1b93'
        const x=w/2+s*(i%3?w/2-rand()**3*118:rand()*10)
        c.fillRect(x,rand()*h,rand()*3+1,rand()*6+1)
      }
      for(let j=0;j<3;j++){
        const y=rand()*h
        for(let i=0;i<12;i++){
          c.strokeStyle='rgba(21,16,13,.114)';c.lineWidth=rand()*2.6+1
          c.beginPath();c.arc(w*.56,y,170+67*s+rand()*8,1.74+rand()*.24,4.67-rand()*.93);c.stroke()
        }
      }
    }
    scuffs(c,w,h,34)
  }))
  for(const z of [-48,0,48])floor(18,z,18,48,streetWear,0xffffff,.061)
  for(const s of sides){
    for(let j=0;j<15;j++){
      const x=18+s*(6.66+rand()*2.02),z=-49+7*j+rand()*4
      fragments(x,z,1.14+rand()*.79,9,.052)
      for(let k=0;k<3;k++)weeds(18+s*(8.72+rand()*.51),z+rand()*2,.3+rand()**2*1.22)
    }
    // Occasional fragments reach a little farther into the traffic lanes.
    for(const z of [-31,-12,5,16,26,35])fragments(18+s*(3+rand()*2.8),z+rand()*5,1.19,5,.051)
  }
}
