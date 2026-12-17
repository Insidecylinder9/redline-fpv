// Six-degree-of-freedom FPV game model. See docs/flight-model.md for
// conventions, sources, and the distinction between data and design choices.
export const G = 9.80665, DEFAULT_MASS = .750
const IX = 0.0021, IY = 0.0043, IZ = 0.0025
const LEVER = 0.1195 / Math.SQRT2 // projection of a diagonal arm, metres
// Manufacturer bench pulls from 50 to 100% command. A constant nominal
// voltage keeps free-flight response repeatable. See docs/five-inch.md.
const voltages = [25.18,25.12,25.08,25.04,24.97,24.95]
export const pulls = [564,785,1047,1248,1452,1678].map((gf,i)=>gf*.001*G*(22.2/voltages[i])**2)
export const MAX_FORCE = pulls[5] // N per rotor
export function motorThrust(command) {
  const x=channel(command,0)
  if(x<=.5)return pulls[0]*4*x*x
  const u=(x-.5)*10, i=Math.min(4,Math.floor(u))
  return pulls[i]+(u-i)*(pulls[i+1]-pulls[i])
}
export function motorCommand(force) {
  if(force<=pulls[0])return .5*Math.sqrt(Math.max(0,force)/pulls[0])
  for(let i=1;i<pulls.length;i++)if(force<=pulls[i])
    return .4+.1*(i+(force-pulls[i-1])/(pulls[i]-pulls[i-1]))
  return 1
}
const YAW_LEVER = 1.909e-8 / 1.563e-6 // reaction torque / thrust
const MOTOR_TAU = 0.025

const D2R = Math.PI / 180
const STILL = [0, 0, 0]
const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v))
const channel = (s, lo = -1) => Number.isFinite(s) ? clamp(s, lo, 1) : 0
const maxRate = axis => (axis === 'yaw' ? 460 : 660) * D2R

// Published RC rate, super rate and expo for the freestyle preset.
export function freestyleRate(stick) {
  const s=channel(stick), u=Math.abs(s)
  return D2R * 206 * s * (.98+.02*u**3) / (1-.55*u)
}

// Both helpers use pilot signs. The body-axis sign change happens in step().
export function stickRate(stick, axis = 'roll') {
  const s = channel(stick)
  return maxRate(axis) * s * (0.30 + 0.70 * s * s)
}

export function rateStick(radPerSec, axis = 'roll') {
  const target = channel(radPerSec / maxRate(axis))
  // Starting at the endpoint keeps Newton's method on the convex half.
  let s = 1
  for (let i = 0; i < 7; i++)
    s -= (s * (0.3 + 0.7 * s * s) - Math.abs(target)) / (0.3 + 2.1 * s * s)
  return s * Math.sign(target)
}

// Allocate forces, not motor speeds. The pitch and roll contributions
// within each diagonal pair are opposites, with a shared yaw contribution.
function mix(out, collective, tx, ty, tz, hoverForce) {
  const pitch = tx / (4 * LEVER)
  const roll = tz / (4 * LEVER)
  const scale = (MAX_FORCE / 2) / Math.max(MAX_FORCE / 2, Math.abs(pitch) + Math.abs(roll))
  const a = scale * (pitch - roll)
  const b = scale * (pitch + roll)
  const A = Math.abs(a), B = Math.abs(b)

  // Preserve pitch/roll first, fit yaw in remaining headroom, then shift
  // collective just enough for every rotor to remain within its limits.
  // Limit how much extra lift a fast yaw can introduce near hover.
  const yawBudget = clamp(Math.min(collective, MAX_FORCE - collective), 1.04 * hoverForce, 2.8)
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

export class Quad {
  pos = [0, 0, 0]
  vel = [0, 0, 0]
  q = [0, 0, 0, 1]
  omega = [0, 0, 0]
  motors = [0, 0, 0, 0]

  _alpha = [0, 0, 0]
  _forces = [0, 0, 0, 0]
  _setpoint = [0,0,0]
  feedforward = 1.70
  rateGain = 110
  damping = 2.25

  constructor(massKg=DEFAULT_MASS) {
    if(!Number.isFinite(massKg) || massKg<.55 || massKg>.95)throw new RangeError('Mass outside the 5-inch preset range')
    this.mass=massKg
    this.hoverForce=G*this.mass/4
    this.hover=motorCommand(this.hoverForce)
    this.hoverSpeed=Math.sqrt(this.hoverForce/MAX_FORCE)
    this.reset()
  }

  reset(position = [0, 1.2, 0], yaw = 0) {
    for (let i = 0; i < 3; i++) this.pos[i] = position[i]
    this.vel.fill(0)
    this.q[0] = this.q[2] = 0
    this.q[1] = Math.sin(yaw / 2)
    this.q[3] = Math.cos(yaw / 2)
    this.omega.fill(0)
    this.motors.fill(0)
    this._alpha.fill(0)
    this._forces.fill(0)
    this._setpoint.fill(0)
  }

  // The caller schedules fixed physics ticks and handles contact with scenery.
  step(dt, input = {}, wind = STILL) {
    if (!(dt > 0 && dt <= 1 / 240)) {
      throw new RangeError('Use a fixed physics step in seconds, e.g. 1/480 (maximum 1/240)')
    }
    const MASS=this.mass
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
    mix(f, motorThrust(throttle), tx, ty, tz, this.hoverForce)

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
    const planarDrag = 0.30 + 0.007 * speed
    const axialDrag = 0.15 + 0.018 * speed
    const alongUp = thrust + (planarDrag - axialDrag) * axial
    v[0] += dt * ((alongUp * ux - planarDrag * vx) / MASS)
    v[1] += dt * ((alongUp * uy - planarDrag * vy) / MASS - G)
    v[2] += dt * ((alongUp * uz - planarDrag * vz) / MASS)
    for (let i = 0; i < 3; i++) this.pos[i] += dt * v[i]
  }
}
