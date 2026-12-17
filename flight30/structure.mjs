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
  const ochre=0xa08054,ivory=0xe4d9bf
  const dark=()=>pick([0x45382f,0x514740,0x554943,0x715f55,0x75645a,0x584639])
  const roofing=tile('metal',1,1,{roughness:.94,metalness:.26})
  const concrete=tile('concrete',1,1)
  const paint=tile('crack',1,1)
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
    const cut=broken?.96:.715
    for(const s of both){
      if(!broken)skin(a,half,r0,r1,s<0?-1:cut,s<0?-cut:1,barrel,barrel?concrete:roofing,dark())
      beam(edge(r0,s*cut),edge(r1,s*cut),.098,steel)
    }
    const pieces=barrel?4:2
    for(const r of [r0,r1])for(let j=0;j<pieces;j++)
      beam(edge(r,-1+2*j/pieces),edge(r,-1+(2*j+2)/pieces),.095,tar)
    // Remaining glazing bars cast fine, uneven shadows on the rails.
    // Each laps both long edges. Only the first few strips of the
    // corrugated patches survived, all clipped to the end sill.
    if(!barrel){
      const age=.5+.5*Math.cos(a*7.3+r0*1.71)
      const bars=broken?0:age>.78?2:age>.21?1:0
      for(let j=0;j<bars;j++){
        const r=r0+(r1-r0)*(j+1)/(bars+1)
        beam(edge(r,-cut),edge(r,cut),.042,tar)
      }
      if(age<.175&&r0>10){
        const side=Math.sin(a*13)<0?-1:1
        const count=2+Math.floor(4*Math.abs(Math.cos(a*9)))
        const dr=(r1-r0)*(.18+.16*Math.cos(a*5)**2)
        for(let j=0;j<count;j++){
          const t=side*(cut-(j+.5)*.118)
          const base=edge(r0,t),tip=edge(r0+dr*(1-.19*Math.sin(j*7+a)),t)
          tip[1]-=(j%3)*.062
          const width=.123*r0*Math.sin(half)
          const x=(tip[0]-base[0])*Math.cos(a)+(tip[2]-base[2])*Math.sin(a)
          const dy=tip[1]-base[1]
          box((base[0]+tip[0])/2,(base[1]+tip[1])/2,(base[2]+tip[2])/2,
            Math.hypot(x,dy),.041,width,j%2?0x786553:0x54483b,metal,-a,0,Math.atan2(dy,x))
        }
      }
    }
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
      // Adjacent bays often failed together. Keep a brighter patch in
      // the sunward quadrant and interrupt the regular rings elsewhere.
      const state=.52*Math.cos(3*a+.47+j*1.3)+.30*Math.cos(7*a-j*.93)+.18*Math.sin(a*13+j*2.8)
      if(state<-.39){
        skin(a,half,y,end,-1,1,false,roofing,pick([0x817a6c,0x8e8470,0x94897b,0x9f9486]))
        for(const t of [-.64,.64])beam(point(a,y*Math.cos(half),roofY(y)-.125,y*t*Math.sin(half)),
          point(a,end*Math.cos(half),roofY(end)-.125,end*t*Math.sin(half)),.069,steel)
      }else strip(a,half,y,end,false,state>.65)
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

  // Old whitewash starts to fail at the foot, where water and workshop
  // grime have wicked into the porous coating. Scores and streaks are in
  // lopsided groups rather than a uniform coat of dirt across every post.
  function weather(index){
    return new T.MeshStandardMaterial({map:canvasMap(256,1024,(c,w,h)=>{
      const g=c.createLinearGradient(0,0,0,h)
      for(const [s,col] of [[0,'#241c15a6'],[.07,'#472b183d'],[.45,'#5c49320a'],[.82,'#311e0f42'],[1,'#170f0ce9']])g.addColorStop(s,col)
      c.fillStyle=g;c.fillRect(0,0,w,h)
      // Rust drips start at fixings, spread at the break and taper toward the foot.
      for(let j=0;j<18;j++){
        const x=rand()*w,y=pick([0,0,0,180,460,680,860])+rand()*30
        const len=80+rand()**2*690
        for(let i=0;i<24;i++){
          c.fillStyle=pick(['#48201018','#9a4b1416','#39231613','#38221218'])
          c.fillRect(x+12*(rand()-rand()),y,1+6*rand(),len*rand())
        }
      }
      for(let k=0;k<23;k++){
        let x=pick([0,w,rand()*w]),y=h*(1-rand()**2)
        for(let j=0;j<48;j++){
          x+=12*(rand()-.5);y+=20*(rand()-.5)
          c.fillStyle=pick(['#332923cf','#362d29b2','#3826159a','#312b2691','#92735397','#bea68fa8'])
          c.fillRect(x,y,2+rand()**2*21,1+rand()*12)
        }
      }
      if(index===1||index===4||index===7){
        // Original paint marker scrawls and hairline overspray.
        const y=130+rand()*180
        for(const [offset,ink,width] of [[4,'#15141b9b',14],[0,index===4?'#a4b9b8a8':'#f0ebd9be',7]]){
          c.lineJoin='round';c.lineCap='round';c.strokeStyle=ink;c.lineWidth=width
          c.beginPath();c.moveTo(37,y+36+offset)
          c.bezierCurveTo(377,y-138+offset,-112,y+408+offset,176,y+148+offset)
          c.lineTo(85,y+13+offset);c.lineTo(51,y+330+offset)
          c.lineTo(185,y+245+offset);c.lineTo(35,y+407+offset)
          c.stroke()
          c.beginPath();c.moveTo(36,y+474+offset);c.lineTo(232,y+391+offset);c.stroke()
        }
      }
      // A split in the lime coating follows the edges of the flange.
      // Use a separate sequence so pre-existing materials and placements
      // retain their original seed, including their worn numbering.
      let wearSeed=2271+index*287
      const wear=()=> (wearSeed=wearSeed*48271%2147483647)/2147483647
      for(let i=0;i<12;i++){
        let x=i%3?i%2?1:w-6:w*wear(),y=h*wear()
        const length=24+wear()*137,drift=(wear()-.5)*.65
        for(let k=0;k<length;k++){
          x+=drift+2.5*(wear()-.5);y+=1.28
          c.fillStyle='#d1b69382';c.fillRect(x-2,y,3,2)
          c.fillStyle=k%4?'#351e14aa':'#954723a0'
          c.fillRect(x,y,2+9*wear()**4,2.4)
        }
      }
      c.globalCompositeOperation='destination-out'
      for(let i=0;i<5100;i++){c.fillStyle=i%3?'#0009':'#000e';c.fillRect(w*rand(),h*rand(),1+rand()*4,1+rand()*5)}
      c.globalCompositeOperation='source-over'
    }),transparent:true,depthWrite:false,roughness:.92})
  }
  const patina=Array.from({length:8},(_,i)=>weather(i))
  // A single masked atlas so the numbers cost one draw batch. Index by
  // azimuth around the ring. Plate faces sit against the flange.
  const labels=new T.MeshStandardMaterial({map:canvasMap(2048,1024,(c,w,h)=>{
    for(let j=0;j<48;j++){
      const x=j%8*256,y=Math.floor(j/8)*170
      c.fillStyle=pick(['#d3cab2','#d9d1ba','#bab39c','#cbc396'])
      c.font='bold 160px Arial';c.textBaseline='middle';c.textAlign='center'
      c.fillText(String(j+1).padStart(2,'0'),x+128,y+92,229)
      c.fillRect(x+36,y+150,179,4)
      c.globalCompositeOperation='destination-out'
      for(const p of [80,173])c.fillRect(x+p,y+6,6,131)
      for(let k=0;k<640;k++)c.fillRect(x+rand()*254,y+rand()*162,1+rand()*6,1+rand()**5*14)
      c.globalCompositeOperation='source-over'
    }
  }),alphaTest:.43,roughness:.87})
  const atlas=Array.from({length:48},(_,j)=>{
    const g=new T.PlaneGeometry(),uv=g.attributes.uv
    for(let k=0;k<4;k++)uv.setXY(k,(j%8*256+3+250*uv.getX(k))/2048,
      1-(Math.floor(j/8)*170+2+166*(1-uv.getY(k)))/1024)
    return g
  })
  function label(i,a,r,y,side,w){
    const normal=side===1?a:a+pi
    run(a,r+side*(w/2+.005),y,0,.011,w*.9,w*.96,0x302925,iron)
    put(atlas[i],labels,...point(a,r+side*(w/2+.01125),y),w*.92,w*.83,1,0xe9e1d5,0,pi/2-normal)
    for(const k of both)run(a,r+side*(w/2+.013),y,k*w*.44,.014,.022,.022,0x91837a)
  }
  const stained=(a,r,y,w,h,mat,normal)=>{
    const [x,Y,z]=point(a,r,y)
    sign(x+.0033*Math.cos(normal),Y,z+.0033*Math.sin(normal),w*.989,h,mat,pi/2-normal)
  }
  const bolt=new T.CylinderGeometry(.012,.012,.021,6)
  function services(i,a,r,w){
    // Cast-iron switch boxes with clips securely fixed to a web.
    const side=i%3?1:-1,t=(w*.5-.04)*side
    const y=1.25+(i%5)*.114
    const pale=pick([0x7b766c,0x656666,0xa39980,0x817869])
    run(a,r,y,t,.29,.506,.161,dark(),metal)
    run(a,r,y,t+side*.092,.278,.49,.046,pale,iron)
    for(const dy of [-.18,.18])run(a,r-.132,y+dy,t+side*.1,.038,.089,.045,tar,iron)
    run(a,r+.103,y,t+side*.125,.018,.116,.025,tar)
    for(const d of [-.079,-.052,-.025,.002,.029,.056])
      run(a,r-.028,y+.12+d,t+side*.115,.118,.011,.005,carbon)
    for(const dx of [-.089,.067]){
      const top=dx<0?5.4:3.99
      const radius=.021,axis=t+side*.036
      pipe(a,r+dx,(top+y)/2,axis,radius,top-y,dark())
      for(let h=y+.36;h<top;h+=.82)
        run(a,r+dx,h,axis,.067,.041,.106,steel,iron)
      run(a,r+dx,top,axis,.096,.125,.122,pale,iron)
      pipe(a,r+dx,(y+.24)/2,axis,radius,y-.24,tar)
    }
  }
  function post(i,a,r,core){
    const high=core?roofY(r)-.19:8.65, seam=(core?2.36:2.95)+.19*Math.sin(i*.68),foot=core?.38:.45
    const colorGroup=Math.floor(i/8)
    const paintColor=core?pick([
      [0xb2a994,0xbeb59b,0xc8bca4],
      [0xab7957,0xb28b65,0x916d58],
      [0xb3ab97,0xd6c9af,0xb1a48f],
      [0xae8a64,0xb49c78,0xb79c71],
      [0x677677,0x939a94,0x849295],
      [0xb8a88b,0xc1b8aa,0x968573]
    ][colorGroup]):chalk()
    // Built-up stops, base plates and opposing I flanges.
    run(a,r,.105,0,foot+.24,.35,foot+.21,dark(),slab)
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
      label(core?i/2:i,a,r,seam+.42,side,foot)
      for(const d of [.23,seam,5.2,7.2]){
        run(a,r+side*(foot/2+.005),d,0,.02,.076,foot*.94,side>0?tar:dark(),iron)
        if(core||d===seam)for(const k of both){
          put(bolt,iron,...point(a,r+side*(foot/2+.018),d,k*foot*.315),1,1,1,ash,0,-a,pi/2)
        }
      }
    }
    if(core){
      // Branching steel knees, painted foot and circular ties shaped like the
      // surviving Y posts in the turntable photographs.
      // Keep a marker visible from the approach lane as well as the pit.
      const face=i%3?-1:1
      const sideAxis=foot*.5-.04
      run(a,r,seam+.795,-face*(sideAxis+.006),foot-.09,.284,.016,0x383230,iron)
      put(atlas[i/2],labels,...point(a,r,seam+.795,-face*(sideAxis+.0148)),foot-.105,.254,1,0xf2e8db,0,-a+(face===1?pi:0))
      if(i%6!==2)services(i,a,r,foot)
      const band=colorGroup===4?0x363c3f:pick([0x673e2e,0x673e2e,0x473837])
      run(a,r,.77,0,foot+.022,.112,foot+.02,band,rust)
      run(a,r,.864,0,foot+.022,.027,foot+.02,band,iron)
      // Rusted framing and switchgear along the old service pipe.
      const offset=r+.315
      beam(point(a,offset,6.57),point(a+2*A,offset,6.57),.09,0x784a36)
      run(a,r+.203,6.57,0,.355,.184,.098,tar,iron)
      run(a,offset,6.57,0,.142,.151,.195,steel,iron)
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
      if(i%5===0)services(i,a,r,foot)
      if(i%3===0){
        pipe(a,r+.02,3.95,.31,.054,7.94,ash)
        for(const k of [1.36,4.1,7])run(a,r,k,.24,.15,.089,.31,tar)
      }
    }
    // Cast support shoes and steel web splice plates bear on the post.
    // The unpainted brass isolators and ladder brackets mark repair bays.
    const serviceSide=i%3?-1:1
    if(core||i%3===1){
      for(const k of both){
        const x=r+k*(foot/2+.016)
        run(a,x,5.2,0,.044,.325,foot*.67,0x5e3a29,rust)
        for(const y of [5.1,5.3])for(const t of both)
          run(a,x+k*.026,y,t*foot*.21,.024,.036,.036,ash,iron)
      }
      if(i%5===1||i%7===0){
        const rail=serviceSide*(foot/2+.058)
        for(const dx of [-.129,.129]){
          pipe(a,r+dx,3.56,rail,.016,6.17,0x604534,rust)
          for(const h of [.51,2.14,4.22,6.51])
            run(a,r+dx,h,rail*.76,.057,.063,.182,steel,iron)
        }
        for(let j=0;j<20;j++)if(j!==4&&j!==13)
          run(a,r,.63+j*.308,rail,.29,.028,.035,j%3?steel:ochre,iron)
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
      if(j%2===0){
        // Bottom-chord gussets stand just proud of the diagonal web.
        for(const side of both){
          run(a,u+.033,tieY(u)+.115,side*.077,.388,.211,.027,0x634736,rust)
          for(const dx of [-.084,.147])
            run(a,u+dx,tieY(u)+.147,side*.097,.044,.044,.029,ash,iron)
        }
      }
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
      const y=d>40?7.79:8.34
      const off=d>40?1.37:0
      const drop=rand()<.11?-.33:0
      run(alpha,d,y,off,2.14,.122,.31,ash,metal,drop)
      run(alpha,d+.061*Math.sin(drop),y-.061*Math.cos(drop),off,2,.029,.254,0xafa891,basic,drop)
      for(const side of both){
        // A rail across the bay seats on both lower chords, even where
        // the original roof glazing has completely failed.
        const x=d+side*.78*Math.cos(drop),attach=y+side*.78*Math.sin(drop)
        const R=x/Math.cos(A/2),Y=d>40?8.17+.31*(R-outer)/(57-outer):tieY(R)
        const span=2*R*Math.sin(A/2)
        run(alpha,x,Y,0,.052,.086,span+.04,steel,iron)
        along(alpha,x,attach,x,Y,.019,.022,tar,basic,off)
      }
    }
    if(i%2===1){
      const d=41.8,y=arch(d,0)
      const h=pick([.91,1.55,2,2.32,2.72])
      pipe(alpha,d,y+h/2-.33,0,.291,h+1.38,red,rust)
      pipe(alpha,d,y+.042,0,.52,.19,ash,iron)
      pipe(alpha,d,y-.99,0,.46,.11,tar,rust)
      for(const dy of [.17,h*.56,h+.26])pipe(alpha,d,y+dy,0,.318,.088,steel,iron)
      pipe(alpha,d,y+h+.359,0,.285,.021,carbon,basic)
      if(rand()<.62){
        for(const k of both)run(alpha,d,y+h+.51,k*.22,.047,.41,.039,red,rust)
        pipe(alpha,d,y+h+.73,0,.454,.074,dark(),rust)
      }
    }
    if(i%4===1){
      const d=35.36
      // Both ends fasten under the radial truss.
      const seat=tieY(d)
      for(const angle of [a,a+2*A])run(angle,d,seat,0,.109,.28,.18,tar,iron)
      let p=point(a,d,seat)
      for(let j=1;j<=8;j++){
        const t=j/8,q=point(a+t*2*A,d,seat-.75*4*t*(1-t))
        beam(p,q,.021,carbon);p=q
      }
    }
  }
  // Central raised ventilation lantern on a spoked hub. Broken glass and
  // the gap under the top cap admit a narrow cone of sky into the pit.
  for(let i=0;i<24;i++){
    const a=(2*i+.5)*A,b=a+2*A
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
