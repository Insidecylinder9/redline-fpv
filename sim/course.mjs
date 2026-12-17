// Working in metres. Heading zero is local north (-Z), positive yaw points west.
export const start = [0,2.5,32]
export const RADIUS = .1843

// Normals always point towards free space. A sphere against the actual
// nearest feature avoids invisible corners on angled roofs and window frames.
const epsilon=1e-9
function nearest(x,y,z,hx,hy,hz,kind,radius){
  const dx=Math.max(-hx,Math.min(x,hx)),dy=Math.max(-hy,Math.min(y,hy)),dz=Math.max(-hz,Math.min(z,hz))
  const nx=x-dx,ny=y-dy,nz=z-dz,d2=nx*nx+ny*ny+nz*nz
  if(d2>radius*radius+epsilon)return null
  if(d2>epsilon){
    const d=Math.sqrt(d2)
    return {n:[nx/d,ny/d,nz/d],depth:radius-d,kind}
  }
  const a=hx-Math.abs(x),b=hy-Math.abs(y),c=hz-Math.abs(z)
  const n=a<=b&&a<=c?[Math.sign(x)||1,0,0]:b<=c?[0,Math.sign(y)||1,0]:[0,0,Math.sign(z)||1]
  return {n,depth:radius+Math.min(a,b,c),kind}
}

const structure='Structure strike'
function obstacle(b,x,y,z,radius){
  const pad=radius-RADIUS
  const dx=x-b.x,dz=z-b.z
  if(y<b.y0-pad||y>b.y1+pad||Math.abs(dx)>b.rx+pad||Math.abs(dz)>b.rz+pad)return null
  if(b.axes){
    const e=b.axes,dy=y-b.y
    const hit=nearest(e[0]*dx+e[1]*dy+e[2]*dz,
      e[4]*dx+e[5]*dy+e[6]*dz,e[8]*dx+e[9]*dy+e[10]*dz,...b.half,structure,radius)
    if(!hit)return null
    const [a,c,d]=hit.n
    hit.n=[e[0]*a+e[4]*c+e[8]*d,e[1]*a+e[5]*c+e[9]*d,e[2]*a+e[6]*c+e[10]*d]
    return hit
  }
  if(b.round){
    const d=Math.hypot(dx,dz)
    if(d>b.rx+pad)return null
    const low=y-b.y0+pad,high=b.y1-y+pad
    if(Math.min(low,high)<b.rx+pad-d)return {kind:structure,n:[0,low<high?-1:1,0],depth:Math.min(low,high)}
    return {kind:structure,n:d?[dx/d,0,dz/d]:[1,0,0],depth:b.rx+pad-d}
  }
  return nearest(dx,y-(b.y0+b.y1)/2,dz,b.rx-RADIUS,(b.y1-b.y0)/2-RADIUS,b.rz-RADIUS,structure,radius)
}
export function surface(p,solids,radius=RADIUS){
  if(typeof radius!=='number')radius=RADIUS
  const [x,y,z]=p,dx=x-18,kind='Outside flight area'
  if(y>110)return {kind,n:[0,-1,0],depth:y-110}
  if(dx*dx+z*z>140*140){
    const r=Math.hypot(dx,z)
    return {kind,n:[-dx/r,0,-z/r],depth:r-140}
  }
  for(const b of solids){
    const hit=obstacle(b,x,y,z,radius)
    if(hit)return hit
  }
  return null
}

export function contact(p,solids,radius=RADIUS){return surface(p,solids,radius)?.kind||''}
