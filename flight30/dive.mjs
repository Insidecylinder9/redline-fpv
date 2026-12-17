import * as T from 'three'

// Derelict north workshop. Three storeys and a clear lift shaft.
// The centreline at x=2 exits toward the roundhouse along +Z.
export function dive({box:B,beam,slab,iron,metal,rust,brick,put,outArt,weather,grime}){
  const skin=new T.PlaneGeometry(),pi=Math.PI
  let seed=991
  const r=()=> (seed=seed*16807%2147483647)/2147483647
  const wash=(mat,x,y,z,w,h,a)=>put(skin,mat,x,y,z,w,h,1,0xd7c9b6,0,a,0,false)
  const stain=()=>weather[Math.floor(4*r())]
  const sides=[-1,1]
  const grey=0xa9a094,dark=0x756e63,steel=0x5b4133,clay=0x996650
  const X=i=>-10+8*i,Z=j=>-108+7*j
  for(let i=0;i<=4;i++)for(let j=0;j<=5;j++){
    const x=X(i),z=Z(j)
    B(x,7.15,z,.58,14.58,.58,(i+j)%3?grey:dark,slab)
    B(x,.32,z,.91,.83,.91,dark,slab)
    for(const s of sides){
      wash(grime,x,1.94,z+s*.294,.551,2.36,s>0?0:pi)
      wash(stain(),x+s*.294,2.25,z,.553,2.99,s*pi/2)
    }
    B(x,.73,z,.754,.09,.759,0x62554b,iron)
    // Missing corners of the cast jacket expose the original oxide bars.
    const side=(i+j)%2?1:-1
    const y=.89+r()*1.5
    for(let h=0;h<4;h++)
      B(x+side*.277,y+h*.078,z-.257,.055+r()*.072,.103,.135+r()*.089,h%2?dark:0x796657,slab,0,.07)
    B(x+side*.301,y+.12,z-.284,.029,.62,.026,steel,rust)
    for(const h of [y-.18,y+.42])B(x+side*.27,h,z-.284,.122,.045,.049,dark,iron)
  }
  for(let k=1;k<=3;k++){
    const y=4.8*k
    for(let i=0;i<=4;i++)B(X(i),y-.28,-90.5,.5,.61,35.44,dark,slab)
    for(let j=0;j<=5;j++)B(6,y-.23,Z(j),32.46,.56,.54,grey,slab)
    for(let i=0;i<4;i++)for(let j=0;j<5;j++){
      if(i===1&&j===2)continue
      if(k===3&&[0,4,8,14,16,17].includes(i*5+j))continue
      if((k===2&&i===3&&j===3)||(k===1&&i===0&&j===1))continue
      B(X(i)+4,y-.035,Z(j)+3.5,7.99,.22,6.99,(i+j+k)%4?grey:0x908476,slab)
    }
    // Tie lines and short bent bars at the old lift sill. Keep a generous
    // rectangle down the shaft for the dive and pull-out towards the dome.
    for(const s of sides){
      const z=-90.5+s*3.5
      wash(stain(),2,y-.24,z-s*.276,7.31,.521,s<0?0:pi)
      wash(grime,2+s*3.744,y-.27,-90.5,6.29,.568,-s*pi/2)
      for(let j=0;j<8;j++){
        const x=-1.251+j*.907+r()*.178,w=.13+r()*.226
        B(x,y-.093,z-s*.268,w,.165,.092,dark,slab,0,0,r()*.12)
        if(r()>.46){
          const b=[x,y-.09,z-s*(.375+r()*.094)]
          beam([x,y-.09,z-s*.238],b,.024,steel)
          beam(b,[x+.067,y-.164,z-s*.39],.024,steel)
        }
      }
      for(const j of [0,5])wash(stain(),6,y-.235,Z(j)+s*.277,31.96,.53,s>0?0:pi)
    }
    // Long punched ribbons leave a generous slot between sill and lintel.
    for(const j of [0,5])for(let i=0;i<4;i++){
      if(i===1||(!i&&k===1))continue
      const x=X(i)+4,z=Z(j)
      B(x,y-4.24,z,7.42,1.13,.35,k===1?clay:grey,k===1?brick:slab)
      B(x,y-3.66,z,7.57,.13,.54,dark,slab)
      for(const s of sides){
        wash(stain(),x,y-4.24,z+s*.179,7.35,1.09,s>0?0:pi)
        if(k===1||r()<.36)wash(outArt[(i*3+j+k+(s>0?4:0))%16],x-.53,y-4.23,z+s*.185,5.17,.99,s>0?0:pi)
        B(x,y-3.58,z+s*.18,7.42,.046,.062,steel,rust)
      }
      if(i===3&&j===0){
        B(x,y-1.97,z,7.44,3.29,.29,clay,brick)
        for(const s of sides)wash(stain(),x,y-2.02,z+s*.15,7.37,3.04,s>0?0:pi)
      }
      else B(x+2.51,y-2.11,z,.093,3.17,.14,steel,rust)
    }
    for(const i of [0,4])for(let j=0;j<5;j++){
      if(j===2||(j===3&&i===4)||(j===1&&k===2))continue
      const x=X(i),z=Z(j)+3.5
      B(x,y-4.26,z,.39,1.14,6.45,j===4?clay:dark,j===4?brick:slab)
      B(x,y-3.68,z,.51,.14,6.49,grey,slab)
      for(const s of sides){
        wash(stain(),x+s*.201,y-4.26,z,6.36,1.13,s*pi/2)
        if(i===4&&k<3)wash(outArt[2+j+3*k],x+s*.21,y-4.28,z,5.96,.98,s*pi/2)
      }
      if(j===0){
        B(x,y-2.11,z,.29,3.12,6.44,clay,brick)
        for(const s of sides){
          wash(stain(),x+s*.151,y-2.11,z,6.35,3.03,s*pi/2)
          if(k===1)wash(outArt[i+2+(s>0?5:0)],x+s*.157,y-2.21,z,5.52,2.53,s*pi/2)
        }
      }
    }
  }
  // The surviving row of roof monitors is confined to the east wing.
  for(const j of [0,1,3]){
    const z=Z(j)+3.5
    for(const x of [6,14,22]){
      B(x,15.01,z+2.95,.17,1.38,.16,steel,iron)
      beam([x,14.43,z-2.94],[x,15.7,z+2.95],.15,steel)
    }
    // The front and back cross-members seat on real posts or roof beams.
    // Corrugations left after collapse remain attached to the lower rail.
    for(const s of sides)B(14,15.055+s*.61,z+s*2.93,16.23,.145,.135,steel,iron)
    for(let i=0;i<24;i++){
      if((i+j*4)%13===7)continue
      const x=6.284+i*.67,torn=(i+3*j)%13<=3
      const run=torn?1.3+3.25*r():6.13
      const t=-.212+(torn?.09*r():0),mid=z-2.99+run/2*Math.cos(t)
      const h=14.516-run/2*Math.sin(t)
      B(x,h,mid,.676,.073,run,i%5===2?0x82766b:0x62584d,metal,0,t)
      B(x-.303,h+.038,mid,.045,.062,run,steel,rust,0,t)
    }
  }
}
