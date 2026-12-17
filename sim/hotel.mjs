import * as T from 'three'

// Mar Azul. Metric layout, sea to the north. The modules are a fictional
// resort, assembled around an open atrium with three independent flight axes.
export function hotel({block,box,beam,strut,incline,cylinder,solid,sign,floor,banner,
                       tile,basic,canvasMap,put,solids,spray}){
  const pi=Math.PI,tau=2*pi
  let seed=31979
  const rnd=()=> (seed=seed*48271%2147483647)/2147483647
  const pick=a=>a[Math.floor(rnd()*a.length)]
  const chalk=0xfff5dc,ochre=0xb96b3e,reef=0x337f9a,steel=0x663929,shade=0x373b45
  const limestone=[0xfff7e5,0xfaf1dc,0xf2dfc7,0xf7f3ec]
  const concrete=tile('concrete',3,3),stucco=tile('crack',2,1.4)
  const masonry=tile('brick',3.6,2.5),spall=tile('broken',2,1),oxidized=tile('rust',2,1)
  const plaster=()=>pick(limestone)
  const tags=Array.from({length:16},(_,i)=>spray(i))
  const panel=new T.PlaneGeometry()
  // Vary rolls and offsets independently of wall direction. Larger pieces
  // nearly touch the coping. Small tags collect in their lower corners.
  function piece(x,y,z,w,h,index,a=0){
    const skew=(rnd()-.5)*.067
    put(panel,tags[index],x,y,z,w,h,1,0xffffff,0,a,skew,false)
    if(h>2.14&&rnd()<.48){
      const dx=w*(rnd()>.5?.315:-.315)
      put(panel,tags[Math.floor(rnd()*8)],x+dx*Math.cos(a)+.012*Math.sin(a),y-h*.29,
        z-dx*Math.sin(a)+.012*Math.cos(a),w*.36,.65,1,0xfbe9d0,0,a,-.09,false)
    }
  }
  const stain=new T.MeshLambertMaterial({transparent:true,opacity:.61,depthWrite:false,
    map:canvasMap(512,256,(c,w,h)=>{
      for(let i=0;i<52;i++){
        const x=w*rnd(),d=h*(.07+.93*rnd()**3)
        for(let k=0;k<20;k++){
          c.fillStyle=k%3?'rgba(81,49,28,.08)':'rgba(22,13,10,.11)'
          c.fillRect(x+25*rnd(),0,.5+4*rnd(),rnd()*d)
        }
      }
    })})
  // A glazed mosaic with missing tesserae. Its grout gives scale at pool height.
  function mosaic(scaleX,scaleY){
    const map=canvasMap(512,512,(c,w,h)=>{
      c.fillStyle='#bdb8a3';c.fillRect(0,0,w,h)
      for(let i=0;i<32;i++)for(let j=0;j<32;j++){
        const bare=rnd()<.048||((i-21)**2+(j-9)**2<19&&rnd()<.75)
        c.fillStyle=bare?pick(['#9d8b76','#afa795','#cebaa0']):pick(['#78bfd7','#669fbc','#88b4c5','#72a7c1','#649cbc','#6eaaca'])
        c.fillRect(16*i,16*j,bare?16:15,bare?16:15)
      }
      for(let i=0;i<3200;i++){
        c.fillStyle='rgba(66,49,34,.20)';c.fillRect(rnd()*w,rnd()*h,6*rnd(),3*rnd())
      }
    })
    map.wrapS=map.wrapT=T.RepeatWrapping
    map.repeat.set(scaleX,scaleY)
    return new T.MeshStandardMaterial({map,roughness:.56})
  }
  const tessera=mosaic(6,10),poolSide=mosaic(6,.45)
  const floorstone=tile('concrete',13,16),porch=tile('crack',10,12)
  const col=(x,z,y,h,r=.27,color=chalk)=>{
    solid(x,y+h/2,z,r*2,h,r*2,true)
    cylinder(x,y+h/2,z,r,h,color,stucco)
    for(const j of [0,h-.16])cylinder(x,y+j+.08,z,r+.065,.16,0xe2cead,concrete)
  }
  // Segmental masonry arches. Draw and collide with the same keystones.
  function arch(x,y,z,r,gauge,depth,steps=16){
    const rr=r+gauge/2,d=pi/steps
    for(let i=0;i<steps;i++){
      const a=d*(i+.5),xx=Math.cos(a)*rr,yy=Math.sin(a)*rr
      incline(x+xx,y+yy,z,gauge,2*(rr+gauge*.5)*Math.tan(d/2),depth,
        i%7===0?0xe7cdae:plaster(),stucco,0,0,a)
      if(i%3===0)box(x+xx,y+yy,z,gauge*.75,.036,depth+.024,0xab9278,concrete,0,0,a)
    }
  }
  function rebar(x,y,z){
    for(let n=-1;n<=1;n++){
      const h=.25+rnd()*.74
      box(x+n*.095,y+h*.5,z,.022,h,.022,steel,basic,0,.05*rnd(),.08*(rnd()-.5))
    }
  }
  // The narrow apron surrounds a dry, regulation-length swimming pool.
  floor(18,9,74,89,floorstone,0xc8bdaa,.015)
  floor(18,-19,99,25,tile('floor',18,6),0xe4ded0,.028)
  floor(18,16,15.98,24.98,tessera,0xc0c7cc,.037)
  for(let i=0;i<6;i++){
    const x=18+(i-2.5)*2.5
    floor(x,16,.17,21.3,basic,0x234a6e,.044)
    for(const s of [-1,1]){
      floor(x,16+s*10.65,.87,.16,basic,0x234a6e,.045)
      if(s<0){
        block(x,1.35,2.76,.46,.36,.45,0xe6d7bb,stucco)
        box(x,1.56,2.76,.63,.08,.65,reef)
      }
    }
  }
  for(const side of [-1,1]){
    // The surrounding raised deck leaves the centre of the pool below its rim.
    const x=18+side*10.24,z=16+side*13.37
    block(x,.60,16,4.48,1.2,28.50,plaster(),concrete)
    block(18,.60,z,16,1.2,1.74,plaster(),concrete)
    sign(18,.61,16+side*12.488,15.98,1.13,poolSide,side<0?0:pi)
    sign(18+side*7.988,.61,16,24.99,1.13,poolSide,-side*pi/2)
    box(18,1.212,z,15.97,.024,.24,0xaa7140)
    box(x-side*2,1.22,16,.16,.04,25,0xb57f4a)
    for(let k=0;k<7;k++){
      const h=(7-k)*1.2/7
      block(18,h*.5,16+side*(14.40+k*.32),7,h,.32,plaster(),stucco)
      block(x+side*(2.40+k*.32),h*.5,16, .32,h,6,plaster(),stucco)
    }
    for(const n of [-1,1]){
      const cz=16+n*9.6
      for(const t of [-1,1]){
        cylinder(18+side*7.69,1.03,cz+t*.32,.03,1.62,steel)
        beam([18+side*7.69,1.83,cz+t*.32],[18+side*8.3,1.28,cz+t*.32],.053,steel)
      }
      for(let y=.24;y<1.2;y+=.24)box(18+side*7.69,y,cz,.055,.055,.69,steel)
    }
    for(let n=0;n<11;n++)floor(x,4+n*2.4,4.45,.026,basic,0x826e5c,1.209)
    piece(18+side*12.49,.61,9,3.8,1.12,side>0?1:2,side*pi/2)
    sign(x,.615,30.266,4.48,1.17,stain)
    piece(18+side*5.67,.61,30.27,3.8,1.09,side>0?6:12)
    if(side>0)piece(x+.17,.54,30.27,2.12,.96,7)
  }
  // Ruined diving tower. A 2.3 m opening remains between the decks.
  for(const z of [21,24]){
    block(7.2,3.58,z,.59,5,.6,plaster(),stucco)
    block(8.7,3.67,z,.4,4.95,.46,plaster(),stucco)
  }
  for(const y of [3.55,6.25]){
    block(8.9,y,22.5,4.8,.29,3.6,plaster(),concrete)
    block(12.3,y+.216,22.5,2,.13,.81,0x4a899e)
    for(let i=0;i<5;i++)box(11.45+i*.4,y+.29,22.5,.09,.01,.8,0xe7bf83)
    sign(8.86,y-.008,24.16,3.6,.23,stain)
  }
  for(let k=0;k<18;k++)box(6.89,1.38+k*.27,22.5,.07,.05,.64,steel)
  for(const s of [-1,1])box(6.9,3.87,22.5+s*.33,.055,5.43,.055,steel)
  // The long wings flank a central hotel lobby. Missing slabs line up
  // vertically, with independent routes along the back corridor and balconies.
  const height=3.96
  const paint=[0xc07c58,0x5986a2,0xe6b774,0xbd7c59]
  for(const s of [-1,1]){
    const count=s===-1?6:5
    for(let i=0;i<count;i++){
      const y=i*height
      for(let b=0;b<6;b++){
        const x=18+s*(12+6*b),cap=y+height
        if(i===count-1&&b>=4)continue
        const hole=b===2&&i>0
        if(hole){
          for(const dz of [-6.3,6.3])block(x,cap,-18+dz,6,.29,5.4,plaster(),concrete)
          for(const d of [-1,1])block(x+d*2.59,cap,-18,.82,.29,7.2,plaster(),stucco)
        }else block(x,cap,-18,6,.29,18,plaster(),concrete)
        // Room partitions stop at the circulation spine. Each front has a
        // different combination of empty aperture, masonry and surviving fins.
        const pier=x+s*3
        for(const z of [-26.68,-19,-12.17]){
          block(pier,y+1.98,z,.42,3.96,.45,plaster(),stucco)
          if(i===count-1||b>3&&i===count-2)rebar(pier,cap+.14,z)
        }
        if((i+b)%3!==1){
          block(pier,y+1.97,-15.56,.21,3.76,6.66,plaster(),(b+i)%4===1?masonry:stucco)
          if((i+b)%4===0)piece(pier-.12*s,y+1.68,-15.5,5.65,2.54,(b*3+i+s+1)%16,-s*pi/2)
        }
        const pane=(i*3+b+(s<0?0:2))%5
        for(const dz of [-1,1]){
          const z=-18+dz*8.89
          if(pane===4&&dz===1){
            const damaged=i>0&&rnd()<.39
            const w=damaged?2.4+rnd()*1.53:5.98,offset=x+(5.98-w)*s*.5
            block(offset,y+1.98,z,w,3.75,.21,damaged?0xd4a68e:plaster(),damaged?masonry:pick([stucco,spall,masonry]))
            sign(offset,y+1.97,z+.12,w,3.72,stain)
            if(!damaged&&i<4){
              const mural=s<0?[8,6,11,4]:[13,14,0,10]
              piece(x+rnd()*.24-.12,y+1.75+rnd()*.18,z+.135,5.72,2.48+rnd()*.74,mural[i])
            }
            if(damaged)for(let k=0;k<6;k++){
              const d=.25+.17*Math.floor(rnd()*4)
              block(offset-s*(w+d)*.5,y+.25+k*.28,z,d,.27,.23,0xba805f,masonry)
            }
          }else{
            const parapet=pane===1?.19:.85+.19*rnd()
            if(i>0||pane!==1){
              const w=rnd()<.32?2.5+rnd()*2.32:5.99,bx=x+s*(5.99-w)*.5
              block(bx,y+.09+parapet/2,z,w,parapet,.22,plaster(),rnd()<.2?spall:stucco)
              box(bx,y+.103+parapet,z,w,.066,.31,paint[(i+b)%4])
              if(w<5&&parapet>.6)rebar(bx-s*(w*.5-.16),y+parapet+.1,z)
              if(parapet>.8&&rnd()<(i<2?.38:.085)&&w>4.6)
                piece(bx-s*.67,y+.09+parapet/2,z+dz*.126,2.2+rnd()*.84,.79,Math.floor(rnd()*8),dz<0?pi:0)
            }
            if(pane===2||pane===0){
              const ox=x+2.05*s
              const stripped=rnd()<.31
              block(ox,y+2,z,1.86,3.73,.24,stripped?0xdab99c:0xc89b72,stripped?spall:stucco)
              for(let k=0;k<5;k++){
                const height=stripped?rnd()**2*3.4+.21:3.7
                box(ox+(k-2)*.33,y+3.85-height*.5,z+dz*.13,.095,height,.19,0xe7c79e)
              }
              sign(ox,y+2,z+dz*.24,1.86,3.71,stain,dz>0?0:pi)
            }
          }
          // Deep slab edge, joints, plaster scars and brown mineral streaks.
          box(x,cap-.03,z+dz*.11,5.99,.31,.09,plaster(),stucco)
          sign(x,cap-.036,z+dz*.164,5.98,.305,stain,dz<0?pi:0)
        }
        if(i>0){
          const z=-12.05
          block(x-2.24*s,y+1.98,z,1.49,3.72,.23,plaster(),pane===2?spall:stucco)
          block(x,y+3.57,z,6,.58,.24,plaster(),stucco)
          if(pane!==3)box(x+.65*s,y+3.22,z,.09,.14,.16,steel)
          const fins=pane===1?3:7
          // Slits narrower than a prop span behave as one screen.
          solid(x+s*(2.57-(fins-1)*.315/2),y+2.28,z+.42,(fins-1)*.315+.15,3.14,.19)
          for(let k=0;k<fins;k++)box(x+s*(2.57-k*.315),y+2.28,z+.42,.11,3.14,.17,paint[(i+1)%4],concrete,.25)
        }
        if(pane===3){
          solid(x+1.615,y+2.03,-9.14,1.94,3.68,.09)
          for(let k=0;k<6;k++){
            const q=x+2.54-k*.37
            box(q,y+2.03,-9.14,.05,3.68,.066,steel,basic,0,.08*rnd(),(rnd()-.5)*.09)
          }
        }
        if(b===0)for(const z of [-26.66,-18,-11.9])block(18+9*s,y+1.97,z,.6,height,.62,plaster(),stucco)
      }
    }
  }
  // Lobby portal. A pair of concentric arches frames the sea beyond the pool.
  for(const z of [-9.7,-26.3]){
    for(const s of [-1,1]){
      col(18+5.15*s,z,0,2.88,.37)
      block(18+7.2*s,3.85,z,3.52,7.7,.59,plaster(),stucco)
      const x=18+7.2*s
      piece(x,1.8,z+.322,3.42,3.26,z< -20?s<0?13:11:s<0?9:15)
      sign(x,5.43,z+.31,3.44,4.56,stain)
      for(let k=0;k<4;k++)box(x-1.2+k*.8,6.48,z+.31,.24,2.47,.24,paint[k],concrete)
    }
    arch(18,2.72,z,4.85,.58,.83,28)
    block(18,8.13,z,18,.38,.86,plaster(),concrete)
  }
  for(const s of [-1,1]){
    block(18+s*7.19,7.98,-18,3.61,.34,16.12,plaster(),concrete)
    for(const y of [11.86,15.82,19.78]){
      block(18+6.96*s,y,-18,4.1,.29,17.99,plaster(),concrete)
      block(18,y,-18+s*6.93,9.84,.29,4.13,plaster(),concrete)
    }
    for(const z of [-26.52,-9.48]){
      block(18+s*4.98,14.03,z,.41,12,.59,plaster(),stucco)
      for(let k=0;k<8;k++){
        const w=.21+rnd()*.18
        block(18+s*(5.45+k*.46),14.02,z,w,11.96,.4,pick(paint),concrete)
      }
    }
    for(let i=0;i<3;i++){
      const y=8.07+i*height
      block(18,y+.49,-18+s*8.88,9.87,.93,.2,plaster(),stucco)
      if(i===1)piece(16.2,y+.51,-18+s*9.002,2.69,.84,3,s>0?0:pi)
    }
  }
  // A hollow sign frame, partially rusted away on the north face.
  const hotelName=banner('M A R   A Z U L','#1e4155','#f3d7ab')
  block(18,21.86,-9.73,14.4,2.38,.28,0x784833,oxidized)
  sign(18,21.9,-9.569,14.07,2.15,hotelName)
  for(let n=0;n<=6;n++){
    const x=11.35+n*2.22
    block(x,21.52,-9.85,.122,3.56,.22,steel)
    strut([x,19.91,-11.68],[x,22.88,-9.91],.106,steel)
  }
  for(const y of [20.69,23.04])box(18,y,-9.72,14.64,.1,.46,ochre)
  // Palm-topped end pavilions, ruined pergolas and shallow stairs.
  for(const s of [-1,1]){
    const x=18+s*38
    floor(x,11,16,41,porch,0xf6dec0,.031)
    for(let k=0;k<7;k++){
      const z=-5+k*5.2
      for(const d of [-1,1]){
        if(k!==4||d>0)col(x+d*4,z,0,4.2,.22)
        if(k!==3)box(x+d*4,4.42,z,.56,.34,.57,0xb98262)
      }
      if(k===3)continue
      block(x,4.54,z,9.48,.31,.32,plaster(),concrete)
      for(let j=0;j<6;j++){
        if(rnd()>.79)continue
        incline(x,4.87,z+.67*j,9.6,.093,.127,0x865842,basic,0,.028*rnd(),.015*rnd())
      }
    }
    for(const d of [-1,1])block(x+d*4,4.18,10.6,.36,.36,32.4,plaster(),concrete)
  }
  // Open-air venue. A wide radial aisle connects the forecourt to the
  // missing stage wall. The two banks leave a continuous centre dive.
  const cx=-59,cz=0
  floor(cx,4,69,61,tile('crack',18,16),0xe3cdb0,.017)
  floor(cx,0,17.56,18.55,tile('floor',5,5),0xd8cabb,.026)
  for(let k=0;k<9;k++){
    const r=11.4+k*1.35,y=.46*(k+1)
    for(const s of [-1,1]){
      const start=Math.asin(2.18/r),count=12,step=(1.94-start)/count
      for(let i=0;i<count;i++){
        if(k>5&&i===8)continue
        const a=s*(start+(i+.5)*step)
        const f=Math.sin(a),d=Math.cos(a)
        const w=2*(r+.67)*Math.tan(step/2)+.02
        incline(cx+f*r,y/2,cz+d*r,w,y,1.395,plaster(),stucco,a)
        box(cx+f*(r-.39),y+.02,cz+d*(r-.39),w-.16,.041,.49,
          k%3===0?0xa7795b:0xd4c5a9,concrete,a)
        if(i%3===0&&k%2===0)box(cx+f*(r-.696),y-.19,cz+d*(r-.696),w-.12,.115,.05,reef,basic,a)
        if(k===8){
          const px=cx+f*(r+.72),pz=cz+d*(r+.72)
          sign(px,2.05,pz,w-.09,4,stain,a)
          if(i<2||rnd()<.48){
            const h=i===0?3.69:1.15+2.21*rnd()
            piece(px+.02*f,.25+h*.5+rnd()*.2,pz+.02*d,w-.11,h,
              i===0?s<0?12:14:(i*5+(s<0?5:0))%16,a)
          }
        }
      }
    }
  }
  for(const signX of [-1,1]){
    // Symmetric radial galleries behind the high seats, with two broken spans.
    const r=26
    for(let i=0;i<8;i++){
      const a=signX*(.127+i*.234)
      const p=[cx+r*Math.sin(a),cz+r*Math.cos(a)]
      col(p[0],p[1],0,5.8,.29)
      if(i===7||i===3&&signX<0)continue
      const m=a+signX*.117
      incline(cx+r*Math.cos(.117)*Math.sin(m),5.98,cz+r*Math.cos(.117)*Math.cos(m),6.3,.4,1.3,plaster(),stucco,m)
      for(const t of [-1,1]){
        const b=a+(t===-1?0:.234)*signX
        strut([cx+r*Math.sin(b),4.42,cz+r*Math.cos(b)],
          [cx+r*Math.sin(m),5.83,cz+r*Math.cos(m)],.165,ochre)
      }
    }
  }
  // Perforated back wall and stepped performance dais. The central 6 m
  // masonry arch stays open, giving a low cut from the aisle to the bluff.
  block(cx,.51,-13.7,30,1.02,9,plaster(),concrete)
  for(let j=0;j<5;j++){
    const h=.17*(5-j)
    block(cx,h/2,-9.0+j*.38,11.3,h,.385,0xc6bda8,stucco)
  }
  for(const dx of [-12,-6,0,6,12]){
    const y=dx===0?3.74:3.05
    arch(cx+dx,y,-17.75,2.71,.46,.62)
    if(dx!==0){
      block(cx+dx,1.46,-17.7,5.8,.92,.46,plaster(),stucco)
      piece(cx+dx,1.49,-17.46,2.3+rnd(),.88,(dx+12)/3)
    }
  }
  for(const dx of [-15,-9,-3,3,9,15]){
    col(cx+dx,-17.75,1.02,Math.abs(dx)===3?2.82:2.15,.28)
    col(cx+dx,-10.2,1,6.47,.22)
    block(cx+dx,7.53,-14,.32,.36,8.74,plaster(),concrete)
  }
  for(let k=0;k<10;k++){
    const left=k<5
    if(k===3||k===7)continue
    const z=-17.94+k*.88
    block(cx,7.91,z,30.65,.24,.29,0x8c6446)
    if(left)box(cx+11,8.09,z,.36,.14,.58,steel)
  }
  for(const s of [-1,1]){
    const x=cx+14.92*s
    block(x,3.39,-14,.28,4.74,7.62,0xdfb58e,masonry)
    piece(x-.156*s,3.4,-14,6.45,3.19,s<0?10:9,-s*pi/2)
    for(let j=0;j<6;j++){
      const h=1+j*.61
      box(x-.15*s,h,-15,.056,.072,5.39,steel)
    }
  }
  // Roman arcade on the opposite edge. Salvaged sections of the upper
  // promenade form two roofs and a crosswise gap.
  floor(92,1,43,78,tile('crack',10,20),0xd3c3b3,.021)
  for(let b=0;b<7;b++){
    const z=29-b*9
    for(const s of [-1,1]){
      col(92+3.47*s,z,0,3.18,.33)
      block(92+s*3.47,1,z,.81,2,.8,plaster(),stucco)
      box(92+3.47*s,2.03,z,.87,.1,.86,ochre)
      if(b!==6){
        block(92+3.47*s,3.25,z-4.5,.4,.34,9.18,plaster(),concrete)
        if(b%3===1){
          block(92+3.47*s,1.1,z-4.5,.32,2.2,8.98,0xc9a084,stucco)
          piece(92+3.296*s,1.06,z-4.5+s,4.64,2.04,(b+s+8)%16,-s*pi/2)
        }
      }
    }
    if(b!==4){
      arch(92,3.08,z,3.15,.53,.58)
      block(92,6.93,z,8,.39,.62,plaster(),concrete)
    }
    if(b===1||b===5){
      block(92,7.18,z-4.5,7.77,.33,9.02,plaster(),concrete)
      for(const s of [-1,1])block(92+s*3.79,7.77,z-4.5,.17,.95,9.02,plaster(),stucco)
    }
  }
  // Incomplete guest cottages and a covered loggia along the northern edge.
  for(const [x,z] of [[-47,-49],[-29,-61],[43,-56],[70,-42],[105,-54],[-71,57],[57,73],[-17,58]]){
    floor(x,z,17,14,porch,0xcdb9ac,.026)
    for(const signX of [-1,1]){
      const dx=x+signX*6
      for(const j of [-4,0,4])block(dx,1.95,z+j,.48,3.9,.48,plaster(),concrete)
      block(dx,1.31,z+2,.35,2.62,4,plaster(),masonry)
      block(x+signX*4.2,1.82,z-4,3.8,3.64,.24,plaster(),stucco)
      sign(x+signX*4.2,1.73,z-3.859,3.76,2.41,pick(tags))
      block(x+signX*4,3.8,z,4.61,.25,9.42,plaster(),concrete)
    }
    for(const dz of [-4,4])block(x,3.63,z+dz,12,.35,.37,plaster(),stucco)
    for(let j=-4;j<=4;j+=2)block(x,3.92,z+j,3.58,.13,.17,steel)
    for(let k=0;k<12;k++)box(x-4.2,.08+rnd()*.17,z+4.38+rnd()*2,.2+rnd()*.35,.13,.27,0xa35e48,basic,rnd()*3,.26)
  }
  // Folded leaves for a date palm. A single branch geometry is instanced
  // at different pitches. Its leaflet pairs curve away from the midrib.
  const vertices=[],colors=[]
  function tri(a,b,d,tint){
    vertices.push(...a,...b,...d)
    colors.push(tint*.66,tint*.66,tint*.66,tint,tint,tint,tint*.93,tint*.93,tint*.93)
  }
  const spine=t=>[t*3.7,1.73*t-2.66*t*t,0]
  for(let i=0;i<32;i++){
    const t=i/32,[x,y]=spine(t),e=spine(t+1/32)
    const size=(.067+.77*Math.sin(pi*t)**.63)*(.76+rnd()*.25)
    for(const s of [-1,1]){
      const rib=[x,y-.054,.045*s],rib2=[e[0],e[1]-.034,.041*s]
      tri(rib,spine(t),rib2,.8);tri(rib2,e,spine(t),.8)
      if(i<3)continue
      const knee=[x+size*.22,y+.04,size*.29*s]
      const elbow=[knee[0]+.11,y+.018,knee[2]]
      const tip=[x+size*(.36+t*.71),y-size*(.27+rnd()*.44),size*.74*s]
      const tint=.48+rnd()*.52
      tri(rib,knee,elbow,tint);tri(rib,elbow,rib2,tint*.84);tri(knee,tip,elbow,tint)
    }
  }
  const frond=new T.BufferGeometry()
  frond.setAttribute('position',new T.Float32BufferAttribute(vertices,3))
  frond.setAttribute('color',new T.Float32BufferAttribute(colors,3))
  frond.computeVertexNormals()
  const botanic=new T.MeshLambertMaterial({side:T.DoubleSide,vertexColors:true})
  const trunk=new T.CylinderGeometry(.195,.258,1,11)
  const bark=tile('crack',1,3)
  function palm(x,z,h){
    const lean=(rnd()-.5)*.17,dx=Math.sin(lean)*h
    const cos=Math.cos(lean),top=h*cos
    const px=x-dx
    put(trunk,bark,x-dx*.5,top*.5,z,1,h,1,0x785038,0,0,lean)
    // Same slope, same centre line for trunk and collision.
    solid(x-dx*.10,top*.10,z,.53+Math.abs(dx)*.2,top*.2,.53,true)
    for(let j=0;j<5;j++){
      const t=(j+.5)/5
      if(j)solid(x-dx*t,top*t,z,.46+Math.abs(dx)*.2,top*.2,.46,true)
    }
    for(let j=0;j<h-.3;j+=.24+rnd()*.15){
      const r=.27-.045*j/h
      put(trunk,bark,x-j*Math.sin(lean),j*cos,z,r*4.6,.072+rnd()*.09,r*4.6,0x664331,0,0,lean-.04,false)
    }
    for(let k=0;k<19;k++){
      const angle=k*2.399963,scale=.68+rnd()*.5
      const tint=k<3?0x98703b:pick([0x61733e,0x677947,0x7a7d45,0x4a5530,0x899955])
      put(frond,botanic,px,top-.44+.044*k,z,scale,scale,scale,tint,0,angle,-.64+1.86*k/18)
    }
  }
  for(const p of [[-6,33,11],[34.5,27.4,14],[1,6,9],[38,6,10],[-14,24,13],
      [-26,37,7],[48,41,8],[-38,22,10],[-44,32,7.4],[-79,17,12],[-86,-12,13],
      [77,27,8],[103,19,10],[79,-9,12],[107,-32,11],[-6,-36,10],[52,-32,8],
      [68,-59,8.3],[-44,-34,8],[-63,-53,11],[8,58,10],[32,63,8.4]])palm(...p)
  // Windblown scree along foundations, cracked terraces and scrub margins.
  const anchors=solids.filter(b=>b.y0<.35&&!b.axes&&b.rx<7&&b.rz<7)
  const chip=new T.IcosahedronGeometry(.5,0)
  vertices.length=colors.length=0
  for(let j=0;j<23;j++){
    const a=j*2.399963,x=Math.sin(a),z=Math.cos(a)
    const w=.019+rnd()*.072,h=.31+j*.033+rnd()*.23,d=.72-j*.025
    const left=[x*.04-z*w,0,z*.04+x*w],right=[x*.04+z*w,0,z*.04-x*w]
    const l=[x*d*.44-z*w,h*.7,z*d*.44+x*w],r=[x*d*.44+z*w,h*.7,z*d*.44-x*w]
    tri(left,right,l,.44);tri(right,r,l,.57);tri(l,r,[x*d,h,z*d],.83+rnd()*.38)
  }
  const scrub=new T.BufferGeometry()
  scrub.setAttribute('position',new T.Float32BufferAttribute(vertices,3))
  scrub.setAttribute('color',new T.Float32BufferAttribute(colors,3))
  scrub.computeVertexNormals()
  for(let i=0;i<900&&anchors.length;i++){
    const b=pick(anchors),x=b.x+(b.rx+rnd()*.57)*(rnd()<.5?1:-1),z=b.z+(rnd()-.5)*(b.rz*2+.43)
    const r=.055+rnd()**2*.31
    put(chip,concrete,x,.023+r*.17,z,r,r*.53,r*.8,pick([0x996241,0x988c7d,0xbb9e7c,0xcca88d]),rnd(),rnd()*pi,rnd(),false)
    if(i%9===0)tuft(x,.03,z,.18+rnd()*.53)
  }

  // A small mesh per tuft keeps the ground vegetation considerably cheaper
  // than scaled palm fronds. Long outer leaves fold over the inner shoots.
  function tuft(x,y,z,size){
    put(scrub,botanic,x,y,z,size,size*(.65+rnd()*.65),size,pick([0x616336,0x86803d,0x968047,0x5e693e,0xac9d61]),0,rnd()*tau,0,false)
  }
  // Contact stains use soft broken edges. Branching fissures remain visible
  // when flying low over a dry slab, with darker wet patches in the basin.
  function patina(wet){
    const map=canvasMap(512,512,c=>{
      for(let j=0;j<125;j++){
        const a=rnd()*tau,d=158*rnd(),x=256+Math.sin(a)*d,y=256+Math.cos(a)*d,r=12+86*rnd()
        const g=c.createRadialGradient(x,y,0,x,y,r)
        g.addColorStop(0,wet?'rgba(39,61,62,.39)':'rgba(60,43,23,.23)')
        g.addColorStop(.79,wet?'rgba(69,79,59,.21)':'rgba(59,42,29,.044)')
        g.addColorStop(1,'rgba(64,57,26,0)')
        c.fillStyle=g;c.fillRect(x-r,y-r,r*2,r*2)
      }
      if(!wet)for(let j=0;j<7;j++){
        let x=241+rnd()*30,y=210+rnd()*100
        const angle=tau*j/7
        for(let k=0;k<19;k++){
          c.beginPath();c.moveTo(x,y)
          x+=9*Math.cos(angle)+(rnd()-.5)*14
          y+=9*Math.sin(angle)+(rnd()-.5)*14
          c.lineTo(x,y);c.lineWidth=2.84-k*.13;c.strokeStyle='rgba(43,35,26,.71)';c.stroke()
        }
      }
      for(let i=0;i<2500;i++){
        const a=tau*rnd(),d=rnd()*237
        c.fillStyle=i%4?'rgba(42,30,13,.4)':'rgba(225,205,171,.34)'
        c.fillRect(256+d*Math.sin(a),256+d*Math.cos(a),.3+rnd()*4,1+rnd()*3)
      }
    })
    return new T.MeshStandardMaterial({map,roughness:wet?.18:.98,transparent:true,
      depthWrite:false,opacity:wet?.75:.95,polygonOffset:true,polygonOffsetFactor:-1,polygonOffsetUnits:-1})
  }
  const soil=patina(false),puddle=patina(true)
  function patch(x,y,z,r,d,wet=false){
    put(panel,wet?puddle:soil,x,y,z,r,d,1,0xffffff,-pi/2,rnd()*tau,0,false)
  }
  function clump(x,y,z,size,count){
    patch(x,y,z,4*size,3.4*size)
    for(let i=0;i<count;i++){
      const a=tau*rnd(),r=size*rnd(),u=x+Math.cos(a)*r,v=z+Math.sin(a)*r
      if(i%3===0)tuft(u,y,v,(.11+rnd()*.46)*Math.min(size,1.24))
      else{
        const w=.045+rnd()**2*.31
        put(chip,spall,u,y+.14*w,v,w,.52*w,.82*w,pick([0x967d5a,0xba7c55,0xb8a685,0xe0c293]),rnd(),rnd()*tau,rnd(),false)
      }
    }
  }
  for(const [x,z,r] of [[8.2,31,2.3],[13.3,32.3,1.6],[26.8,30.7,2.5],[22.2,33.3,.77],
      [13.3,36.8,1.1],[23,39.6,1.26],[29,36,1.53],[34.3,27.3,2.62],[4.87,21,1.85],
      [-65,24,2.54],[-54.7,24.5,2.8],[-47,27,2.6],[-69,34.7,2.4],[-56,32,1.1],[-64,38,1.74],
      [88.45,30,1.35],[95.5,28.6,2.7],[89,34,.72],[99.5,38,2.95]])clump(x,.033,z,r,33)
  for(let j=0;j<80;j++){
    const west=j<34,x=west?-93+rnd()*67:-18+rnd()*72
    clump(x,.029,(west?34.5:53.5)+(rnd()-.5)*3.4,.47+rnd()*2.17,12)
  }
  for(let j=0;j<60;j++)patch(-16+rnd()*67,.025,-5+rnd()*54,3+rnd()*10,2+rnd()*7)
  for(const [x,z,r] of [[17,37,6],[22.6,35,3.86],[-58.3,37.8,4.6],[91,37,8]]){
    patch(x,.037,z,r,r*.57)
  }
  for(const s of [-1,1]){
    for(let j=0;j<7;j++)patch(18+s*10.28,1.221,5+j*3.7,2+rnd()*2,1+rnd()*3,j===4)
    for(let k=0;k<6;k++){
      const x=18+s*(10+6*k)
      clump(x,.035,-8.2,.74+1.44*rnd(),23)
      clump(x,.034,-27.27,.84+1.33*rnd(),14)
      if(k!==3)clump(18+s*38+4*(k%2?1:-1),.04,-5+k*5.2,1.18,17)
    }
    for(let k=0;k<7;k++)clump(92+s*3.68,.03,29-k*9,.64+rnd(),17)
    for(let j=0;j<12;j++){
      const a=.18+1.72*rnd()
      clump(cx+s*24.1*Math.sin(a),.031,24.1*Math.cos(a),.75+rnd()*1.41,19)
    }
    for(const n of [-1,1])clump(18+s*7.13,.053,16+n*11.65,1.1,28)
  }
  for(let j=0;j<20;j++)patch(13+10*rnd(),.051,7+18*rnd(),2+rnd()*5,2+rnd()*5,j%3===1)
  patch(19,.055,17,11,6.8,true)
}
