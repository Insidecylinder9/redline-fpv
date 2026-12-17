// The original 0.3 source remains unmodified for exact five-inch replay.
export * from './physics-v03.mjs'
import {Quad as Classic, G, motorCommand, motorThrust, MAX_FORCE as baseline, stickRate} from './physics-v03.mjs'
import {fleet,radiusFor} from './airframes.mjs'
export {Classic}
const STILL=[0,0,0]
const clamp=(v,lo,hi)=>Math.max(lo,Math.min(hi,v))
const channel=(s,lo=-1)=>Number.isFinite(s)?clamp(s,lo,1):0

// Undo the normalized motor speed curve after mixing and motor lag.
// Reference fit and limits in docs/coast-data.md.
export function driveLevel(motors){
  let sum=0
  for(const speed of motors)sum+=motorCommand(baseline*speed*speed)
  return sum/4
}

// Allocate forces, not motor speeds. The pitch and roll contributions
// within each diagonal pair are opposites, with a shared yaw contribution.
function mix(out, collective, tx, ty, tz, hoverForce, spec) {
  const {LEVER,YAW_LEVER,MAX_FORCE,power}=spec
  const pitch = tx / (4 * LEVER)
  const roll = tz / (4 * LEVER)
  const scale = (MAX_FORCE / 2) / Math.max(MAX_FORCE / 2, Math.abs(pitch) + Math.abs(roll))
  const a = scale * (pitch - roll)
  const b = scale * (pitch + roll)
  const A = Math.abs(a), B = Math.abs(b)

  // Preserve pitch/roll first, fit yaw in remaining headroom, then shift
  // collective just enough for every rotor to remain within its limits.
  // Limit how much extra lift a fast yaw can introduce near hover.
  const yawBudget = clamp(Math.min(collective, MAX_FORCE - collective), 1.04 * hoverForce, 2.8*power)
  const limit = Math.min(yawBudget, (MAX_FORCE - A - B) / 2)
  const y = clamp(ty / (4 * YAW_LEVER), -limit, limit)
  const c = clamp(collective, Math.max(A - y, B + y), MAX_FORCE - Math.max(A + y, B - y))
  out[0] = c + y + a // front left
  out[1] = c - y + b // front right
  out[2] = c + y - a // rear right
  out[3] = c - y - b // rear left
}

function rotate(q, wx, wy, wz, dt) {
  // Right multiplication by a body-frame incremental rotation.
  const [x, y, z, w] = q
  const speed = Math.hypot(wx, wy, wz)
  if (!speed) return
  const half = speed * dt / 2
  const s = Math.sin(half) / speed, c = Math.cos(half)
  q[0] = c * x + s * (w * wx + y * wz - z * wy)
  q[1] = c * y + s * (w * wy + z * wx - x * wz)
  q[2] = c * z + s * (w * wz + x * wy - y * wx)
  q[3] = c * w - s * (x * wx + y * wy + z * wz)
  const norm = Math.hypot(q[0], q[1], q[2], q[3])
  for (let i = 0; i < 4; i++) q[i] /= norm
}

export class Quad extends Classic {
  constructor(massKg=.750,frame=fleet.five,fixedDrag=false) {
    super()
    if(!Number.isFinite(massKg)||massKg<frame.min/1000||massKg>frame.max/1000)
      throw new RangeError('Mass outside the selected preset range')
    const size=frame.base/239
    // Preserve the five-inch identification at every adjustable weight.
    const inertia=frame.mass/750*size*size, area=(frame.prop/5.1)**2
    this.spec={
      IX:.0021*inertia,IY:.0043*inertia,IZ:.0025*inertia,
      LEVER:.1195*size/Math.SQRT2,YAW_LEVER:1.909e-8/1.563e-6*(frame.prop/5.1),
      MAX_FORCE:baseline*frame.power,power:frame.power,area,tau:frame.tau
    }
    this.frame=frame
    this.radius=frame===fleet.five ? .1843 : radiusFor(frame)
    this.fixedDrag=fixedDrag
    this.mass=massKg
    this.hoverForce=G*massKg/4
    this.hover=motorCommand(this.hoverForce/frame.power)
    this.hoverSpeed=Math.sqrt(this.hoverForce/this.spec.MAX_FORCE)
  }

  // The caller schedules fixed physics ticks and handles contact with scenery.
  step(dt, input = {}, wind = STILL) {
    if (!(dt > 0 && dt <= 1 / 240)) {
      throw new RangeError('Use a fixed physics step in seconds, e.g. 1/480 (maximum 1/240)')
    }
    const MASS=this.mass
    const {IX,IY,IZ,LEVER,YAW_LEVER,MAX_FORCE,power,tau:MOTOR_TAU,area}=this.spec
    const [wx, wy, wz] = this.omega
    const alpha = this._alpha, f = this._forces
    // Acro controller. P on rate error and D on the measured rate, with
    // feed-forward cancellation of the rigid-body cross terms.
    const gx = (IZ - IY) * wy * wz
    const gy = (IX - IZ) * wz * wx
    const gz = (IY - IX) * wx * wy
    // A filtered derivative of the pilot rate request anticipates stick reversals.
    // Limit the contribution per axis so a stepped USB sample stays bounded.
    const rc=-Math.expm1(-dt/.009)
    const px=-stickRate(input.pitch), py=-stickRate(input.yaw,'yaw'), pz=-stickRate(input.roll)
    const dx=rc*(px-this._setpoint[0]),dy=rc*(py-this._setpoint[1]),dz=rc*(pz-this._setpoint[2])
    this._setpoint[0]+=dx;this._setpoint[1]+=dy;this._setpoint[2]+=dz
    const gain=this.feedforward/dt
    const tx = IX * (this.rateGain * (px-wx) - this.damping*alpha[0] + clamp(dx*gain,-235,235)) + gx
    const ty = IY * (38 * (py-wy) - .82*alpha[1] + clamp(dy*gain,-26,26)) + gy
    const tz = IZ * (this.rateGain * (pz-wz) - this.damping*alpha[2] + clamp(dz*gain,-235,235)) + gz
    const throttle = channel(input.throttle, 0)
    mix(f, motorThrust(throttle)*power, tx, ty, tz, this.hoverForce, this.spec)

    const lag = -Math.expm1(-dt / MOTOR_TAU)
    for (let i = 0; i < 4; i++) {
      const target = Math.sqrt(clamp(f[i] / MAX_FORCE, 0, 1))
      this.motors[i] += lag * (target - this.motors[i])
      f[i] = MAX_FORCE * this.motors[i] ** 2
    }

    const [fl, fr, rr, rl] = f
    const thrust = fl + fr + rr + rl
    // Euler's rigid-body equation with actual motor forces.
    alpha[0] = (LEVER * ((fl - rl) + (fr - rr)) - gx) / IX
    alpha[1] = (YAW_LEVER * ((fl - fr) + (rr - rl)) - gy) / IY
    alpha[2] = (LEVER * ((fr - fl) + (rr - rl)) - gz) / IZ
    for (let i = 0; i < 3; i++) this.omega[i] += dt * alpha[i]
    rotate(this.q, (wx + this.omega[0]) / 2, (wy + this.omega[1]) / 2, (wz + this.omega[2]) / 2, dt)

    // Body up in world space. Split relative airflow into the rotor plane
    // and the thrust axis so that a broadside fall incurs different drag.
    const [x, y, z, w] = this.q
    const ux = 2 * (x * y - w * z)
    const uy = 1 - 2 * (x * x + z * z)
    const uz = 2 * (y * z + w * x)
    const v = this.vel
    const vx = v[0] - wind[0], vy = v[1] - wind[1], vz = v[2] - wind[2]
    const axial = vx * ux + vy * uy + vz * uz
    const speed = Math.hypot(vx, vy, vz)
    const planarDrag = ((this.fixedDrag ? .30 : .50*driveLevel(this.motors)) + 0.007 * speed)*area
    const axialDrag = (0.15 + 0.018 * speed)*area
    const alongUp = thrust + (planarDrag - axialDrag) * axial
    v[0] += dt * ((alongUp * ux - planarDrag * vx) / MASS)
    v[1] += dt * ((alongUp * uy - planarDrag * vy) / MASS - G)
    v[2] += dt * ((alongUp * uz - planarDrag * vz) / MASS)
    for (let i = 0; i < 3; i++) this.pos[i] += dt * v[i]
  }
}

