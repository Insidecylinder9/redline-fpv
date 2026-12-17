import * as T from 'three'

// Western maintenance sidings. The workshops are a fictional extension of
// the original Grigny site. Long routes stay clear at ground and eave height.
// All measurements in metres. Plane of the existing exterior apron is -.04.
export function outworks(kit){
  const {box,beam,put,slab,brick,metal,iron,rust,basic,glass,weather,grime,outArt}=kit
  const pi=Math.PI,both=[-1,1]
  let seed=42331
  const r=()=> (seed=seed*16807%2147483647)/2147483647
  const pick=a=>a[Math.floor(r()*a.length)]
  const concrete=()=>pick([0x998f80,0x8b877f,0xaaa094,0xb3aa9d,0x868178])
  const oxide=()=>pick([0x714532,0x6d4331,0x684f43,0x625249,0x8b4c34])
  const ochre=0xba8039,steel=0x524b43,coal=0x2a2524,bone=0xdbcdb3
  const tube=new T.CylinderGeometry(.5,.5,1,12)
  const plane=new T.PlaneGeometry()
  function local(X,Z,a=0){
    const c=Math.cos(a),s=Math.sin(a)
    const p=(x,y,z)=>[X+c*x-s*z,y-.04,Z+c*z+s*x]
    const B=(x,y,z,w,h,d,col,m=slab,rx=0,rz=0,turn=0)=>box(...p(x,y,z),w,h,d,col,m,-a+turn,rx,rz)
    const R=(x,y,z,w,h,col,m=iron,rx=0,rz=0)=>put(tube,m,...p(x,y,z),w,h,w,col,rx,-a,rz)
    const L=(x,y,z,u,v,t,size,col)=>beam(p(x,y,z),p(u,v,t),size,col)
    const mark=(x,y,z,w,h,side,index)=>{
      if(outArt?.[index])put(plane,outArt[index],...p(x,y,z+.006*side),w,h,1,0xcdc1a8,0,-a+(side===1?0:pi),0,false)
    }
    function stain(mat,x,y,z,w,h,turn){
      if(mat!=null)put(plane,mat,...p(x,y,z),w,h,1,0xddcaba,0,-a+turn,0,false)
    }
    return {B,R,L,mark,stain}
  }
  // Recessed clerestory windows. The mullions carry the surviving panes.
  function sash(f,x,y,z,w,h,n){
    const {B}=f
    for(const t of both)B(x,y+t*h/2,z,w+.14,.098,.17,steel,iron)
    B(x,y-.12,z,w,.046,.094,coal,iron)
    for(let j=0;j<=n;j++){
      const u=x-w*.5+w*j/n
      B(u,y,z,.058,h,.076,oxide(),rust)
      if(j<n)for(const s of both)if(r()<.41)
        B(u+w/(2*n),y+s*h*.25-.06,z,w/n-.039,h*.5+s*.12,.027,pick([0xb9b9ae,0x9eaba8,0x848482]),glass)
    }
  }
  function chips(f,x,z,w,y,sign){
    // Individual rain streaks run from the roof return down the outer face.
    for(let j=0;j<9;j++){
      const h=.07+1.05*r()**2
      f.B(x+(r()-.5)*w*.97,y-h*.5,z+sign*.005,.018+.096*r(),h,.023,pick([0x7c5840,0x776657,0x766b60]),rust)
    }
  }
  function pier(f,x,z,h,w){
    const {B}=f
    B(x,.218,z,w+.47,.51,w+.43,0x67605a)
    B(x,.49,z,w+.24,.102,w+.17,oxide(),rust)
    B(x,1.62,z,w,2.19,w,concrete())
    B(x,2.57,z,w+.012,.09,w+.012,oxide(),rust)
    B(x,(h+2.7)/2,z,w,h-2.69,w,concrete())
    B(x,h-.24,z,w+.18,.44,w+.21,0x786f63)
    for(const s of both){
      B(x+s*(w/2+.033),.964,z,.076,.88,.152,oxide(),iron)
      B(x+s*(w/2+.068),1.19,z,.043,.082,.082,steel,metal)
    }
  }
  function shed(f,n,width,eave,style){
    const {B,R,L,mark}=f,d=6.1,length=n*d,half=length/2
    const pitch=.32,crest=eave+width*pitch
    // A shallow central service trench has been filled. Only the metal
    // track plates survive, keeping the straight dive out through both ends.
    for(const s of both){
      B(0,.019,s*.76,length+5.52,.069,.143,oxide(),rust)
      B(0,.063,s*.76,length+5.58,.04,.081,0x92877a,iron)
      for(let k=0;k<n*3+2;k++)B(-half-.78+k*d/3,.024,s*.76,.218,.058,.326,steel,iron)
      B(0,eave-.36,s*width,length+.71,.605,.41,0x746755)
      B(0,eave-.04,s*width,length+.79,.138,.54,oxide(),rust)
      B(0,crest-.084,s*.09,length+.40,.22,.185,steel,iron)
    }
    for(let j=0;j<=n;j++){
      const x=j*d-half
      B(x,eave-.26,0,.189,.219,2*width+.31,oxide(),rust)
      B(x,eave+width*pitch*.5-.12,0,.137,width*pitch+.17,.178,steel,iron)
      for(const s of both){
        const z=s*width
        pier(f,x,z,eave-.27,.48)
        for(const t of both){
          f.stain(grime,x,4.41,z+t*.245,.45,3.53,t===1?0:pi)
          f.stain(weather?.[j%4],x+.245*t,1.51,z,.46,1.73,t*pi/2)
        }
        L(x,eave-2.04,z,x,eave-.26,z-1.88*s,.17,steel)
        L(x,eave,z,x,crest,0,.238,oxide())
        for(let k=0;k<4;k++){
          const v=width*k/4,u=v+width/4
          L(x,k%2?crest-pitch*v:eave-.26,s*v,x,k%2?eave-.26:crest-pitch*u,s*u,.093,steel)
        }
        if(j===n)continue
        const mid=x+d*.5
        // Surviving infill occurs in groups, not at every opening.
        const wall=style===0?(s<0?[0,1,4,7]:[0,5,6]):(s>0?[1,2,5]:[0,3])
        if(wall.includes(j)){
          const face=z+s*.17
          B(mid,.327,z,d-.46,.765,.378,0x665f57)
          B(mid,1.95,z,d-.46,2.57,.34,style?0x9c6e53:0x806457,brick)
          B(mid,3.26,z,d-.397,.148,.47,concrete())
          mark(mid,1.97,face,d-.62,2.45,s,(j+style*3+(s>0?6:0))%16)
          mark(mid,1.97,z-s*.17,d-.62,2.45,-s,(j+10+style)%16)
          B(mid,eave-1.26,z,d-.467,1.25,.34,concrete())
          for(const t of both){
            f.stain(weather?.[(j+style)%4],mid,1.95,z+t*.173,d-.589,2.54,t===1?0:pi)
            f.stain(grime,mid,eave-1.26,z+t*.174,d-.50,1.21,t===1?0:pi)
          }
          chips(f,mid,face,d-.5,eave-.66,s)
          sash(f,mid,(3.31+eave-1.87)/2,z,d-.46,eave-1.87-3.31,7)
        }else if((j+style)%4===1){
          B(mid,eave-1.07,z,d-.44,.94,.177,oxide(),metal)
          for(let k=0;k<16;k++){
            const h=.17+.93*r()
            B(mid-2.58+k*.342,eave-1.48-h/2,z,.358,h,.061,oxide(),rust,.1*(r()-.5))
          }
        }
        for(let k=0;k<4;k++){
          const u=width*k/4
          B(mid,crest-pitch*u+.096,s*u,d+.04,.16,.098,steel,iron)
          if((j===2&&k>1)||(j===5&&k===1)||r()<.14)continue
          const color=pick([0x84786a,0x706d68,0x858077,0x645b53,0x656461])
          const v=u+width/8
          B(mid,crest-pitch*v+.186,s*v,d+.025,.093,width*.25*Math.hypot(1,pitch)+.023,color,metal,s*Math.atan(pitch))
          // Standing seams disappear individually above missing sheets.
          for(let t=0;t<5;t++)B(mid-2.44+t*1.22,crest-pitch*v+.24,s*v,.041,.045,width*.25*Math.hypot(1,pitch),steel,iron,s*Math.atan(pitch))
        }
        if(j%4===style){
          R(x,4.15,z+s*.36,.161,8.38,0x786d5f)
          for(let k=1;k<8;k+=2)B(x,k,z+s*.274,.25,.071,.38,oxide(),rust)
          L(x,8.21,z+s*.36,x,eave,z,.13,steel)
        }
      }
    }
    for(const s of both){
      const x=s*half
      B(x,eave-.6,0,.32,.638,2*width,steel,metal)
      for(let j=-4;j<=4;j++){
        const z=width*j/5,h=pitch*(width-Math.abs(z))-.2
        B(x,eave-.13+h/2,z,.12,h+.154,width/5,oxide(),metal)
      }
      // Cracked, stopped rollers under the end lintel.
      for(const t of both)R(x+s*.19,eave-.82,t*width*.61,.38,width*.77,oxide(),rust,pi/2)
    }
  }
  shed(local(-116,-28),8,10.3,8.56,0)
  shed(local(-91,80,pi/2),6,9.11,9.43,1)

  // Concrete frame with stripped cladding, open stair bays and spalled
  // perimeter beams. Keep slab openings clear from the ground to the roof.
  function deck(f,n,stories){
    const {B}=f
    for(let j=0;j<=n;j++)for(const z of [-9,0,9]){
      const x=(j-n/2)*7
      B(x,stories*2.6-.025,z,.68,stories*5.2+.11,.68,concrete())
      B(x,.221,z,.94,.594,.94,0x746959)
      B(x,.593,z,.807,.198,.807,steel,iron)
      for(let k=0;k<stories;k++){
        const y=k*5.2
        B(x,y+4.534,z,.934,.327,.967,0x71695d)
        B(x,y+4.225,z,.821,.428,.801,0x908579)
        for(const t of both){
          const face=(j+k+(t>0?2:0))%4
          f.stain(weather?.[face],x,y+2.24,z+t*.345,.652,3.571,t>0?0:pi)
          f.stain(grime,x+t*.345,y+2.22,z,.647,3.517,t*pi/2)
          if((j+k+z)%3!==0)f.mark(x,y+1.72,z+t*.343,.614,1.617,t,(face*3+k)%16)
        }
      }
    }
    for(let h=1;h<=stories;h++){
      const y=h*5.2
      for(const z of [-9,0,9])B(0,y-.21,z,n*7+.53,.62,.68,0x84796d)
      for(let j=0;j<=n;j++){
        B((j-n/2)*7,y-.24,0,.46,.54,18,concrete())
        if(j<n)for(const s of both){
          if((j+h+(s>0?2:0))%4===1)continue
          const x=(j+.5-n/2)*7
          B(x,y,s*4.5,7,.26,9,concrete())
          f.stain(weather?.[(j+h)%4],x,y-.205,s*9.345,6.291,.597,s>0?0:pi)
          if((j+h+(s>0?1:0))%3===0){
            // Bonded remnants sit behind the outer lip, clear of the gap.
            B(x,y+.294,s*8.846,4.34,.424,.317,0x83563e,brick)
            B(x-.41,y+.601,s*8.846,3.11,.238,.31,0x906248,brick)
            for(let a=0;a<5;a++)B(x-1.91+a*.469,y+.816,s*8.846,.453,.221,.303,0x785036,brick)
            for(let i=0;i<4;i++)B(x-1.49+.784*i,y+.918,s*8.84,.031,1.22-i*.109,.035,0x5d4032,rust)
          }
          if((j+h)%2===0)f.mark(x,y-.202,s*9.347,5.29,.523,s,(j*h+8)%16)
        }
      }
    }
  }
  deck(local(-115,31),7,3)
  deck(local(-47,-106),6,2)
  {
    const {B,L}=local(-92,-75)
    for(const s of both){
      B(s*10,.06,0,.21,.18,42,steel,iron)
      for(const t of both){
        B(s*10,.53,t*5,.94,.88,3.46,coal,iron)
        L(s*10,.74,t*5,s*8.4,14,t*2.1,.67,ochre)
      }
      B(s*8.4,13.9,0,.93,1.04,5.24,oxide(),rust)
      B(0,14.63,s*2.1,27,1.18,.81,ochre,metal)
    }
    B(-4,15.56,0,5.1,.88,5.64,steel,iron)
    B(-4,17.04,0,3.7,2.32,3.12,oxide(),metal)
    B(-4,18.27,0,4.05,.24,3.55,coal,iron)
    for(const s of both){
      for(let j=-5;j<=5;j++){
        B(2.45*j,14.631,s*2.512,.124,1.153,.114,steel,rust)
        if(j<5)L(2.45*j,14.05,s*2.531,2.45*j+2.45,15.2,s*2.531,.089,steel)
      }
      for(const h of [14.08,15.17])B(0,h,s*2.533,27.02,.101,.159,steel,iron)
      for(let j=-1;j<=1;j++)B(-4+j*1.086,17.37,s*1.577,1.023,.864,.07,0x53666d,glass)
    }
  }
  {
    const {B,R}=local(-43,112)
    for(const x of [-14,0,14]){
      R(x,6.97,0,7.9,14.06,concrete(),slab)
      R(x,14,0,8.34,.41,oxide(),rust)
      R(x,14.29,0,6.92,.39,steel)
    }
    B(0,14.59,0,34,.39,2.6,oxide(),iron)
    for(const s of both){
      B(0,15.69,1.169*s,34,.076,.071,steel,iron)
      for(let j=-8;j<=8;j++)B(2.094*j,15.22,s*1.17,.058,1.114,.066,steel,iron)
    }
  }
}
