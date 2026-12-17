import * as T from 'three'
import { RADIUS } from './course.mjs'

// A fictional Sambre-side station. Units are metres. At azimuth zero the
// radial vector points south (+Z), the local tangent east (+X).
const TAU=Math.PI*2, X=-19, Z=-4
const ash=0x504845, ironOxide=0x87412a, ochre=0xdd8d36, soot=0x282632, stone=0xccc4b5
const sin=Math.sin, cos=Math.cos
const radial=(a,r,h)=>[X+r*sin(a),h,Z+r*cos(a)]
const signed=[-1,1]

// A continuous concrete shell with real two-sided cut edges. A rectangular
// box per ring segment follows the slope of the chord at its midpoint.
function shell({put,tile,solids,box,beam,random,canvasMap,spray}){
  const sectors=64, arc=TAU/sectors
  const heights=[8.6,12.5,16.5,21,26,31,36,41,46,51,56,61,66,71,76,80]
  const radius=y=>17.2*Math.hypot(1,(y-59)/27.5)
  const vertices=[],normals=[],colors=[],uv=[],indices=[]
  const stoneWall=tile('concrete',1,1,{vertexColors:true,side:T.DoubleSide})
  const wear=Array.from({length:sectors},(_,i)=>.79+random()*.17+.12*sin(i*.91))
  const plane=new T.PlaneGeometry()
  const streaks=new T.MeshBasicMaterial({transparent:true,depthWrite:false,opacity:.7,
    map:canvasMap(256,384,(c,w,h)=>{
      for(let i=0;i<22;i++){
        const x=random()*w, reach=(.07+random()*.93)*h
        for(let j=0;j<23;j++){
          c.fillStyle=j%5===0?'rgba(229,215,177,.06)':'rgba(38,22,13,.078)'
          c.fillRect(x+random()*21-10,0,random()*6,random()*reach)
        }
      }
      c.globalCompositeOperation='destination-out'
      c.fillStyle='rgba(0,0,0,.43)'
      for(let i=0;i<8500;i++)c.fillRect(random()*w,random()*h,random()*5,random()*3)
    })
  })
  const matrix=new T.Matrix4(), rot=new T.Euler()
  const color=new T.Color()
  // Mineral scale collects around the wet lower rim. Long trickles leave
  // uneven dry islands and a chalky tide mark above the distribution deck.
  const tide=new T.MeshBasicMaterial({transparent:true,depthWrite:false,
    map:canvasMap(384,384,(c,w,h)=>{
      let high=183
      for(let x=0;x<w;x++){
        high=Math.min(284,Math.max(114,high+(random()-.5)*37))
        c.fillStyle='rgba(34,23,22,.63)'
        c.fillRect(x,high,1,h-high)
        c.fillStyle='rgba(227,201,159,.32)'
        c.fillRect(x,high-random()*12,1,3+random()*24)
        c.fillStyle='rgba(113,60,29,.33)'
        c.fillRect(x,high+random()*60,1,random()*140)
      }
      c.globalCompositeOperation='destination-out'
      for(let i=0;i<7900;i++)c.fillRect(random()*w,random()*h,random()*4,random()*9)
    })
  })
  function panel(points,norm,shade,s,t,w,h){
    const i=vertices.length/3
    for(let j=0;j<4;j++){
      vertices.push(...points[j])
      normals.push(...norm)
      const k=shade*(j<2?.95:1)
      colors.push(color.r*k,color.g*k,color.b*k)
    }
    uv.push(s,t,s+w,t,s+w,t+h,s,t+h)
    indices.push(i,i+1,i+2,i,i+2,i+3)
  }
  // Distinct breaches at different elevations for looping into and out of
  // the tower. The four lower openings align with the distribution channels.
  function missing(i,j){
    i=(i+sectors)%sectors
    if(j<2 && (i%16===0||i%16===15))return true
    if(j>=4 && j<=6 && i>=6 && i<=8-(j===6?1:0))return true
    if(j>=6 && j<=8 && i>=37+(j===8?1:0) && i<=39)return true
    if(j>=9 && j<=10 && i>=55 && i<=58)return true
    if(j>12 && i>=20 && i<=(j===14?24:21))return true
    return false
  }
  const half=.215
  for(let j=0;j<heights.length-1;j++){
    const y0=heights[j], y1=heights[j+1], r0=radius(y0),r1=radius(y1)
    const dr=(r1-r0)*cos(arc/2),dy=y1-y0
    const slant=Math.hypot(dr,dy), turn=Math.atan2(dr,dy)
    const r=(r0+r1)*.5*cos(arc/2)
    for(let i=0;i<sectors;i++){
      if(missing(i,j))continue
      const a=(i+.5)*arc,L=i*arc,R=L+arc
      const strip=d=>[radial(L,r0+d,y0),radial(R,r0+d,y0),radial(R,r1+d,y1),radial(L,r1+d,y1)]
      const front=strip(half),back=strip(-half)
      const n=[sin(a)*cos(turn),-sin(turn),cos(a)*cos(turn)]
      const u=i*.625,v=y0/4.6,scale=(y1-y0)/4.6
      const tone=wear[i]*(.86+.14*random())
      color.set(0xe1d8c8)
      panel(front,n,tone,u,v,.625,scale)
      color.set(j===0?0xaf8c68:j===1?0xc6b39b:0xe2ddd4)
      panel([back[1],back[0],back[3],back[2]],n.map(q=>-q),tone,-u-.625,v,.625,scale)
      color.set(0x948472)
      if(j===0||missing(i,j-1))panel([back[0],back[1],front[1],front[0]],[0,-1,0],1,u,v,.625,.1)
      if(j===heights.length-2||missing(i,j+1))panel([front[3],front[2],back[2],back[3]],[0,1,0],1,u,v,.625,.1)
      const width=(r0+r1)*sin(arc/2)
      const [x,y,z]=radial(a,r,(y0+y1)/2)
      const e=matrix.makeRotationFromEuler(rot.set(turn,a,0,'YXZ')).elements.slice()
      const dims=[width/2,slant*.5,.235]
      const extent=k=>RADIUS+Math.abs(e[k])*dims[0]+Math.abs(e[k+4])*dims[1]+Math.abs(e[k+8])*dims[2]
      solids.push({x,y,z,axes:e,half:dims,rx:extent(0),rz:extent(2),y0:y-extent(1),y1:y+extent(1)})
      for(const side of signed){
        if(!missing(i+side,j))continue
        const angle=side<0?L:R
        const f=side<0?0:1
        const edge=[front[f],back[f],back[3-f],front[3-f]]
        panel(side>0?edge:edge.reverse(),[side*cos(angle),0,-side*sin(angle)],1,0,v,.1,scale)
        // Exposed bar ends hug the sides of the missing concrete.
        for(let k=0;k<14;k++){
          const t=(k+random())/14, depth=.14+random()*.25
          const p=radial(angle,r0+(r1-r0)*t,y0+dy*t)
          beam(p,[p[0]+side*depth*cos(angle),p[1]+random()*.13-.08,p[2]-side*depth*sin(angle)],.028,ironOxide)
        }
      }
      // Keep projecting ribs outside. Inside the shell their bright faces
      // would look like shafts of daylight through otherwise closed panels.
      for(const side of signed){
        if(side>0){
          box(...radial(a,(r0+.222)*cos(arc/2),y0+.024),r0*2*sin(arc/2),.051,.043,0x6b6258,undefined,a,turn)
          if(i%2===0)box(...radial(a,r+.25,y),.092,slant,.11,0x6f665c,undefined,a,turn)
        }
        if(j===0||j===heights.length-2||random()<.28){
          put(plane,streaks,...radial(a,r+side*.232,y),width,slant,1,0xffffff,
            side*turn,side<0?a+Math.PI:a,0,false)
        }
        if(j===0){
          put(plane,tide,...radial(a,r+side*.248,y),width,slant,1,0xffffff,
            side*turn,side<0?a+Math.PI:a,0,false)
          if((side<0&&[1,2,5,9,12,13].includes(i%16))||(side>0&&[3,6,10,14].includes(i%16))){
            const offset=.44
            put(plane,spray((i*7+Math.floor(i/8))%16),
              ...radial(a,r+side*.273-offset*Math.tan(turn),y-offset),
              width*.98,1.76,1,0xffffff,side*turn,side<0?a+Math.PI:a,0,false)
          }
        }
      }
    }
  }
  const geo=new T.BufferGeometry()
  for(const [key,values,stride] of [['position',vertices,3],['normal',normals,3],['uv',uv,2],['color',colors,3]])
    geo.setAttribute(key,new T.Float32BufferAttribute(values,stride))
  geo.setIndex(indices)
  put(geo,stoneWall,0,0,0,1,1,1,0xffffff)
}

// The old haul road continues from the gatehouse to the south opening.
// Use a separate seed so editing the verge never moves distant factory details.
function approach({floor,canvasMap,box,beam,strut,incline,put,tile,spray,sign,brick,rust,slab,basic}){
  let seed=311948
  const rnd=()=>((seed=seed*48271%2147483647)/2147483647)
  const grit=tile('broken',1.4,1)
  const patches=new T.MeshLambertMaterial({depthWrite:false,transparent:true,
    map:canvasMap(256,256,(c,w,h)=>{
      const g=c.createRadialGradient(128,128,5,128,128,120)
      g.addColorStop(0,'#372a24db');g.addColorStop(.67,'#69442175');g.addColorStop(1,'#47332800')
      c.fillStyle=g;c.fillRect(0,0,w,h)
      for(let i=0;i<5200;i++){
        const a=rnd()*TAU,r=rnd()**.65*116
        c.fillStyle=i%4?'#4330206e':'#b1996e6e'
        c.fillRect(128+r*cos(a),128+r*sin(a),rnd()*4,rnd()*3)
      }
    })
  })
  // A small irregular fan gives each oily pool an uneven, reflective edge.
  const pool=new T.CircleGeometry(1,42)
  const pos=pool.attributes.position
  for(let i=1;i<pos.count;i++){
    const a=TAU*(i-1)/42,r=.79+.112*cos(a*4)+.077*sin(a*7)+.072*sin(a*15)
    pos.setXY(i,r*cos(a),r*sin(a))
  }
  const wet=new T.MeshStandardMaterial({color:0x514842,roughness:.13,metalness:.41,envMapIntensity:1.25})
  for(const [x,z,w,d] of [[-21,72,3,1.21],[-13,66,2.8,1.3],[-11,65,1.5,.74],[-29,49,5,2],
    [-24,40,2,1],[-9,39,2,4],[-46,65,7,3],[-32,-59,8,3],[11,56,6,3],[-40,18,5,2]]){
    floor(x,z,w*3,d*3,patches,0xffffff,.055)
    put(pool,wet,x,.069,z,w,d,1,0xffffff,-Math.PI/2,(rnd()-.5)*.48,0,false)
  }
  // Folded grass blades share a single mesh. Dark roots and occasional
  // straw tips keep the verge legible at low altitude.
  const verts=[],colors=[]
  for(let i=0;i<12;i++){
    const a=rnd()*TAU,d=.17*rnd(),dx=cos(a),dz=sin(a),height=.32+rnd()*.64
    const left=[dx*d+.039*dz,0,dz*d-.039*dx],right=[dx*d-.039*dz,0,dz*d+.039*dx]
    const mid=[dx*(d+.15),height*.65,dz*(d+.15)]
    const tip=[dx*(d+.35),height,dz*(d+.35)]
    const blade=[mid[0]+.04*dz,mid[1],mid[2]-.04*dx]
    verts.push(...left,...right,...mid,...mid,...blade,...left,...mid,...blade,...tip)
    for(const f of [.22,.22,.67,.67,.74,.22,.67,.74,1])colors.push(f,f,f)
  }
  const tuft=new T.BufferGeometry()
  tuft.setAttribute('position',new T.Float32BufferAttribute(verts,3))
  tuft.setAttribute('color',new T.Float32BufferAttribute(colors,3))
  tuft.computeVertexNormals()
  const straw=new T.MeshLambertMaterial({side:T.DoubleSide,vertexColors:true})
  function verge(x,z,r){
    floor(x,z,r*2.75,r*1.81,patches,0xffffff,.061)
    for(let k=0;k<10;k++){
      const a=rnd()*TAU,d=r*rnd(),xx=x+d*sin(a),zz=z+.66*d*cos(a)
      const size=.21+rnd()**2*.74
      put(tuft,straw,xx,.045,zz,size,size,size,[0xbb9258,0xccad6b,0x8d7846,0x907247][k%4],0,a,0,false)
      if(k%2===1)box(xx,.053,zz,.07+rnd()*.34,.06+rnd()*.12,.19,k%3?0xb39b7a:0x965433,grit,a,.13,rnd()*.37)
    }
  }
  for(let i=0;i<72;i++){
    const x=X+(i%2?1:-1)*(8+rnd()*34),z=35+60*rnd()
    verge(x,z,1+rnd()*3)
  }
  for(let i=0;i<32;i++){
    const a=(i+.5)*TAU/32
    const [x,,z]=radial(a,40,0)
    verge(x,z,1.64)
  }
  // Flaking road paint and expansion joints. Keep the launch center smooth.
  const paint=new T.MeshLambertMaterial({transparent:true,depthWrite:false,
    map:canvasMap(128,512,(c,w,h)=>{
      c.fillStyle='#f3d08f';c.fillRect(0,0,w,h)
      c.globalCompositeOperation='destination-out'
      for(let i=0;i<2300;i++)c.fillRect(rnd()*w,rnd()*h,rnd()*7,rnd()*14)
    })
  })
  for(const s of signed){
    for(let j=0;j<18;j++){
      const z=35+j*3.25
      floor(X+s*4.64,z,.166,3.22,paint,0xfed381,.051)
      if(j%3)floor(X+s*.132,z,.117,2.77,paint,0xf2ddae,.051)
      if(j%4===0)verge(X+s*5.14,z,.78)
    }
    for(let j=0;j<13;j++)floor(X+s*7.35,43+j*1.53,4.5,.24,paint,0xffe0b3,.05)
  }
  for(let i=0;i<10;i++){
    const z=38+i*5.52
    floor(X,z,26,.035,basic,ash,.046)
    if(i%2)floor(X+(rnd()-.5)*4,z,8,4,patches,0x847362,.058)
  }
  // Broken painted concrete barriers. Walls have matching collision shapes.
  for(const [x,z,a,w,j] of [[-29,69,.18,8.3,10],[-10,61,-.31,7,9],[-8,47,.06,9,4],
    [-32,43,-.12,12,13],[-46,69,.025,11,6],[6,69,.54,10,14],[-33,82,-.57,9,8]]){
    const point=(u,y,d)=>[x+u*cos(a)+d*sin(a),y,z-u*sin(a)+d*cos(a)]
    incline(x,.29,z,w+.33,.58,1.19,0xb2a78e,slab,a)
    incline(x,1.08,z,w,1.19,.52,0xc8b69e,grit,a)
    sign(...point(0,1.06,.28),w*.84,1.28,spray(j),a)
    for(let i=0;i<18;i++){
      const u=(i-8.5)*w/18,d=.046+rnd()*.22
      box(...point(u,1.657+d/2,0),w/18,d,.51,stone,slab,a)
      if(i%4===1){
        const p=point(u,1.67,0)
        beam(p,point(u+.12,1.9+rnd()*.58,.08),.03,ironOxide)
      }
      if(i%5)box(...point(u,.36,.602),w/18,.31,.03,i%2?ochre:ash,basic,a)
    }
    for(const s of signed){
      const [xx,,zz]=point(s*w*.47,.1,.75)
      verge(xx,zz,1.92)
    }
  }
  // Derelict pipe supports at the western edge of the yard. A missing
  // section leaves open sky between the last two crossheads.
  for(let j=0;j<5;j++){
    const z=27+j*12
    for(const x of [-58,-47]){
      incline(x,3.86,z,.63,7.72,.72,0x984531,rust)
      incline(x,.94,z,1.47,1.88,1.4,0xbcb19f,slab)
      strut([x,5.18,z],[x+(x===-58?2.53:-2.53),7.51,z],.26,ironOxide)
      verge(x,z,2.21)
    }
    incline(-52.5,7.63,z,12.8,.58,.93,0xa35135,rust)
    if(j===3||j===4)continue
    for(const x of [-56,-53,-51])incline(x,8.43,z+6,.98,1.01,12,0xb3795b,rust)
    if(j===1){
      incline(-47,2.55,z+6,.48,5.1,11.6,0x985437,brick)
      sign(-46.73,2.49,z+6,10.8,4.54,spray(12),Math.PI/2)
    }
  }
}

export function tower(h){
  const {box,beam,block,strut,incline,cylinder,solid,sign,floor,banner,metal,iron,slab,tile,basic,glass,brick,rust,canvasMap,put,spray}=h
  let seed=72457
  const random=()=>((seed=seed*48271%2147483647)/2147483647)
  const choose=a=>a[Math.floor(random()*a.length)]
  const rough=tile('crack',2,1)
  const cement=tile('concrete',2,1)
  const flake=tile('broken',1,1)
  const letters=banner('M O N C E A U   /   0 6','#482d23','#ead9ad')
  const riverplate=banner('P O M P E S    0 2','#9f542c','#f4ead5')
  const boxR=(draw,a,r,y,w,height,d,col,mat=basic,rx=0)=>draw(...radial(a,r,y),w,height,d,col,mat,a,rx)
  const crossing=a=>Math.abs(sin(a*2))<.01
  function ring(r,y,w,d,color,mat,count=64,draw=incline,skip=()=>false){
    const arc=TAU/count
    for(let i=0;i<count;i++){
      if(skip(i))continue
      boxR(draw,(i+.5)*arc,r*cos(arc/2),y,2*(r+w/2)*sin(arc/2),d,w,color,mat)
    }
  }
  // Disused apron and worn haul roads on both sides of the water.
  floor(-23,-2,113,190,tile('apron',6,10),0xc8bfb4,.025)
  floor(96,-3,82,176,tile('grit',16,32),0xcebfac,.026)
  floor(X,Z,80,80,tile('concrete',15,15),0x786e5c,.036)
  for(const x of [-65,23,73,97,121]){
    for(let z=-84;z<84;z+=5){
      if(random()<.15)continue
      floor(x,z,.16,1.65+random()*1.2,basic,0xe1cfa5,.042)
    }
  }
  for(const x of [-71,-60,19,28,69,78,91,104,117,128])floor(x,0,.093,164,basic,0xc8ad6e,.041)
  shell({...h,random})
  approach(h)
  // Heavy rolled crown, spalling shell foot, thin high service walkway.
  const crownGap=i=>i>=20&&i<=24
  ring(21.5,80,.96,.94,0xbcb3a8,cement,64,incline,crownGap)
  ring(21.5,80.47,1.14,.16,0x554a40,basic,64,box,crownGap)
  ring(36,8.47,1.75,.87,stone,rough)
  ring(36.8,8.7,.16,.33,0x7a604f,basic,64,box)
  for(let i=0;i<64;i++){
    if(crownGap(i))continue
    const a=i*TAU/64
    boxR(box,a,21.69,80.97,.058,1.14,.058,ironOxide)
    for(const y of [80.98,81.51])beam(radial(a,21.69,y),radial(a+TAU/64,21.69,y),.046,ash)
    if(i%8===4){
      cylinder(...radial(a,21.7,81.16),.13,1.34,ash)
      cylinder(...radial(a,21.7,81.92),.145,.23,0xef4922)
    }
  }
  // Alternating raking columns. Omit four matching bays down to grade,
  // preserving the cross-shaped route through the undercroft.
  const bays=32, da=TAU/bays
  for(let i=0;i<bays;i++){
    const a=(i+.5)*da
    const foot=radial(a,38,.58)
    boxR(incline,a,38,.43,1.85,.84,2.63,0xb3a894,rough)
    for(const side of signed){
      const to=a+side*da*.5
      strut(foot,radial(to,36,8.42),.67,choose([0xbeb4a3,0x998f81,0xac9f8a]))
      // Narrow raised formwork edges and collars near the waterline.
      beam(radial(a,38.38,.59),radial(to,36.38,8.41),.095,0x695849)
    }
    if(i%3===1)sign(...radial(a,39.34,.5),1.55,.68,spray(i%4),a)
    for(let j=0;j<8;j++){
      const u=a+(random()-.5)*.065,r=37+random()*3.7
      boxR(box,u,r,.095,.14+random()*.32,.09+random()*.22,.26,choose([0x806757,0xb5a890,0x7b4632]),rough)
    }
  }
  // Distribution deck. Four larger channels, alternating fine grids and
  // broken radial sectors give several vertical cuts down through the fill.
  const breaches=new Set([2,3,11,18,25,26,29])
  for(const [r,w,y,d] of [[6.25,1.72,7.76,.65],[14,.55,7.09,.85],[23,.71,7.15,1.05],[32.2,2.55,7.7,.71]]){
    ring(r,y,w,d,stone,rough,32)
  }
  for(let i=0;i<bays;i++){
    const a=i*da,mid=a+da*.5,trunk=crossing(a)
    boxR(incline,a,20.52,7.26,trunk?2.12:.48,trunk?1.5:.58,29.98,0xbcb09e,cement)
    for(const r of [13.96,23.01,32.25]){
      if(trunk)continue
      boxR(incline,a,r,3.58,.44,7,.48,0xbab4a4,cement)
      boxR(incline,a,r,.39,.98,.78,.99,0x8c8576,rough)
      for(const s of signed)
        beam(radial(a,r,5.85),radial(a,r+s*1.33,6.98),.19,ash)
    }
    // Four narrow maintenance aisles run down the middle of the channels.
    if(trunk){
      for(const s of signed){
        const dx=s*cos(a),dz=-s*sin(a)
        const edge=(r,y)=>{const p=radial(a,r,y);return [p[0]+dx,p[1],p[2]+dz]}
        for(let j=0;j<=14;j++){
          if(j===5||j===11)continue
          const r=7+j*2
          beam(edge(r,7.97),edge(r,9),.047,ironOxide)
          if(j===14||j===4||j===10)continue
          for(const y of [8.51,9])beam(edge(r,y),edge(r+2,y),.043,y>8.6?ochre:ash)
        }
      }
      for(let n=0;n<32;n++)boxR(box,a,7+n*.85,8.038,1.8,.041,.038,ash)
    }
    if(!breaches.has(i)){
      // Narrow wooden laths sit over a solid deteriorated fill layer.
      for(const [r,d] of [[10.4,5.7],[18.35,7.92],[27.17,7.56],[34.08,1.8]]){
        const w=2*r*Math.tan(da/2)
        boxR(incline,mid,r,6.83,w,.58,d,0x776352,iron)
        for(let n=0;n<d/.55;n++){
          const radius=r-d/2+n*.55+.18
          boxR(box,mid,radius,7.31,2*radius*Math.tan(da/2),.34,.258,choose([0x6f5948,0x736451,0x8d785c,0x9c875d]),basic)
        }
      }
      for(let j=0;j<4;j++){
        const u=mid+(j-1.5)*.04
        boxR(box,u,19.4,7.53,.12,.12,24.1,0x534436)
      }
    }else{
      // Splintered boards hang on both sides of a missing panel.
      for(const s of signed)for(let n=0;n<12;n++){
        const r=15.75+n*1.22
        const len=.26+random()*.74
        const angle=mid+s*(da/2-len/(2*r))
        boxR(box,angle,r,7.21,len,.18,.25,0x885d3c)
      }
    }
  }

  // Open central bell mouth. It stops short of the ground for a clean
  // horizontal pass underneath. The guardrail is broken at the four aisles.
  for(let i=0;i<40;i++){
    const a=(i+.5)*TAU/40
    boxR(incline,a,4.71,6.81,1,.53,4.67,0xcac1ae,rough,-1.057)
    if(i%10===0||i%10===9)continue
    boxR(box,a,6.76,8.59,.068,1.17,.068,ash)
    for(const y of [8.59,9.13])boxR(box,a,6.76,y,1.11,.063,.062,y>9?ochre:ironOxide)
  }
  ring(5.84,8.89,.74,.34,0xab9b84,cement,40)
  ring(3.58,4.8,.63,.37,0x59483e,rough,40)
  ring(3.58,4.57,.8,.12,ironOxide,basic,40,box)
  for(const a of [0,Math.PI/2,Math.PI,Math.PI*1.5]){
    boxR(incline,a,31.89,16.48,7.04,.58,.54,0x956644,iron)
    sign(...radial(a,32.2,16.46),6.65,.52,letters,a)
    for(const side of signed){
      const u=a+side*.101
      strut(radial(u,35.93,8.78),radial(u,31.96,16.6),.235,0x643721)
      for(let j=0;j<5;j++)boxR(box,u,35.55-j*.25,9.36+j*.51,.3,.45,.29,j%2?ochre:soot,basic,-.46)
    }
  }

  // A perforated plate ladder follows the west face. Its upper half has
  // peeled off. The inspection landing remains at the end of the lower run.
  const az=-.59
  const rr=y=>17.2*Math.hypot(1,(y-59)/27.5)+.73
  for(let i=0;i<8;i++){
    const bottom=8.7+4*i,top=bottom+4
    for(const side of signed){
      const extend=y=>radial(az+side*.48/rr(y),rr(y),y)
      beam(extend(bottom),extend(top),.085,ironOxide)
      for(const y of [bottom,bottom+2])beam(extend(y),radial(az+side*.48/rr(y),rr(y)-.71,y),.073,ash)
    }
    for(let k=0;k<11;k++){
      const y=bottom+k*4/11
      if((i+k)%17)boxR(box,az,rr(y),y,1.05,.06,.071,ochre)
    }
  }
  boxR(incline,az,rr(40.5)+.12,40.5,4.5,.26,1.44,ironOxide,metal)
  for(const k of signed){
    strut(radial(az+.084*k,rr(40.5)+.67,40.4),radial(az+.084*k,rr(38)-.5,38),.14,ash)
    for(const y of [20.7,26.4,39.1]){
      boxR(box,az+.025*k,rr(y)+.12,y,.19,1.3,.16,0x573629)
    }
  }

  // Slow water. A fixed rippled normal field reflects the same sky
  // as the surrounding metalwork and stays stable during quick roll inputs.
  const waterNormals=canvasMap(512,512,(ctx,w,d)=>{
    ctx.fillStyle='rgb(128,128,255)';ctx.fillRect(0,0,w,d)
    for(let i=0;i<16700;i++){
      const x=random()*w,y=random()*d,dx=1+random()*1.8,len=1+random()**2*29
      ctx.fillStyle='rgb('+Math.round(102+random()*52)+','+Math.round(119+random()*18)+',252)'
      for(const shift of [0,-512])ctx.fillRect(x,y+shift,dx,len)
    }
  })
  waterNormals.colorSpace=T.NoColorSpace
  waterNormals.wrapS=waterNormals.wrapT=T.RepeatWrapping
  waterNormals.repeat.set(3,29)
  const water=new T.MeshStandardMaterial({color:0x344250,roughness:.16,metalness:.6,
    envMapIntensity:1.45,normalMap:waterNormals,normalScale:new T.Vector2(.49,.56)})
  floor(44.3,0,22.4,298,water,0xffffff,.059)
  // Quay joints, storm drains, bollards, mooring rings and weeded coping.
  const tyre=new T.TorusGeometry(.43,.126,6,18)
  const hardware=new T.MeshStandardMaterial({color:0x2d292a,roughness:.84})
  for(const [x,side] of [[33.1,1],[55.5,-1]]){
    for(let i=-17;i<=17;i++){
      const z=i*8.4,high=.48+random()*.19
      block(x,high/2,z,1.42,high,8.36,0xa8a59c,cement)
      box(x,high+.024,z,1.48,.054,8.32,0xc3bba8,rough)
      if(i%2===0)for(let j=-6;j<=6;j++)
        box(x-side*.942,.044,z+j*.095,.366,.026,.049,soot)
      if(i%3){
        put(tyre,hardware,x+side*.805,.56,z,.8,.8,.8,0xffffff,0,Math.PI/2,0)
        cylinder(x,high+.19,z,.222,.38,ironOxide)
        cylinder(x,high+.4,z,.309,.093,ash)
      }
      for(let k=0;k<6;k++){
        const zz=z+random()*7-3.5
        for(let j=0;j<5;j++)box(x-side*(.86+random()*.23),.16,zz+random()*.25,
          .022,.3+random()*.72,.043,choose([0x876334,0x725434,0xb5a573]),basic,0,random()-.5,random()-.5)
      }
    }
  }
  // A service bridge and two elevated pipe runs link the station to the
  // cooling circuit. A broken center truss leaves a dive down to the canal.
  const duct=new T.CylinderGeometry(1,1,1,24)
  const pipe=(x,y,z,len,r,color,mat=metal)=>{
    put(duct,mat,x,y,z,r,len,r,color,0,0,Math.PI/2)
    solid(x,y,z,len,r*2,r*2)
  }
  for(const [z,y] of [[-24,10.2],[43,6.3]]){
    for(const x of [25.5,37.5,51.1,65]){
      for(const s of signed){
        block(x,(y-1)/2,z+s*2.9,.73,y-1,.73,0x9f8167,slab)
        block(x,.6,z+s*2.9,1.85,1.14,1.85,0x786b62,rough)
        strut([x,y-3.56,z+s*2.87],[x,y-1.22,z+s*.56],.27,ironOxide)
      }
      block(x,y-1.04,z,.79,.56,7.48,0xa68465,cement)
    }
    if(z<0){
      for(const s of signed){
        const zz=z+s*1.9
        pipe(47.2,y+.04,zz,53.6,.866,s===1?0xc38b65:0xa4a7b1)
        for(let i=0;i<14;i++){
          const xx=21.5+i*3.9
          pipe(xx,y+.04,zz,.123,.978,ironOxide,basic)
          for(let j=0;j<10;j++)box(xx,y+.04+.92*cos(j*TAU/10),zz+.92*sin(j*TAU/10),.19,.087,.087,ash)
        }
        cylinder(20.42,y*.56,zz,.87,y*.92,0x9c8067,metal)
        solid(20.42,y*.56,zz,1.74,y*.92,1.74,true)
        cylinder(20.42,y*.78,zz,.983,.15,ironOxide)
      }
      block(47,y-.61,z,54,.18,1.48,0xa29382,iron)
    }else{
      block(44,y-.53,z,52,.4,6.57,0x968678,slab)
      for(const s of signed){
        const zz=z+s*3.11
        block(44,y-.21,zz,52,.52,.26,ironOxide)
        for(let i=0;i<11;i++){
          if(i===5)continue
          const x=18+i*4.72
          block(x,y+1.76,zz,.23,4.16,.19,ash)
          block(x+2.36,y+3.84,zz,4.92,.34,.23,ironOxide)
          strut([x,y+(i%2?0:3.78),zz],[x+4.72,y+(i%2?3.78:0),zz],.21,0xac6844)
          if(i%2===1)box(x+2.36,y+1.12,zz+s*.21,4.66,2.42,.09,0xa5907b,rust)
        }
      }
      sign(34.6,y+1.22,z+3.38,4.19,.99,riverplate)
    }
  }

  // Partial demolition has opened a continuous run through the machine
  // house. Its north and south gables each retain the old hoist doors.
  const steel=0x542f28
  const turbid=new T.MeshStandardMaterial({color:0x8c989e,metalness:.52,roughness:.38})
  floor(96,-4,45,84,tile('concrete',10,20),0x948b82,.048)
  const building=banner('C E N T R A L E   /   B','#342b26','#e8d6b9')
  for(const s of signed){
    const x=97+s*21,z=-4+s*40
    for(const dx of signed){
      block(97+dx*13.5,5.62,z,15,11.24,.62,0xf2dbc0,brick)
      block(97+dx*13.5,16.3,z,15,4.82,.6,0xa89980,metal)
      block(97+dx*13.5,12.6,z,15,2.7,.17,0xaaa89a,glass)
      block(97+dx*6,5.58,z,.31,11.22,1.17,0x693e2c)
      for(let j=0;j<5;j++)box(97+dx*6,j*.41+.26,z,.36,.4,1.2,j%2?ash:ochre)
      sign(97+dx*13.4,3.57,z+s*.349,10.42,4.67,spray((s+2*dx+4)%4),s>0?0:Math.PI)
    }
    block(97,14.82,z,12,7.8,.57,0xe3cbb9,brick)
    block(97,18.83,z,43.6,.57,.97,0xa3a091,slab)
    sign(97,13.12,z+s*.359,10.79,1.74,building,s>0?0:Math.PI)
    for(let j=0;j<=10;j++){
      const zz=-44+j*8
      block(x,9.49,zz,.72,18.98,.77,0x984935,brick)
      block(x,.8,zz,1.31,1.6,1.3,0x8b8076,slab)
      box(x,14.8,zz,1.16,.5,1.52,steel)
      if(j===10)continue
      const cz=zz+4
      if(j!==4&&j!==5&&j!==8){
        block(x,3.1,cz,.62,6.2,7.48,0xdfbea3,brick)
        block(x,7.26,cz,.37,2.12,7.49,0xa59385,rust)
        for(let k=0;k<6;k++){
          const pz=cz+(k-2.5)*1.21
          box(x,11.52,pz-.59,.221,6.4,.083,steel)
          for(let n=0;n<4;n++)if(random()>.39)block(x,9.12+n*1.58,pz,.078,1.54,1.18,0xbfc9d4,random()>.5?glass:turbid)
        }
        for(let n=1;n<=4;n++)box(x,8.32+n*1.58,cz,.205,.099,7.57,steel)
        if(j%3===1)sign(x+s*.335,2.8,cz,6.65,3.39,spray(j%4),s*Math.PI/2)
      }
      block(x,16.78,cz,.47,4.19,7.62,0xd6c7b2,metal)
      // Alternating open skylights reveal machinery in the northern bays.
      if((j+s*3+10)%5>1){
        const slope=Math.atan(5/21)
        incline(97+s*10.5,21.6,cz,21.63,.26,8.02,0xc1b4a0,iron,0,0,-s*slope)
      }
      block(97+s*9.8,7.42,zz,.58,14.84,.58,0x83614b,cement)
      if(j!==4&&j!==5)block(97+s*15.32,7.4,cz,11.46,.42,8.06,0xafafab,cement)
      if(j%3===0){
        const bx=97+s*14.95
        solid(bx,3,cz,4.75,6,4.75,true)
        cylinder(bx,3,cz,2.35,6,0xbaa88d,metal)
        for(let k=0;k<6;k++)cylinder(bx,.5+k*1.01,cz,2.43,.093,ironOxide)
      }
    }
    block(97+s*10.1,14.36,-4,.55,.69,81,steel)
    box(97+s*10.1,14.74,-4,.73,.11,81,ochre)
  }
  for(let j=0;j<=10;j++){
    const z=-44+j*8
    block(97,18.31,z,42,.42,.35,steel)
    for(const s of signed){
      strut([97,23.91,z],[97+21*s,18.87,z],.305,ironOxide)
      for(let k=0;k<6;k++){
        const u=k*3.5,v=u+3.5
        strut([97+s*u,k%2?18.33:23.9-u*.24,z],[97+s*v,k%2?23.9-v*.24:18.33,z],.169,ash)
      }
    }
  }
  for(const z of [19,20.54]){
    block(97,15.4,z,21.15,.94,.52,0xdb8d3e)
    for(let k=0;k<21;k++)box(87+k,15.4,z,.09,1.01,.57,ash)
  }
  // Two flues on the north quay. Catwalks, rings and broken service stairs.
  for(const [x,z,height] of [[70,-68,61],[91,-80,47]]){
    cylinder(x,height/2,z,3.74,height,0xd2aa92,tile('brick',16,height/1.48))
    solid(x,height/2,z,7.48,height,7.48,true)
    cylinder(x,2.4,z,4.6,4.8,0xaca497,cement)
    solid(x,2.4,z,9.2,4.8,9.2,true)
    for(let y=5;y<height;y+=3.2)cylinder(x,y,z,3.8,.134,steel)
    for(let k=0;k<5;k++)cylinder(x,height-2-k*3,z,3.81,3,k%2?0xdfccab:0xb4462f)
    cylinder(x,height+.25,z,4.08,.57,0x766659)
    cylinder(x,height+.561,z,3.42,.033,0x242020)
    for(let y=9;y<height;y+=18){
      cylinder(x,y,z,4.72,.21,ironOxide)
      solid(x,y,z,9.44,.21,9.44,true)
      for(let k=0;k<18;k++){
        const a=k*TAU/18,b=a+TAU/18
        box(x+4.62*sin(a),y+.58,z+4.62*cos(a),.069,1.14,.072,ash)
        beam([x+4.62*sin(a),y+1.12,z+4.62*cos(a)],[x+4.62*sin(b),y+1.12,z+4.62*cos(b)],.074,ochre)
      }
    }
    for(const s of signed)box(x+s*.42,height/2,z+3.86,.09,height,.085,ironOxide)
    for(let y=4.9;y<height;y+=.48)box(x,y,z+3.86,.85,.068,.08,ash)
  }
}
