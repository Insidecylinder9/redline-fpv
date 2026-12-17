import { Curve, MathUtils, Quaternion, Vector3 } from 'three'
import { contact, RADIUS } from './course.mjs'
import { Quad, rateStick, motorCommand, G } from './physics-v03.mjs'

const seconds = 24
const preroll = 2
const dt = 1/480

// Cubic B-spline for the pilot's moving target. The camera records the
// actual flight of the quad, including its inertia and response delay.
const controls = [
  [0,3,58],[0,3,40],[0,2,17],[0,2,-7],[0,2,-22],[0,4,-32],
  [-4,10,-43],[-5,17,-57],[-18,23,-66],[-34,27,-60],[-37,30,-44],
  [-34,29,-26],[-33,27,-8],[-30,24,5],[-26,17,15],[-19,9,21],
  [-8,5,20],[3,5,13],[12,7,9],[21,7,9],[31,7,9],[39,7,9],
  [51,5,13],[58,5,23],[57,8,36],[47,14,46],[37,21,51]
].map(p=>new Vector3(...p))

class Line extends Curve {
  getPoint(t, target = new Vector3()) {
    const span = controls.length-3, k = Math.min(Math.floor(t*span),span-1)
    const u = t*span-k, v = 1-u
    return target.set(0,0,0)
      .addScaledVector(controls[k], v**3/6)
      .addScaledVector(controls[k+1], (4-6*u*u+3*u**3)/6)
      .addScaledVector(controls[k+2], (4-6*v*v+3*v**3)/6)
      .addScaledVector(controls[k+3], u**3/6)
  }
}

export function demo(solids) {
  const route = new Line()
  route.arcLengthDivisions = 1800
  const total = seconds+preroll
  const speed = route.getLength()/total
  const q = new Quad(), frames = []
  q.reset(route.getPoint(0).toArray())
  q.motors.fill(q.hoverSpeed)
  q.vel[2] = -speed
  let tilt = 25
  for (let tick=0;tick<=total*480;tick++) {
    const t = tick*dt/total
    const v = route.getTangentAt(t).multiplyScalar(speed)
    const inv = new Quaternion(...q.q).invert()
    const force = route.getPointAt(t)
      .sub(new Vector3(...q.pos)).multiplyScalar(6)
      .addScaledVector(v.clone().sub(new Vector3(...q.vel)),4.5)
      .add(new Vector3(0,G,0)).applyQuaternion(inv)
    // Steer toward a point 140 milliseconds ahead. Only the demo's camera
    // adjusts its mount angle slowly so it can frame climbs and descents.
    const heading = route.getTangentAt(Math.min(1,t+.14/total)).applyQuaternion(inv)
    const turn = Math.atan2(heading.x,-heading.z)
    const aim = v.clone().applyQuaternion(inv)
    const target = MathUtils.clamp(Math.atan2(aim.y,-aim.z)*180/Math.PI - 3,8,42)
    tilt += (target-tilt)*dt*7
    if (q.pos[1]<=RADIUS || contact(q.pos,solids)) {
      throw new Error(`Demo collision at ${tick*dt-preroll}s, ${q.pos}`)
    }
    const sticks={
      roll:rateStick(7*Math.atan2(force.x,force.y)),
      pitch:rateStick(-7*Math.atan2(force.z,force.y)),
      yaw:rateStick(4*turn,'yaw'),
      throttle:motorCommand(q.mass*force.length()/4)
    }
    if(tick>=preroll*480 && tick%8===0)
      frames.push({pos:q.pos.slice(),q:q.q.slice(),tilt,motors:q.motors.slice(),sticks})
    q.step(dt,sticks)
  }
  return frames
}
