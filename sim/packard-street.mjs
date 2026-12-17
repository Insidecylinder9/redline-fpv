import * as T from 'three'

// All coordinates in metres. The bridge axis is X, the road runs along Z.
// Keep the asphalt flat for close prop washes and uninterrupted ground skims.
const pi=Math.PI,tau=pi*2, sides=[-1,1], lane=3.48
const west=-1,east=1
const soot=0x2e2927,ironBrown=0x634437,primer=0x994631,zinc=0xa69b87

// A 25 x 46.875 m layer above the rough asphalt. Three independent stamps
// maintain the lane cadence while repairs, patch edges and lost paint vary.
function roadMarks(c,w,h,random){
  const d=375/8
  c.save()
  c.scale(w/25,h/d)
  c.translate(12.5,0)
  const spot=(x,y,r,ink)=>{
    const shade=c.createRadialGradient(x,y,0,x,y,r)
    shade.addColorStop(0,ink);shade.addColorStop(1,'#271e1600')
    c.fillStyle=shade;c.fillRect(x-r,y-r,r*2,r*2)
  }
  // The old paving differs on the outbound carriageway. Tyres polish
  // parallel tracks, with a dark crown between them where oil has settled.
  for(const side of sides){
    for(let j=0;j<3;j++){
      const x=side*(j+.5)*lane
      c.fillStyle=random()<.5?'#32292813':'#e7cec00c'
      c.fillRect(x-lane/2,0,lane,d)
      for(let k=0;k<32;k++){
        const dx=(k%2?1:-1)*(.69+random()*.28)
        c.fillStyle='rgba(28,25,22,.042)'
        c.fillRect(x+dx,random()*d-.6,.027+random()*.12,3+random()*22)
      }
      for(let k=0;k<26;k++)spot(x+random()*.29-.14,random()*d,.21+random()*.43,'#21191222')
    }
    for(let k=0;k<38;k++)spot(12.41*side,random()*d,.22+random()*1.27,'#311c1280')
  }
  for(let j=0;j<8;j++){
    const x=random()*20-10,y=random()*d
    c.fillStyle='#231f2166';c.fillRect(x,y,1.4+random()*2.5,.5+random()*3)
  }
  // Faded double center stripe, two broken lane dividers and edge stripe.
  for(const side of sides){
    for(let j=0;j<32;j++){
      const y=j*d/32
      c.fillStyle=random()>.15?'#e6ad36cf':'#c995397f'
      c.fillRect(side*.121-.056,y,.112,d/32-.007)
      if(random()>.19){
        c.fillStyle='#e3dfcd84'
        c.fillRect(side*10.52-.056,y,.112,d/32)
      }
    }
    for(let i=0;i<4;i++)for(let j=1;j<3;j++){
      const y=i*d/4+1.12
      c.fillStyle=random()>.27?'#f3e8d3b3':'#c2b89f66'
      c.fillRect(side*j*lane-.057,y,.114,2.88)
    }
  }
  // Scrape pigment away from edges and expose the base material below.
  c.globalCompositeOperation='destination-out'
  for(let i=0;i<4100;i++){
    const x=(i%2?1:-1)*[.12,lane,lane*2,10.52][i%7%4]
    c.fillStyle=i%3?'#000000bf':'#00000060'
    c.fillRect(x+random()*.24-.134,random()*d,.014+random()*.045,.016+random()**3*.37)
  }
  c.globalCompositeOperation='source-over'
  // Tar repairs and frost splits branch away from a common break.
  function fracture(x,y,a,n,width){
    c.beginPath();c.moveTo(x,y)
    for(let k=0;k<n;k++){
      const t=a+(random()-.5)*1.86
      x+=Math.cos(t)*(.08+random()*.23)
      y+=Math.sin(t)*(.08+random()*.24)
      c.lineTo(x,y)
      if(random()<.14){
        const dx=Math.cos(a+1.3),dy=Math.sin(a+1.3)
        c.lineTo(x+dx*.28,y+dy*.27);c.lineTo(x+dx*.48-.1,y+dy*.52+.08);c.moveTo(x,y)
      }
    }
    c.strokeStyle='#e0c8a941';c.lineWidth=width*2.4;c.stroke()
    c.strokeStyle='#191617be';c.lineWidth=width;c.stroke()
  }
  for(let i=0;i<127;i++)fracture(random()*25-12.5,random()*d,random()*pi,7+random()*21,.017+random()**2*.035)
  // A pale broken lip, exposed aggregate and fine grit collect at each pit.
  for(let i=0;i<17;i++){
    const r=.12+random()**2*.55,x=(i%2?1:-1)*(.68+random()*11.09),y=random()*d
    const outline=Array.from({length:33},(_,k)=>{
      const a=k*tau/33,f=r*(.61+random()*.39)
      return [Math.cos(a)*f,Math.sin(a)*f*1.24]
    })
    for(const [size,ink] of [[1.11,'#dfbd9480'],[1,'#463933db'],[.79,'#241f1eca']]){
      c.fillStyle=ink;c.beginPath()
      for(const [u,v] of outline)c.lineTo(x+u*size,y+v*size)
      c.fill()
    }
    for(let k=0;k<90;k++){
      const [u,v]=outline[k%outline.length],f=.33+random()*1.53
      c.fillStyle=k%4?'#0e0a0b78':'#ddc39598'
      c.fillRect(x+f*u,y+f*v,random()*.065,random()*.07)
    }
    fracture(x,y,random()*tau,12,.027)
  }
  // Salt, ash and leaves along the channels between curb and traffic.
  for(let i=0;i<3900;i++){
    c.fillStyle=['#cbaf888b','#32211eab','#c18a5485','#241b1ac9'][i%4]
    c.fillRect((i%2?1:-1)*(12.43-random()**3*2.34),random()*d,.01+random()*.066,.03+random()*.088)
  }
  c.restore()
}

// Bare winter trees use tapered branching geometry and share three meshes.
// Keep small side shoots visual. The trunk is a separate collision volume.
function winterTree(rand){
  const verts=[],tints=[]
  const up=new T.Vector3(0,1,0)
  const tri=(a,b,c,light)=>{
    verts.push(...a,...b,...c)
    for(let j=0;j<3;j++)tints.push(light*1.08,light,light*.94)
  }
  function segment(a,b,r,s,n){
    const dir=b.clone().sub(a).normalize()
    const axis=Math.abs(dir.y)>.98?new T.Vector3(0,0,1):up
    const u=dir.clone().cross(axis).normalize(),v=dir.clone().cross(u)
    const corner=(p,rad,angle)=>p.clone().addScaledVector(u,rad*Math.cos(angle)).addScaledVector(v,rad*Math.sin(angle))
    for(let j=0;j<n;j++){
      const a0=j*tau/n,a1=(j+1)*tau/n,shade=.54+rand()*.35
      const p=corner(a,r,a0),q=corner(a,r,a1),t=corner(b,s,a1),w=corner(b,s,a0)
      tri(p,q,t,shade);tri(p,t,w,shade)
    }
  }
  function fork(p,angle,spread,size,rad,depth){
    const a=angle+(rand()-.5)*.68
    const q=p.clone().add(new T.Vector3(Math.cos(a)*spread*size,size*(.67+rand()*.37),Math.sin(a)*spread*size))
    segment(p,q,rad,rad*.68,depth>2?5:3)
    if(!depth)return
    fork(q,a,spread*.77,size*(.73+.14*rand()),rad*.67,depth-1)
    fork(q,a+(rand()<.5?1:-1)*(.8+rand()),.6+rand()*.45,size*(.5+rand()*.28),rad*.51,depth-1)
  }
  const root=new T.Vector3(0,0,0),bend=new T.Vector3(.08,1.72,-.05),top=new T.Vector3(.21,3.34,.08)
  segment(root,bend,.225,.164,8)
  segment(bend,top,.17,.132,7)
  for(let j=0;j<7;j++){
    const a=tau*j/7+.2*rand()
    segment(new T.Vector3(0,.47,0),new T.Vector3(.59*Math.cos(a),.017,.59*Math.sin(a)),.131,.037,4)
    fork(bend.clone().lerp(top,(j+1)/7),a,.56+rand()*.35,1.11+rand()*.44,.076+rand()*.034,3)
  }
  fork(top,.82,.14,1.62,.13,4)
  const geo=new T.BufferGeometry()
  geo.setAttribute('position',new T.Float32BufferAttribute(verts,3))
  geo.setAttribute('color',new T.Float32BufferAttribute(tints,3))
  geo.computeVertexNormals()
  return geo
}

function grass(rand){
  const positions=[],colors=[]
  for(let i=0;i<14;i++){
    const a=tau*rand(),r=.25*rand(),u=Math.cos(a),v=Math.sin(a)
    const y=.21+rand()*.6,f=.24+rand()*.36
    const root=[r*u,0,r*v],second=[r*u-v*.045,0,r*v+u*.045]
    const knee=[u*(r+f*.44),y*.78,v*(r+f*.44)],end=[u*(r+f),y,v*(r+f)]
    const edge=[knee[0]-v*.036,knee[1],knee[2]+u*.036]
    positions.push(...root,...second,...knee,...knee,...second,...edge,...edge,...end,...knee)
    for(const k of [.19,.23,.74,.74,.23,.68,.68,1,.74])colors.push(k,k,k*.86)
  }
  const geo=new T.BufferGeometry()
  geo.setAttribute('position',new T.Float32BufferAttribute(positions,3))
  geo.setAttribute('color',new T.Float32BufferAttribute(colors,3))
  geo.computeVertexNormals()
  return geo
}

export function street({block,box,beam,strut,incline,cylinder,solid,sign,floor,
  iron,slab,tile,basic,glass,rust,canvasMap,put,spray}){
  let seed=320185
  const rand=()=> (seed=seed*48271%2147483647)/2147483647
  const choose=palette=>palette[Math.floor(rand()*palette.length)]
  const decal=map=>new T.MeshLambertMaterial({map,transparent:true,depthWrite:false,
    polygonOffset:true,polygonOffsetFactor:-1,polygonOffsetUnits:-1})
  const concrete=tile('concrete'),broken=tile('broken')
  const lot=tile('grit',43,52),road=tile('apron',3.2,48)
  floor(0,-47.5,330,400,lot,0xbab0a4,.01)
  floor(0,-47.5,25,375,road,0xbfbab6,.03)
  const wear=Array.from({length:3},()=>decal(canvasMap(1024,2048,(c,w,h)=>roadMarks(c,w,h,rand))))
  for(let i=0;i<8;i++)floor(0,-235+(i+.5)*375/8,25,375/8,wear[[0,1,2,1,0,2,0,1][i]],0xffffff,.042)
  const stain=decal(canvasMap(128,128,c=>{
    const g=c.createRadialGradient(64,64,3,64,64,64)
    g.addColorStop(0,'#241811d4');g.addColorStop(.55,'#382a1d87');g.addColorStop(1,'#2c221200')
    c.fillStyle=g;c.fillRect(0,0,128,128)
  }))
  const damp=new T.MeshStandardMaterial({color:0x52473f,roughness:.16,metalness:.47,envMapIntensity:1.13})
  const pool=new T.CircleGeometry(1,48)
  for(let k=1;k<=49;k++){
    const a=(k-1)*tau/48,r=.84+.057*Math.cos(12*a)+.055*Math.sin(7*a)+.09*Math.cos(5*a)
    pool.attributes.position.setXY(k,Math.cos(a)*r,Math.sin(a)*r)
  }
  for(const [x,z,r,d] of [[-10.9,26,1,3.6],[-11.28,22,.44,.74],[5.1,32,.87,.36],[9.8,12,1.47,.88],
    [11.8,34,.43,3.67],[-11.3,-22,.75,2.5],[10.5,-41,1.1,2],[-6,-87,1.62,.42],[11.1,-121,1.1,4]]){
    floor(x,z,r*3.2,d*3.2,stain,0xffffff,.048)
    put(pool,damp,x,.055,z,r,d,1,0xffffff,-pi/2,.22*rand()-.11,0,false)
  }
  // Flush iron access covers in alternating wheel tracks.
  for(const [x,z] of [[-5.6,18],[8.4,53],[2.8,-18],[-9.4,-62],[6.85,-117],[4,-152],[-6,86]]){
    cylinder(x,.041,z,.43,.027,soot)
    cylinder(x,.055,z,.391,.016,0x746153)
    for(let j=-5;j<=5;j++){
      const len=2*Math.sqrt(.33**2-(j*.059)**2)
      box(x,.065,z+j*.059,len,.005,.019,soot)
    }
  }
  const tree=Array.from({length:3},()=>winterTree(rand))
  const bark=new T.MeshLambertMaterial({vertexColors:true})
  const tuft=grass(rand)
  const straw=new T.MeshLambertMaterial({vertexColors:true,side:T.DoubleSide})
  const weeds=(x,z,size)=>{
    put(tuft,straw,x,.047,z,size,size,size,choose([0xd6a767,0xba995a,0x967b4f,0xc6b697]),0,rand()*tau,0,false)
  }
  const shades=[0x705347,0x593d30,0x473630,0x664a3a]
  for(const s of sides){
    const locations=s===west?[19,46,68,104,122,-18,-39,-83,-95,-137,-178,-193,-216]:
      [26,59,73,94,111,-31,-63,-78,-127,-156,-181,-209]
    for(const z of locations){
      const x=s*(18.34+rand()*.8),size=.66+rand()*.42
      floor(x,z,5,5,stain,0xffffff,.062)
      put(choose(tree),bark,x,.04,z,size,size,size,choose(shades),0,rand()*tau)
      solid(x,size*1.72,z,.41*size,3.44*size,.41*size,true)
      for(let j=0;j<7;j++)weeds(x+rand()*1.4-.7,z+rand()*2.6-1.3,.37+rand()*.61)
    }
  }
  // Sidewalk flags run in short bays. Long continuous colliders keep the
  // hull from catching on joints. Drive cuts include the entire bridge span.
  const shoulder=tile('grit',1.36,89)
  for(const s of sides){
    floor(s*17.25,-47.5,9.5,375,shoulder,0xe2c89e,.027)
    for(const [lo,hi] of [[-235,-191],[-183,-151],[-143,-92],[-82,-46],[-37,-11],[11,50],[59,96],[105,140]]){
      const n=Math.ceil((hi-lo)/2.25),step=(hi-lo)/n
      solid(14.36*s,.096,(lo+hi)/2,3.72,.192,hi-lo)
      for(let j=0;j<n;j++){
        const z=lo+(j+.5)*step,h=.179+.012*rand()
        const color=choose([0xbeb6a4,0xd3c7b5,0xdbd1c3,0xafa99c])
        box(14.47*s,h/2,z,3.49,h,step-.026,color,j%7?concrete:slab)
        box(12.61*s,.097,z,.214,.194,step-.018,j%5?0xd1c2ad:0x847562,concrete)
        if(j%5===3){
          box(12.24*s,.051,z,.48,.026,.91,soot)
          for(let k=-4;k<=4;k++)box(12.24*s,.067,z+k*.091,.45,.011,.036,ironBrown)
        }
      }
    }
    // Uneven windrows of brick fragments, salt-speckled soil and dry grass.
    for(let j=0;j<82;j++){
      const z=-232+rand()*369
      if(Math.abs(z)<13)continue
      const x=s*(16.85+rand()*3.84)
      floor(x,z,rand()*3+1.12,rand()*5+2,stain,0xffffff,.059)
      for(let k=0;k<5;k++){
        const xx=x+rand()*.98-.49,zz=z+rand()*2.9-1.45
        const r=.059+rand()**2*.19
        box(xx,.04+r*.21,zz,r*1.47,r*.6,r*1.11,choose([0xbbad99,0x71483d,0x9a826d,0x944b38]),broken,rand()*pi,.07,.44*rand())
        if(k%2===0)weeds(xx,zz,.18+rand()*.83)
      }
    }
  }
  // Iron standards with tapered shoes, curved cantilevers and sodium heads.
  const bulb=new T.MeshBasicMaterial({color:0xffca7b})
  for(const s of sides)for(let j=0;j<11;j++){
    const z=121-34*j+(s===east?9:0)
    if(Math.abs(z)<12)continue
    const x=14.95*s,top=8.93+rand()*.44
    const finish=choose([0x4c4946,0x61554a,0x756858])
    const foot=(y,r,h,c)=>cylinder(x,y,z,r,h,c)
    foot(.46,.246,.62,ironBrown)
    foot(.87,.19,.25,finish)
    foot(.76,.258,.067,soot)
    foot(1.04,.167,.17,soot)
    foot((top+1)/2,.092,top-1,finish)
    solid(x,.57,z,.48,.9,.48,true)
    solid(x,top/2,z,.197,top,.197,true)
    for(const y of [1.91,2.1,7.61,8.28])foot(y,.104,.063,zinc)
    const a=[x,top-.19,z],b=[x-.64*s,top+.49,z],d=[x-1.98*s,top+.68,z]
    strut(a,b,.092,finish);strut(b,d,.078,finish)
    beam([x,top-1.27,z],[x-1.24*s,top+.56,z],.049,finish)
    const head=x-2.15*s
    block(head,top+.65,z,.83,.21,.39,0x726c61)
    box(head,top+.76,z,.53,.049,.34,zinc)
    box(head,top+.519,z,.57,.083,.29,0xffdfb6,j%3?glass:bulb)
    if(j%2===0){
      box(x,2,z+.11,.43,.68,.048,0xcdb9a0)
      for(let k=0;k<4;k++)box(x,2.2-k*.14,z+.14,.31,.067,.013,k?soot:primer)
    }
  }
  // Screen-printed event notices layered over a weathered steel backboard.
  const flyers=new T.MeshLambertMaterial({map:canvasMap(1024,512,(c,w,h)=>{
    c.fillStyle='#48362c';c.fillRect(0,0,w,h)
    for(let j=0;j<22;j++){
      const ink=choose(['#26272a','#bb422a','#574668','#dcc298'])
      c.save();c.translate(j<15?rand()*w:65+(j-15)*153,86+rand()*318);c.rotate((rand()-.5)*.33)
      c.fillStyle=ink;c.fillRect(-91,-128,182,256)
      c.fillStyle=ink==='#dcc298'?'#322526':'#f7dfb6'
      c.font='800 51px barlow-condensed';c.fillText(choose(['STATIC','ECHO','NIGHT','DRIFT']),-81,-75,162)
      c.beginPath();c.arc(0,-4,56,0,tau);c.fill()
      c.fillStyle=ink;c.fillRect(-58,-13,116,18)
      c.fillStyle='#e59c41';c.fillRect(-74,63,148,11)
      for(let i=0;i<5;i++)c.fillRect(-74,83+i*7,72+rand()*75,3)
      c.restore()
    }
    for(let k=0;k<4800;k++){
      c.fillStyle=k%4?'#26191176':'#efddb68a'
      c.fillRect(rand()*w,rand()*h,rand()*8,rand()**3*17)
    }
  })})
  for(const [s,z,angle,art] of [[west,27,.48,13],[east,16,-.62,2],[east,84,-1.22,7],[west,-30,1.74,5],[east,-111,-1.08,12]]){
    const x=18.68*s
    const p=(u,y,v)=>[x+Math.cos(angle)*u+Math.sin(angle)*v,y,z-Math.sin(angle)*u+Math.cos(angle)*v]
    incline(x,1.83,z,4.46,2.08,.145,0x944737,rust,angle)
    for(const t of sides){
      incline(...p(t*1.82,1.49,0),.145,2.98,.19,ironBrown,iron,angle)
      box(...p(0,1.83+t*1.03,0),4.6,.11,.21,zinc,basic,angle)
      beam(p(t*1.82,1.4,-.11),p(t*1.82,.1,-.95),.065,ironBrown)
    }
    sign(...p(0,1.83,.088),4.29,1.89,flyers,angle)
    sign(...p(0,1.83,-.11),4.13,1.8,spray(art),angle+pi)
  }
}
