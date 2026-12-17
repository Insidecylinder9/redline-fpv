import * as T from 'three'

// Grigny. A local radial frame carries the old track gauge through the bays.
// Measurements are in metres. Increasing bay numbers turn from +X toward +Z.
// The split sidings and workshop contents are interpretations of abandonment.
export function yard(kit){
  const {box,beam,put,basic,iron,metal,rust,slab,brick,glass,canvasMap,tile}=kit
  const step=Math.PI/24, pi=Math.PI, tau=2*pi, sides=[-1,1], level=-.04
  let seed=19451104
  const rand=()=> (seed=seed*48271%2147483647)/2147483647
  const pick=xs=>xs[Math.floor(rand()*xs.length)]
  const mix=(a,b)=>a+(b-a)*rand()
  const soot=0x241f20, tire=0x191717, charcoal=0x453e39, rustRed=0x954322
  const warm=0xdfd0b0, nickel=0x938a7c, brass=0xb9834b, chalk=0xe5d8bd
  const oxide=()=>pick([0x80462a,0x5e3525,0x6e3b2a,0xa05730,0x794332])
  const fleck=()=>pick([0x887a6d,0xceb989,0xc7af97,0xb7aea2,0x5e5754,0x564641])
  const worn=()=>pick([0xa54b2b,0x4e6472,0x7e4130,0xc88c3e,0x636467,0x4c5266])
  const stone=tile('broken',1,1)
  const cast=tile('concrete',1,1)
  const sheet=new T.PlaneGeometry()
  const tube=new T.CylinderGeometry(.5,.5,1,12)
  const loop=new T.TorusGeometry(.5,.056,5,18)
  const washer=new T.TorusGeometry(.5,.11,5,16)
  const brush=(w,h,paint)=>new T.MeshLambertMaterial({
    map:canvasMap(w,h,paint),transparent:true,depthWrite:false
  })
  function dust(c,x,y,w,h,color,amount){
    c.save();c.translate(x,y);c.scale(w,h)
    const g=c.createRadialGradient(0,0,.09,0,0,1)
    g.addColorStop(0,color);g.addColorStop(1,'rgba(28,22,18,0)')
    c.globalAlpha=amount;c.fillStyle=g;c.fillRect(-1,-1,2,2);c.restore()
  }
  // A single bake per family. Under-carriage lubricant leaves long twin
  // stains with a narrow polished ribbon between repeating mounting strips.
  const bed=brush(2048,512,(c,w,h)=>{
    for(const s of sides){
      const y=256+s*150
      for(let i=0;i<77;i++)dust(c,rand()*w,y+mix(-23,23),mix(44,275),mix(18,93),'#422815',mix(.1,.43))
      for(let i=0;i<160;i++){
        c.fillStyle=pick(['#8e4b2d88','#2e201664','#cb8c5757'])
        c.fillRect(rand()*w,y+mix(-29,29),mix(9,156),mix(.6,3))
      }
      c.fillStyle='#211812cd';c.fillRect(0,y-13,w,26)
      for(let i=0;i<12;i++){
        c.fillStyle='#30201975';c.fillRect(i*w/12+20,y-33,28,66)
      }
    }
    for(let i=0;i<3200;i++){
      c.fillStyle=pick(['#5029179c','#1d161196','#d6c7a131'])
      c.fillRect(w*rand(),h*rand(),mix(1,9),mix(.7,3))
    }
  })
  const spill=brush(512,512,(c,w,h)=>{
    dust(c,256,256,238,234,'#211710',.75)
    for(let k=0;k<66;k++){
      const a=tau*rand(),d=165*rand(),s=6+57*rand()**3
      dust(c,256+d*Math.cos(a),256+d*Math.sin(a),s,s*.76,'#1a130e',mix(.45,.95))
    }
    for(let k=0;k<520;k++){
      const a=tau*rand(),d=238*rand()
      c.fillStyle=pick(['#160f0a73','#2b2419b0','#7e553a7e'])
      c.fillRect(256+d*Math.cos(a),256+d*Math.sin(a),2+rand()*7,1+rand()*5)
    }
  })
  const safety=brush(1024,256,(c,w,h)=>{
    c.fillStyle='#272324';c.fillRect(0,0,w,h);c.fillStyle='#d49945'
    for(let x=-140;x<w;x+=197){
      c.beginPath();c.moveTo(x,0);c.lineTo(x+86,0);c.lineTo(x+219,h);c.lineTo(x+133,h);c.fill()
    }
    c.globalCompositeOperation='destination-out'
    for(let k=0;k<1600;k++)c.fillRect(w*rand(),h*rand(),rand()**3*34,rand()*8)
  })
  const wood=new T.MeshStandardMaterial({roughness:.91,map:canvasMap(512,128,(c,w,h)=>{
    c.fillStyle='#d6c5a5';c.fillRect(0,0,w,h)
    for(let i=0;i<520;i++){
      const y=h*rand(),x=w*rand()
      c.strokeStyle=pick(['#4a351e37','#a482643a','#fff0c553'])
      c.lineWidth=mix(.3,1.8);c.beginPath();c.moveTo(x,y)
      c.quadraticCurveTo(x-63,y+mix(-4,4),x-175*rand(),y+mix(-1.3,1.3));c.stroke()
    }
    for(let j=0;j<4;j++)dust(c,mix(33,455),mix(12,117),mix(5,16),mix(3,8),'#231712',.66)
    for(const x of [0,w])dust(c,x,h/2,22,128,'#392312',.6)
  })})
  // 'u' follows the rails. 'v' is the transverse offset. Group axes may
  // be independently rotated so fallen fixtures do not all follow a grid.
  function frame(bay,radius=0,side=0,twist=0){
    const a=bay*step,ca=Math.cos(a),sa=Math.sin(a)
    const cx=radius*ca-side*sa,cz=radius*sa+side*ca
    const angle=a+twist,C=Math.cos(angle),S=Math.sin(angle)
    function p(u,y,v){return [cx+u*C-v*S,level+y,cz+u*S+v*C]}
    function B(u,y,v,w,h,d,col,m=basic,turn=0,rx=0,rz=0){
      box(...p(u,y,v),w,h,d,col,m,-angle+turn,rx,rz)
    }
    const M=(g,m,u,y,v,w,h,d,col,turn=0,rx=0,rz=0,shadow=true)=>
      put(g,m,...p(u,y,v),w,h,d,col,rx,-angle+turn,rz,shadow)
    const D=(u,y,v,w,d,m,col=0xffffff)=>M(sheet,m,u,m===bed?.0015:m===spill?.0024:.001,v,w,d,1,col,0,-pi/2,0,false)
    const R=(u,y,v,diam,h,col,m=iron,rx=0,rz=0)=>M(tube,m,u,y,v,diam,h,diam,col,0,rx,rz)
    const rod=(from,to,w,col)=>beam(p(...from),p(...to),w,col)
    return {B,M,D,R,rod,p}
  }

  // Measured spokes turn in 7.5-degree increments. The inward ends maintain
  // the 1.51 m centre spacing visible on the scanned steel bridge.
  const stripped=new Set([3,6,10,13,17,21,26,32,42,43,44,45])
  const stopAt=new Set([1,4,7,9,12,16,19,22,25,28,30,33,35,37,40,46])
  for(let i=0;i<48;i++){
    const {B,M,D,R,rod}=frame(i)
    const gone=stripped.has(i)
    const oil=gone?.22:.78
    for(let k=0;k<4;k++){
      const center=15.6+(k+.5)*9.6
      if(!gone||k%2===0)D(center,.0065,0,9.598,2.577,bed,gone?0xb6a688:0xf1dfc3)
      if(rand()<oil)D(center+mix(-2,3),.011,rand()-.5,mix(1.2,4.7),mix(.68,1.58),spill)
    }
    if(gone){
      for(const s of sides){
        for(let j=0;j<6;j++){
          const u=16.55+5.9*j
          B(u,.004,.755*s,mix(.36,2.78),.01,.072,0x423933)
          B(u,.019,.755*s,.14,.04,.184,oxide(),rust)
        }
      }
      continue
    }
    for(const s of sides){
      const v=s*.755
      for(let k=0;k<4;k++){
        const x=15.6+(k+.5)*9.6
        B(x,.010,v,9.595,.025,.146,oxide(),rust)
        B(x,.041,v,9.589,.042,.036,0x4d332a,iron)
        B(x,.069,v,9.591,.022,.076,pick([0x877463,0x665548,0x897362,0x5d4c40]),iron)
        if(k)for(const t of sides){
          B(x-4.8,.04,v+t*.029,.47,.039,.031,oxide(),rust)
          for(const j of [-1,1])B(x-4.8+j*.155,.043,v+t*.048,.026,.032,.018,nickel)
        }
      }
      for(let n=0;n<20;n++){
        const u=15.91+n*1.92
        if(rand()>.87)continue
        B(u,.014,v,.161,.029,.27,patina(),rust)
        if(n<5||n%2===0){
          const t=(n%3===0?-1:1)*s
          B(u,.038,v+t*.091,.078,.027,.051,0x57433a,iron,rand()*.09)
        }
      }
    }
    if(stopAt.has(i)){
      const x=mix(51.5,53.39)
      for(const s of sides){
        const v=.755*s
        B(x-.21,.112,v,1.48,.116,.186,oxide(),rust)
        B(x,.63,v,.19,1.12,.164,patina(),rust)
        rod([x-.91,.121,v],[x,.93,v],.115,rustRed)
        rod([x+.53,.123,v],[x,.87,v],.105,patina())
        for(const t of sides)B(x,.83,v+t*.091,.22,.34,.032,nickel,iron)
        R(x-.22,.98,v,.184,.245,soot,iron,0,pi/2)
        R(x-.37,.98,v,.336,.085,charcoal,rust,0,pi/2)
      }
      B(x,1.03,0,.21,.272,2.42,0x8d3020,wood)
      M(sheet,safety,x-.106,1.036,0,1.1,.203,1,0xffffff,-pi/2,0,0,false)
      for(let k=0;k<15;k++)B(x-.112,mix(.917,1.136),mix(-1.12,1.12),.019,mix(.018,.049),mix(.031,.12),pick([soot,oxide(),warm]),wood,0,mix(-.52,.52))
    }
  }
  function patina(){return pick([0x392b26,0x664536,0x51413b,0x8e5c3c])}


  const beforeGravel=seed
  // The rail seats are cut into the slab. Open joints are dark, with lighter
  // patches of ballast, worn castings and old tar pushed out at the edges.
  // Use an independent stream so additions do not move the workshop contents.
  seed=87151
  const scab=new T.TetrahedronGeometry(.5)
  const aggregate=new T.IcosahedronGeometry(.5)
  const pan=tile('grit',5,.34,{roughness:.98})
  const polished=new T.MeshStandardMaterial({
    roughness:.33,metalness:.72,map:canvasMap(2048,64,(c,w,h)=>{
      const g=c.createLinearGradient(0,0,0,h)
      for(const [x,y] of [[0,'#614533'],[.17,'#967359'],[.33,'#9e9286'],[.7,'#b3aca1'],[.85,'#836249'],[1,'#594333']])g.addColorStop(x,y)
      c.fillStyle=g;c.fillRect(0,0,w,h)
      for(let j=0;j<1100;j++){
        c.fillStyle=pick(['#35190c48','#34272031','#fffce939','#77696037'])
        c.fillRect(rand()*w,rand()*h,1+rand()**4*183,.7+rand()**3*2.7)
      }
      for(let j=0;j<40;j++)dust(c,rand()*w,pick([1,61]),mix(9,73),mix(3,29),'#753c1c',.65)
    })
  })
  const oxideBed=brush(2048,512,(c,w,h)=>{
    // Bedding squeezed out along the foot of an old rail, porous edges.
    for(let s of sides){
      for(let j=0;j<2000;j++){
        const x=w*rand(),y=256+s*mix(70,172)
        c.fillStyle=pick(['#45271abc','#110d0bb5','#19171cb0','#964e2055'])
        c.fillRect(x,y,mix(.5,26),mix(.6,17))
      }
      for(let k=0;k<40;k++){
        const x=w*rand(),y=256+s*mix(48,130)
        dust(c,x,y,rand()*266,rand()*123,'#281608',.47)
      }
    }
  })
  const walkway=brush(2048,128,(c,w,h)=>{
    // Uneven surviving fragments of a faded ochre maintenance stripe.
    for(let x=-22;x<w;x+=192){
      c.fillStyle=pick(['#c4904ad4','#c59b4cb2','#ceb0739f','#a7814ac5'])
      c.fillRect(x,mix(6,19),190,96)
    }
    c.globalCompositeOperation='destination-out'
    for(let i=0;i<6100;i++){
      c.fillStyle='rgba(1,1,1,'+mix(.26,1)+')'
      c.fillRect(rand()*w,rand()*h,rand()**2*21+1,rand()*8+.5)
    }
    for(let i=0;i<43;i++){
      dust(c,w*rand(),h*rand(),mix(49,273),mix(56,219),'#000',.99)
    }
  })
  const protect=new Set([0,24,36])
  const approach=new Set([0,1,21,22,23,24,25,26,27,35,36,37,47])
  for(let i=0;i<48;i++){
    const {B,D,M,R}=frame(i)
    const missing=stripped.has(i),near=approach.has(i)
    const stop=missing?2:4
    for(const s of sides){
      const v=.755*s
      for(let k=0;k<stop;k++){
        const u=(k+.5)*9.6+15.6
        if(!missing){
          B(u,.001,v,9.599,.006,.291,0x655957,pan)
          // Gouges expose individual strips of bare steel.
          const span=mix(1.32,8.61)
          if(near||rand()<.31)B(u+.5*(9.58-span)*s,.0793,v+mix(-.006,.006),span,.0034,mix(.038,.057),pick([0x908377,0xb5a38a,0xd6c9bc]),polished)
        }
        if(near||rand()<.35)D(u,.003,v,9.59,.64,oxideBed)
        if(near&&k<3&&!missing){
          // Loose ballast and angular chipped slab fragments follow the
          // channel lip. Low points sit inside the slab instead of above it.
          for(let j=0;j<(i===24?84:25);j++){
            const x=u+mix(-4.6,4.6),t=pick(sides),z=v+t*(.089+rand()**3*.25)
            const d=.024+.098*rand()**2
            const c=pick([0x3f3532,0x61504a,0x51473d,0x897569,0x413d39,0x765745,0x333536])
            M(scab,basic,x,.003,z,d,.49*d,d*mix(.5,1.28),c,t*rand()*pi,mix(-.15,.15),mix(-.22,.22))
          }
          for(let n=0;n<9;n++){
            const x=15.91+9.6*k+n*.96
            if(rand()<.15)continue
            // Pawls with captured bolts, front and rear. Some shoes are empty.
            B(x,.011,v,.172,.03,.287,oxide(),rust)
            for(let t of sides){
              if(rand()<.09)continue
              B(x,.035,v+.086*t,.088,.028,.066,patina(),iron,.023*t,0,.08)
              R(x,.046,v+.103*t,.028,.024,leadSteel())
            }
          }
        }
      }
      if(Math.abs(i-24)<=1||pick([0,0,1])){
        for(let j=0;j<3;j++){
          if(rand()<.28&&i!==24)continue
          const x=26.85+j*8.1
          D(x,.002,s*(i===24?1.33:1.21),7.51,.099,walkway,pick([0xb89a7b,0xdac192,0xe7cfb3]))
        }
      }
    }
  }

  // Wild fennel and dried grass survived in cracks of the lifted bays.
  // Individual blades have rooted bases, bent tips and dark sheaths.
  const blade=new T.BufferGeometry()
  const xyz=[],tex=[],idx=[]
  for(let k=0;k<4;k++){
    const t=k/3,w=.5*(1-.94*t**2)
    xyz.push(-w,t-.29*t*t,t*t*.53,w,t-.29*t*t,t*t*.53)
    tex.push(0,t,1,t)
    let b=k*2
    if(k)idx.push(b-2,b-1,b,b,b-1,b+1)
  }
  blade.setAttribute('position',new T.Float32BufferAttribute(xyz,3))
  blade.setAttribute('uv',new T.Float32BufferAttribute(tex,2))
  blade.setIndex(idx);blade.computeVertexNormals()
  const stalk=new T.MeshStandardMaterial({roughness:.89,side:T.DoubleSide,map:canvasMap(64,256,(c,w,h)=>{
    const g=c.createLinearGradient(0,0,0,h)
    g.addColorStop(0,'#ead5a5');g.addColorStop(.6,'#c1bd78');g.addColorStop(1,'#5d5637')
    c.fillStyle=g;c.fillRect(0,0,w,h)
    c.fillStyle='#c89e6f';c.fillRect(30,0,3,h)
  })})
  function tuft(f,scale,n){
    const {M,D,rod}=f
    D(0,.0032,0,.9*scale,.67*scale,spill,0xa9926d)
    for(let j=0;j<n;j++){
      const w=mix(.015,.043),h=mix(.18,.67)*scale
      M(blade,stalk,mix(-.088,.088),-.012,mix(-.069,.069),w,h,h*mix(.56,1.57),pick([0xb4a584,0x9e8665,0x888564,0x8a8257,0xcbac72]),j*2.4,mix(-.27,.24))
    }
    if(n>=16){
      const x=mix(-.11,.11),z=mix(-.11,.11),h=scale*.49
      rod([0,-.006,0],[x,h,z],.009,0x746043)
      for(let k=0;k<5;k++){
        const u=x+.082*Math.cos(k*2.4),v=z+.082*Math.sin(k*2.4),y=h+mix(.073,.17)
        rod([x,h,z],[u,y,v],.005,0x8e7a50)
        M(aggregate,basic,u,y,v,.049,.025,.049,0xb6966e)
      }
    }
  }
  for(const i of [1,3,6,10,13,17,19,21,23,25,26,32,35,37,42,43,44,45,47]){
    for(let j=0;j<4;j++){
      const u=mix(19.7,51.4)
      const side=(i===23||i===35||i===47)?-1:(i===1||i===25||i===37)?1:pick(sides)
      for(let k=0;k<3;k++)tuft(frame(i,u+.31*k,side*mix(.92,1.21)),mix(.36,1.25),k?7:16)
    }
  }

  seed=beforeGravel
  // Broken boards have rounded dents along the exposed edges and open
  // channels between three bearers. The collapsed variant has loose slats.
  function pallet(f,base,broken){
    const {B}=f
    for(const v of [-.414,0,.414])B(0,base+.076,v,1.21,.116,.092,0x8b6c4b,wood)
    for(const x of [-.51,0,.51])B(x,base+.016,0,1,.032,.112,0x745238,wood,pi/2)
    for(let j=0;j<8;j++){
      const x=(j-3.5)*.151,col=pick([0xab895f,0x90735a,0x785a46,0xaf8760])
      if(broken&&j===2)continue
      const torn=broken&&(j===4||j===5)
      B(x,base+.15,torn?.143:0,torn?.732:1.03,.034,.122,col,wood,pi/2+(torn?.024:0))
      if(torn)B(x+.022,base+.143,-.236,.18,.028,.048,col,wood,1.56+mix(-.12,.12),0,.08)
      if(j%3===0)for(const s of sides)B(x,base+.168,s*.411,.016,.009,.018,soot)
    }
    if(broken){
      B(.59,base+.175,.232,1.15,.034,.114,0xa58864,wood,1.08,0,.025)
      B(-.29,base+.183,-.24,.7,.035,.093,0x8e6a47,wood,-.68,0,.071)
    }
  }
  function barrel(f,color,fallen){
    const {R,D}=f
    D(.02,.014,.02,1.44,1.24,spill)
    const can=(y,d,h,c,m=iron)=>fallen?R(y-.44,.298,0,d,h,c,m,0,-pi/2):R(0,y,0,d,h,c,m)
    can(.442,.568,.86,color,rust)
    can(.53,.572,.18,pick([0xd4b780,0x857460,0xcaa978]),metal)
    for(const y of [.015,.269,.647,.876])can(y,.598,.032,patina())
    can(.881,.53,.013,leadSteel(),iron)
    if(fallen)R(.454,.412,.13,.081,.032,soot,iron,0,-pi/2)
    else R(.12,.9,.129,.079,.033,soot)
  }
  function leadSteel(){return pick([0x817164,0x686064,0x4a4342])}
  function trolley({B,R,D,rod},color){
    D(0,.009,0,1.83,1.18,spill)
    B(0,.232,0,1.13,.073,.635,charcoal,rust)
    for(const s of sides)for(const t of sides){
      const u=.437*s,v=.244*t
      B(u,.174,v,.091,.132,.069,nickel,iron)
      R(u,.089,v,.18,.092,tire,basic,pi/2)
      R(u,.095,v+.046*t,.077,.018,nickel,iron,pi/2)
      B(s*.534,.586,t*.298,.046,.724,.049,oxide(),iron)
    }
    for(const y of [.318,.923]){
      B(0,y,0,1.101,.05,.62,color,iron)
      for(const s of sides){
        B(0,y+.047,s*.296,1.126,.08,.039,color,rust)
        B(s*.54,y+.047,0,.032,.083,.61,color,rust)
      }
    }
    B(-.162,.62,.011,.683,.52,.539,color,rust)
    for(let j=0;j<4;j++){
      const depth=j===2?.203:0
      B(-.162,.428+j*.116,-.268-depth/2,.642,.105,.053+depth,shade(color),iron)
      B(-.162,.428+j*.116,-.305-depth,.27,.019,.029,nickel)
    }
    for(const t of sides)rod([.524,.89,t*.269],[.73,1.05,t*.269],.036,patina())
    B(.73,1.05,0,.039,.042,.57,tire)
    for(let j=0;j<6;j++)B(mix(-.4,.39),.965,mix(-.21,.19),mix(.06,.24),.036,.05,pick([brass,soot,nickel]),iron,mix(-1,1))
    R(.321,.502,.09,.195,.321,patina(),rust)
    R(.304,1.102,.103,.121,.31,oxide(),iron)
  }
  function shade(c){return new T.Color(c).multiplyScalar(mix(.46,.9)).getHex()}
  function lockers({B,M,D,rod},color,n){
    const length=n*.494
    D(0,.012,-.124,length*1.7,1.77,spill)
    B(0,1.037,.03,length,1.823,.52,0x3b3331,rust)
    B(0,1.964,.027,length+.05,.049,.61,patina(),iron)
    for(const s of sides)B(s*(length*.5-.055),.093,.022,.082,.186,.486,soot,iron)
    for(let j=0;j<n;j++){
      const x=(j-(n-1)*.5)*.494,open=(j===0)
      if(open){
        B(x,1.022,-.239,.452,1.746,.022,tire)
        for(const y of [.326,1.569])B(x,y,-.283,.458,.038,.09,patina(),iron)
        B(x,1.718,-.275,.303,.211,.075,nickel,rust)
      }
      const a=open?-.83:mix(-.02,0),cs=Math.cos(a),sn=Math.sin(a)
      const door=(u,y,v,w,h,d,c,m)=>{
        const t=u+.23
        B(x-.23+t*cs-v*sn,y,-.263+t*sn+v*cs,w,h,d,c,m,-a)
      }
      for(const h of [.31,1.74])B(x-.23,h,-.249,.048,.125,.078,0x614437,iron)
      door(0,1.037,0,.473,1.785,.044,shade(color),iron)
      door(.16,1.025,-.04,.033,.167,.049,nickel,iron)
      door(0,1.46,-.026,.121,.052,.011,0xd5bc8a)
      for(let k=0;k<6;k++){
        door(0,1.581+k*.045,-.021,.274,.018,.014,soot)
        door(0,1.589+k*.045,-.027,.283,.009,.015,nickel,iron)
      }
      for(let k=0;k<7;k++){
        const h=rand()**2*.26
        door(mix(-.212,.212),.148+h*.5,-.025,mix(.012,.044),.021+h,.009,patina(),rust)
      }
    }
    if(n>2)rod([length*.5,.121,.28],[length*.5+.22,1.45,-.27],.021,soot)
  }
  // Loose axle assemblies, flanged wheels, brake drum and central boss.
  function axle({R,D,M,B},lying){
    const x=lying?.48:0
    D(x,.013,0,2.16,lying?1.8:3.4,spill)
    if(!lying){
      R(0,.518,0,.149,2.32,soot,iron,pi/2)
      R(0,.518,0,.25,.638,oxide(),rust,pi/2)
    }
    for(const s of lying?[1]:sides){
      function wheel(v,d,t,col,m=iron){
        if(lying)R(0,.071+v,0,d,t,col,m)
        else R(0,.518,s*(.75+v),d,t,col,m,pi/2)
      }
      wheel(0,.98,.122,patina(),rust)
      wheel(-.054,1.039,.036,nickel)
      wheel(.063,.851,.036,oxide(),rust)
      wheel(.072,.693,.026,soot)
      wheel(.112,.291,.187,patina(),rust)
      wheel(.218,.145,.047,nickel)
      for(let k=0;k<10;k++){
        const a=k*tau/10,v=.265*Math.sin(a),u=.265*Math.cos(a)
        if(lying)B(u,.165,v,.276,.046,.072,patina(),rust,-a)
        else B(u,.518+v,.837*s,.276,.053,.045,patina(),rust,0,0,a)
      }
    }
  }
  // Hanging loops on a discarded wooden reel. The loose end runs along
  // the floor and never crosses a protected line.
  function spool({B,R,D,M,rod}){
    D(0,.013,0,1.67,1.61,spill)
    R(0,.39,0,.64,.68,tire,basic)
    for(let j=0;j<8;j++)M(loop,basic,0,.154+.066*j,0,.643,.643,.48,j%2?tire:soot,0,pi/2)
    for(const y of [.041,.765])R(0,y,0,1.003,.086,0x9a734e,wood)
    R(0,.812,0,.142,.019,tire)
    for(let j=0;j<4;j++)R(.268*Math.cos(j*pi/2),.818,.268*Math.sin(j*pi/2),.04,.027,patina())
    let last=[.32,.16,0]
    for(let j=1;j<=28;j++){
      const a=j/28,theta=3.57*pi*a
      const p=[.32+a*2.25+.41*Math.sin(theta),.010+.146*(1-a)**14,.83*a+.61*Math.sin(theta*.93)]
      rod(last,p,.023,tire);last=p
    }
  }
  function rack({B,R,D,rod},color){
    D(0,.012,0,3.25,1.51,spill)
    for(const s of sides)for(const t of sides)B(s*1.03,1.09,t*.361,.057,2.182,.057,color,rust)
    for(const y of [.139,.718,1.319,1.92]){
      B(0,y,0,2.12,.062,.764,patina(),iron)
      B(0,y-.014,-.369,2.14,.103,.043,color,rust)
      const filled=rand()<.61
      for(let j=0;j<4;j++){
        if(rand()<.37)continue
        const x=(j-1.5)*.478
        if(filled){
          const h=mix(.163,.375)
          B(x,y+.03+h*.5,0,.43,h,.496,0xbf9869,wood,mix(-.12,.12))
          B(x,y+.036+h,-.014,.064,.014,.492,0x876443)
        }else{
          R(x,y+.21,0,.215,.361,oxide(),rust)
          R(x,y+.403,0,.227,.029,leadSteel())
        }
      }
    }
    for(const s of sides)rod([s*1.03,.15,.359],[-s*1.03,1.907,.359],.036,charcoal)
  }

  // Clusters are laid out as workstations instead of a grid of props. Group
  // centres sit either in the lifted sidings or beside a surviving track.
  // The three approach axes at 0, 24 and 36 remain open for floor skims.
  const workshops=[
    [1,26.4,.38, .12,'cart'], [47,31.6,-.34, .48,'axle'],
    [2,45.8,1.72,.04,'bench'], [3,35.0,0,.68,'store'],
    [4,29.4,-1.48,.12,'cans'],[5,44.3,-1.8,.01,'pallet'],
    [6,25.3,0,-.31,'wire'],[6,51.1,-.21,-.92,'store'],
    [9,34.5,1.51,.41,'cart'],[10,49.5,0,-.12,'axle'],
    [12,25.7,1.29,.13,'cans'],[13,43.7,.17,1.38,'bench'],
    [14,36.4,-1.32,.51,'pallet'],[16,26.1,-1.37,-.14,'wire'],
    [17,33.6,-.86,.33,'axle'],[18,47.5,-1.88,-.08,'store'],
    [21,24.3,0,-.36,'pallet'],[21,44.8,.82,1.48,'bench'],
    [22,32.7,1.7,.15,'cans'],[23,46.2,-1.91,-.07,'wire'],
    [23,23.74,.16,-.37,'cart'],[25,28.4,.24,-.19,'wire'],
    [25,43.2,1.38,-.4,'pallet'],[26,51.7,-.87,.25,'store'],
    [27,34.8,-1.54,.12,'cans'],[29,48.4,1.63,.58,'axle'],
    [31,32.2,1.59,-.15,'pallet'],[32,23.73,0,.45,'cart'],
    [32,48.1,.94,.17,'bench'],[33,32.8,-1.51,-.06,'wire'],
    [35,25.8,-.73,.17,'cans'],[35,44.4,-.31,-.4,'axle'],
    [37,30.5,.72,.21,'store'],[37,48.5,1.87,.3,'cart'],
    [39,24.2,1.22,.28,'pallet'],[40,46.7,-1.81,.07,'store'],
    [41,29.5,-.98,.18,'cart'],[42,49.2,.71,-1.19,'bench'],
    [43,33.2,-.56,.52,'wire'],[44,25.9,.28,-.23,'axle'],
    [44,48.3,.22,.29,'store'],[45,32.1,-.72,-.57,'pallet'],
    [46,44.6,-1.33,.04,'cans'],[47,23.9,-.26,.29,'pallet']
  ]
  for(const [i,d,v,turn,kind] of workshops){
    const f=frame(i,d,v,turn), nearby=(u,z,a=0)=>frame(i,d+u,v+z,turn+a)
    switch(kind){
      case 'store':
        lockers(f,worn(),rand()<.45?2:3)
        barrel(nearby(-1.54,.11),oxide(),false)
        trolley(nearby(1.69,.03,.37),worn())
        break
      case 'bench':
        rack(f,worn())
        if(i===2||i===18||i===32)barrel(nearby(-2.03,-.36),worn(),false)
        else axle(nearby(-.07,-1.46),true)
        break
      case 'cart':
        trolley(f,worn())
        barrel(nearby(-1.29,.04,.34),patina(),true)
        break
      case 'wire':
        spool(f)
        barrel(nearby(-1.31,.13,.17),worn(),false)
        break
      case 'axle':
        axle(f,false);axle(nearby(1.26,.31),true)
        break
      case 'pallet':
        pallet(f,0,false);pallet(nearby(.093,.08,.11),.166,true)
        pallet(nearby(1.6,-.065,-.27),0,true)
        break
      case 'cans':
        barrel(f,worn(),false);barrel(nearby(.81,.21),oxide(),false)
        barrel(nearby(-1.22,.16,-.8),worn(),true)
    }
  }

  // A belt-driven shop compressor sits out of service on the uphill side.
  // A hose drops from its regulator into loose coils behind the service line.
  const gauge=new T.MeshStandardMaterial({roughness:.55,map:canvasMap(256,256,(c,w,h)=>{
    c.fillStyle='#221e1a';c.fillRect(0,0,w,h)
    c.translate(128,128)
    c.fillStyle='#cdbc96';c.beginPath();c.arc(0,0,113,0,tau);c.fill()
    c.lineWidth=4
    for(let j=0;j<=30;j++){
      const a=.72*pi+j*pi*1.56/30,cs=Math.cos(a),sn=Math.sin(a),d=j%5?86:66
      c.strokeStyle=j>22?'#a43222':'#443831'
      c.beginPath();c.moveTo(cs*d,sn*d);c.lineTo(cs*102,sn*102);c.stroke()
    }
    c.strokeStyle='#292020';c.lineWidth=8;c.beginPath();c.moveTo(14,-14);c.lineTo(-63,61);c.stroke()
    dust(c,56,41,60,61,'#72462b',.62)
  })})
  const hub=new T.SphereGeometry(.5,16,10)
  const dial=new T.CircleGeometry(.5,20)
  function compressor(f,c){
    const {B,D,R,M,rod}=f
    D(.04,.003,0,2.95,2.61,spill)
    for(const s of sides){
      R(.443,.175,s*.281,.354,.091,tire,basic,pi/2)
      R(.443,.175,s*.337,.219,.034,patina(),iron,pi/2)
      R(.443,.175,s*.36,.093,.032,nickel,iron,pi/2)
      B(-.429,.112,s*.17,.089,.227,.081,oxide(),rust)
      B(-.429,.011,s*.17,.134,.026,.114,tire)
      B(.041,.234,s*.17,1.154,.069,.092,0x704025,iron)
      M(hub,rust,s*.539,.491,0,.254,.574,.574,c)
      R(s*.486,.491,0,.607,.039,oxide(),iron,0,pi/2)
      R(s*.549,.491,0,.593,.046,patina(),iron,0,pi/2)
      rod([-.479,.253,s*.19],[-.802,.98,s*.19],.029,oxide())
    }
    R(.443,.175,0,.068,.724,patina(),iron,pi/2)
    B(-.802,.98,0,.044,.046,.405,tire)
    R(0,.491,0,.579,1.104,c,rust,0,pi/2)
    R(0,.491,0,.583,.39,shade(c),iron,0,pi/2)
    B(0,.784,0,.982,.086,.338,charcoal,rust)
    R(-.269,.953,0,.31,.409,0x514745,metal,0,pi/2)
    for(let j=0;j<10;j++)R(-.413+j*.028,.953,0,.348,.011,soot,iron,0,pi/2)
    for(const s of sides){
      const x=.25+.089*s
      R(x,.961,0,.167,.294,leadSteel())
      for(let k=0;k<5;k++)R(x,1.01+k*.026,0,.175,.018,patina(),iron)
      R(x,1.138,0,.083,.069,brass)
      rod([x,1.164,0],[x,1.164,.111],.027,brass)
      rod([x,1.164,.111],[.447,1.164,.111],.027,brass)
    }
    rod([.445,1.164,.111],[.445,.712,.111],.027,brass)
    R(.452,.92,.11,.089,.105,brass)
    R(.526,.92,.11,.166,.124,tire,iron,0,pi/2)
    M(dial,gauge,.58802,.92,.11,.151,.151,1,0xffffff,pi/2)
    R(.626,.514,0,.073,.122,brass,iron,0,pi/2)
    let last=[.679,.514,0]
    for(let k=1;k<=56;k++){
      const t=k/56,flat=Math.max(0,(t-.29)/.71)
      const u=.679+Math.min(1,t/.29)*.714+flat*.51+.51*Math.sin(flat*4.88*pi)
      const v=.053*t+.385*(1-Math.cos(flat*4.88*pi))
      const y=.012+.502*Math.max(0,1-(t/.29)**2)**2
      rod(last,[u,y,v],.027,0x2f2725);last=[u,y,v]
    }
    R(last[0],.023,last[2],.049,.126,brass,iron,0,pi/2)
  }
  compressor(frame(24,31.4,1.97,.037),0x935530)
  compressor(frame(10,27,.11,1.3),0x67473a)
  compressor(frame(32,36.2,.11,-.39),0x61584c)

  // A worker's old wheel chocks, stacked brake shoes and tipped drain pan
  // break the regular rhythm of the pillars along the primary approach.
  {
    const f=frame(24,26.57,-1.979,.28)
    const {B,D,R,M}=f
    D(-.28,.003,0,2.41,1.54,spill)
    for(let j=0;j<4;j++){
      const x=-.52+j*.285
      B(x,.069,0,.253,.143,.44,patina(),wood)
      B(x,.193,.012,.217,.111,.44,0x995637,rust)
      B(x,.251,.015,.231,.026,.42,leadSteel(),iron)
      for(const t of sides)R(x,.266,t*.124,.079,.019,0x332920,iron)
    }
    R(.774,.062,-.048,.443,.129,0x674333,rust)
    R(.774,.125,-.048,.414,.014,0x1a1612,glass)
    B(-.531,.328,.053,.476,.227,.092,0x966143,wood,0,0,.32)
    for(const s of sides)B(-.484+s*.099,.348,.048,.036,.251,.118,patina(),iron,.05,0,.32)
  }

  // Windrows of slate, bent strips of iron and splintered battens on the
  // decommissioned stretches. Larger fragments sink into the dust.
  for(const i of stripped){
    for(const [dist,v] of [[20.6,-.45],[30.4,.6],[43,-.98],[47.4,-.19]]){
      const {B,D}=frame(i,dist,v,rand()*.7)
      D(0,.013,0,4.63,1.98,spill)
      for(let j=0;j<4;j++){
        const t=rand()
        B(mix(-.65,.65),.017,mix(-.44,.44),mix(1.1,3.6),mix(.041,.075),mix(.082,.154),
          t<.51?oxide():0xaa8258,t<.51?rust:wood,mix(-.45,.46),mix(-.14,.14),mix(-.046,.046))
      }
      if(rand()<.46){
        B(.62,.067,-.48,1.34,.032,.69,patina(),metal,.38,.18,.07)
        B(1.24,.051,-.68,.206,.038,.69,charcoal,rust,.38,.18,.51)
      }
    }
  }
  const cluster=(f,size,count,weed)=>{
    const {D,B}=f
    D(0,.008,0,size*2.96,size*1.91,spill)
    for(let j=0;j<count;j++){
      const u=j/count,rr=size*(.09+u*rand()),t=j*2.4+rand()
      const x=rr*Math.cos(t),z=rr*Math.sin(t)
      const m=rand(),w=(1.13-u)*mix(.085,.38),h=w*mix(.22,.47)
      if(m<.67){
        B(x,h*.41,z,w,h,w*mix(.4,.89),m<.22?oxide():fleck(),m<.22?brick:stone,t,mix(-.26,.26),mix(-.32,.32))
      }else if(m<.90){
        B(x,.005,z,w,.011,w*mix(.24,.63),pick([0xede2c4,0x84a2af,0x73695b]),glass,t,mix(-.28,.28),.16)
      }else{
        B(x,.018,z,.235,.016,.168,fleck(),cast,t,.094,.087)
        B(x+.11*Math.cos(t),.025,z-.11*Math.sin(t),.066,.011,.148,chalk,cast,t,.07,.54)
      }
    }
    if(weed)for(let j=0;j<12;j++){
      const theta=j*2.4+rand(),a=mix(.24,1.29),h=mix(.19,.68)*(1-.51*j/12)
      const edge=.5*h*Math.sin(a),c=pick([0xc49b56,0xb1945c,0x8b754e,0xaa8142,0x705b45])
      B(.125+edge*Math.sin(theta),.5*h*Math.cos(a),.11+edge*Math.cos(theta),mix(.018,.049),h,.012,c,basic,theta,a)
    }
  }
  for(let i=0;i<48;i++){
    if(i===0||i===24||i===36)continue
    const side=i===1||i===25||i===37?1:i===47||i===23||i===35?-1:pick(sides)
    cluster(frame(i,mix(21.1,24.6),side*mix(.31,1.08)),mix(.56,1.02),18,rand()<.29)
    cluster(frame(i,mix(42,48),side*mix(.61,1.84)),1.33,20,rand()<.21)
    cluster(frame(i,mix(54.6,55.4),mix(-1.91,1.93)),1.16,22,rand()<.46)
    if(i%2===0)cluster(frame(i,mix(30.9,36.4),-.71*side),1.22,24,true)
  }
  // Clusters at the sides of the three axial flight paths give a near-field
  // speed cue without touching the middle of any launch corridor.
  for(const i of [0,24,36])for(const s of sides){
    for(const d of [25.6,33.4,43,50.7])cluster(frame(i,d,s*mix(2.19,2.43),rand()*.6),.59,16,rand()<.3)
  }

  // Layer the valley skyline behind the tree cards and service sheds.
  // Both toes of this low, irregular berm sink into the distant terrain.
  // Use the original grit texture and shared materials throughout.
  {
    const pos=[],uv=[],idx=[],count=196
    for(let j=0;j<=count;j++){
      const a=tau*j/count
      const height=12.4+5.1*Math.cos(3*a-.42)+3.5*Math.sin(7*a)+
        1.2*Math.sin(15*a+.56)+1.15*Math.cos(31*a)+.57*Math.sin(83*a)
      const profile=[[121+3*Math.cos(a*9),-.72],[131+4*Math.sin(a*7),height*.32],
        [154+6*Math.cos(a*4),height*.85],[171+3*Math.cos(a*21),height],[192,-.88]]
      for(let k=0;k<profile.length;k++){
        const [d,y]=profile[k],p=pos.length/3
        pos.push(d*Math.cos(a),y,d*Math.sin(a));uv.push(7*j/count,(d+y)/37)
        if(k&&j)idx.push(p-6,p-1,p,p-6,p,p-5)
      }
    }
    const hill=new T.BufferGeometry()
    hill.setAttribute('position',new T.Float32BufferAttribute(pos,3))
    hill.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
    hill.setIndex(idx);hill.computeVertexNormals()
    put(hill,pan,0,0,0,1,1,1,0x595448)
  }

  // Axle cradles retired from service. Stand only in the peripheral
  // bays where the tracks have been lifted, off the main approaches.
  for(const [i,d,v,turn] of [[3,48.8,-1.75,.1],[13,50.1,1.46,-.13],
    [17,44.8,-1.6,.65],[42,37.5,1.35,-.19],[43,51.1,-1.2,.16]]){
    const {B,R,rod}=frame(i,d,v,turn)
    for(const s of sides){
      B(s*.96,.045,0,.35,.105,1.43,0x563e31,wood)
      for(const t of sides){
        B(s*.96,.505,t*.59,.068,.87,.084,0x76452f,rust)
        rod([s*.96,.11,t*.59],[s*.96,.68,0],.081,0x564539)
      }
      B(s*.96,.647,0,.12,.124,1.27,0x62483b,rust)
      B(0,.24,s*.59,1.99,.125,.069,0x58493b,iron)
    }
    const count=i===13?2:3
    for(let k=0;k<count;k++){
      const v=(k-1)*.35
      R(.069*Math.cos(k+i),.829,v,.246,2.68,0x735442,rust,0,pi/2)
      for(const s of sides){
        R(s*.749,.829,v,.327,.118,0x423631,iron,0,pi/2)
        R(s*1.029,.829,v,.247,.118,nickel,iron,0,pi/2)
      }
    }
  }

  // Surviving stretches of the overhead line are beyond the practice
  // boundary. The mast feet sit in concrete, the wire sags between arms.
  for(const bays of [[-2.4,-.42,1.56,3.5],[21.9,23.7,25.2,27.1],[32.5,34.3,36.1,38.2]]){
    let last=null
    for(const i of bays){
      const {B,R,rod,p}=frame(i,81.4)
      B(0,.35,0,.77,.82,.76,0x877d6d,cast)
      for(const side of sides)B(side*.17,4.65,0,.068,8.13,.151,charcoal,iron)
      for(let j=0;j<13;j++)rod([j%2?-.17:.17,.73+j*.6,0],[j%2?.17:-.17,1.33+j*.6,0],.059,0x514236)
      B(-1.4,6.89,0,3.48,.093,.114,0x795641,rust)
      rod([.12,8.47,0],[-2.89,6.89,0],.044,0x53372a)
      R(-2.71,6.68,0,.088,.46,0x51483d)
      for(let k=0;k<4;k++)R(-2.71,6.57+k*.062,0,.177,.037,0xa19070)
      const end=p(-2.71,6.46,0)
      if(last){
        let from=last
        for(let j=1;j<=8;j++){
          const t=j/8,to=last.map((v,k)=>v+(end[k]-v)*t)
          to[1]-=1.26*t*(1-t)
          beam(from,to,.029,0x35302c);from=to
        }
      }
      last=end
    }
  }
}
