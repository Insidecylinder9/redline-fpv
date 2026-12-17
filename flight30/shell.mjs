import {mill} from './mill.mjs'
import {boiler} from './boiler.mjs'
import {freight} from './freight.mjs'
import {outworks} from './outworks.mjs'
import {dive} from './dive.mjs'
import {reclaim} from './reclaim.mjs'
import {bridge} from './bridge.mjs'
import * as T from 'three'
import {structure} from './structure.mjs'
import {yard} from './yard.mjs'
import {perimeter} from './perimeter.mjs'

// RedLine's original stage key stays private to the exporter. Shipped map ID is grigny.
export function packard(kit){
  const {box,tile,put,basic}=kit
  let seed=3921
  function rnd(){return (seed=seed*16807%2147483647)/2147483647}
  const tau=2*Math.PI
  // Small annular strips, real open pit below deck datum. Wrapped photo textures
  // keep metre scale across widening bays. Top, underside and both vertical returns.
  function ring(a,b,r,R,y,mat,col,phase,depth=.34){
    // Stable world mapping keeps texture grain continuous across sector edges.
    if(r<195)phase=0
    const pos=[],uv=[],idx=[]
    function corner(t,d,h){return [d*Math.cos(t),h,d*Math.sin(t)]}
    const u=corner(a,r,y),v=corner(b,r,y),w=corner(b,R,y),x=corner(a,R,y)
    const U=corner(a,r,y-depth),V=corner(b,r,y-depth),W=corner(b,R,y-depth),X=corner(a,R,y-depth)
    function face(corners,top=false){
      let i=pos.length/3
      for(const [cx,h,cz] of corners){
        pos.push(cx,h,cz)
        uv.push((cx*.885+cz*.465)/4.85+phase,(cz*.885-cx*.465+h-y)/4.85+phase*.31)
      }
      idx.push(i,i+1,i+2,i+2,i+3,i)
    }
    face([u,v,w,x],true);face([X,W,V,U]);face([u,U,V,v]);face([x,w,W,X]);face([x,X,U,u]);face([v,V,W,w])
    const g=new T.BufferGeometry()
    g.setAttribute('position',new T.Float32BufferAttribute(pos,3));g.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
    g.setIndex(idx);g.computeVertexNormals()
    g.userData.frontage=(a+b)*.5; g.userData.ground=true
    put(g,mat,0,0,0,1,1,1,col)
  }
  const surfaces=['floor','apron','crack','concrete','grit','scrub'].map(m=>tile(m,1,1,{roughness:.91}))
  for(let i=0;i<96;i++){
    let a=(i-1)*tau/96,b=i*tau/96
    ring(a,b,12.13,15.15,-.074,surfaces[0],0x9d9792,0)
    for(const [j,[r,R]] of [[15.15,19.2],[19.2,25.5],[25.5,32.4],[32.4,39.6],[39.6,45.8],[45.8,52],[52,57.8],[57.8,72],[72,195]].entries()){
      const q=rnd(),m=j>7?1:j===7?4:q<.035?3:q<.11?2:q<.23?1:0
      const l=m===0?.68+.31*rnd():.48+.27*rnd()
      rnd()
      const amt=j<7?.845+.044*rnd():j===7?.84:.83
      ring(a,b,r,R,-.04,j<7?surfaces[0]:surfaces[m],new T.Color(amt,amt*.964,amt*.923),rnd()*3)
    }
  }
  // Dark below grade support continuous under hairline floor joints.
  for(let i=0;i<24;i++)ring(i*tau/24,(i+1)*tau/24,12.45,74,-.19,surfaces[4],0x342e28,0)
  box(0,-2.06,0,25,.18,25,0x302828,surfaces[4])
  // Broken rock and weld spatter nest along the transition from survey to infill.
  const gravel=new T.DodecahedronGeometry(.5)
  for(let j=0;j<135;j++){
    const t=rnd()*tau,d=15.75+rnd()*38
    for(let i=0;i<5+rnd()*18;i++){
      const x=d*Math.cos(t)+(rnd()-rnd())*2.3,z=d*Math.sin(t)+(rnd()-rnd())*2.3
      if(Math.hypot(x,z)<15.55||Math.abs(z)<1.25||Math.abs(x)<1.25)continue
      const s=.029+.19*rnd()**2
      put(gravel,basic,x,-.04+s*.088,z,s,.41*s,s*(.43+rnd()),[0x837264,0x594b41,0x494443,0x9f9283,0x382d25][j%5],.2,rnd()*6,.24)
    }
  }
  bridge(kit)
  structure(kit)
  yard(kit)
  perimeter(kit)
  const works={...kit,slab:tile('concrete',1,1,{roughness:.91}),brick:tile('brick',1,1,{roughness:.96}),iron:tile('metal',1,1,{roughness:.62,metalness:.48}),metal:tile('metal',1,1,{roughness:.77,metalness:.35}),rust:tile('rust',1,1,{roughness:.84})}
  freight(works);outworks(works);dive(works);boiler(works);mill(works)
  reclaim(works)
}
