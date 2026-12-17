import * as T from 'three'

// The furnace aisle faces the seventh bay of the roundhouse.
export function boiler({box,put,beam,brick,iron,slab,metal,rust,glass,outArt,weather,grime}){
  const a=7*Math.PI/24,c=Math.cos(a),s=Math.sin(a)
  const p=(x,y,z)=>[(95+x)*c-z*s,y-.04,(95+x)*s+z*c]
  const B=(x,y,z,w,h,d,col,m,rx=0)=>box(...p(x,y,z),w,h,d,col,m,-a,rx)
  const L=(u,v,r=.14)=>beam(p(...u),p(...v),r,0x6d4534)
  const drum=new T.CylinderGeometry(.5,.5,1,20)
  const rusted=0x7c4734, coal=0x3b3733, lime=0xada498
  const both=[-1,1],sheet=new T.PlaneGeometry()
  function skin(tex,x,y,z,w,h,yaw){
    if(tex!=null)put(sheet,tex,...p(x,y,z),w,h,1,0xcfbeab,0,-a+yaw,0,false)
  }
  // Broken barrel flues, concrete threshold and iron guide rails.
  for(const k of both){
    B(0,.119,k*2.84,16.41,.071,.112,coal,iron)
    for(let j=-3;j<=3;j++)B(2.52*j,.142,k*2.84,.224,.055,.19,rusted,rust)
  }
  B(0,0,0,16.7,.21,16.4,0x8f8477,slab)
  for(const k of both){
    const x=11.55,z=k*6.22,h=k>0?19.4:25.8
    B(x,1.48,z,4.5,3.1,4.4,0x827668,slab)
    const stack=new T.CylinderGeometry(1.11,1.88,1,22)
    const coords=stack.attributes.uv
    for(let i=0;i<coords.count;i++)coords.setXY(i,coords.getX(i)*3,coords.getY(i)*6)
    put(stack,brick,...p(x,(h+2.9)/2,z),1,h-2.9,1,k>0?0x997562:0x9f674e)
    for(const f of [.02,.31,.62,.86,.93,.99]){
      const d=3.94-1.54*f
      put(drum,iron,...p(x,2.9+f*(h-2.9),z),d,.18,d,coal)
    }
    put(drum,rust,...p(x,h,z),2.49,.32,2.49,rusted)
    put(drum,iron,...p(x,h+.151,z),1.95,.04,1.95,0x211e1c)
    put(drum,rust,...p(9,2.12,z),1.19,4,1.19,rusted,0,-a,Math.PI/2)
    // Taper each ladder with the wall and clamp it to the iron hoops.
    const pitch=1.54/(h-2.9)/2
    const edge=y=>z+k*(2.04-pitch*(y-2.9))
    for(const j of both)L([x+j*.244,3.01,edge(3.01)],[x+j*.244,h-.21,edge(h-.21)],.054)
    for(let y=3.22;y<h-.2;y+=.393)B(x,y,edge(y),.541,.034,.064,coal,iron)
    for(let y=3.24;y<h-.27;y+=2.81)B(x,y,edge(y)-k*.159,.68,.09,.484,coal,iron)
    for(const j of both){
      skin(weather?.[k===1?1:0],x,1.53,z+j*2.204,4.432,2.92,j===1?0:Math.PI)
      skin(outArt?.[(k===j?9:14)],x,1.524,z+j*2.212,3.81,2.01,j===1?0:Math.PI)
    }
    // A broken brick envelope around the old furnace.
    B(0,.49,7.93*k,16.33,1.06,.44,lime,slab)
    B(0,9.05,7.93*k,16.46,.61,.42,lime,slab)
    B(0,6.38,7.93*k,16.4,.3,.39,coal,iron)
    for(let i=0;i<4;i++){
      const u=-6+4*i
      if(i!==(k>0?2:1)) B(u,3.46,7.93*k,4,5.74,.31,0x98644e,brick)
      if(i!==(k>0?2:1))for(const j of both){
        const face=7.93*k+.162*j,rot=j===1?0:Math.PI
        skin(weather?.[i],u,3.52,face,3.61,5.28,rot)
        if(i!==3||j<0)skin(outArt?.[(i*3+3*k+j+18)%16],u,2.49,face+.006*j,3.54,2.62,rot)
      }
      // Keep individual panes seated against the crossbar and mullions.
      B(u,7.574,7.93*k,4.04,.084,.147,coal,iron)
      for(let d=-2;d<=2;d++){
        if(d!==2||i===3)B(u+d,7.6,7.93*k,.078,2.37,.142,coal,iron)
        if(d===2)continue
        for(const j of both){
          if((i+d+j*k+6)%3===0||i===(k<0?3:1))continue
          const y=7.574+.567*j
          B(u+d+.5,y,7.93*k,.946,1.087,.051,0x77828a,glass)
          skin(grime,u+d+.5,y,7.959*k,.9,1,k===1?0:Math.PI)
        }
      }
      const damaged=i===1&&k===1||i===2&&k===-1
      for(let j=0;j<6;j++){
        const t=u+(j-2.5)*.665
        // Corrugation remnants hang from the ridge or the outer wall.
        const length=damaged?[2.45,1.52,0,0,1.89,3.5][j]:8.58
        if(!length)continue
        const mid=damaged?(j<3?length/2:8.58-length/2):4.29
        const z=k*mid*Math.cos(.302),y=11.93-mid*Math.sin(.302)
        B(t,y,z,.665,.128,length,[0x796655,0x786659,0x70655b][(i+j)%3],metal,k*.302)
        B(t+.299,y+.072,z,.049,.073,length,coal,iron,k*.302)
      }
    }
    B(0,9.3,7.99*k,16.54,.26,.29,coal,iron)
    for(const j of both){
      B(j*8,4.55,5.57*k,.356,9.25,4.87,0x996750,brick)
      B(j*8,4.65,3.18*k,.46,9.4,.33,lime,slab)
      for(const t of both)skin(weather?.[t===j?1:3],j*8+t*.183,4.17,k*5.57,4.31,8.16,t*Math.PI/2)
      skin(outArt?.[k===1?4:12],j*7.807,2.46,k*5.57,4.08,2.96,-j*Math.PI/2)
      if(k===1)B(j*8,7.35,0,.42,.19,6.24,coal,iron)
      if(outArt)put(new T.PlaneGeometry(),outArt[k>0?3:6],...p(j*8.19,2.26,k*5.57),4.19,3.15,1,0xcdbaa2,0,-a+j*Math.PI/2,0)
    }
    B(k*8,8.29,0,.39,1.76,6.21,0x84604d,brick)
    // One surviving external return flue with its cast seat.
    if(k>0){
      B(-2,.61,10.5,7.2,1.3,3.7,0x71665a,slab)
      put(drum,metal,...p(-2,2.75,10.5),3.22,6.7,3.22,0x725243,0,-a,Math.PI/2)
      for(const u of [-4.7,-2.7,-.45,.9])put(drum,rust,...p(u,2.75,10.5),3.37,.144,3.37,coal,0,-a,Math.PI/2)
    }
  }
  B(0,11.9,0,16.42,.21,.3,coal,iron)
  for(let x=-8;x<=8;x+=4){
    B(x,9.04,0,.235,.27,16.11,coal,iron)
    for(const k of both){
      B(x,4.61,k*7.93,.424,9.35,.55,lime,slab)
      L([x,9.3,k*8.18],[x,11.86,0],.26)
      L([x,9,k*3.2],[x,10.72,k*3.2])
      L([x,9,k*3.2],[x,11.89,0])
    }
  }
}
