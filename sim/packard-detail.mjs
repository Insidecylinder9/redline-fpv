// Surface dressing in existing batches. An independent sequence keeps the
// buildings, measured footprint, collision bounds and traffic lanes unchanged.
export function packardDetail({box,floor,basic,glass},factory,{rubble,cast,pool,rain}){
  let seed=75987
  const rand=()=> (seed=seed*48271%2147483647)/2147483647
  const pick=items=>items[Math.floor(rand()*items.length)]
  const tau=2*Math.PI
  const mortar=[0xcfc4ad,0x82746b,0xeee2c9,0xa59989]
  const terracotta=[0xb96441,0x994932,0xe69463,0x763c2a,0xbc7550]
  const stalk=[0xb79455,0xb5a078,0x8c784f,0x665036]
  // Loose gravel and broken masonry fall away from the largest piece.
  function spill(x,z,y,size){
    const a=rand()*tau
    for(let j=0;j<7;j++){
      const d=(.05+j*.14)*size,t=a+j*2.4+rand()*.55
      const w=(.28-j*.029)*(.73+.49*rand())*size
      const h=w*(.19+.29*rand()),brick=rand()<.61
      box(x+d*Math.cos(t),y+h*.36,z+d*Math.sin(t),w,h,w*(.45+.23*rand()),
        brick?pick(terracotta):pick(mortar),brick?rubble:cast,t,.28*(rand()-.5),.44*(rand()-.5))
    }
  }
  // Bent blades lean away from the crack, keeping the roots together.
  function weeds(x,z,y,height){
    const color=pick(stalk)
    for(let j=0;j<6;j++){
      const a=j*2.4+rand(),lean=.22+rand()*.86,h=height*(.5+.5*rand())
      const reach=Math.sin(lean)*h*.5
      box(x+Math.sin(a)*reach,y+Math.cos(lean)*h*.48,z+Math.cos(a)*reach,
        .021+rand()*.028,h,.013,j<4?color:pick(stalk),basic,a,lean)
    }
  }
  function scraps(x,z,y){
    const a=rand()*tau,w=.12+rand()*.13
    const color=pick([0xe4d6bb,0xc7b394,0xe9e5d7,0xc89068])
    // Two curling sections and a narrower, torn corner.
    for(let j=0;j<3;j++){
      const offset=(j-1)*w*.36
      box(x+Math.cos(a)*offset,y+.017+(j===2?.02:0),z-Math.sin(a)*offset,
        w*.38,.007,w*(j===2?.39:.69),color,basic,a,.085,[.14,-.11,.49][j])
    }
  }
  function shards(x,z,y){
    for(let j=0;j<5;j++){
      const angle=rand()*tau,d=.36*rand(),w=.043+.15*rand()
      box(x+Math.sin(angle)*d,y+.014,z+Math.cos(angle)*d,w,.008,w*(.16+.4*rand()),
        pick([0xd9ecff,0x819baa,0xb8c8c6]),glass,angle,.34*(rand()-.5),.32*(rand()-.5))
    }
  }

  // Concentrate debris on the unpaved strip between the walk and the plant,
  // leaving a few metres clear between groups and the drive cuts open.
  for(const side of [-1,1]){
    for(const row of [-84,-76,-69,-57,-51,-32,-24,-18,12,17,22,26,33,37,43,48,64,78]){
      const z=row+rand()*2.4,x=side*(17.78+rand()*2.67)
      floor(x,z,1.7+rand()*1.8,.42+rand()*.61,pick(rain),0xceb297,.066)
      if(row>0&&row<50)floor(x,z,3.67,2.48,pool,0xffffff,.062)
      spill(x,z,.027,.98+rand()*.7)
      if(rand()<.63)spill(x+side*.72,z+.63,.027,.65+rand()*.43)
      if(rand()<.6)scraps(x-side*.63,z-.68,.031)
      for(let k=0;k<3;k++){
        const xx=side*(16.43+rand()*.59)
        weeds(xx,z+k*.32,.023,.16+rand()*.41)
      }
      if(rand()<.39)shards(x,z+.91,.031)
    }
  }

  // Repeat the structural grid so that the dust, paper and glass sit at
  // the real column bases. Keep the middle of each bay open for low passes.
  for(const [x0,x1,z0,z1,,id] of factory){
    if(!id.endsWith('-drive'))continue
    const nx=Math.round((x1-x0)/6.45),nz=Math.round((z1-z0)/6.45)
    const dx=(x1-x0)/nx,dz=(z1-z0)/nz
    for(let j=nz;j>=0;j--){
      const z=z0+dz*j
      if(z< -108||Math.abs(z)<3.35)continue
      for(let i=0;i<=nx;i++){
        const x=x0+i*dx,s=i===nx?-1:1,t=j===nz?-1:1
        if(rand()<.68)floor(x+s*dx*.5,z,dx-.12,.13+rand()*.31,pick(rain),0xb59e88,.063)
        if(rand()<.46)continue
        const xx=x+s*(.31+rand()*.32),zz=z+t*(.37+rand()*.29)
        floor(xx,zz,1.34,.69,pick(rain),0xddcabc,.064)
        spill(xx,zz,.048,.59+rand()*.6)
        if(rand()<.6)shards(xx+s*.34,zz+t*.39,.05)
        if(rand()<.36)scraps(xx-s*.31,zz+t*.55,.05)
        if((i===0||i===nx)&&rand()<.61)weeds(xx,zz,.048,.18+rand()*.19)
      }
    }
  }
}
