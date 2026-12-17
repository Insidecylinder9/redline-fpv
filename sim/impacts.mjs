import {surface} from './course.mjs'
export const GROUND=.18
const clearance=.00015

// During contact only, rotate toward level while keeping horizontal heading.
// Use projected forward even upside down, falling back to right when vertical.
function settle(q,amount){
  const a=q.q,[x,y,z,w]=a
  const f=2*(w*y+x*z),b=1-2*(x*x+y*y)
  const yaw=Math.hypot(f,b)>.02?Math.atan2(f,b):Math.atan2(2*(w*y-x*z),1-2*(y*y+z*z))
  let sy=Math.sin(yaw/2),cy=Math.cos(yaw/2)
  if(y*sy+w*cy<0){sy=-sy;cy=-cy}
  const keep=1-amount
  a[0]=x*keep;a[1]=y*keep+sy*amount;a[2]=z*keep;a[3]=w*keep+cy*amount
  const norm=Math.hypot(...a)
  for(let i=0;i<4;i++)a[i]/=norm
  for(const i of [0,2]){
    q.omega[i]*=keep
    q._alpha[i]*=keep
  }
}

function land(q,dt){
  const v=q.vel
  const speed=Math.hypot(v[0],v[2]),impact=Math.max(0,-v[1])
  // Friction removes speed over distance instead of freezing a horizontal skim.
  const loss=impact*.22+dt*3.6
  const factor=speed>loss?1-loss/speed:0
  v[0]*=factor;v[2]*=factor
  v[1]=Math.max(0,v[1])
  const tipped=q.q[0]**2+q.q[2]**2
  settle(q,tipped>.45?.65:1-Math.exp(-dt*23))
}

// The finite play volume and all scenery use the same non-penetrating response.
// Resolve even in normal mode so switching God mode on can resume at the hit.
export function resolveMotion(q,prev,solids,god,dt){
  let crash='',assisted=false
  if(q.pos[1]<=GROUND){
    q.pos[1]=GROUND
    land(q,dt)
  }
  let hit=surface(q.pos,solids,q.radius)
  if(!hit)return null
  let impact=0
  for(let i=0;i<6 && hit;i++){
    const {n,depth,kind}=hit
    const v=q.vel
    const speed=-(v[0]*n[0]+v[1]*n[1]+v[2]*n[2])
    for(let j=0;j<3;j++)q.pos[j]+=n[j]*(depth+clearance)
    if(n[1]>.995 && kind==='Structure strike'){
      land(q,dt)
    }else{
      if(!god)crash=kind
      assisted=true
      if(speed>0){
        // Keep a grazing pass fluid. Return a fraction of the incoming normal velocity.
        const rebound=speed>1.2?.31:0
        for(let j=0;j<3;j++)v[j]+=(1+rebound)*speed*n[j]
        if(speed>2.5 && i===0)settle(q,.36)
      }
    }
    impact=Math.max(impact,speed)
    if(q.pos[1]<GROUND){q.pos[1]=GROUND;land(q,dt)}
    hit=surface(q.pos,solids,q.radius)
  }
  // In a tight corner use the last clear tick instead of moving through a wall.
  if(hit){
    for(let i=0;i<3;i++)q.pos[i]=prev[i]
    q.vel.fill(0)
  }
  return {crash,assisted,impact}
}
