import * as T from 'three'

// Original reconstruction of the outer drum at Badan, Grigny. Reference for
// proportions, wall build-up, clerestories, annex and water tower only:
// https://www.deambulations-photos.com/portfolio/france/galerie-rotonde-sncf-grigny-69/
// No photograph or lettering from the site is used as a texture.
export function perimeter(kit){
  const {box,incline,beam,cylinder,solid,put,sign,tile,slab,basic,iron,metal,rust,glass,canvasMap,spray}=kit
  let state=487941
  const r=()=> (state=state*48271%2147483647)/2147483647
  const pick=arr=>arr[Math.floor(r()*arr.length)]
  const pi=Math.PI,tau=2*pi,angle=tau/48,sides=[-1,1]
  const R=57,ring=R*Math.cos(angle/2),width=2*R*Math.sin(angle/2)
  const dark=0x272424,steel=0x584d46,oxide=0x875032,chalk=0xe2dcca
  const ox=()=>pick([0x613525,0x6c4534,0x8b5844,0x653d32,0x976a4d])
  const dust=()=>pick([0xc5b9a9,0xe2d9c6,0xd1c3b4,0xb5aea5,0xcec4b6])
  const ash=()=>pick([0xafaaa3,0xd5d1c7,0xe0ddd2,0xb3b1ae,0xc8c4bc])
  const wall=tile('concrete',1,1),flake=tile('broken')
  const ironwork=tile('metal',1,1,{metalness:.32,roughness:.64})
  const art=Array.from({length:16},(_,i)=>spray(i))
  // Slow capillary rise from the foot of each panel, rusty water from the
  // transom, pop-outs of the pale lime finish and exposed brick beneath.
  const overlay=map=>new T.MeshStandardMaterial({map,roughness:.95,transparent:true,depthWrite:false})
  const weather=Array.from({length:4},(_,index)=>overlay(canvasMap(1024,768,(c,w,h)=>{
    const g=c.createLinearGradient(0,0,0,h)
    for(const [at,col] of [[0,'#26180fd1'],[.08,'#4926124c'],[.32,'#3a302211'],[.59,'#26201904'],[.88,'#28252048'],[1,'#17191ad4']])g.addColorStop(at,col)
    c.fillStyle=g;c.fillRect(0,0,w,h)
    for(let n=0;n<72;n++){
      const x=r()*w,base=n%4===0,tall=(.026+r()**3*.72)*h,f=base?-1:1,a=6+r()*45
      c.fillStyle=pick(['#41200d16','#15141918','#92613721','#c2b3951a'])
      for(let k=0;k<72;k++)c.fillRect(x+a*(r()-r()),base?h:0,.8+r()*5,tall*r()*f)
    }
    for(let i=0;i<16;i++){
      let x=w*r(),y=i%2?h:0
      const f=i%2?-1:1,drift=(r()-.5)*3.1
      for(let j=0,n=18+183*r();j<n;j++){
        const X=x+drift+(r()-.5)*8,Y=y+f*(1+r()*3)
        c.fillStyle='#d1bea74f';c.fillRect(x-1,y,3+r()*9,1+r()*4)
        c.lineWidth=.69+1.52*r();c.strokeStyle='#281d18a2'
        c.beginPath();c.moveTo(x,y);c.lineTo(X,Y);c.stroke()
        x=X;y=Y
      }
    }
    // Offset mortar beds at one or two spalled patches per panel.
    for(let i=0;i<(index===1?0:1+index%2);i++){
      const u=r()*w,v=r()*h
      for(let j=0;j<12;j++){
        const m=Math.ceil(1+Math.sin(j*pi/12)*(.6+3.1*r()))
        for(let k=-m;k<m;k++){
          const x=u+35*k+17*(j%2),y=v+12*j
          c.fillStyle='#50443ab6';c.fillRect(x-1,y-1,36,13)
          c.fillStyle=pick(['#914d32cb','#693f32dd','#a3674cce','#78503abc'])
          c.fillRect(x,y,33,10)
          if(Math.abs(k)>=m-1){
            c.fillStyle='#d0c8b69a';c.fillRect(x+r()*16,y,r()*19,11)
          }
        }
      }
    }
    for(let i=0;i<15200;i++){
      c.fillStyle=pick(['#19181941','#2b1e184a','#ecddbc54','#f2e9d84c'])
      c.fillRect(w*r(),h*r(),1+r()**4*6,1+r()*2)
    }
  })))
  const grime=overlay(canvasMap(384,512,(c,w,h)=>{
    for(let i=0;i<24;i++){
      const u=r()*w,deep=h*(.28+r()*.72)
      for(let m=0;m<19;m++){
        c.fillStyle=pick(['#442e2016','#4b413723','#d1c4b523','#8c58382e'])
        c.fillRect(u+(r()-r())*28,0,2+r()*7,r()*deep)
      }
    }
    for(let i=0;i<3700;i++){
      c.fillStyle=i%3?'#241e1530':'#eeddb643'
      c.fillRect(w*r(),h*r(),2+5*r(),1+4*r())
    }
  }))
  const numbers=new T.MeshStandardMaterial({roughness:.73,map:canvasMap(2048,1024,(c,w,h)=>{
    for(let i=0;i<48;i++){
      const x=i%8*256,y=Math.floor(i/8)*170
      c.fillStyle='#31383a';c.fillRect(x,y,256,170)
      c.strokeStyle='#bbb9ad';c.lineWidth=3;c.strokeRect(x+8,y+8,240,154)
      c.font='bold 142px Arial';c.fillStyle='#eeead8';c.textBaseline='middle';c.textAlign='center'
      c.fillText(String(i+1).padStart(2,'0'),x+128,y+92,204)
      for(let j=0;j<310;j++){
        c.fillStyle=j%2?'#372e2b99':'#8f4f36a8';c.fillRect(x+r()*252,y+r()*165,1+r()*5,1+r()*4)
      }
    }
  })})
  // Local x follows the ring, +z points into the building. All permanent
  // obstacles use the same centre, yaw and dimensions as their rendered OBB.
  function local(theta,distance=ring){
    const cs=Math.cos(theta),sn=Math.sin(theta),yaw=-pi/2-theta
    const p=(u,y,v)=>[(distance-v)*cs-u*sn,y,(distance-v)*sn+u*cs]
    const draw=fn=>(u,y,v,w,h,d,col,m,twist=0)=>fn(...p(u,y,v),w,h,d,col,m,yaw,0,twist)
    const decal=(u,y,v,w,h,m,back=false)=>sign(...p(u,y,v),w,h,m,yaw+(back?pi:0))
    const line=(a,b,radius,col)=>beam(p(...a),p(...b),radius,col)
    return {p,yaw,B:draw(box),O:draw(incline),A:decal,L:line}
  }
  const {raven,patina,thicket}=paintedDetails(canvasMap,overlay)
  const fineGlass=new T.MeshStandardMaterial({roughness:.36,metalness:.52,side:T.DoubleSide})
  const shards=Array.from({length:4},()=>{
    const tri=new T.BufferGeometry()
    tri.setAttribute('position',new T.Float32BufferAttribute([0,0,0,.08+r()*.18,0,0,0,.08+r()*.11,0],3))
    tri.setAttribute('uv',new T.Float32BufferAttribute([0,0,1,0,0,1],2))
    tri.computeVertexNormals()
    return tri
  })
  // Broken pane remnants live only in the corners. Whole surviving panes
  // and each upright and transom have real contact shapes.
  function lights(f,i){
    const {O,B,A,p,yaw}=f
    const rows=2,cols=8,dy=1.42,dx=.806,base=5.45
    const survival=i>=16&&i<=23?.06:.13+.47*r()
    for(let k=0;k<=cols;k++){
      const u=(k-4)*dx
      O(u,base+dy,.066,k%4?.045:.085,dy*2,.119,pick([dark,steel,oxide]),iron)
      if(k%4===0)B(u,base+dy,.136,.022,dy*2,.034,ox(),iron)
    }
    for(let k=0;k<=rows;k++)O(0,base+k*dy,.043,cols*dx,.062,.131,steel,iron)
    for(let k=0;k<cols;k++)for(let j=0;j<rows;j++){
      const u=dx*(k-3.5),y=base+dy*(j+.5)
      if(r()<survival){
        O(u,y,.042,dx-.034,dy-.048,.023,pick([0x8f9ca4,0xb4a58c,0x777674,0xa5a6a3,0xbbc7c5]),glass)
        A(u,y,.055,dx-.063,dy-.064,grime)
      }else if(r()<.69){
        const corner=Math.floor(4*r())
        const xx=u+(corner===1||corner===2?1:-1)*(dx/2-.022)
        const yy=y+(corner>=2?1:-1)*(dy/2-.027)
        put(pick(shards),fineGlass,...p(xx,yy,.056),1,1,1,pick([0x79909e,0x9eafb4,0x988f85]),0,yaw,corner*pi/2)
      }
    }
  }
  const open=new Set([0,7,11,17,18,19,20,21,24,30,36,43,44,45])
  const loading=new Set([1,2,6,8,16,22,25,35,42,46])
  for(let i=0;i<48;i++){
    const theta=angle*i,f=local(theta),{O,B,A,L,p,yaw}=f
    const post=local(theta+angle/2,R)
    const tint=pick([0xc5a788,0xc3aa93,0xd4bda0,0xb2a28f])
    post.O(0,4.49,0,.56,8.98,.74,tint,wall)
    post.O(0,.385,0,.77,1,.95,dust(),slab)
    post.B(0,8.59,0,.78,.76,.901,ash(),slab)
    post.A(0,4.59,.372,.55,7.27,grime)
    post.B(0,1.61,.377,.545,1.42,.041,pick([0x77615b,0x926e52,0x734b38]),flake)
    for(const s of sides){
      post.B(s*.27,4.67,.386,.047,6.93,.053,ox(),iron)
      for(let j=0;j<5;j++)post.B(s*.237,1.14+r()*6.8,.389,.093+r()*.081,.075+r()*.223,.055,pick([steel,tint,ash()]),flake)
    }
    if(i%3!==1){
      const [xx,,zz]=post.p(0,0,-.456)
      cylinder(xx,4.32,zz,.091,8.79,ox(),iron)
      for(let j=0;j<4;j++)post.B(0,1.7+2.05*j,-.456,.25,.103,.234,steel,metal)
    }
    const g=new T.PlaneGeometry()
    const uv=g.attributes.uv
    for(let k=0;k<4;k++)uv.setXY(k,(i%8*256+2+252*uv.getX(k))/2048,1-(Math.floor(i/8)*170+2+166*(1-uv.getY(k)))/1024)
    put(g,numbers,...post.p(0,3.74,.441),.505,.34,1,0xffffff,0,post.yaw,0,false)
    post.B(0,3.74,.405,.526,.361,.068,steel,iron)
    for(const s of sides)post.B(s*.225,3.74,.449,.017,.025,.021,chalk)

    O(0,8.665,0,width-.47,.67,.406,dust(),slab)
    B(0,8.36,.181,width-.41,.107,.146,steel,iron)
    A(0,8.692,.205,width-.53,.56,pick(weather))
    const bay=width-.51
    for(const s of sides)B(s*3.274,6.868,0,.144,2.98,.31,dust(),slab)
    if(i!==19&&i!==20&&i!==44)lights(f,i)
    O(0,5.308,0,bay,.247,.47,ash(),slab)
    B(0,5.22,.235,bay,.054,.135,steel,metal)
    if(!open.has(i)&&!loading.has(i)){
      const plaster=i%5===0?0xccbea7:ash()
      O(0,2.546,0,bay,5.293,.324,plaster,wall)
      A(0,2.61,.164,bay-.07,5.15,pick(weather))
      A(0,2.61,-.164,bay-.07,5.15,pick(weather),true)
      A(0,2.66,.168,bay-.06,5.04,patina)
      B(0,.184,.149,bay,.582,.112,0x655b52,flake)
      B(0,2.683,.16,bay,.021,.016,0x675e5b)
      for(const s of sides)B(s*2.32,2.597,.159,.025,5.193,.019,0x5f5952)
      for(let k=0;k<12;k++){
        const x=(r()-.5)*(bay-.55),y=.36+r()*4.55
        B(x,y,.164,.043+r()*.209,.03+r()*.08,.012,pick([ash(),plaster,0x887869]),flake)
      }
      const first=(i*5+3)%16
      A((r()-.5)*.74,1.79,.166,5.61+r()*.53,2.31+r()*.31,i%11===3?raven:art[first])
      if(i%4!==0)A((r()-.5)*1.8,3.88,.166,3.12+r()*1.94,1.47+r()*.31,art[(i+6)%16])
      A(0,1.56,-.166,5.98,2.45,art[(i+9)%16],true)
      if(i%3===1){
        B(0,4.9,.198,bay,.096,.093,steel,iron)
        for(const s of sides)B(s*2.74,4.87,.25,.185,.18,.129,dark)
        for(let m=0;m<10;m++){
          const sag=t=>[(t-.5)*5.48,4.87-3.6*t*(1-t),.268]
          L(sag(m/10),sag((m+1)/10),.027,dark)
        }
      }
    }else{
      // Paired leaves stowed at the jamb or across the opening.
      const parked=open.has(i),clear=parked?5.69+r()*.67:0
      const leaf=(bay-clear)*.5
      for(let j=-3;j<=3;j++)B(j,5.175,.161,.116,.22,.269,ox(),rust)
      B(0,5.1,.264,bay,.161,.168,steel,rust)
      B(0,5.04,.282,bay,.037,.215,ox(),metal)
      const shade=pick([0x708389,0x727a7b,0x8a8984,0x755345,0x6f7b84])
      for(const s of sides){
        const x=s*(clear+leaf)*.5
        O(x,2.483,.041,leaf,5.161,.144,shade,ironwork)
        B(s*(clear*.5+.044),2.52,.137,.087,5,.091,ox(),metal)
        B(x,.13,.129,leaf,.45,.058,ox(),rust)
        B(x,4.924,.139,leaf,.12,.078,dark,iron)
        A(x,2.603,.1143,leaf,4.83,grime)
        if(!parked){
          for(let j=1;j<=4;j++)B(x,1.035*j,.15,leaf,.092,.091,steel,iron)
          for(let j=1;j<=5;j++){
            const u=x+leaf*(j/6-.5)
            B(u,2.558,.134,.03,4.96,.052,shade,metal)
          }
          L([x-1.6,1.035,.18],[x+1.6,4.14,.18],.084,ox())
          A(x,1.49,.116,leaf-.042,1.84,art[(i+(s===1?7:0))%16])
        }
      }
      if(!parked)A(0,1.87,-.033,6.26,2.79,art[(i+9)%16],true)
      for(const s of sides)for(let j=0;j<4;j++)
        B(s*(bay*.5-.047),.31+.257*j,.128,.09,.179,.047,j%2?dark:0xba813e)
    }
  }
  surrounds(kit,local,art,weather,r,pick)
  industrialBelt(kit,local,art,thicket)
  // Three wooded ridges beyond the sidings, with a long valley to the south.
  // Continue below the distant ground so high lines never see a horizontal cut.
  for(let k=0;k<3;k++){
    const N=512, points=[],faces=[],uv=[]
    for(let i=0;i<=N;i++){
      const a=i*tau/N, phi=a+.73*k
      const r=161+k*113+16*Math.cos(4*phi)+9*Math.sin(9*a)
      const hill=(11+13*k)*(1+.32*Math.cos(3*phi)+.17*Math.sin(7*phi)+.079*Math.sin(21*phi)+.031*Math.cos(61*a)+.016*Math.sin(157*a))
      for(let j=0;j<4;j++){
        const d=r+[-39,-15,0,30][j]
        const h=[-8,hill*.61,hill,-11][j]
        points.push(d*Math.cos(a),h,d*Math.sin(a));uv.push(i*.27,h*.07)
        if(i>0&&j>0){
          const t=i*4+j
          faces.push(t-5,t-1,t,t-5,t,t-4)
        }
      }
    }
    const ridge=new T.BufferGeometry()
    ridge.setAttribute('position',new T.Float32BufferAttribute(points,3))
    ridge.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
    ridge.setIndex(faces);ridge.computeVertexNormals()
    put(ridge,wall,0,0,0,1,1,1,[0x36322f,0x4d5154,0x626971][k])
  }
}

// Parallax layers beyond the entrances. A cast concrete water tower and a
// corrugated maintenance annex recall the neighbouring utility buildings.
function surrounds({box,beam,put,cylinder,solid,slab,basic,iron,rust,metal,tile},local,art,weather,r,pick){
  const tau=Math.PI*2,ox=0x80583d,umber=0x484039,stone=0xb0a496
  const wall=tile('concrete',2,2)
  const tank=tile('concrete',7,2)
  const tower=local(2.301,89),[tx,,tz]=tower.p(-1,0,0)
  function drum(y,radius,h,col,m,collide=true){
    cylinder(tx,y,tz,radius,h,col,m)
    if(collide)solid(tx,y,tz,radius*2,h,radius*2,true)
  }
  drum(6.4,3.57,12.8,stone,tank)
  drum(.29,3.83,.78,0x695e56,slab)
  for(let i=0;i<6;i++)drum(12.79+i*.349,3.84+i*.41,.35,0x85796e,tank)
  drum(17.934,6.08,6.45,0xaa9d87,tank)
  drum(14.841,6.2,.294,umber,iron,false)
  drum(21.032,6.33,.46,0x746e68,slab)
  drum(21.284,5.87,.17,ox,rust)
  // Control hut at the crown and braces beneath the cistern.
  drum(21.95,1.81,1.28,0x655249,metal)
  drum(22.654,2.071,.183,0x4e4741,iron)
  for(let i=0;i<18;i++){
    const a=tau*i/18,cs=Math.cos(a),sn=Math.sin(a)
    const p=(u,y)=>[tx+cs*u,y,tz+sn*u]
    box(...p(6.07,17.94),.208,5.98,.103,0x796a60,slab,-a-Math.PI/2)
    if(i%3===0)beam(p(3.45,11.32),p(5.74,14.92),.242,0x675e56)
    if(i%2===1)box(...p(3.55,10.08),.72,1.18,.13,0x383638,iron,-a-Math.PI/2)
  }
  tower.B(-1,1.52,3.602,1.71,3.01,.15,umber,metal)
  tower.A(-1,1.38,3.679,1.65,1.49,art[6])
  // The shed nearest the cistern is open down its central aisle.
  const shed=local(2.598,84)
  for(const s of [-1,1]){
    shed.O(s*7.7,4.16,0,.37,8.52,15.5,0x747878,metal)
    shed.O(s*5.96,4.16,7.65,3.6,8.52,.39,stone,wall)
    shed.O(s*5.96,4.16,-7.65,3.6,8.52,.39,stone,wall)
    shed.A(s*5.96,4.11,7.847,3.55,8,pick(weather))
    shed.A(s*5.96,1.41,7.85,3.52,2.23,art[s<0?12:7])
    for(let i=0;i<7;i++)shed.B(s*7.93,4.16,-7.5+2.5*i,.136,8.47,.198,ox,iron)
    shed.B(s*4.13,3.16,7.736,.17,6.32,.32,0x61473a,rust)
    shed.O(0,7.44,s*7.66,8.38,2.01,.37,0x7f858a,metal)
  }
  shed.B(0,8.49,0,16.4,.22,16.6,0x764939,rust)
  // A low masonry wall and rusted fence skirt the far yard, interrupted
  // at access lanes. Keep the main sunlit openings free of tall scenery.
  for(let i=0;i<58;i++){
    if(i%10===0||i%10===1)continue
    const f=local(tau*i/58,104)
    f.O(0,.47,0,11.26,1.14,.29,0x857d73,slab)
    f.B(0,1.067,0,11.26,.114,.41,stone,slab)
    for(const x of [-5.59,-1.87,1.87])f.O(x,1.75,0,.076,1.51,.076,ox,iron)
    for(let j=0;j<4;j++)f.B(0,1.43+.31*j,.039,11.25,.026,.026,umber)
    if(i%3===1)f.A(0,.544,.147,3.83,.92,art[i%16])
  }
  for(let k=0;k<22;k++){
    if(k===9||k===10||k===11)continue
    const theta=tau*k/22,d=128+39*r(),f=local(theta,d)
    const height=5+r()*12,w=22+13*r()
    f.O(0,.5*height-.05,0,w,height+.1,18,0x99948b,pick([wall,metal,slab]))
    f.B(0,height-.15,9.07,w+.61,.32,.41,0x51483e,iron)
    for(let j=0;j<6;j++){
      const x=w*(j/6-.42)
      f.B(x,height-2.43,9.025,w/6-.63,1.93,.135,pick([0x574f45,0x5a5753,0x454342]),iron)
      f.B(x,height-2.43,9.118,.11,2.01,.147,0xa69683)
      f.B(x-w/12,height/2,9.116,.26,height,.284,0x766958,slab)
    }
    if(k%4===0){
      const [x,,z]=f.p(-3,0,-13),h=height*1.88+12
      cylinder(x,h/2-.05,z,1.17,h+.10,0xad7e64,wall)
      for(let j=0;j<4;j++)cylinder(x,h-j*1.52,z,1.22,.19,0x6c5748,iron)
      if(k%8===0){
        cylinder(x+4,h*.24-.06,z,2.41,h*.48+.12,stone,metal)
        for(let j=0;j<3;j++)cylinder(x+4,h*.48-j*.77,z,2.49,.17,umber,iron)
      }
    }
  }
  // Thin winter scrub. Each variety has five or six bending stems and
  // forked brown leaf sprays. Reuse geometry across hundreds of tufts.
  const brush=new T.MeshStandardMaterial({vertexColors:true,side:T.DoubleSide,roughness:.92})
  const sprigs=Array.from({length:5},()=>{
    const verts=[],colors=[]
    const tri=(a,b,c,t)=>{
      verts.push(...a,...b,...c)
      for(let j=0;j<3;j++)colors.push(t,t*.879,t*.691)
    }
    const polar=(x,y,z,a,d)=>[x+Math.cos(a)*d,y,z+Math.sin(a)*d]
    for(let j=0;j<7;j++){
      const a=r()*tau,len=.54+r()*.62,spread=.12+r()*.58
      let p=polar(0,.005,0,a,.093)
      for(let k=1;k<=4;k++){
        const t=k/4,q=polar(0,t*len,0,a+.15*r(),.08+t*t*spread)
        const l=polar(...p,a+1.57,.012),edge=polar(...q,a+1.57,.014-t*.01)
        tri(p,q,l,.26);tri(q,edge,l,.29)
        if(k>=2)for(const side of [-1,1]){
          const dir=a+side*(.5+r())
          const leaf=polar(q[0],q[1]+.12*r(),q[2],dir,.074+r()*.125)
          tri(q,leaf,polar(...q,dir+1.5,.026+r()*.047),.32+.6*r())
        }
        p=q
      }
    }
    const g=new T.BufferGeometry()
    g.setAttribute('position',new T.Float32BufferAttribute(verts,3))
    g.setAttribute('color',new T.Float32BufferAttribute(colors,3))
    g.computeVertexNormals()
    return g
  })
  const autumn=[0xa99260,0xd1ae76,0x746443,0x887651,0xb5a17e]
  for(let i=0;i<106;i++){
    const theta=r()*tau,rad=60+41*r()
    if(theta>2.12&&theta<2.77&&rad>72&&rad<99)continue
    const f=local(theta,rad),size=.4+r()*1.91
    for(let j=0;j<3;j++){
      const s=size*(.5+r()*.67)
      put(pick(sprigs),brush,...f.p((r()-.5)*2.96,-.073,r()*1.04),s,s,s,pick(autumn),0,tau*r(),0,true)
    }
  }
  // Bare tree silhouettes break up the low shed wall. Branches taper
  // toward the sky. Trunk contacts prevent flying through the main stems.
  for(let i=0;i<47;i++){
    const a=tau*(i+.56*r())/47,dist=76+r()*22
    if(a>2.1&&a<2.78)continue
    const f=local(a,dist),h=2.21+r()*3.14
    f.O(0,h/2-.05,0,.31,h+.1,.28,0x4e4034,wall)
    for(let j=0;j<6;j++){
      const theta=j*2.4+r(),dx=Math.cos(theta),dz=Math.sin(theta),v=1+r()*1.89
      const A=[0,h*(.47+.45*r()),0],B=[dx*v,h*(1+r()*.86),dz*v]
      f.L(A,B,.104,umber)
      for(const s of [-1,1]){
        const C=[B[0]+dx*.74+s*.62,B[1]+.83+1.2*r(),B[2]+dz*.89+s*.327]
        f.L(B,C,.047,umber)
        f.L(C,[C[0]+.43*dx,C[1]+.61,C[2]+.47*dz],.022,umber)
      }
    }
  }
}
// An original bird stencil, cut through by ribs and chipped paint. One
// continuous silhouette keeps it readable from the turntable in motion.
function paintedDetails(canvasMap,overlay){
  let seed=73091
  const r=()=> (seed=seed*16807%2147483647)/2147483647
  const raven=overlay(canvasMap(1536,640,(c,w,h)=>{
    const fill=(s,p)=>{c.fillStyle=s;c.fill(new Path2D(p))}
    function disc(x,y,rad,t){c.fillStyle=t;c.beginPath();c.arc(x,y,rad,0,6.284);c.fill()}
    for(let i=0;i<420;i++){
      let x=390+r()*820,y=102+r()*390
      disc(x,y,2+61*r()**2,i%3?'#171820d8':'#0e3c47b5')
      if(i%8===0)c.fillRect(x,y,1+r()*6,r()*96)
    }
    disc(852,305,248,'#c65838')
    disc(852,305,223,'#ea8e54')
    for(let j=0;j<14;j++)c.fillRect(277+r()*760,143+r()*311,130+r()*300,5+r()*9)
    const silhouette='M50,155 L740,290 Q797,209 900,210 Q975,141 1047,247 L1191,282 1047,313 Q946,458 692,398 L191,555 230,489 130,500 478,346 129,354 293,320 74,280 221,250 Z'
    c.strokeStyle='#efe4b9';c.lineWidth=24;c.stroke(new Path2D(silhouette))
    fill('#151d28',silhouette)
    fill('#38485c','M149 207L733 307 391 279 565 354 212 285 341 284Z')
    fill('#ded4ac','M852 249L962 214 1033 265 962 252Z')
    fill('#a65b39','M1030 262L1154 282 1013 284Z')
    disc(965,250,26,'#d57243');disc(971,246,14,'#221f2d');disc(974,242,6,'#fff1ca')
    for(let i=0;i<13;i++){
      const x=i*19+502;c.fillStyle=i%3?'#6d848b':'#c5cbaf'
      c.beginPath();c.moveTo(x,321);c.lineTo(x-210,409);c.lineTo(x-133,388);c.fill()
    }
    c.globalCompositeOperation='destination-out'
    for(let i=0;i<9500;i++)c.fillRect(r()*w,r()*h,1+r()**5*18,1+r()**4*6)
  }))
  const patina=overlay(canvasMap(1024,1024,(c,w,h)=>{
    // Entrained dirt below sill, long weeps off window anchors and mossy toe.
    for(let i=0;i<160;i++){
      const x=r()*w,len=90+r()**3*740
      const g=c.createLinearGradient(0,0,0,len)
      g.addColorStop(0,i%4?'#241c1d21':'#77372230');g.addColorStop(1,'#2e211a00')
      c.fillStyle=g;c.fillRect(x,0,2+r()*65,len)
      for(let n=0;n<27;n++)c.fillRect(x+(r()-r())*10,0,1+r()*3,len*r())
    }
    for(let i=0;i<21000;i++){
      c.fillStyle=i%3?'#19161a55':'#6c624178'
      c.fillRect(w*r(),h-r()**4*161,1+r()*9,1+r()*6)
    }
  }))
  // Silhouette cards are masked, double sided and rooted below the soil.
  // They sit only beyond the collision boundary, grouped around real trunks.
  const thicket=Array.from({length:4},(_,index)=>new T.MeshStandardMaterial({
    map:canvasMap(1024,1024,c=>{
      function branch(x,y,a,h,w,age){
        const tx=x+Math.cos(a)*h,ty=y+Math.sin(a)*h
        c.strokeStyle=age>1?'#827361':'#76694b';c.lineWidth=w;c.lineCap='round'
        c.beginPath();c.moveTo(x,y);c.lineTo(tx,ty);c.stroke()
        if(age>0){
          branch(tx,ty,a-.11-r()*.54,h*(.63+r()*.14),w*.65,age-1)
          branch(tx,ty,a+.1+r()*.57,h*(.63+r()*.14),w*.65,age-1)
          if(r()>.48)branch(tx,ty,a-.15+r()*.33,h*.68,w*.51,age-1)
        } else {
          for(let i=0;i<27;i++){
            const dx=r()-r(),dy=r()-r()
            c.fillStyle=['#3b3b2c','#777651','#544731','#756441','#424035','#39362b'][Math.floor(r()*6)]
            c.beginPath();c.ellipse(tx+dx*61,ty+dy*51,1.5+r()*8,1.2+r()*4.5,r()*6.28,0,6.284);c.fill()
          }
        }
      }
      for(let i=0;i<3;i++)branch(498+r()*27,1032,-Math.PI/2+(r()-.5)*.59,158+17*r(),10+r()*19,5)
      if(index===3)for(let i=0;i<3;i++)branch(506,1031,-1.37-r()*.35,172,11,4)
    }),alphaTest:.52,side:T.DoubleSide,roughness:.86
  }))
  return {raven,patina,thicket}
}

// Beyond the 67 m play limit, give the open bays several distinct layers
// of parallax. Broken sidings, parked box wagons, warehouse frontage and
// a windbreak prevent a bright blank strip behind the near window grid.
function industrialBelt({put,tile,rust,metal,iron,slab,box},local,art,thicket){
  let seed=481
  const rnd=()=> (seed=seed*16807%2147483647)/2147483647
  const pick=a=>a[Math.floor(rnd()*a.length)]
  const pi=Math.PI,A=pi/24,plane=new T.PlaneGeometry()
  const brick=tile('brick',3,2),tin=tile('metal',1,1),carbon=0x272423
  const brown=()=>pick([0x69331f,0x573a29,0x704431,0x815039])
  const tree=(angle,d,h,w)=>{
    const f=local(angle,d)
    for(let j=0;j<3;j++){
      const scale=h*(.78+.25*rnd())
      put(plane,pick(thicket),...f.p(0,scale*.5-.18,0),w,scale,1,
        pick([0x7a7471,0x837664,0x796858,0x786a5e,0x79736b]),(j-1)*.10,f.yaw+j*pi/3,0)
    }
  }
  for(let i=0;i<177;i++){
    const a=(i+rnd())*2*pi/177
    const h=6+rnd()*14
    tree(a,107+rnd()*12,h,h*(.64+rnd()*.41))
  }
  for(let i=0;i<48;i++){
    let t=i*A
    if(i===17||i===18||i===19||i===20)continue
    const f=local(t,89+3*rnd()),h=4.7+rnd()**2*7.5
    if(i%4!==1&&i%7!==3){
      const w=10.6
      f.B(0,h*.5-.058,0,w,h+.116,10,pick([0x61483c,0x765c4b,0x716459,0x414346]),i%3?brick:tin)
      f.B(0,h+.04,0,w+.51,.21,10.68,carbon,rust)
      f.B(0,h-.6,5.008,w,.94,.22,brown(),iron)
      f.B(0,h*.39,5.023,4.38,h*.748,.166,0x334043,tin)
      for(let k=-2;k<=2;k++){
        f.B(k*2.1,h*.5-.04,5.043,.157,h+.14,.263,brown(),metal)
        f.B(k*2.1,h-1.45,5.12,1.83,.75,.16,0x202a30,iron)
      }
      for(let k=0;k<3;k++)f.B(0,1+k*.73,5.16,4.47,.051,.15,0x473724,rust)
      if(i%2===1)f.A(0,1.49,5.111,3.78,2.55,art[i%16])
      if(i%5===1)f.B(0,h+1.52,0,4.7,3.15,3.5,0x62554a,tin)
    }
    const n=i%3===0?11:6
    for(let j=0;j<n;j++){
      const h=.85+rnd()**2*8.5
      tree(t+(rnd()-.5)*A,69.6+12*rnd(),h,h*(.67+rnd()*.61))
    }
  }
  const wheel=new T.CylinderGeometry(.5,.5,1,16)
  for(const [k,d,body] of [[.34,76,0x7b3624],[6.6,74,0x44535b],[11.15,76,0x764926],[24,75,0x692f22],[29.65,72,0x5a5150],[35.74,78,0x4d3730],[44.34,76,0x5a3a2d]]){
    const f=local(k*A,d)
    for(let i=-14;i<=14;i++)f.B(i*.67,.006,0,.18,.12,2.26,0x372822,rust)
    for(const s of [-1,1]){
      f.B(0,.129,s*.755,19.6,.147,.124,carbon,iron)
      for(const j of [-1,1]){
        const x=s*4.45+j*.79
        for(const side of [-1,1])put(wheel,iron,...f.p(x,.614,side*.758),.859,.195,.859,carbon,pi/2,f.yaw,0)
        f.B(x,.844,0,.28,.471,2.03,carbon,iron)
      }
      f.B(s*4.45,.955,0,3,.316,2.37,brown(),rust)
    }
    f.B(0,1.18,0,13.85,.289,2.763,0x2b2423,iron)
    f.B(0,2.85,0,13.55,3.12,2.678,body,tin)
    f.B(0,4.44,0,13.76,.14,2.8,0x493d36,rust)
    f.B(0,2.829,1.36,3.69,2.87,.103,brown(),metal)
    for(let j=-6;j<=6;j++)f.B(j*1.099,2.886,1.389,.113,3.192,.132,brown(),iron)
    for(const j of [-1,1])f.A(j*4.274,2.147,1.345,4.529,1.427,art[(Math.floor(k)+j+16)%16])
  }
  // Banks of sleepers stacked behind the interior light wells.
  for(const k of [2,5,8,10,14,22,27,30,34,37,41,46]){
    const f=local(k*A,70)
    for(let y=0;y<8;y++)for(let n=-2;n<=2;n++)
      f.B(n*.317,-.04+.102+.204*y,.12*(rnd()-.5),.299,.207,2.48,brown(),rust)
  }
}
