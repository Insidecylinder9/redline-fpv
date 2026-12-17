// An abandoned ore conveyor tied into the tower's upper deck. The middle
// transfer bay has lost both its belt and its roof, leaving a vertical line
// at [51, *, 3] and a transverse opening at [51, 16.2, *].
export function yard({block,box,beam,strut,incline,cylinder,solid,sign,banner,metal,iron,slab,tile,basic,rust}){
  const stations = [35.6,40,44.4,48.8,53.2,57.6,62,66.4]
  const sides = [-1,1], middle=3, z=3, half=2.65
  const steel=0x493a32, web=0x773e28, oxide=0xa65834, coal=0x2c2b2a
  const brass=0xdaa449, dark=0x242529, zinc=0xbfbab1
  const sheet=tile('metal',1.7,1.2,{metalness:.32,roughness:.68})
  const deck=tile('floor',1,1)
  const plate=banner('C V   0 4   /   E A S T','#342e2a','#ebc887')
  const stencil=banner('S I E R R A    M I L L','#823e29','#f4e3c2')
  // A pair of stringers carries the remaining belt on either side of the
  // breach. The two exposed roller beds mark the edges of the shaft.
  function belt(x,i) {
    block(x,14.39,z,4.36,.57,1.64,coal,iron)
    for(const s of sides){
      box(x,14.38,z+s*.82,4.4,.16,.10,oxide)
      for(const offset of [-1.67,0,1.67]){
        box(x+offset,14.36,z+s*.85,.10,.62,.10,steel)
        box(x+offset,14.13,z+s*.85,.22,.064,.26,zinc)
      }
    }
    if(i===2||i===4){
      for(let j=-4;j<=4;j++){
        const xx=x+j*.485
        box(xx,14.71,z,.13,.13,1.61,0x766052,basic,0,0,.64)
        for(const s of sides)box(xx,14.71,z+s*.83,.072,.075,.21,brass)
      }
      // A torn section hangs from the last two rollers.
      const dir=i===2?1:-1
      incline(x+dir*2.15,14.16,z,.09,1.17,1.48,dark,deck,0,0,dir*.16)
    }else{
      box(x,14.72,z,4.38,.085,1.55,dark)
      for(let j=-2;j<=2;j++)box(x+j*.86,14.765,z,.035,.013,1.52,0x454340)
    }
  }

  // Deep flanged longitudinal chords carry across the missing bay. The
  // hanging lower flanges and riveted splice plates cast separate shadows.
  for(const s of sides){
    const edge=z+s*half
    for(const [y,h] of [[13.71,.49],[18.04,.28]]){
      block(51,y,edge,31.12,h,.13,web)
      for(const direction of sides)box(51,y+direction*h/2,edge,31.12,.06,.33,steel)
    }
    for(const [i,x] of stations.entries()){
      block(x,15.98,edge,.225,4.1,.22,i%3===0?oxide:web)
      for(const y of [13.77,17.95]){
        box(x,y,edge+s*.18,.46,.48,.055,0x643b30)
        for(const u of sides)for(const v of sides)
          box(x+u*.15,y+v*.15,edge+s*.22,.049,.047,.041,0x99816a)
      }
      // Knee braces stop short of the centre so the longitudinal line is
      // open in both directions. Each end has a visible clearance marker.
      strut([x,17.12,edge],[x,18.02,edge-s*.94],.12,steel)
      if(i===0||i===stations.length-1){
        for(let j=0;j<6;j++)
          box(x,14.17+j*.24,edge,.28,.235,.28,j%2?coal:brass)
      }
    }
    for(let i=0;i<7;i++){
      const a=stations[i],b=stations[i+1],x=(a+b)*.5
      if(i===middle){
        // Only the outside maintenance strips survive here. The shaft
        // stays clear from above the ridge down to the apron.
        block(x,14.01,edge-s*.22,4.38,.15,.56,0xb09279,iron)
        for(const u of sides)box(x+u*2.07,14.10,edge-s*.22,.14,.05,.55,brass)
        continue
      }
      const high=(i%2)===(s>0?1:0)
      strut([a,high?17.97:14,edge],[b,high?14:17.97,edge],.16,i%3?oxide:steel)
      // The cladding is in different states of repair on the two sides.
      const full=s>0 ? i===1||i===6 : i===0||i===4
      if(full){
        block(x,15.42,edge+s*.17,4.23,2.78,.065,0xe2d6c8,metal)
        block(x+.51,17.44,edge+s*.175,3.18,.86,.078,0xc5afa2,rust)
        for(let j=-4;j<=4;j++)box(x+j*.46,15.43,edge+s*.216,.037,2.72,.07,0x70675b)
        for(const y of [14.2,16.8])box(x,y,edge+s*.236,4.36,.09,.06,steel)
      }else if((i===2&&s>0)||(i===5&&s<0)){
        // Bent remnants pivot about the eaves. Their collision volume
        // follows the visible sheet, so the lower gap remains open.
        incline(x-.52,17.13,edge+s*.56,2.84,1.78,.07,0xdba888,sheet,0,-.51*s,.09)
      }
      for(let j=0;j<3;j++){
        const xx=a+.14+j*1.42
        box(xx,14.63,edge-s*.24,.052,1.11,.055,oxide)
      }
      for(const y of [14.59,15.17])
        box(x,y,edge-s*.24,4.38,.05,.052,y>15?brass:oxide)
    }
  }

  for(const [i,x] of stations.entries()){
    block(x,13.77,z,.20,.35,5.44,steel)
    block(x,18.04,z,.17,.21,5.59,coal)
    for(const s of sides){
      strut([x,18.11,z+s*2.85],[x,18.69,z],.119,web)
      beam([x,18.13,z+s*1.29],[x,18.57,z+s*.52],.061,steel)
    }
    box(x,18.36,z,.08,.57,.08,steel)
    if(i===0||i===7){
      const end=i===7?1:-1
      block(x,18.1,z,.24,.63,4.18,coal)
      sign(x+end*.125,18.1,z,4.05,.57,plate,end*Math.PI/2)
      for(const s of sides)box(x+end*.13,18.10,z+s*2.31,.042,.5,.33,brass)
    }
    if(i===7||i===middle)continue
    const mid=x+2.2
    block(mid,14.01,z,4.4,.18,5.42,0xb8a79b,deck)
    box(mid,13.58,z,4.42,.15,.18,coal)
    belt(mid,i)
    for(const s of sides){
      const damaged=(i===1&&s<0)||(i===4&&s>0)
      const w=damaged?1.36:4.39, cx=damaged?x+.68:mid
      // Slightly pitched steel sheets, an exposed purlin and a ridge cap.
      incline(cx,18.48,z+s*1.45,w,.079,2.97,i%3===1?0xbcb5ab:0xcfb498,
        i%3===1?rust:sheet,0,s*.20)
      box(mid,18.32,z+s*1.52,4.42,.086,.106,steel)
      for(const offset of [-1.95,1.95])
        box(mid+offset,14.106,z+1.9*s,.15,.012,.85,brass)
    }
    box(mid,18.79,z,4.4,.094,.17,web)
  }

  // Two abutments wrap around the existing concrete posts on the west.
  // The free end stands on a riveted trestle with a drive-through base.
  for(const s of sides){
    const edge=z+s*half
    box(35.39,13.52,edge,.8,.18,.88,steel)
    box(35.28,12.92,edge,.17,1.15,.49,web)
    strut([35.3,12.44,edge],[36.65,13.6,edge],.18,steel)
    for(const x of [62,66.4]){
      block(x,.48,edge,1.16,.96,1.23,0xbda993,slab)
      box(x,1,edge,.85,.11,.85,steel)
      block(x,7.22,edge,.44,12.55,.48,web)
      for(const d of sides)box(x+d*.203,7.2,edge,.068,12.45,.62,steel)
      for(const y of [1.17,6.9,13.22])box(x,y,edge,.54,.37,.68,oxide)
      for(let j=0;j<5;j++)box(x,1.51+.31*j,edge,.524,.305,.639,j%2?coal:brass)
      strut([x,10.75,edge],[x,13.57,z+s*.62],.22,steel)
    }
    for(const [a,b] of [[1.17,6.9],[6.9,13.22]]){
      strut([62,a,edge],[66.4,b,edge],.18,oxide)
      strut([62,b,edge],[66.4,a,edge],.18,steel)
    }
    block(64.2,6.9,edge,4.42,.23,.27,steel)
    // Enamel nameplates face the two yard approaches.
    const placardX=s>0?42.2:55.4
    box(placardX,15.53,edge+s*.29,3.82,.71,.078,steel)
    sign(placardX,15.53,edge+s*.334,3.71,.60,stencil,s>0?0:Math.PI)
  }

  // Dead motor drive, feed conduits and a narrow access ladder.
  const ladderZ=z+half+.53
  for(const s of sides)box(66.4+s*.264,7.58,ladderZ,.058,14.38,.054,steel)
  for(let j=0;j<44;j++)box(66.4,.66+.32*j,ladderZ,.55,.041,.053,0x867662)
  for(let j=0;j<6;j++)box(66.4,1.27+2.43*j,ladderZ-.17,.51,.066,.44,oxide)
  block(63.84,14.65,z-1.64,1.52,1.07,.92,0x8d8e85,iron)
  for(let j=0;j<10;j++)box(63.24+.132*j,15.22,z-1.65,.043,.105,.72,steel)
  for(const r of [0,.22]){
    const x=62.42+r, zz=z-half-.13
    solid(x,7.67,zz,.128,12.68,.128,true)
    cylinder(x,7.67,zz,.064,12.68,0x594e47)
    for(let j=0;j<6;j++)cylinder(x,1.73+j*2.38,zz,.094,.108,oxide)
  }
  block(62.43,1.24,z-half-.12,.84,1.51,.63,0xd1cbbf,iron)
  for(let j=0;j<5;j++)box(62.45,1.48+j*.066,z-half-.45,.50,.029,.046,coal)
}
