import * as T from 'three'

// Unit 03. The longitudinal axes run north–south. All dimensions are metres.
// Leave the three turbine aisles and the crane maintenance alley unobstructed.
export function hall({block, box, beam, cylinder, solid, sign, floor, banner, metal,
                      iron, slab, tile, basic, glass, strut, incline,canvasMap}) {
  const bays = [-100.6, -87, -73.4], axes = [-107.4, -93.8, -80.2, -66.6]
  const half = 6.8, step = 7.8, stations = Array.from({length:7}, (_,n)=>-25.4+n*step)
  const coal = 0x302e2c, rust = 0x834932, red = 0x9f4229, cold = 0x504944
  const ochre = 0xce8e36, chalk = 0xe6dbc0, oxide = 0x814934
  const steel = tile('rust', 3, 2, {metalness:.21,roughness:.78})
  const spall = tile('broken', 2, 1)
  // The masonry scan has about five brick lengths and sixteen courses per tile.
  const masonry = tile('brick', 2.35, 5.6)
  const tall = tile('brick', .8, 10.7), plinth = tile('brick', 4.6, 3.2)
  const cornice = tile('brick', 10.9, 1.43), lintel=tile('brick', 6.2, 1.43)
  const worn = tile('crack', 1.7, 2.1)
  const smoked = new T.MeshStandardMaterial({color:0xa6b1bb,metalness:.82,roughness:.24})
  const cast = tile('metal', 1, .75, {roughness:.56,metalness:.34})
  const roof = tile('rust', 4, 2)
  const plate = banner('T U R B I N E    /    0 3', '#713320', '#ebdac0')
  const hazard = banner('DANGER    HIGH VOLTAGE', '#b78943', '#291e1b')
  const numbering = banner('N O R T H     W O R K S', '#353938', '#e6d2a8')
  let state = 803
  const random = () => (state=state*48271%2147483647)/2147483647
  const choose = a => a[Math.floor(random()*a.length)]

  const stain=new T.MeshBasicMaterial({
    transparent:true,depthWrite:false,opacity:.68,
    map:canvasMap(512,256,(c,w,h)=>{
      // Mineral deposits under sills and runoff below the parapet.
      for(let i=0;i<30;i++){
        const x=random()*w,reach=h*(.09+.91*random()**2)
        for(let k=0;k<24;k++){
          c.fillStyle=k%8?'rgba(36,24,17,.115)':'rgba(233,214,181,.15)'
          c.fillRect(x+(random()-.5)*27,0,1+random()*6,reach*random())
        }
      }
      c.globalCompositeOperation='destination-out'
      c.fillStyle='rgba(0,0,0,.47)'
      for(let i=0;i<5800;i++)c.fillRect(random()*w,random()*h,1+random()*9,random()*4)
    })
  })
  // Worn panel joints and dark parallel grooves give a speed cue close to the slab.
  floor(-87,-2,41.8,47.96,tile('concrete',8,10),0xaca8a0,.032)
  for(let i=-5;i<=5;i++)floor(-87+3.4*i,-2,.025,47.96,basic,0x443d37,.035)
  for(let i=-5;i<=5;i++)floor(-87,-2+3.9*i,41.8,.023,basic,0x443d37,.035)
  for(const x of bays){
    for(const s of [-1,1]) {
      // Original rails are partly sunk into the concrete.
      floor(x+s*.72,-2,.075,47.8,basic,0x44362c,.039)
      floor(x+s*.72,-2,.026,47.8,basic,0xa19583,.043)
      for(let i=0;i<12;i++) if(random()>.2)
        floor(x+s*3,-24+i*4,.095,1.8+random()*1.8,basic,0xb8a06a,.041)
    }
  }

  // Local wall coordinates put u along the facade and v through its thickness.
  function facade(side, axis, center, outward){
    const add = (fn,u,y,v,w,h,d,color,mat=basic) => side ?
      fn(axis+v,y,center+u,d,h,w,color,mat) :
      fn(center+u,y,axis+v,w,h,d,color,mat)
    const wall = (...a)=>add(block,...a)
    const trim = (...a)=>add(box,...a)
    const board = (y,v,w,h,material) => side ?
      sign(axis+outward*v,y,center,w,h,material,outward*Math.PI/2) :
      sign(center,y,axis+outward*v,w,h,material,outward<0?Math.PI:0)
    const proxy = (u,y,w,h) => side ?
      solid(axis,y,center+u,.055,h,w) : solid(center+u,y,axis,w,h,.055)
    const streak=(u,top,v,w,h)=>side ?
      sign(axis+outward*v,top-h/2,center+u,w,h,stain,outward*Math.PI/2) :
      sign(center+u,top-h/2,axis+outward*v,w,h,stain,outward<0?Math.PI:0)
    return {wall,trim,board,proxy,streak}
  }

  // Broken lights are absent geometry, not painted black squares. Clip the
  // muntins too wherever an entire group was torn out of the steel frame.
  function windows({proxy,trim,streak},cols,rows,punched,breach=false){
    const pitch=.94, width=cols*pitch, base=13-rows
    const left=-width/2
    const low=breach?base:8, high=breach?10:11, edge=(cols===6?1:2)*pitch
    const tint=[0xcedeef,0x9bb5c3,0xeee1cd,0x83959a,0xf2f4ed]
    const intact=[]
    for(let j=0;j<rows;j++){
      const y=base+j+.5, open=punched&&y>low&&y<high
      intact.push([])
      for(let i=0;i<cols;i++){
        const x=left+(i+.5)*pitch
        if(open&&Math.abs(x)<edge){intact[j].push(false);continue}
        const pane=random()>(open ? .43 : .22)
        intact[j].push(pane)
        if(pane){
          trim(x,y,0,pitch-.026,.974,.033,choose(tint),random()<.47?smoked:glass)
          if(random()<.11)trim(x,y-.39,.026,pitch*.89,.12,.022,0x77716b,worn)
        }else if(random()<.51){
          // Narrow ragged shards survive at the putty line of a broken pane.
          for(let k=0;k<5;k++){
            const h=.04+random()**3*.19
            trim(x-.36+k*.18,y-.49+h*.5,0,.173,h,.017,0xb7c2ca,smoked)
          }
        }
      }
    }
    // Merge neighbouring lights into rectangular colliders, keeping individual
    // broken panes navigable. Only the narrow glazing bars are decorative.
    for(let j=0;j<rows;j++) for(let i=0;i<cols;i++) if(intact[j][i]){
      let w=1,h=1
      while(intact[j][i+w])w++
      while(j+h<rows&&intact[j+h].slice(i,i+w).every(Boolean))h++
      for(let r=j;r<j+h;r++)intact[r].fill(false,i,i+w)
      proxy(left+(i+w/2)*pitch,base+j+h/2,w*pitch,h)
    }
    for(let i=0;i<=cols;i++){
      const u=left+i*pitch, gauge=i%2 ? .047 : .087
      if(punched&&Math.abs(u)<edge-.01){
        if(!breach)trim(u,(low+base)/2,0,gauge,low-base,.105,coal)
        trim(u,(high+13)/2,0,gauge,13-high,.105,cold)
      }else trim(u,base+rows/2,0,gauge,rows,.113,cold)
    }
    for(let y=base;y<=13;y++){
      const gauge=(y%3) ? .05 : .095
      if(punched&&(y>low||breach)&&y<high){
        const w=width/2-edge
        for(const s of [-1,1]) trim(s*(edge+w/2),y,0,w,gauge,.115,coal)
      }else trim(0,y,0,width,gauge,.115,coal)
    }
    if(!breach)trim(0,base-.09,0,width+.41,.18,.76,0xd7c7ad,slab)
    else for(const s of [-1,1])trim(s*3.42,base-.09,0,2.95,.18,.76,0xd7c7ad,slab)
    trim(0,13.11,0,width+.48,.22,.73,0xa49c8c,slab)
    if(cols===6)streak(0,base-.18,.272,width,1.3+random()*2)
  }
  function door({trim},w,h,breach=false){
    for(const s of [-1,1]){
      trim(s*(w/2+.06),h/2,0,.25,h,.8,rust)
      for(let j=0;j<7;j++) trim(s*(w/2+.06),.16+j*.33,0,.265,.33,.82,j%2?coal:ochre)
    }
    if(breach)return
    trim(0,h+.06,0,w+.5,.24,.84,coal)
    trim(0,h+.29,0,w+.74,.25,.74,0xc0a790,steel)
  }

  // North and south portals. The centre bay has a clerestory above the lintel.
  for(const dir of [-1,1]){
    const z=-2+dir*23.4
    for(const x of bays){
      const center=x===-87, f=facade(false,z,x,dir)
      const {wall,trim,board,streak}=f
      const breach=x===-73.4
      const w=center?8.4:6.2,h=center?6.3:5.1
      for(const s of [-1,1]){
        const jamb=half-w/2
        const u=s*(half-jamb/2)
        wall(u,3.5,0,jamb,7,.52,choose([0xb5a99c,0xeed5c3,0xfff0df]),masonry)
        wall(s*5.75,10,0,2.1,6,.52,choose([0xe7d3c2,0xfbe2cb,0xcfbdad]),masonry)
        trim(s*6,7.2,0,.58,14.4,.84,0xbba796,tall)
        trim(u,.57,0,jamb,1.14,.62,0xb8a998,spall)
        streak(u,6.85,.274,jamb,3.5+random()*2)
        streak(s*5.75,13,.272,1.99,3.8)
        // A deeper brick reveal and corbelled concrete cap flank each tall bay.
        trim(s*6,13.15,0,.86,.21,1.02,0xb2997e,worn)
        trim(s*6,13.44,0,1.09,.34,1.19,0xc4af95,worn)
        trim(s*6,13.68,0,1.18,.15,1.32,0x79675b)
        if(breach){
          // The east head box fell out, leaving a second high transfer line.
          // Individual courses terminate at different lengths on each side.
          const yTop=7
          for(let row=0;row<7;row++){
            const dh=(yTop-h)/7
            const len=.42+random()*.64+.048*row
            wall(s*(w/2-len/2),h+(row+.5)*dh,0,len,dh,.53,choose([0xc8afa0,0xb99170,0xdcc1a1]),worn)
            for(let k=0;k<2;k++){
              trim(s*(w/2-len-.065),h+(row+.25+k*.5)*dh,0,.13+random()*.17,dh*.48,.43,choose([0x894333,0x673522,0xa96546]))
            }
          }
          const p0=[x+s*(w*.5+.07),h+.06,z+dir*.27]
          const p1=[x+s*(s<0?1.74:1.14),h-(s<0?.36:1.29),z+dir*(s<0?.33:.94)]
          strut(p0,p1,.22,oxide)
          for(let i=0;i<4;i++)trim(s*(w*.5-1.15),6.12+i*.19,dir*(.08+i*.035),.78+i*.08,.037,.037,coal)
        }
      }
      if(!breach)wall(0,(7+h)/2,0,w,7-h,.53,0xaa8e77,slab)
      wall(0,13.88,0,13.6,1.76,.54,0xe8cfc1,cornice)
      streak(0,14.69,.282,13.4,1.58)
      windows(f,10,6,center||breach,breach)
      door(f,w,h,breach)
      // Cast-iron drain stack with missing shoe, clamps and broken elbow.
      const down=x+(x===-73.4?-5.34:5.34), face=z+dir*.392
      cylinder(down,8.09,face,.119,12.96,rust)
      for(let j=0;j<6;j++)cylinder(down,2.14+j*2.28,face,.149,.124,cold)
      beam([down,1.65,face],[down+.31,.94,face],.179,rust)
      // Small inspection lamp and dead feeder looping below the eaves.
      const lampX=x-5.22
      box(lampX,3.22,face,.45,.17,.245,coal)
      box(lampX,3.08,face,.32,.16,.182,chalk)
      box(lampX,5.44,face,.049,4.32,.055,cold)
      const loose=i=>[x-5.22+i*.57,7.6-.051*i-.96*Math.sin(i*.26),face+dir*.035]
      const end=breach?5:12
      for(let i=0;i<end;i++)beam(loose(i),loose(i+1),.042,coal)
      beam(loose(end),breach?[x-2.22,4.26,face]:[x+1.8,6.44,face],.042,coal)
      if(center){
        trim(0,13.92,dir*.34,10.65,1.48,.16,coal)
        board(13.92,.435,10.4,1.36,numbering)
        // A faded rolling shutter is stuck against the head box.
        trim(0,6.69,dir*.345,w-.32,.59,.125,0xd7c3a7,steel)
      }else if(breach){
        // Fallen threshold brackets and a slumped masonry pile clear of the aisle.
        for(const side of [-1,1])for(let k=0;k<61;k++){
          const dx=random()-.5,dz=random()-.5
          const p=1-Math.min(1,Math.hypot(dx,dz)*1.85)
          box(x+side*3.24+dx*3.4,.11+p*p*random()*.9,z+dir*(.92+dz*2.7),
            .24+random()*.35,.12+random()*.15,.16+random()*.19,choose([0x8b5444,0x7f4737,0xb09276]),basic,
            random()*Math.PI,random()*.9-.45,random()*.56-.28)
        }
      }
      else {
        // A section of roof was used to board over two rows of glazing.
        const patchZ=z+dir*.162
        incline(x+2.91,8.12,patchZ,3.49,2.08,.095,0xc8b19b,steel,0,0,-.062)
        for(const j of [-1,1])box(x+2.81,8.12+j*.68,patchZ+dir*.092,3.55,.117,.07,rust,basic,0,0,-.062)
      }
    }
    block(-87,14.84,z,41.1,.21,.87,0xbab19e,slab)
  }

  for(const dir of [-1,1]){
    const x=-87+dir*20.4
    for(let n=0;n<6;n++){
      const z=stations[n]+step/2
      const f=facade(true,x,z,dir),{trim,wall,board}=f
      if(n===2){
        // East-west drive, offset from the power pole at z=0.
        for(const s of [-1,1]){
          wall(s*3.48,6.5,0,.84,13,.57,0xe8cbc0,tall)
          trim(s*3.21,3.5,0,.21,7,.85,red)
        }
        wall(0,9.73,0,6.12,6.54,.34,0xc3a48a,steel)
        door(f,6.12,6.46)
        trim(0,8.6,dir*.34,6.04,1.28,.21,coal)
        board(8.6,.462,5.94,1.18,plate)
        // Two rusty canopy brackets remain after the awning came down.
        for(const s of [-1,1])trim(s*2.78,6.83,dir*.36,.17,.18,.46,oxide)
      }else{
        for(const s of [-1,1])wall(s*3.36,6.5,0,1.08,13,.52,0xdac6b6,tall)
        wall(0,2,0,5.64,4,.52,0xefdcc7,plinth)
        trim(0,.46,0,6.63,.92,.68,0xbfb29b,spall)
        windows(f,6,9,n===4||n===1)
        if(n===3){
          trim(0,1.16,dir*.31,1.28,2.32,.12,coal)
          trim(0,1.1,dir*.38,1.09,2.2,.058,0x929487,iron)
          trim(-.41,1.04,dir*.43,.145,.047,.06,0xede1bf)
          board(2.77,.316,2.6,.39,hazard)
        }
      }
      wall(0,13.9,0,step,1.8,.54,0xe9c6ad,lintel)
      f.streak(0,14.74,.282,step-.34,1.45)
      trim(0,14.87,0,step,.2,.87,0x928573,slab)
    }
  }

  // Riveted stanchions, runways and triangular lattice beams. The central
  // truss has a taller pitch, visible from both the yard and the crane floor.
  for(const x of axes){
    block(x,12.04,-2,.49,.52,47.6,coal)
    box(x,12.36,-2,.65,.14,47.6,rust)
    for(const z of stations){
      const outer=x===axes[0]||x===axes[3]
      block(x,7.4,z,.46,14.8,.46,coal)
      for(const s of [-1,1])box(x,7.4,z+s*.226,.55,14.8,.08,rust)
      block(x,.66,z,outer ? .9 : 1.05,1.32,1.02,0xc6b9ac,spall)
      box(x,1.37,z,.79,.15,.75,oxide)
      box(x,11.73,z,.83,.23,1.09,rust)
      for(const s of [-1,1])for(let k=0;k<3;k++)
        box(x,1.66+.3*k,z+s*.272,.56,.15,.05,ochre)
    }
  }
  const roofCuts=[[1,3],[2,4],[0,4]]
  for(const [b,x] of bays.entries()){
    const peak=b===1?19.38:17.64, tie=14.18
    const trussHeight=distance=>peak-(peak-15.07)*distance/half
    const slope=Math.atan((peak-15.07)/half)
    for(const z of stations){
      block(x,tie,z,13.6,.27,.31,coal)
      box(x,tie-.15,z,13.6,.067,.42,oxide)
      block(x,(tie+peak)/2,z,.14,peak-tie,.14,rust)
      for(const s of [-1,1]){
        strut([x,peak,z],[x+s*half,15.07,z],.24,rust)
        for(let k=0;k<4;k++){
          const u=k*1.7,v=u+1.7
          const a=k%2?trussHeight(u):tie, c=k%2?tie:trussHeight(v)
          strut([x+s*u,a,z],[x+s*v,c,z],.133,oxide)
          box(x+s*u,a,z,.34,.35,.168,cold)
        }
        if(z===stations[0]||z===stations[6]){
          // Weathered vent louvers with narrow daylight slits.
          const rows=b===1?13:8
          for(let k=0;k<rows;k++){
            const y=15.06+k*.305
            const len=(peak-y)/Math.tan(slope)
            block(x+s*len/2,y,z,len,.237,.12,k%2?rust:coal)
          }
        }
      }
    }
    for(let n=0;n<6;n++){
      const z=stations[n]+step/2
      // Entire sheets and purlins have fallen out over the dive lines.
      const hole=roofCuts[b].includes(n)
      for(const s of [-1,1]){
        if(hole && (n!==1||s>0)){
          block(x+s*6.18,14.95,z,.114,.185,step,oxide)
          continue
        }
        const tint=choose([0xd7c7b9,0xbba995,0xe2d3ca,0xa89684])
        incline(x+s*3.4,trussHeight(3.4)+.158,z,half/Math.cos(slope),.153,step,tint,roof,0,0,-s*slope)
        for(let k=0;k<4;k++){
          const d=k*1.7+.85
          incline(x+s*d,trussHeight(d)-.049,z,.118,.154,step,rust,basic,0,0,-s*slope)
        }
      }
    }
  }

  // Suspended stator housing. Each segment is tangent to a 3.4 m clear bore.
  // The original lower and upper lines pass under and above the housing.
  const cx=-87, cy=5.35, cz=7, count=36, tau=2*Math.PI
  block(cx,12.92,cz,13.79,.77,.71,0xae6d38,cast)
  for(const side of [-1,1]){
    box(cx,12.92+side*.39,cz,13.79,.115,.91,0x663621)
    const dx=1.52*side
    block(cx+dx,12.64,cz,.62,.94,1.16,ochre)
    block(cx+dx,6.95,cz,.35,.37,.96,0x895338)
    for(const j of [-1,1]){
      const z=cz+j*.38
      strut([cx+dx,7,z],[cx+dx,12.22,z],.054,coal)
      box(cx+dx,7.24,z,.116,.32,.121,0xa29984)
    }
  }
  for(let i=0;i<count;i++){
    const a=i*tau/count, dx=Math.cos(a), dy=Math.sin(a)
    const piece=(draw,r,depth,width,z,d,color,mat=basic)=>
      draw(cx+dx*r,cy+dy*r,cz+z,depth,width,d,color,mat,0,0,a)
    piece(incline,1.96,.52,.388,0,1.25,0xa68464,cast)
    piece(box,2.11,.28,.084,0,1.13,rust)
    for(const side of [-1,1]){
      piece(box,2.00,.44,.377,.614*side,.099,i%9===0?ochre:0xa65d2d)
      piece(box,2.066,.084,.084,.687*side,.07,0x302e2c)
      piece(box,1.762,.094,.30,.636*side,.115,0xc9a983)
    }
    for(let j=-1;j<=1;j++)piece(box,1.694,.035,.064,j*.438,.42,0x724331)
  }

  // A seized overhead travelling crane, with cables wound around the drum.
  for(const z of [-17.85,-16.22]){
    block(-87,12.96,z,13.92,.98,.42,0xba7236)
    for(const y of [12.47,13.46])box(-87,y,z,14.1,.12,.71,0x693e2d)
    for(let i=0;i<17;i++)box(-93.62+i*.83,12.96,z,.077,.91,.51,rust)
  }
  sign(-87,12.98,-15.944,4.36,.75,hazard)
  block(-90.6,13.47,-17,2.5,1.23,2.84,0xa77c53,steel)
  for(const s of [-1,1]){
    const x=-90.6+s*.42
    box(x,10.54,-17,.061,5.78,.061,coal)
    solid(x,10.54,-17,.061,5.78,.061)
  }
  block(-90.6,7.66,-17,1.02,.78,.52,ochre)
  for(const s of [-1,1])box(-90.6+s*.26,7.66,-17,.17,.77,.55,coal)
  beam([-90.6,7.34,-17],[-90.51,6.84,-17],.12,coal)
  beam([-90.51,6.84,-17],[-90.92,6.58,-17],.12,coal)
  beam([-90.92,6.58,-17],[-91.13,6.91,-17],.12,coal)

  // The remnants of a mezzanine, inspection ladder and steam separators.
  block(-105.16,4.41,10.02,4.02,.29,19.7,0xaca090,steel)
  for(let i=0;i<=10;i++){
    const z=.24+i*1.95
    if(i!==4&&i!==5)box(-103.21,5.06,z,.07,1.12,.07,rust)
    if(i>2&&i<6) continue
    if(i<10) for(const y of [4.98,5.57])box(-103.21,y,z+.976,.067,.062,1.97,0x92633c)
  }
  for(const z of [2.1,6,13.8,17.7]){
    block(-103.27,2.18,z,.22,4.36,.24,oxide)
    beam([-103.27,3.22,z],[-104.5,4.32,z],.125,oxide)
  }
  for(const s of [-1,1])box(-102.93,2.78,15.2+s*.37,.069,5.56,.065,rust)
  for(let y=.28;y<5.3;y+=.32)box(-102.93,y,15.2,.049,.05,.74,cold)
  for(const z of [-20.7,-16.34,-11.99]){
    const x=-104.78
    solid(x,3.81,z,3.17,7.54,3.17,true)
    cylinder(x,3.81,z,1.52,7.54,0xab9e90,metal)
    cylinder(x,8.12,z,.44,1.15,rust)
    cylinder(x,8.74,z,.61,.14,coal)
    for(let y=.3;y<7.6;y+=1.43)cylinder(x,y,z,1.57,.11,coal)
    for(const s of [-1,1])box(x+1.62,4,z+s*.29,.06,8,.06,cold)
    for(let y=.28;y<7.9;y+=.33)box(x+1.61,y,z,.059,.048,.58,rust)
  }
  for(const z of [-22.8,-12.78,3.3,15.1]){
    // Boxes with inspection covers, cable conduits and porcelain insulators.
    block(-67.43,1.23,z,.9,2.38,2.56,0x9e958c,iron)
    for(const s of [-1,1]){
      box(-67.91,1.33,z+s*.6,.073,2.02,1.1,0x666469)
      box(-67.96,1.23,z+s*.6,.047,.27,.045,0x232120)
      for(let i=0;i<6;i++)box(-67.96,.48+i*.063,z+s*.6,.04,.032,.77,coal)
      cylinder(-67.42,3.18,z+s*.72,.115,1.59,rust)
      for(let i=0;i<4;i++)cylinder(-67.42,3.6+i*.11,z+s*.72,.17,.06,0xc8bba8)
    }
  }

  // Broken masonry and fallen strips of roofing collect near wall returns.
  for(const x of [-106,-68])for(const z of [-23,-11,-.4,13.5,19]){
    for(let i=0;i<21;i++){
      const dx=(random()-.5)*2.21,dz=(random()-.5)*3.64
      const h=.05+random()*.15
      box(x+dx,.052+h*.4,z+dz,.12+random()*.32,h,.08+random()*.14,
          choose([0x8f5a46,0x714632,0xb0a697,0x726155]),basic,random()*Math.PI,random()*.38)
    }
  }
  for(const [x,z] of [[-96,8.7],[-82,-10.4],[-71,16.6]]){
    for(let j=0;j<4;j++)box(x,.081+j*.077,z+j*.24,1.34,.062,2.4,0x978678,steel,.25+j*.19,.04)
  }
}
