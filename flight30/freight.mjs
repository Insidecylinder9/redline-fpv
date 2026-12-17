import * as T from 'three'

// Eastern service yard. Coordinates in m. Leave the 10 m centre exit clear.
export function freight({box,put,metal,iron,brick,rust,slab,basic,beam,outArt,grime,weather}) {
  const sides=[-1,1], half=Math.PI/2
  const sheet=new T.PlaneGeometry()
  const wheel=new T.CylinderGeometry(.5,.5,1,10)
  const dark=0x393536, brown=0x6c4330, concrete=0x999083
  // Local X follows the track. Local Z is across the track.
  function frame(x,z,angle) {
    const c=Math.cos(angle),s=Math.sin(angle)
    const P=(u,y,v)=>[x+c*u-s*v,y,z+s*u+c*v]
    const B=(u,y,v,w,h,d,col,mat,tilt=0)=>box(...P(u,y,v),w,h,d,col,mat,-angle,tilt)
    function skin(tex,u,y,v,w,h,side){
      if(tex!=null)put(sheet,tex,...P(u,y,v),w,h,1,0xd4c5b2,0,-angle+(side<0?Math.PI:0),0,false)
    }
    return {P,B,skin}
  }
  function track(a,b) {
    const length=Math.hypot(b[0]-a[0],b[1]-a[1])
    const {B}=frame((a[0]+b[0])/2,(a[1]+b[1])/2,Math.atan2(b[1]-a[1],b[0]-a[0]))
    B(0,-.024,0,length+.14,.113,3.05,0x716455,slab)
    const ties=Math.ceil(length/.8)
    for(let i=0;i<ties;i++)B(length*((i+.5)/ties-.5),.066,0,.2,.1,2.38,brown,rust)
    for(const s of sides){
      B(0,.166,s*.755,length+.085,.124,.083,0x8d8276,iron)
      B(0,.221,s*.755,length+.081,.019,.109,0xa2998a,metal)
      for(let i=0;i<ties;i+=2)B(length*((i+.5)/ties-.5),.112,s*.755,.164,.04,.233,brown,rust)
    }
  }
  function buffer(x,z,angle){
    const {B}=frame(x,z,angle)
    for(const s of sides)B(0,.49,s*.76,.38,1.09,.23,brown,iron)
    B(0,1.02,0,.23,.31,2.45,0x993a27,rust)
  }
  function wagon(x,z,angle,col){
    const {P,B,skin}=frame(x,z,angle)
    const id=Math.floor(Math.abs(x+z))
    B(0,1.144,0,13.18,.32,2.69,dark,iron)
    for(const s of sides){
      for(const j of [-4.92,-3.55,3.55,4.92])
        put(wheel,iron,...P(j,.625,s*.755),.8,.193,.8,dark,half,-angle,0)
      B(s*4.22,.948,0,2.54,.26,1.87,brown,rust)
      B(0,2.72,s*1.337,3.13,2.68,.135,0x6b5345,metal)
      const t=s*1.324
      for(let i=-3;i<=3;i++){
        const u=i*2.077
        if(i===0)continue
        B(u,2.74,t,.106,2.93,.108,dark,iron)
        if(i===-1||i===3)continue
        skin(weather?.[(i+id+4)%4],u+1.04,2.73,1.309*s,1.985,2.69,s)
      }
      // Tags continue behind the vertical stiles of the box wagon.
      for(const j of sides){
        skin(outArt?.[(id+7*j+2*s+16)%16],j*3.921,2.626,1.316*s,4.3,1.97,s)
        B(j*1.475,2.73,s*1.409,.102,2.75,.071,brown,iron)
        B(j*6.528,1.043,s*.673,.342,.178,.191,dark,iron)
        B(j*6.666,1.041,s*.673,.158,.322,.325,0x543c31,rust)
      }
      B(0,4.076,1.38*s,4.84,.118,.174,brown,rust)
      B(0,1.422,1.394*s,3.311,.118,.165,dark,iron)
      skin(grime,0,2.697,s*1.408,2.91,2.49,s)
      skin(outArt?.[(id+3*s+16)%16],0,2.513,s*1.414,2.75,1.76,s)
      B(.91*s,2.43,s*1.43,.044,.818,.087,dark,iron)
      for(let i=0;i<6;i++)B(-5.765,1.258+i*.368,s*1.363,.531,.051,.16,dark,iron)
      for(const j of sides)B(-5.765+.26*j,2.159,s*1.407,.051,2.145,.073,brown,rust)
      for(let i=-3;i<=3;i++)B(6.45*s,2.747,i*.365,.089,2.89,.069,brown,iron)
      for(let i=-4;i<=4;i++)B(.703*i+s*3.363,4.277,0,.048,.079,2.729,dark,iron)
    }
    B(0,2.74,0,12.91,2.92,2.608,col,metal)
    B(0,4.217,0,13.164,.124,2.78,0x62584c,rust)
  }
  function shed(x,z,angle,paint){
    const {P,B,skin}=frame(x,z,angle),id=Math.round(Math.abs(z)+x)
    B(0,-.034,0,42.4,.14,13.4,concrete,slab)
    for(const s of sides){
      for(let i=-3;i<=3;i++){
        B(7*i,3.484,6.17*s,.292,7.09,.302,brown,iron)
        const u=7*i+3.5
        B(7*i,.36,6.17*s,.687,.746,.707,0x898071,slab)
        B(7*i,.884,6.17*s,.483,.379,.473,0x564334,rust)
        if(i<3&&i!==0&&i!==-2){
          B(u,2.16,6.17*s,7,4.36,.17,paint,brick)
          B(u,4.341,6.17*s,7,.197,.284,concrete,slab)
          for(const j of sides){
            skin(weather?.[(i+4+id)%4],u,2.184,6.17*s+.091*j,6.77,4.109,j)
            skin(outArt?.[(id+5*i+3*j+4*s+32)%16],u,1.921,6.17*s+.098*j,6.35,3.129,j)
          }
          for(let j=0;j<6;j++){
            const k=u-2.7+j*1.08
            if((id+i+j)%4!==1)B(k,5.48,6.17*s,1.043,2.132,.084,0x76695e,metal)
            B(k-.54,5.396,6.17*s,.082,2.241,.13,dark,iron)
          }
        }
      }
      B(0,6.818,6.17*s,42.4,.783,.26,dark,iron)
      // Laced trusses run from each pier to the ridge. Keep entire gaps
      // under the missing roof for dive entries, only frame the edges.
      for(let i=-3;i<=3;i++){
        const u=7*i
        beam(P(u,7,6.67*s),P(u,8.4,0),.23,brown)
        beam(P(u,6.93,2.58*s),P(u,7.75,2.58*s),.103,dark)
        beam(P(u,6.93,2.58*s),P(u,8.41,0),.107,dark)
        beam(P(u,5.19,6.17*s),P(u,6.9,4.39*s),.167,brown)
      }
      for(let i=-3;i<3;i++){
        const u=7*i+3.5
        const gap=i===-1&&s<0||i===1&&s>0
        if(!gap)B(u,7.657,3.32*s,7.04,.149,.126,dark,iron)
        for(let j=0;j<7;j++){
          let length=6.85
          if(gap)length=[6.85,1.38,0,0,0,.87,2.27][j]
          else if((id+9*i+3*j+s)%13===0)length=2.119
          if(!length)continue
          const along=j<4?length/2:6.85-length/2
          const y=8.441-along*Math.sin(.21),v=s*along*Math.cos(.21)
          B(u+j-3,y,v,.999,.125,length,paint,metal,s*.21)
          B(u+j-2.56,y+.061,v,.067,.079,length,brown,rust,s*.21)
        }
      }
    }
    B(0,8.41,0,42.37,.223,.296,dark,iron)
    for(let i=-3;i<=3;i++){
      B(7*i,6.91,0,.29,.31,12.65,brown,iron)
      B(7*i,7.66,0,.14,1.538,.14,dark,iron)
    }
  }
  for(const sign of sides){
    for(const radius of [75,81]){
      const x=36+radius,z=sign*(38+radius)
      let last=[x,sign*8]
      const to=p=>{track(last,p);last=p}
      to([x,sign*38])
      for(let i=1;i<=24;i++){
        const t=half*i/24
        to([36+radius*Math.cos(t),sign*(38+radius*Math.sin(t))])
      }
      to([14,z])
      buffer(x,sign*8.45,half)
      buffer(14.6,z,0)
    }
    wagon(111,sign*18,half,sign>0?0x703b29:0x586675)
    wagon(117,sign*30,half,0x7e5633)
    wagon(25,sign*113,0,0x814632)
    box(121.8,-.04,sign*38,5.13,.104,61,0x787369,slab)
    box(45,-.04,sign*124,61,.104,5.13,0x757269,slab)
    shed(132,sign*31,half,sign>0?0x886f5e:0x706155)
    shed(44,sign*135,0,sign>0?0x6c625a:0x806457)
  }
}
