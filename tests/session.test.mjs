import test from 'node:test'
import assert from 'node:assert/strict'
import { Session, tick } from '../sim/flight.mjs'
import { launch } from '../sim/spots.mjs'
import { fleet } from '../sim/airframes.mjs'
import { stickRate, freestyleRate } from '../sim/physics.mjs'

const {point:start} = launch('works','yard')
const hz = 1/tick
const neutral = {roll:0, pitch:0, yaw:0, throttle:0}
const session = ({usb=false,solids=[],...settings}={}) =>
  new Session(usb,solids,{spot:'works',frame:'five',profile:'precision',assist:'assist',wind:0,rates:100,tilt:0,god:false,...settings})
function run(s, ticks, pressed=[], radio=null) {
  const keys = new Set(pressed)
  for (let i=0; i<ticks; i++) {
    s.step(keys,radio)
    if (s.crash) assert.fail(s.crash+' at '+s.time+' s')
  }
}
function near(actual,expected,tol=1e-9) {
  assert.ok(Math.abs(actual-expected) <= tol, `expected ${expected} ± ${tol}, got ${actual}`)
}

test('assisted keyboard climbs on W and recovers level flight after a bank', () => {
  const s = session()
  assert.ok(s.assist)
  assert.deepEqual(s.quad.pos,start)
  run(s,hz/2,['KeyW'])
  assert.ok(s.quad.vel[1] > 2 && s.quad.pos[1] > start[1])
  run(s,hz)
  near(s.quad.vel[1],0,.03)
  const height = s.quad.pos[1]
  run(s,168,['ArrowRight'])
  assert.ok(s.quad.q[2] < -.15)
  run(s,600)
  near(s.quad.q[2],0,.005)
  near(s.quad.pos[1],height,.1)
  assert.ok(s.quad.pos[0] > 1)
})

test('keyboard acro retains throttle and bank after releasing keys', () => {
  const s = session({assist:'acro'})
  assert.ok(!s.assist)
  run(s,48,['KeyW'])
  const throttle = s.input.throttle
  assert.ok(throttle > s.quad.hover)
  run(s,48,['ArrowRight'])
  run(s,360)
  near(s.input.throttle,throttle)
  assert.ok(s.quad.q[2] < -.1 && s.quad.vel[0] > 1)
  near(s.quad.omega[2],0,.01)
  run(s,48,['KeyS'])
  near(s.input.throttle,s.quad.hover)
})

test('radio starts on the ground, takes off on throttle and keeps its pitch after stick release', () => {
  const s = session({usb:true})
  assert.equal(s.assist,false)
  run(s,hz/2,[],neutral)
  near(s.quad.pos[1],.18)
  assert.deepEqual(s.quad.motors,[0,0,0,0])
  run(s,hz/2,[],{...neutral,throttle:.55})
  assert.ok(s.quad.pos[1]>1)
  const hold = {...neutral,throttle:s.quad.hover}
  run(s,192,[],{...hold,pitch:.2})
  assert.ok(s.quad.vel[2] < -.3)
  run(s,288,[],hold)
  assert.ok(s.quad.q[0] < -.1 && s.quad.vel[2] < -1.5)
  near(Math.hypot(...s.quad.omega),0,.001)
})

test('neutral USB hover has no extra lift, leveling, drift or keyboard intervention', () => {
  const s = session({usb:true})
  const q = s.quad
  q.reset([0,8,0])
  q.motors.fill(q.hoverSpeed)
  const input = {...neutral,throttle:q.hover}
  const keyboard = ['KeyW','ArrowRight','ArrowUp','KeyA']
  run(s,2*hz,keyboard,input)
  assert.deepEqual(s.input,input)
  near(q.pos[1],8)
  near(Math.hypot(...q.vel),0)
  near(Math.hypot(...q.omega),0)
  // A banked craft with neutral sticks should drift and lose height.
  q.q = [0,0,-Math.sin(.15),Math.cos(.15)]
  run(s,hz,keyboard,input)
  near(q.q[2],-Math.sin(.15))
  assert.ok(q.pos[0] > 1 && q.pos[1] < 7.9)
})

test('cinematic and user rate scaling operate in angular velocity space', () => {
  const s = session({usb:true,profile:'cinema',rates:80})
  const sticks = {pitch:.5,roll:-.4,yaw:.63,throttle:.49}
  s.controls(new Set(),sticks)
  for (const axis of ['roll','pitch','yaw'])
    near(stickRate(s.input[axis],axis),freestyleRate(sticks[axis])*.53*.8)
  near(s.input.throttle,sticks.throttle)
  assert.equal(s.tilt,10)
})

test('ground is safe while normal mode still distinguishes structural and boundary hits', () => {
  const soft = session({usb:true})
  soft.quad.vel[1] = -1
  run(soft,1,[],neutral)
  near(soft.quad.vel[1],0)
  for (const [options,position,velocity,label] of [
    [{solids:[{x:0,z:10,y0:0,y1:3,rx:1,rz:1}]},[0,2,11.01],[0,0,-10],'Structure strike'],
    [{},[18,109.99,0],[0,10,0],'Outside flight area']
  ]) {
    const s = session(options)
    s.quad.pos = position
    s.quad.vel = velocity
    s.step(new Set())
    assert.equal(s.crash,label)
    s.rewind()
    assert.equal(s.crash,'')
    assert.equal(s.time,0)
    assert.deepEqual(s.quad.pos,start)
  }
})

test('the replay keeps 60 seconds at 60 Hz plus the starting sample', () => {
  const s = session()
  run(s,61*hz)
  assert.equal(s.frames.length,3601)
  near(s.frames[0].steps*tick,1)
  near(s.frames.at(-1).steps*tick,61)
  for (let i=1; i<s.frames.length; i++)
    near((s.frames[i].steps-s.frames[i-1].steps)*tick,1/60)
  s.rewind()
  near(s.time,58)
  assert.equal(s.frames.length,3421)
})

test('rewind restores motor dynamics and filtered keyboard inputs for exact reflight', () => {
  const s = session({wind:2})
  run(s,hz,['KeyW','KeyD'])
  const frame = structuredClone(s.frames.at(-1))
  const replay = () => {
    run(s,120,['ArrowUp','KeyA'])
    run(s,3*hz-120)
  }
  replay()
  const future = structuredClone(s.frames.slice(61))
  s.rewind()
  assert.equal(s.time,1)
  assert.equal(s.frames.length,61)
  assert.deepEqual(s.keys,frame.keys)
  assert.deepEqual(s.input,frame.input)
  replay()
  assert.deepEqual(s.frames[60],frame)
  assert.deepEqual(s.frames.slice(61),future)
})

test('all airframes hover on their own default mass and clamp user mass to preset limits', () => {
  for(const [frame,spec] of Object.entries(fleet)){
    for(const [mass,expected] of [[undefined,spec.mass],[1,spec.min],[9999,spec.max]]){
      const s=session({frame,mass,assist:'acro'})
      near(s.quad.mass,expected/1000)
      run(s,hz)
      near(s.quad.pos[1],start[1])
      near(s.quad.vel[1],0)
      assert.ok(s.quad.hover>0&&s.quad.hover<1)
    }
  }
})
