import test from 'node:test'
import assert from 'node:assert/strict'
import { Quad, stickRate, rateStick, G, MAX_FORCE, motorThrust, motorCommand, freestyleRate } from '../sim/physics.mjs'

const dt = 1 / 480
function hover() {
  const q = new Quad()
  q.motors.fill(q.hoverSpeed)
  return q
}
function ticks(q, n, command, wind) {
  for (let i = 0; i < n; i++) q.step(dt, command, wind)
}
function near(actual, expected, epsilon = 1e-9) {
  assert.ok(Math.abs(actual - expected) < epsilon, `${actual} vs ${expected} within ${epsilon}`)
}

test('from rest, zero motor speed gives instantaneous gravitational acceleration', () => {
  const q = new Quad()
  q.step(dt, {throttle: 0})
  near(q.vel[1] / dt, -9.80665)
  ticks(q, 479, {})
  assert.ok(q.vel[1] > -G && q.vel[1] < -8)
  assert.ok(q.pos[1] < 0) // no phantom floor
  assert.deepEqual(q.motors, [0, 0, 0, 0])
})

test('the motor time constant is 25 ms and thrust is quadratic', () => {
  const q = new Quad()
  ticks(q, 12, {throttle: 1})
  for (const motor of q.motors) near(motor, 1 - Math.exp(-1))
  q.motors.fill(0.5)
  q.vel.fill(0)
  q.step(dt, {throttle: motorCommand(MAX_FORCE*.25)})
  near(q.vel[1] / dt, MAX_FORCE / 0.750 - G)
  ticks(q, 12, {throttle: 0})
  for (const motor of q.motors) near(motor, 0.5 * Math.exp(-1))
})

test('level hover has no drift over 30 simulated seconds', () => {
  const q = hover()
  near(q.hoverSpeed, Math.sqrt(0.750 * G / (4*MAX_FORCE)))
  ticks(q, 480 * 30, {throttle: q.hover})
  near(q.pos[1], 1.2)
  near(Math.hypot(...q.vel), 0)
  assert.deepEqual(q.q, [0, 0, 0, 1])
})

test('inverted hover thrust accelerates downward at twice gravity', () => {
  const q = hover()
  q.q = [0, 0, 1, 0]
  q.step(dt, {throttle: q.hover})
  near(q.vel[1] / dt, -2*G)
  near(q.vel[0], 0)
})

test('positive pitch lowers nose, positive roll banks right, positive yaw looks right', () => {
  const p = hover(), r = hover(), y = hover()
  ticks(p, 120, {pitch: 0.25, throttle: p.hover})
  ticks(r, 120, {roll: 0.25, throttle: r.hover})
  ticks(y, 120, {yaw: 0.25, throttle: y.hover})
  assert.ok(p.vel[2] < -0.2 && p.q[0] < 0 && p.omega[0] < 0)
  assert.ok(r.vel[0] > 0.2 && r.q[2] < 0 && r.omega[2] < 0)
  const [x, yy, z, w] = y.q
  const noseX = -2 * (x * z + w * yy)
  assert.ok(noseX > 0.1 && y.omega[1] < 0)
  near(y.vel[0], 0)
  near(y.vel[2], 0)
})

test('a quarter-turn on reset rotates subsequent pitch into the world X axis', () => {
  const q = new Quad()
  q.reset([3, 5, 2], -Math.PI / 2)
  q.motors.fill(q.hoverSpeed)
  ticks(q, 120, {pitch: 0.25, throttle: q.hover})
  assert.ok(q.pos[0] > 3)
  near(q.pos[2], 2)
})

test('steady rates approach commanded values across all axes and throttle limits', () => {
  for (const [i, axis] of ['pitch','yaw','roll'].entries()) {
    for (const throttle of [0, 0.38, 1]) {
      const q = new Quad()
      ticks(q, 480, {[axis]: 1, throttle})
      near(q.omega[i], -(axis === 'yaw' ? 460 : 660) * Math.PI / 180, 0.01)
      ticks(q, 480, {throttle})
      near(Math.hypot(...q.omega), 0, 0.01)
    }
  }
})

test('releasing roll stops rotation while retaining the bank and sideways drift', () => {
  const q = hover()
  ticks(q, 144, {roll: 0.3, throttle: q.hover})
  ticks(q, 240, {throttle: q.hover})
  const bank = q.q[2]
  assert.ok(bank < -0.15)
  ticks(q, 480, {throttle: q.hover})
  near(q.q[2], bank, 1e-5)
  assert.ok(q.vel[0] > 2)
})

test('yaw saturation limits spurious altitude gain at hover', () => {
  const q = hover()
  ticks(q, 480, {yaw: 1, throttle: q.hover})
  ticks(q, 480, {throttle: q.hover})
  near(q.pos[1], 1.2, 0.10)
})

test('wind is relative air velocity and drag dissipates relative kinetic energy', () => {
  const a = hover(), b = hover()
  b.vel[0] = -5
  ticks(a, 480, {throttle: a.hover}, [5,0,0])
  ticks(b, 480, {throttle: b.hover})
  assert.ok(a.vel[0] > 0 && a.vel[0] < 5)
  near(a.vel[0] - b.vel[0], 5)
  near(a.pos[0] - b.pos[0], 5)
})

test('state stays bounded through a minute of harsh alternating inputs and resets cleanly', () => {
  const q = new Quad()
  for (let i = 0; i < 480 * 60; i++) {
    q.step(dt, {
      pitch: i % 233 < 112 ? 1 : -1,
      roll: i % 331 < 154 ? -1 : 1,
      yaw: i % 551 < 231 ? 1 : -1,
      throttle: i % 421 < 198 ? 0 : 1
    })
    assert.ok(q.motors.every(m => m >= 0 && m <= 1))
    near(Math.hypot(...q.q), 1)
    assert.ok(Math.hypot(...q.vel) < 100 && Math.hypot(...q.omega) < 28)
  }
  q.reset()
  assert.deepEqual(q, new Quad())
})

test('the rate curve is invertible and saturates at full stick', () => {
  for (const axis of ['yaw', 'roll', 'pitch']) {
    for (let i = -100; i <= 100; i++) near(rateStick(stickRate(i / 100, axis), axis), i / 100)
    near(stickRate(2, axis), stickRate(1, axis))
    near(rateStick(-100, axis), -1)
  }
})
