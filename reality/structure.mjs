import * as T from 'three'

// Interpretive geometry from Grigny's heritage entry IA69001604 and the
// Deambulations Photographiques Badan gallery. All surfaces are generated.
// Tangential local +Z points toward the next track. Support lines sit between
// the tracks, and the inner trusses span two sectors of the apron each.
export function structure(kit){
  const {box,beam,put,sign,basic,slab,metal,rust,iron,glass,tile,canvasMap}=kit
  const pi=Math.PI,tau=2*pi,N=48,A=tau/N,both=[-1,1]
  const center=17.5,outer=39.5
  let seed=227819
  const rand=()=> (seed=seed*16807%2147483647)/2147483647
  const pick=a=>a[Math.floor(rand()*a.length)]
  const carbon=0x242022,steel=0x665c52,ash=0x86786a,red=0x9e5137,tar=0x413a34
  const ochre=0xe6a828,ivory=0xe4d9bf
  const dark=()=>pick([0x45382f,0x514740,0x554943,0x715f55,0x75645a,0x584639])
  const roofing=tile('metal',1,1,{roughness:.94,metalness:.26})
  const concrete=tile('concrete',1,1)
  const paint=tile('broken',1,1)
  const chalk=()=>pick([0xd6c8b7,0xcbbfb0,0xc1b09f,0xe7dac6])
  function point(a,r,y,z=0){
    return [r*Math.cos(a)-z*Math.sin(a),y,r*Math.sin(a)+z*Math.cos(a)]
  }
  const run=(a,r,y,t,w,h,d,color,mat=basic,rz=0)=>box(...point(a,r,y,t),w,h,d,color,mat,-a,0,rz)
  // Set the wide face into the local vertical plane for built-up steelwork.
  function along(a,x,y,u,v,w,d,color,mat=iron,t=0){
    run(a,(x+u)/2,(y+v)/2,t,Math.hypot(u-x,v-y),w,d,color,mat,Math.atan2(v-y,u-x))
  }
  function girder(a,x,y,u,v,h,color){
    along(a,x,y,u,v,h,.053,color,metal)
    for(const s of both)along(a,x,y+s*h/2,u,v+s*h/2,.039,.235,steel,iron)
  }
  const rod=new T.CylinderGeometry(1,1,1,12)
  const pipe=(a,r,y,t,rad,h,color,mat=iron)=>put(rod,mat,...point(a,r,y,t),rad,h,rad,color)
  const roofY=r=>r<=center?17.62-.237*r:13.4725-.133*(r-center)
  const tieY=r=>r<=center?11.04+.084*(center-r):11.04-.127*(r-center)
  const arch=(r,k)=>8.78+.22*(r-outer)/(57-outer)+1.06*(1-k*k)
  // Purpose-built tapering sheets. End and edge faces keep daylight out of
  // panel seams. Split into planar strips for the old barrel-vaulted edge.
  function skin(a,half,r0,r1,t0,t1,barrel,mat,color,n=1){
    const vv=[],uv=[],indices=[]
    function face(a,b,c,d){
      const id=vv.length/3
      const w=Math.hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2])/3
      const h=Math.hypot(c[0]-b[0],c[1]-b[1],c[2]-b[2])/3
      vv.push(...a,...b,...c,...d)
      uv.push(0,0,w,0,w,h,0,h)
      indices.push(id,id+1,id+2,id,id+2,id+3)
    }
    const middle=(r0+r1)/2
    const pt=(r,t,dy)=>[r*Math.cos(half)-middle,(barrel?arch(r,t):roofY(r))+dy,r*t*Math.sin(half)]
    for(let j=0;j<n;j++){
      const left=t0+(t1-t0)*j/n, right=t0+(t1-t0)*(j+1)/n
      const A=pt(r0,left,0),B=pt(r1,left,0),C=pt(r1,right,0),D=pt(r0,right,0)
      const a=pt(r0,left,-.115),b=pt(r1,left,-.115),c=pt(r1,right,-.115),d=pt(r0,right,-.115)
      face(A,D,C,B);face(a,b,c,d);face(A,a,d,D);face(B,C,c,b)
      if(!j)face(A,B,b,a)
      if(j===n-1)face(D,d,c,C)
    }
    const mesh=new T.BufferGeometry()
    mesh.setAttribute('position',new T.Float32BufferAttribute(vv,3))
    mesh.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
    mesh.setIndex(indices);mesh.computeVertexNormals()
    put(mesh,mat,...point(a,middle,0),1,1,1,color,0,-a)
  }
  function strip(a,half,r0,r1,barrel,broken){
    // A battered coaming seats a variable number of surviving steel mullions.
    const h=(r,k)=>(barrel?arch(r,k):roofY(r))+.021
    const edge=(r,k)=>point(a,r*Math.cos(half),h(r,k),r*Math.sin(half)*k)
    const cut=broken?.96:.78
    for(const s of both){
      if(!broken)skin(a,half,r0,r1,s<0?-1:cut,s<0?-cut:1,barrel,barrel?concrete:roofing,dark())
      beam(edge(r0,s*cut),edge(r1,s*cut),.098,steel)
    }
    const pieces=barrel?4:2
    for(const r of [r0,r1])for(let j=0;j<pieces;j++)
      beam(edge(r,-1+2*j/pieces),edge(r,-1+(2*j+2)/pieces),.095,tar)
    if(broken)return
    const divs=barrel?4:r1<15?2:3
    for(let k=0;k<divs;k++){
      const lo=-cut+2*cut*k/divs,hi=lo+2*cut/divs
      if(k>0&&rand()>.085)beam(edge(r0,lo),edge(r1,lo),.049,ash)
      // Most glazing is gone. Small remnants over one end of the opening.
      if(rand()<.29){
        const end=rand()<.5?r1:r0
        const across=Math.min(.85,(r1-r0)*(.15+.38*rand()))
        const x0=end===r1?r1-across:r0,x1=end===r1?r1:r0+across
        skin(a,half,x0,x1,lo,hi,barrel,glass,pick([0xc1ad8a,0x939eaa,0xc0bdaf]))
        const l=end===r1?x0:x1
        beam(edge(l,lo),edge(l,hi),.045,tar)
      }
    }
    if(!barrel&&rand()>.37)beam(edge(r0,-cut),edge(r1,cut),.022,steel)
  }
  function cover(i,inner){
    const a=inner?(i*2+1.5)*A:i*A,half=inner?A:A/2
    const holes=inner?[[2.48,7.24],[10.16,13.96],[17.63]]:[[17.43,20.5],[23.7,27.9],[31.2,34.3],[37.4,39.6]]
    for(let j=0;j<holes.length;j++){
      const [x,y]=holes[j]
      if(y)skin(a,half,x,y,-1,1,false,roofing,pick([0xb19d86,0xa79f91,0xa29380,0x9b9387,0x918573]))
      if(!y||j===holes.length-1)continue
      const end=holes[j+1][0]
      strip(a,half,y,end,false,(i*3+j*7)%13===2)
    }
    if(inner)return
    const lost=i===19||i===20||i===5||i===34
    const outerPaint=chalk()
    skin(a,half,39.52,44.8,-1,1,true,concrete,outerPaint,6)
    if(lost||i%4===2){
      strip(a,half,44.8,49.2,true,lost)
    }else skin(a,half,44.8,49.2,-1,1,true,concrete,outerPaint,6)
    skin(a,half,49.2,57.06,-1,1,true,concrete,outerPaint,6)
    // Annual roof repairs leave patches of discoloured concrete at the edge.
    for(const r of [39.55,49.25,56.95]){
      const at=k=>point(a,r*Math.cos(half),arch(r,k)-.15,r*k*Math.sin(half))
      for(let j=0;j<6;j++)beam(at(j/3-1),at((j+1)/3-1),.17,steel)
    }
    for(const r of [40.1,49.3]){
      if(i%5===2)continue
      const dx=r*Math.cos(half)
      for(const y of [8.27,8.52])run(a,dx,y,0,.25,.052,2*r*Math.sin(half),steel,metal)
      run(a,dx,8.4,0,.078,.22,2*r*Math.sin(half),dark(),iron)
    }
  }
  for(let i=0;i<N/2;i++)cover(i,true)
  for(let i=0;i<N;i++)cover(i,false)

  // Shared peeling paint, accumulated coal grime and one-stroke tags on the
  // lower faces. These marks are new, unrelated to actual artists' signatures.
  function weather(index){
    return new T.MeshStandardMaterial({map:canvasMap(128,768,(ctx,w,h)=>{
      const gradient=ctx.createLinearGradient(0,0,0,h)
      gradient.addColorStop(0,'#2d2113a8');gradient.addColorStop(.18,'#331f0d1e')
      gradient.addColorStop(.8,'#67391323');gradient.addColorStop(1,'#271c17de')
      ctx.fillStyle=gradient;ctx.fillRect(0,0,w,h)
      for(let i=0;i<156;i++){
        ctx.fillStyle=pick(['#2b1f1557','#7731173d','#c985492d','#381b1123'])
        ctx.fillRect(w*rand(),pick([0,h])-h*rand()*.23,2+5*rand(),h*rand()**4)
      }
      if(index){
        const dx=rand()*22,y=146+rand()*219
        ctx.lineJoin='round';ctx.lineCap='round'
        for(const [j,color,width] of [[5,'#1a1324',16],[0,index%2?'#80c4cb':'#f75e20',8]]){
          ctx.beginPath();ctx.strokeStyle=color;ctx.lineWidth=width
          ctx.moveTo(12+dx,y+13+j)
          ctx.bezierCurveTo(206,y+j-160,-88,y+j+226,107,y+j+87)
          ctx.lineTo(54,y+j+22);ctx.lineTo(34,y+j+183)
          ctx.lineTo(107,y+j+153);ctx.lineTo(17,y+j+220)
          ctx.stroke();ctx.beginPath();ctx.moveTo(14,y+j+254);ctx.lineTo(112,y+j+214);ctx.stroke()
        }
      }
      ctx.globalCompositeOperation='destination-out'
      for(let i=0;i<2400;i++){ctx.fillStyle=i%3?'#0009':'#000e';ctx.fillRect(w*rand(),h*rand(),1+rand()*5,1+rand()*7)}
      ctx.globalCompositeOperation='source-over'
    }),transparent:true,depthWrite:false,roughness:.92})
  }
  const patina=[0,1,2,3].map(weather)
  const stained=(a,r,y,w,h,mat,normal)=>{
    const [x,Y,z]=point(a,r,y)
    sign(x+.005*Math.cos(normal),Y,z+.005*Math.sin(normal),w,h,mat,pi/2-normal)
  }
  function post(i,a,r,core){
    const high=core?roofY(r)-.19:8.65, seam=core?2.36:2.95,foot=core?.38:.45
    const paintColor=core?pick([ochre,0xd8902a,0xe6ab39]):chalk()
    // Built-up stops, base plates and opposing I flanges.
    run(a,r,.119,0,foot+.24,.32,foot+.21,dark(),slab)
    run(a,r,.307,0,foot+.195,.065,foot+.178,red,rust)
    for(const d of both)for(const k of both)
      pipe(a,r+d*(foot*.5+.04),.365,k*(foot*.5),.031,.086,steel)
    const col=core?dark():pick([0x454344,0x625b54,0x4a423e])
    for(const [bottom,top,color,mat] of [[.31,seam,paintColor,paint],[seam,high,col,iron]]){
      const Y=(bottom+top)/2,H=top-bottom
      run(a,r,Y,0,foot-.045,H,foot-.08,color,mat)
      for(const k of both)run(a,r+k*(foot*.5-.017),Y,0,.039,H,foot,color,mat)
    }
    for(const side of both){
      stained(a,r+side*foot/2,seam/2+.16,foot,seam-.32,pick(patina),side===1?a:a+pi)
      for(const d of [.23,2.38,5.2,7.2]){
        run(a,r+side*(foot/2+.005),d,0,.02,.076,foot*.94,side>0?tar:dark(),iron)
      }
    }
    if(core){
      // Branching steel knees, yellow foot and circular ties shaped like the
      // surviving Y posts in the turntable photographs.
      run(a,r,1.08,0,foot+.022,.182,foot+.02,red,rust)
      along(a,r,2.2,r-.68,5.05,.18,.24,steel)
      along(a,r-.68,5.05,r-3,9.64,.164,.213,ash)
      along(a,r-3,9.64,r-3.78,tieY(r-3.78),.16,.219,steel)
      along(a,r,5.15,r-.68,5.05,.146,.19,steel)
      along(a,r,5.18,r+4.65,tieY(r+4.65),.18,.19,steel)
      along(a,r-.08,2,r-.37,3.70,.172,.254,ochre,paint)
      run(a,r-.57,4.73,0,.29,.39,.304,tar,iron)
      run(a,r,tieY(r),0,.74,.48,.41,ash,metal)
    }else{
      run(a,r,7.71,0,.58,.32,.55,steel,iron)
      for(const d of both)along(a,r,6.53,r+d*1.7,8.21,.126,.16,steel)
      if(i%3===0){
        pipe(a,r+.02,3.95,.31,.054,7.94,ash)
        for(const k of [1.36,4.1,7])run(a,r,k,.24,.15,.089,.31,tar)
      }
    }
    run(a,r,high-.11,0,.62,.19,.57,tar,iron)
  }
  // Radial trusses split at the inner ring. Warren diagonals and vertical
  // struts sit between the flanged lower chord and roof girder.
  function rib(a,r,R,n){
    girder(a,r,tieY(r),R,tieY(R),.205,dark())
    girder(a,r,roofY(r)-.264,R,roofY(R)-.264,.23,steel)
    for(let j=0;j<n;j++){
      const u=r+j*(R-r)/n,v=u+(R-r)/n
      const high=j%2===0
      along(a,u,high?roofY(u)-.33:tieY(u),v,high?tieY(v):roofY(v)-.33,.104,.091,dark())
      along(a,u,tieY(u),u,roofY(u)-.23,.088,.107,ash)
      run(a,u,tieY(u)+.15,0,.26,.29,.137,tar,iron)
      run(a,u,roofY(u)-.42,0,.204,.33,.139,steel,rust)
    }
  }
  function tie(a,b,r,y,w,color){
    beam(point(a,r,y),point(b,r,y),w,color)
  }
  for(let i=0;i<N;i++){
    const a=(i+.5)*A,b=a+A
    post(i,a,outer,false)
    rib(a,center,outer,7)
    for(const d of [20.5,23.7,27.9,31.2,34.3,37.45,39.5])tie(a,b,d,roofY(d)-.181,.137,dark())
    for(const d of [center,28.5,outer])tie(a,b,d,tieY(d),d===28.5?.09:.22,dark())
    if(i%2===0){
      post(i,a,center,true)
      rib(a,2.3,center,4)
      for(const d of [2.4,7.25,10.14,13.95,17.5])tie(a,a+2*A,d,roofY(d)-.236,.149,tar)
      for(const d of [2.4,9.8])tie(a,a+2*A,d,tieY(d),.1,steel)
      // Horizontal X stays beneath alternate radial panels.
      beam(point(a,9.8,tieY(9.8)),point(a+2*A,center,tieY(center)),.036,steel)
      beam(point(a,center,tieY(center)),point(a+2*A,9.8,tieY(9.8)),.036,steel)
      beam(point(a,center,tieY(center)),point(b,28.5,tieY(28.5)),.041,steel)
      beam(point(a,28.5,tieY(28.5)),point(b,center,tieY(center)),.041,steel)
    }
    // Outer low lean-to. Concrete shells fold up between each pair of rails.
    girder(a,outer,8.17,57,8.48,.276,tar)
    run(a,56.74,8.67,0,.43,.62,.4,steel,iron)
    run(a,outer,9.14,0,.33,2,.23,steel,iron)
    // Fluorescent casings, broken suspension wire and rusty smoke stacks.
    const alpha=i*A
    for(const d of [34.2,46.7,52.3]){
      if(rand()<.23)continue
      const y=d>40?7.85:8.76
      const off=d>40?1.37:0
      const drop=rand()<.11?-.33:0
      run(alpha,d,y,off,2.14,.122,.31,ash,metal,drop)
      run(alpha,d-.008,y-.068,off,2,.029,.254,ivory,basic,drop)
      for(const side of both){
        const x=d+side*.78
        along(alpha,x,y+.078+side*.78*Math.sin(drop),x,d>40?9.24:roofY(x)-.17,.019,.022,tar,basic,off)
      }
    }
    if(i%2===1){
      const d=41.8,y=arch(d,0)
      const h=pick([.91,1.55,2,2.32,2.72])
      pipe(alpha,d,y+h/2-.33,0,.291,h+1.38,red,rust)
      pipe(alpha,d,y+.042,0,.52,.19,ash,iron)
      pipe(alpha,d,y-.99,0,.46,.11,tar,rust)
      for(const dy of [.17,h*.56,h+.26])pipe(alpha,d,y+dy,0,.318,.088,steel,iron)
      pipe(alpha,d,y+h+.37,0,.285,.014,carbon,basic)
      if(rand()<.62){
        for(const k of both)run(alpha,d,y+h+.51,k*.22,.047,.41,.039,red,rust)
        pipe(alpha,d,y+h+.73,0,.454,.074,dark(),rust)
      }
    }
    if(i%4===1){
      const d=35.36
      let p=point(a,d,9.56)
      for(let j=1;j<=8;j++){
        const t=j/8,q=point(a+t*2*A,d,9.56-1.14*4*t*(1-t))
        beam(p,q,.021,carbon);p=q
      }
    }
  }
  // Central raised ventilation lantern on a spoked hub. Broken glass and
  // the gap under the top cap admit a narrow cone of sky into the pit.
  for(let i=0;i<24;i++){
    const a=(i+.5)*A,b=a+2*A
    for(const h of [12.33,16.77,17.04,18.01])tie(a,b,2.4,h,.179,tar)
    pipe(a,2.4,17.41,0,.057,1.23,dark())
    if(i%3===0)along(a,.19,13.18,2.37,12.42,.098,.086,steel)
    if(i%2===0)along(a,.11,18.66,2.4,17.99,.091,.088,tar)
    if(i%4===0)along(a,2.4,12.3,2.4,16.97,.125,.104,steel)
  }
  pipe(0,0,13.16,0,.48,.3,tar,rust)
  pipe(0,0,18.64,0,.27,.29,steel,iron)
  const hood=new T.CylinderGeometry(.15,2.88,.56,24,1,true)
  put(hood,roofing,0,18.319,0,1,1,1,ash)
  const liner=new T.CylinderGeometry(.15,2.88,.56,24,1,true)
  const idx=liner.index.array
  for(let i=0;i<idx.length;i+=3)[idx[i],idx[i+1]]=[idx[i+1],idx[i]]
  liner.computeVertexNormals()
  put(liner,roofing,0,18.289,0,1,1,1,tar)
}
