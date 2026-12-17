import { Curve, MathUtils, Quaternion, Vector3 } from 'three'
import { Quad, G, motorCommand, rateStick } from './physics-v03.mjs'
import { contact, RADIUS } from './course.mjs'

// Guide points for a simulated pilot. Only the drone's integrated body pose
// reaches the camera. The two seconds of run-in let the motors settle.
const turbine = [
  [-100,1.6,92],[-96,1.7,74],[-91,1.8,56],[-87,3.1,38],
  [-87,4.45,23],[-87,5.925,7],[-87,3.55,-8],[-87,2.6,-23],
  [-87,4,-34],[-84,12,-46],[-73,24,-55],[-57,32,-53],
  [-44,34,-42],[-40,30,-27],[-39,26,-10],[-39,25,8]
]
const bridge = [
  [143,34,14],[128,30,11],[112,23,6],[96,18,3],
  [81,16.36,3],[66,16.2,3],[51,16.2,3],[34,16.2,3],
  [19,16.2,3],[8.5,15.45,3.2],[-2,11.3,5.6],[-8,6,14],
  [-7,2.5,25],[3,1.55,36],[16,2.1,44],[32,9,45],[45,19,43]
]

class Path extends Curve {
  constructor(points) {
    super()
    this.nodes=points.map(p=>new Vector3(...p))
    this.arcLengthDivisions=2000
  }
  getPoint(t,out=new Vector3()){
    const spans=this.nodes.length-3, i=Math.min(spans-1,Math.floor(spans*t))
    const u=t*spans-i, v=1-u, p=this.nodes
    return out.set(0,0,0)
      .addScaledVector(p[i],v**3/6)
      .addScaledVector(p[i+1],(4-6*u*u+3*u**3)/6)
      .addScaledVector(p[i+2],(4-6*v*v+3*v**3)/6)
      .addScaledVector(p[i+3],u**3/6)
  }
}

export function fly(points,seconds,solids,Model=Quad){
  const route=new Path(points), runIn=2, total=seconds+runIn
  const dt=1/480, speed=route.getLength()/total
  const quad=new Model(), frames=[]
  const initial=route.getTangentAt(0).multiplyScalar(speed)
  quad.reset(route.getPointAt(0).toArray(),Math.atan2(-initial.x,-initial.z))
  quad.vel=initial.toArray()
  quad.motors.fill(quad.hoverSpeed)
  let tilt=29
  for(let i=0;i<=total*480;i++){
    const t=i*dt/total, velocity=route.getTangentAt(t).multiplyScalar(speed)
    const inv=new Quaternion(...quad.q).invert()
    const force=route.getPointAt(t).sub(new Vector3(...quad.pos)).multiplyScalar(6)
      .addScaledVector(velocity.clone().sub(new Vector3(...quad.vel)),4.5)
      .add(new Vector3(0,G,0)).applyQuaternion(inv)
    // Lead the turn with yaw. Pitch the camera smoothly to keep the flight
    // line in view as the airframe pitches to accelerate or brake.
    const heading=route.getTangentAt(Math.min(1,t+.14/total)).applyQuaternion(inv)
    const aim=velocity.applyQuaternion(inv)
    const target=MathUtils.clamp(Math.atan2(aim.y,-aim.z)*180/Math.PI-2,8,46)
    tilt+=(target-tilt)*dt*7
    const sticks={
      roll:rateStick(7*Math.atan2(force.x,force.y)),
      pitch:rateStick(-7*Math.atan2(force.z,force.y)),
      yaw:rateStick(4*Math.atan2(heading.x,-heading.z),'yaw'),
      throttle:motorCommand(quad.mass*force.length()/4)
    }
    const hit=contact(quad.pos,solids)
    if(hit||quad.pos[1]<=RADIUS)throw new Error(`${hit||'Ground'} at ${i*dt-runIn}s, ${quad.pos}`)
    if(i>=runIn*480 && i%8===0){
      frames.push({pos:quad.pos.slice(),q:quad.q.slice(),tilt,motors:quad.motors.slice(),sticks})
    }
    quad.step(dt,sticks)
  }
  return frames
}

export function filmLines(solids){
  return {turbine:fly(turbine,12,solids),bridge:fly(bridge,12,solids)}
}
