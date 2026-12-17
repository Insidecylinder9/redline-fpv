// La Rotonde finale. One continuous art-directed camera take, with the
// five-inch collision sphere checked against the V2.1 level triangles.
// Run at the workspace root with node tools/finale.mjs
import {Curve,Vector3 as V,Quaternion,Matrix4} from 'three'
import {join} from 'node:path'
import {mkdir,writeFile} from 'node:fs/promises'
import {execFileSync} from 'node:child_process'
const fps=60,duration=24,N=fps*duration
const points=[
  // From morning light on the east service road, drop to rail height.
  [64,3,0],[51.7,2.02,.09],[43,1.56,.15],[33,.68,-.19],[25,.6,.18],[19,.97,.09],
  // Back of the operator's cabin, slip past the handrail and into the pit.
  [14,1.46,-.55],[11.08,1.52,-1.01],[8.4,1.58,-1.17],[5.68,1.59,-2.87],[2.13,.35,-4.81],
  [-2.2,-.08,-5.08],[-6,.68,-4.92],[-11,1.1,-3.64],
  // Hook a pair of posts through two different openings of the inner ring.
  [-16.87,1.96,-3.21],[-22.8,3.23,-3.41],[-28,4.8,-.65],[-29.2,5.53,5.35],[-25,4.83,9.25],
  [-20,2.76,7.36],[-16.5,1.97,5.66],[-12.16,2.37,4.74],
  // Climbing wingover under the lantern, bank and drop into the north yard.
  [-6,6.29,3.56],[.1,9.94,1.94],[6.04,9.72,-2.66],[6.4,6.85,-9.24],[.36,3.51,-15.37],
  [-.97,1.36,-21],[-1.33,1.83,-27.4],[-5,3.16,-32.07],[-12.8,4.69,-31.64],[-17.26,3.65,-26.82],
  [-16.83,2.93,-21.6],[-11.09,2.09,-16.17],[-5.9,1.47,-13.3],
  // Round the cab, hook past the exposed bridge girder, and come up the rails.
  [1.66,1.89,-12.53],[8.72,2.21,-11.29],[13.82,1.76,-7],[14.7,1.22,-1.9],
  [12.83,2.21,3.96],[7.12,1.04,7.94],[.2,.24,8.58],[-6.93,.68,6.68],
  [-12.46,1.76,4.39],[-14.18,2.34,.64],[-12.96,1.39,-2.9],[-9.71,1.19,-3.59],
  [-5.46,1.48,-1.12],[-1.3,.7,.09],[4.16,.63,.07],[10,1.79,.17],[16,2.36,.2]
].map(v=>new V(...v))
class Line extends Curve{
  getPoint(t){
    const n=points.length-3,i=Math.min(n-1,Math.floor(n*t)),u=t*n-i,v=1-u
    const w=[v*v*v,4-6*u*u+3*u*u*u,4-6*v*v+3*v*v*v,u*u*u]
    return w.reduce((r,j,k)=>r.addScaledVector(points[i+k],j/6),new V())
  }
}
const limit=(n,low,high)=>Math.min(high,Math.max(low,n))
const line=new Line();line.arcLengthDivisions=12000
const L=line.getLength()
const at=s=>line.getPointAt(limit(s/L,0,1)),up=new V(0,1,0),localZ=new V(0,0,1)
const tangent=s=>at(s+.53).sub(at(s-.53)).normalize()
// Allocate time by curvature. Smooth brake / throttle changes in travel space.
const M=3600,ds=L/M
let speed=Array.from({length:M+1},(_,i)=>{
  const s=ds*i,d=tangent(s+1).sub(tangent(s-1)).multiplyScalar(.5)
  const bend=(i<32||i>M-35)?.01:Math.max(d.length(),Math.abs(d.y)*(d.y<0?1.9:1.1))
  return limit(Math.sqrt(12.5/Math.max(.01,bend)),4.1,14)
})
for(let i=1;i<=M;i++)speed[i]=Math.min(speed[i],Math.sqrt(speed[i-1]**2+2*5.5*ds))
for(let i=M-1;i>=0;i--)speed[i]=Math.min(speed[i],Math.sqrt(speed[i+1]**2+2*5*ds))
for(let k=0;k<3;k++)speed=speed.map((_,i)=>{
  let sum=0
  for(let j=-23;j<=23;j++)sum+=speed[limit(i+j,0,M)]
  return sum/47
})
const time=[0]
for(let i=1;i<=M;i++)time[i]=time[i-1]+ds*2/(speed[i]+speed[i-1])
const scale=time[M]/duration
const tAt=t=>{
  let lo=0,hi=M
  while(hi-lo>1){const m=(hi+lo)>>1;if(time[m]<t*scale)lo=m;else hi=m}
  return limit(ds*(lo+(t*scale-time[lo])/(time[hi]-time[lo])),0,L)
}
const pose=t=>{
  const s=tAt(t),v=speed[Math.round(s/ds)]*scale,p=at(s)
  const forward=tangent(s),right=forward.clone().cross(up).normalize()
  const wind=tangent(s+2).sub(tangent(s-2)).multiplyScalar(v**2/4)
  // Anticipate yaw through the turn. Modest damping leaves the bank perceptible.
  const bank=-.62*Math.atan2(wind.dot(right),limit(9.81+wind.y*.25,6,14))
  const aim=at(s+v*.35).sub(at(s-v*.095)).normalize().lerp(forward,.14).normalize()
  aim.y=aim.y*.77-.045-.031*p.y+.012*Math.sin(t*2.7)
  const q=new Quaternion().setFromRotationMatrix(new Matrix4().lookAt(p,p.clone().add(aim),up))
  q.multiply(new Quaternion().setFromAxisAngle(localZ,bank+.015*Math.sin(t*4.15)+.003*Math.sin(t*8.4))).normalize()
  return {s,v,p,q,bank}
}
const dir=join(process.cwd(),'native','v2.1','Saved')
await mkdir(dir,{recursive:true})
const rows=[],speeds=[],rates=[]
const track=Array.from({length:N},(_,i)=>pose(i/fps))
// Smooth only the camera’s attitude, in a consistent quaternion hemisphere.
// Positions and clearance testing are kept on the same continuous flight line.
function orient(i){
  const mid=track[i].q,mix=new Quaternion(0,0,0,0)
  for(let j=-17;j<=17;j++){
    const q=track[limit(i+j,0,N-1)].q
    const weight=(mid.dot(q)<0?-1:1)*Math.exp(-.5*(j/7)**2)
    mix.x+=weight*q.x;mix.y+=weight*q.y;mix.z+=weight*q.z;mix.w+=weight*q.w
  }
  return mix.normalize()
}
let prev
for(let i=0;i<N;i++){
  const {s,v,p,bank}=track[i],q=orient(i)
  if(i%60===0)console.log(i/fps,[s,v,p.x,p.y,p.z,bank*180/Math.PI].map(n=>n.toFixed(2)).join(' '))
  if(prev){
    if(prev.dot(q)<0)q.set(-q.x,-q.y,-q.z,-q.w)
    rates.push(prev.angleTo(q)*fps*180/Math.PI)
  }
  speeds.push(v)
  prev=q
  rows.push([0,...[-100*p.z,100*p.x,100*p.y,q.z,-q.x,-q.y,q.w].map(a=>a.toFixed(12))].join(','))
}
console.log('Length',L,'scale',scale,'speed',Math.min(...speeds),Math.max(...speeds),'peak angular rate',Math.max(...rates))
const path=join(dir,'finale.csv')
await writeFile(path,rows.join('\n')+'\n')
console.log('Camera CSV',path)
if(!process.argv[2])process.exit(0)
const check=process.argv[2]
const tri=process.argv[3] || join(process.cwd(),'native','v2.1','Content','FlightData','grigny.tri')
try{
 const s=execFileSync(check,[tri,path,String(fps)],{encoding:'utf8'})
 const result=s.split('Shot ').at(-1)
 if(!result.includes('PASS 1440 frames')||!(Number(result.match(/minimum clearance ([\d.-]+)/)?.[1])>.20)) throw Error('Finale missed its 20 cm clearance target')
 console.log(result)
}catch(e){
 console.error(e.stdout?.split('\n').slice(9).join('\n')||e.message)
 process.exitCode=1
}
