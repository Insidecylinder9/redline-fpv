import * as T from 'three'

// Each stroke is a separate pass of the nozzle. The local coordinates leave
// room for overhanging crossbars and the base of the next letter to overlap.
const lettering={
  R:[[6,126,13,8,69,2,89,25,67,53,14,67,50,66,104,122]],
  I:[[3,13,89,1],[44,12,41,118],[2,124,84,108]],
  S:[[97,12,65,4,8,29,16,49,85,75,82,97,23,124,3,112]],
  E:[[91,2,14,12,6,117,101,101],[9,68,72,53]],
  V:[[-7,-4,31,128,103,1]],
  O:[[11,96,21,26,64,1,95,33,78,101,32,119,10,97]],
  D:[[5,126,14,2,70,12,97,54,75,102,8,124]],
  F:[[8,131,16,14,100,-1],[14,68,83,56]],
  T:[[-9,7,109,1],[54,6,38,129]],
  L:[[22,1,8,127,102,106]],
  A:[[-7,132,51,-1,94,120],[-5,92,109,73]]
}
function stroke(c,points,color,width){
  c.strokeStyle=color;c.lineWidth=width;c.beginPath();c.moveTo(points[0],points[1])
  for(let i=2;i<points.length;i+=2)c.lineTo(points[i],points[i+1])
  c.stroke()
}

function spray(c,word,light,mid,base,random){
  c.lineJoin='round';c.lineCap='round'
  const ink='#211b28'
  // Clouds of overspray, quick secondary strokes and rivulets below the fill.
  for(let i=0;i<160;i++){
    const x=110+random()*556,y=85+random()*119
    c.fillStyle=i%3?base+'79':ink+'57'
    c.beginPath();c.arc(x,y,6+random()*41,0,Math.PI*2);c.fill()
    c.fillRect(x,y,random()*3,random()**2*99)
  }
  for(let i=0;i<1500;i++){
    c.fillStyle=i%2?mid+'92':ink+'88'
    c.fillRect(48+random()*659,26+random()*226,1+random()*4,1+random()*4)
  }
  stroke(c,[183,174,54,203,119,164,56,128,164,146],light,5)
  stroke(c,[528,91,716,39,639,96,703,88,619,143],ink,12)
  stroke(c,[187,202,612,163,304,235,617,199],ink,20)
  stroke(c,[184,201,612,162,304,234,617,198],mid,7)
  const shapes=Array.from(word,(letter,i)=>({
    paths:lettering[letter],x:174+i*115,y:83-i*7+random()*17,lean:random()*.42-.17
  }))
  for(const [dx,dy,width,color] of [[7,10,65,light],[8,10,57,ink],[0,0,49,ink],[0,0,31,base],[-1,-5,25,mid],[-6,-12,5,light]]){
    for(const {paths,x,y,lean} of shapes){
      c.save();c.translate(x+dx,y+dy);c.transform(1,-.055,lean-.26,.97,0,0)
      for(const p of paths)stroke(c,p,color,width)
      c.restore()
    }
  }
  stroke(c,[97,89,74,51,104,64,110,38,123,69,158,49,140,81,97,89],mid,6)
  // Pitted substrate shows through the color. Leave the interior slightly
  // translucent so corrugation, aggregate and ambient shadows remain visible.
  c.globalCompositeOperation='destination-out'
  for(let i=0;i<6100;i++){
    c.fillStyle=i%6?'#0007':'#000e'
    c.fillRect(random()*768,random()*288,random()*6,.5+random()*3)
  }
  for(let i=0;i<50;i++)c.fillRect(random()*768,random()*234,1+random()*4,random()*52)
  c.globalCompositeOperation='source-over'
}

function runoff(c,w,h,random){
  for(let i=0;i<32;i++){
    const x=random()*w,l=(.08+random()**2*.89)*h
    for(let j=0;j<24;j++){
      c.fillStyle=j%3?'rgba(32,22,12,.105)':'rgba(132,51,20,.15)'
      c.fillRect(x+(random()+random()-1)*w*.043,0,1+random()*3,l*random())
    }
  }
}

function tussock(random){
  // Bent blades with lighter tips. Every clump shares one geometry and material.
  const verts=[],colors=[]
  for(let i=0;i<15;i++){
    const angle=random()*6.283,dx=Math.cos(angle),dz=Math.sin(angle)
    const d=random()*.19,h=.14+random()*.38,r=.012+random()*.018
    const stem=[dx*d,0,dz*d],mid=[dx*d*1.42,h*.54,dz*d*1.42]
    const tip=[dx*d*2.21,h,dz*d*2.21]
    const edge=([x,y,z],f)=>[x+dz*f,y,z-dx*f]
    const a=edge(stem,r),b=edge(stem,-r),c=edge(mid,r*.44),e=edge(mid,-r*.44)
    verts.push(...a,...b,...c,...b,...e,...c,...c,...e,...tip)
    for(const f of [.15,.15,.63,.15,.63,.63,.63,.63,1])colors.push(f,f,f)
  }
  const geo=new T.BufferGeometry()
  geo.setAttribute('position',new T.Float32BufferAttribute(verts,3))
  geo.setAttribute('color',new T.Float32BufferAttribute(colors,3))
  geo.computeVertexNormals()
  return geo
}

export function patina({canvasMap,sign,box,block,cylinder,floor,tile,basic,solids,put,solid}){
  const pi=Math.PI
  // This independent sequence keeps the scenery and line markers stable.
  let seed=84363
  const random=()=> (seed=seed*16807%2147483647)/2147483647
  const decal=(map,opacity=.81)=>new T.MeshLambertMaterial({
    map,transparent:true,depthWrite:false,opacity,polygonOffset:true,polygonOffsetFactor:-1,polygonOffsetUnits:-2
  })
  const tag=(...args)=>decal(canvasMap(768,288,c=>spray(c,...args,random)))
  const tags=[
    tag('LOST','#fed7bd','#dc8056','#8e2b47'),
    tag('RISE','#d4dded','#709bc1','#473c76'),
    tag('VOID','#fff5e9','#aa91c6','#814457'),
    tag('RAFT','#fff6cc','#dfad4d','#ae492c')
  ]
  const leak=decal(canvasMap(512,256,(c,w,h)=>runoff(c,w,h,random)),.75)
  // Rust leaches from the top band over the galvanized curved walls.
  const wrap=new T.CylinderGeometry(3.865,3.865,1,32,1,true)
  const streaks=decal(canvasMap(1024,512,(c,w,h)=>runoff(c,w,h,random)),.78)
  for(const [x,z,h] of [[23,-25,18],[32,-25,15],[-22,2,22],[-31,2,22],[-40,2,22],[65,53,16],[75,53,13]]){
    put(wrap,streaks,x,h-6.15,z,1,7.3,1,0xffffff,0,pi/8*Math.floor(random()*16),0,false)
  }
  const scrap=tile('rust',3,1),wall=tile('crack',2,1)
  for(const [x,z,n] of [[17,0,4],[-46,-39,3],[68,-66,2]]){
    for(let j=0;j<n;j++){
      const y=4.7*j
      for(const k of [0,1,2]){
        for(let d=0;d<3;d++){
          const xx=x+k*6+(d-1)*.16
          const ht=.25+random()*1.5
          box(xx,y+4.7+ht*.5,z,.033,ht,.036,0x402a20)
        }
      }
      for(const s of [-1,1]){
        sign(x+4.5,y+4.46,z+6+s*6.515,9.96,.35,leak,s===-1?pi:0)
        for(const u of [0,6])sign(x+u,y+3.18,z+6+s*6.27,.52,2.15,leak,s===-1?pi:0)
      }
      // Remnants of the exterior wall leave one half of each deck open.
      const offset=j%2?3:9
      const x0=x+offset
      block(x0,y+.64,z+12,5.55,1.27,.24,0xa99789,wall)
      if(j%3===0)sign(x0,y+.66,z+12.131,4.16,1.18,tags[(j+n+1)%4])
      if(j%2===0){
        block(x+3,y+1.68,z,5.7,3.35,.28,0xaa9882,wall)
        sign(x+3,y+1.5,z+.153,5.5,2.05,tags[(j/2+n)%4])
        block(x+17.9,y+1.1,z+2.9,.18,2.2,5.44,0xc28459,scrap)
      }
    }
  }
  for(const [x,z] of [[0,-18],[-31,40],[70,23]]){
    for(let j=-1;j<=1;j++)for(const s of [-1,1]){
      if(j!==s)sign(x+7.835*s,1.27,z+j*7,5.9,2.26,tags[(j+2+s+4)%4],-s*pi/2)
      sign(x+7.88*s,4.2,z+j*7.4,7.36,2.34,leak,-s*pi/2)
    }
  }
  for(const [i,x,z] of [[0,-12,7],[1,-19,7],[2,-15,12],[3,-3,-61],[1,4,-61],[0,9,35],[1,24,35],[0,42,-7]]){
    if(i!==0)sign(x,1.3,z+1.27,5.74,2.27,tags[i])
  }
  // The pipe centre lines stay in the same lanes. Split the corner proxy so
  // an approach under the curved elbow can graze its concave side.
  const barrel=new T.CylinderGeometry(.5,.5,1,16)
  const bolt=new T.CylinderGeometry(.5,.5,1,6)
  const elbow=new T.TorusGeometry(.45,.21,16,8,pi/2)
  const collar=0x51403a
  for(const [x,z,length] of [[-12,-26,20],[12,5,16],[62,26,22],[-54,34,22],[-54,-36,26]]){
    for(let i=0;i<2;i++){
      const xx=x+i*.86,span=length-.9
      const pipe=i===0?0xd9af87:0xe6d9c7
      solid(xx,2.8,z,.42,.42,span)
      put(barrel,scrap,xx,2.8,z,.42,span,.42,pipe,pi/2)
      for(let j=-length/2+1;j<length/2;j+=2){
        for(const t of [-1,1])put(barrel,basic,xx,2.8,z+j+.042*t,.52,.055,.52,collar,pi/2)
        for(let k=0;k<6;k++){
          const a=pi*k/3
          put(bolt,basic,xx+.235*Math.cos(a),2.8+.235*Math.sin(a),z+j,.035,.17,.035,0x65554c,pi/2,0,0,false)
        }
      }
      for(const s of [-1,1]){
        const end=z+s*length/2
        solid(xx,1.175,end,.42,2.35,.42,true)
        cylinder(xx,1.175,end,.21,2.35,pipe,scrap)
        for(let h=.25;h<2.35;h+=.98)cylinder(xx,h,end,.268,.087,collar)
        put(elbow,scrap,xx,2.35,end-s*.45,1,1,1,pipe,0,-s*pi/2)
        solid(xx,2.5,end-s*.065,.42,.5,.5)
        solid(xx,2.72,end-s*.245,.42,.46,.65)
      }
    }
  }
  // Rotated members often have broad, mostly empty bounds near the ground.
  // Only bake occlusion where an upright post or plinth meets the floor.
  const fixed=solids.filter(b=>b.y0<=.4&&!b.axes&&Number.isFinite(b.rx+b.rz))
  const brush=tussock(random)
  const straw=new T.MeshLambertMaterial({vertexColors:true,side:T.DoubleSide})
  const grass=(x,z,size)=>{
    put(brush,straw,x,.014,z,size,size,size,random()>.48?0xc89b5d:0x988163,0,random()*6.28,0,false)
  }
  // Weathered hardstanding and ambient occlusion baked below the static structures.
  const grime=decal(canvasMap(2048,2048,(c,w,h)=>{
    const scale=w/250
    function stain(x,z,rx,rz){
      c.save()
      c.translate(w/2+x*scale,h/2+z*scale)
      c.rotate(random()*pi)
      c.scale(scale*rx,scale*rz)
      const tint=c.createRadialGradient(0,0,.035,0,0,1)
      tint.addColorStop(0,'#241b1788');tint.addColorStop(.66,'#22181635');tint.addColorStop(1,'#211c1800')
      c.fillStyle=tint;c.fillRect(-1,-1,2,2)
      c.restore()
    }
    for(const b of fixed){
      const x=w/2+b.x*scale,z=h/2+b.z*scale
      for(const d of [8,5,3,2,1,0]){
        c.fillStyle='rgba(18,13,11,'+(d>=5?.032:.127)+')'
        const rx=Math.max(.4,(b.rx-.16)*scale)+d,rz=Math.max(.4,(b.rz-.16)*scale)+d
        if(b.round){c.beginPath();c.arc(x,z,rx,0,pi*2);c.fill()}
        else c.fillRect(x-rx,z-rz,rx*2,rz*2)
      }
      if(random()>.45)stain(b.x+b.rx,b.z,.4+random(),.3+random()*.9)
    }
    for(let i=0;i<120;i++){
      const x=random()*149-61,z=random()*128-64
      stain(x,z,1+random()*3,.8+random())
      for(let j=0;j<5;j++)stain(x+random()*2,z+random()*2,.2+random(),.1+random()*.4)
    }
    // Paired fading wheel scuffs around the loading apron. Concentrate
    // stronger rubber marks near the shed mouths and turning areas.
    for(const [x,z,r,start,end] of [[11,11,12,2.27,3.75],[-18,19,17,-.21,1.32],[4,-38,7,.35,3.1],[53,-39,13,-2.23,.14],[-39,12,11,.62,2.1],[39,14,13,0,1.9]]){
      for(const tire of [-1,1])for(let j=0;j<7;j++){
        c.lineWidth=.6+random()*1.3
        c.strokeStyle='rgba(30,22,18,.105)'
        c.beginPath()
        c.arc(w/2+x*scale,h/2+z*scale,(r+tire*.87+random()*.24)*scale,start+.21*random(),end-.21*random())
        c.stroke()
      }
    }
    for(let i=0;i<180;i++){
      c.strokeStyle='rgba(18,11,8,.47)';c.lineWidth=.32+random()*.61
      let x=random()*w,y=random()*h
      c.beginPath();c.moveTo(x,y)
      for(let j=0;j<23;j++){
        x+=random()*10-4;y+=random()*9-6
        c.lineTo(x,y)
        if(random()<.08){
          c.lineTo(x+random()*23-12,y-random()*11)
          c.moveTo(x,y)
        }
      }
      c.stroke()
    }
  }),.74)
  floor(0,0,250,250,grime,0xffffff,.051)
  const debris=tile('crack',.25,.25)
  const chunk=new T.OctahedronGeometry(.5,0)
  // Flakes of spalled concrete and brick, with soft occlusion already on
  // the asphalt. Leave the main floor clear of tall decorative fragments.
  for(let i=0;i<565&&fixed.length;i++){
    const b=fixed[Math.floor(random()*fixed.length)]
    const s=random()>.5?1:-1
    const x=b.x+s*(b.rx+.04+random()**2*.35),z=b.z+(random()-.5)*(2*b.rz+.39)
    if(i%3===0)for(let j=0;j<3;j++)grass(x+random()*.48,z+random()*.45,.29+random()*.78)
    for(let k=0;k<5;k++){
      const r=.042+random()**2*.18
      put(chunk,debris,x+(random()-.5)*.72,r*.21+.024,z+(random()-.5)*.88,
        r,r*(.24+random()*.42),r*.84,[0xa48b76,0xc3b6a8,0xa65536,0x77655c][k%4],
        random(),random()*6.28,random(),false)
    }
  }
  for(const [x,z,span,alongX] of [[-46,71,128,true],[-46,-71,128,true],[85,-66,129,false],[-113,-44,88,false]]){
    for(let i=0;i<68;i++){
      const t=random()*span
      for(let j=0;j<3;j++)grass(x+(alongX?t:0)+random(),z+(alongX?0:t)+random(),.54+random()*.8)
    }
  }
}

export function wallArt(canvasMap,random){
  const words=[
    ['LOST','#ffe4cd','#ed7054','#8e2b47'],['RISE','#d4dded','#709bc1','#473c76'],
    ['VOID','#fff5e9','#aa91c6','#814457'],['RAFT','#fff6cc','#dfad4d','#ae492c'],
    ['VOLT','#ffdef1','#ef5094','#813561'],['SALT','#fff7da','#51b2ca','#43449e'],
    ['FALL','#fff4d8','#f5834e','#961b38'],['RIFT','#b9e7ff','#d7d7d6','#4b5365']
  ]
  const cache=[]
  return i=>{
    i=Math.abs(i|0)%16
    return cache[i]??=new T.MeshLambertMaterial({
      map:canvasMap(768,288,c=>i<8?spray(c,...words[i],random):mural(c,i-8,random)),transparent:true,opacity:.88,
      polygonOffset:true,polygonOffsetFactor:-1,polygonOffsetUnits:-2,depthWrite:false,side:T.DoubleSide
    })
  }
}

// Original wall paintings. Use different silhouettes and loose paint behind
// each image, so a panel can be applied without a rectangular sticker edge.
function mural(c,i,rnd){
  const ink='#1e1528',paper='#fff4ce'
  const [base,light,accent]=[
    ['#a22251','#f5683e','#ffc232'],['#303890','#23a8cc','#ff6995'],
    ['#863256','#ef3869','#fabb4a'],['#ab3723','#ff9136','#fff8ca'],
    ['#0c536e','#62cdee','#f16a30'],['#5e3078','#b271cf','#fff36c'],
    ['#1d367e','#5876c5','#fb5996'],['#ab2334','#f85f33','#5bdeea']
  ][i]
  c.lineCap='round';c.lineJoin='round'
  function path(col,points,border=0){
    c.beginPath();c.moveTo(points[0],points[1])
    for(let j=2;j<points.length;j+=2)c.lineTo(points[j],points[j+1])
    c.closePath();c.fillStyle=col;c.fill()
    if(border){c.strokeStyle=ink;c.lineWidth=border;c.stroke()}
  }
  function dot(x,y,r,col){
    c.fillStyle=col;c.beginPath();c.arc(x,y,r,0,Math.PI*2);c.fill()
  }
  for(let j=0;j<160;j++){
    const x=rnd()*600+84,y=146+(rnd()-.5)*122
    const col=j<98?ink:base
    dot(x,y,6+rnd()*42,col)
    if(j%3===0){c.fillStyle=col;c.fillRect(x,y,1+rnd()*5,Math.min(278-y,rnd()*133))}
  }
  for(let j=0;j<41;j++){
    const x=75+rnd()*622,y=60+171*rnd()
    stroke(c,[x-42,y+18,x+34,y-24],j%3?light:accent,1+rnd()*12)
  }
  const mirror=fn=>{
    for(const dir of [-1,1]){
      c.save();c.translate(384,0);c.scale(dir,1);fn();c.restore()
    }
  }
  if(i%4===0){
    // Winged iris.
    mirror(()=>{
      for(let k=0;k<4;k++){
        let edge=349-k*33,y=39+k*52
        path(k%2?light:paper,[68,98,edge,y,edge-56,y+46,103,205],9)
      }
    })
    path(paper,[178,141,285,74,390,51,490,76,592,137,478,199,385,229,264,191],15)
    for(const [r,col] of [[95,ink],[81,accent],[65,base],[57,light],[41,ink]])dot(386,138,r,col)
    dot(361,108,19,paper);dot(403,168,7,paper)
    stroke(c,[166,118,283,54,408,25],paper,6)
  }else if(i%4===1){
    // Broken sun, layers of mountains and a single bright winding river.
    dot(410,130,118,ink);dot(410,130,110,accent)
    for(let j=0;j<6;j++){c.fillStyle=base;c.fillRect(299,99+15*j,226,2+j*1.5)}
    path(light,[70,182,213,71,303,162,349,120,447,182,566,66,712,193,561,219,274,231],12)
    path(paper,[130,144,213,71,265,122,206,101,215,122,181,116])
    path(paper,[486,147,566,66,642,135,549,102,557,125])
    path(base,[110,220,215,136,322,183,398,157,452,185,576,135,688,206,547,222,275,249],9)
    path(accent,[366,164,439,193,387,208,535,249,389,252,323,206,404,190])
  }else if(i%4===2){
    // A fox mask with lightning-like ears.
    mirror(()=>{
      path(light,[0,81,128,22,118,107,209,73,136,159,215,169,0,255],14)
      path(ink,[8,172,145,108,112,172,39,192])
      path(paper,[36,173,115,130,90,163])
      path(base,[12,123,103,52,90,103,61,87])
      path(paper,[0,201,128,184,0,253])
      path(ink,[0,193,33,198,0,225])
      stroke(c,[184,120,289,69,220,129,314,124],paper,12)
    })
  }else{
    // Graphic thundercloud. Stacked outlines soften the edge of the silhouette.
    for(const [extra,col] of [[19,paper],[12,ink],[0,light]]){
      for(const [x,y,r] of [[198,139,49],[266,115,72],[363,105,82],[461,119,72],[540,143,53]])dot(x,y,r+extra,col)
    }
    for(const x of [220,541]){
      stroke(c,[x,177,x-68,239],ink,22)
      stroke(c,[x,177,x-68,239],accent,10)
    }
    path(accent,[385,57,290,168,353,159,275,272,477,123,405,125,478,54],11)
    stroke(c,[397,68,326,142,373,140],paper,7)
    stroke(c,[223,98,249,77,289,72],paper,11)
  }
  for(let n=0;n<1600;n++){
    c.fillStyle=n%3?ink:paper
    c.fillRect(rnd()*741+10,rnd()*240+22,1+rnd()*2,1+rnd()*3)
  }
  c.globalCompositeOperation='destination-out'
  c.fillStyle='#000a'
  for(let n=0;n<4400;n++)c.fillRect(rnd()*768,rnd()*288,rnd()*6,rnd()*4)
  for(let n=0;n<50;n++)c.fillRect(rnd()*768,rnd()*288,1+rnd()*2,rnd()*75)
  c.globalCompositeOperation='source-over'
}
