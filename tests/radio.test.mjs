import test from 'node:test'
import assert from 'node:assert/strict'
import { Calibration, mapAxes, validMapping, Radio } from '../sim/radio.mjs'

// Intentionally asymmetric endpoints, inverted throttle, nonzero centers and reordered channels.
const home = [-0.04, 0, 0.02, 0.05, -1, 0.94]
const moves = [[5,-0.82],[5,0.94],[0,0.91],[0,-0.79],[3,-0.85],[3,0.98],[2,-0.93],[2,0.9]]
const at = (index, value) => home.with(index,value)
function hold(w, axes, start = 0) {
  for (let i = 0; i < 7; i++) w.advance(axes,start+i*100)
}
function fullSetup() {
  const w = new Calibration(home)
  moves.forEach((move,i) => {
    hold(w,at(...move), i*800)
    assert.equal(w.step,i+1)
  })
  return w
}

test('guided mapping detects reordered channels, endpoint signs and uneven travel', () => {
  const w = fullSetup()
  assert.ok(w.canSave(home))
  assert.ok(!w.canSave(at(5,0.4)))
  assert.ok(!w.canSave(at(0,0.9)))
  const map = axes => mapAxes(w.profile,axes)
  assert.deepEqual(map(home),{throttle:0,roll:0,pitch:0,yaw:0})
  assert.deepEqual(map([.91,0,-.93,-.85,-1,-.82]),{throttle:1,roll:1,pitch:1,yaw:1})
  assert.deepEqual(map([-1,0,1,1,-1,1]),{throttle:0,roll:-1,pitch:-1,yaw:-1})
  assert.deepEqual(map([-.03,0,.01,.06,-1,-1]),{throttle:1,roll:0,pitch:0,yaw:0})
  assert.ok(Math.abs(map(at(5,.06)).throttle - .5) < 1e-9)
})

test('USB throttle can start negative and pitch can increase in the forward direction', () => {
  const base = [0, 0, -1, 0]
  const w = new Calibration(base)
  for (const [i,axis] of [2,2,0,0,1,1,3,3].entries()) {
    hold(w,base.with(axis,i%2 ? -1 : 1),i*800)
  }
  assert.ok(w.canSave(base))
  assert.deepEqual(mapAxes(w.profile,[1,1,0,-1]),{roll:1,pitch:1,throttle:.5,yaw:-1})
})

test('rejects noisy, multi-axis, duplicate, incomplete and stale actions', () => {
  const w = new Calibration(home)
  hold(w,at(5,-.82).with(0,.45))
  hold(w,at(2,.7))
  assert.equal(w.step,0)
  const high = at(5,-.82)
  for (let i = 0; i < 10; i++) w.advance(at(5, i%2 ? -.9 : -.7),i*80)
  w.advance(high,2000)
  w.advance(high,3000)
  assert.equal(w.step,0)
  hold(w,high,3100)
  hold(w,home,4000)
  hold(w,high,5000)
  assert.equal(w.step,2)
  hold(w,at(0,.9),6000)
  hold(w,at(0,.9),7000)
  assert.equal(w.step,3)
  assert.equal(w.canSave(home),false)
  assert.throws(()=>new Calibration([0,0,0]))
  assert.throws(()=>new Calibration([0,0,0,NaN]))
})

test('stored profiles require four distinct usable axes and consistent endpoints', () => {
  const {profile} = fullSetup()
  for (const p of [null,{}, {...profile, yaw:profile.roll}, {...profile,count:7},
    {...profile,roll:{...profile.roll,center:NaN}},
    {...profile,yaw:{...profile.yaw,high:1}},
    {...profile,pitch:{...profile.pitch,index:-1}},
    {...profile,throttle:{...profile.throttle,low:-.5}}
  ]) assert.equal(validMapping(p,6),false)
  assert.equal(validMapping(profile,6),true)
})

// Stub only the DOM surface used by Radio. Step time deterministically for USB hot-plug tests.
function element() {
  const controls = new Map()
  function node() {
    return {style:{}, firstElementChild:{style:{}}, replaceChildren(){},
      querySelector(k) {
        if (!controls.has(k)) controls.set(k,node())
        return controls.get(k)
      }}
  }
  const el = node()
  el.closest = () => null
  el.getClientRects = () => [{}]
  el.querySelector('.rc-meters').children = [node(),node(),node(),node()]
  el.querySelector('.rc-raw').children = home.map(()=>({lastElementChild:node()}))
  return el
}

test('end-to-end virtual radio setup, profile reload, loss, invalid sample, switching and cancellation', t => {
  const pilot = {connected:true,index:1,id:'FPV test',axes:home}
  const second = {connected:true,index:2,id:'Pad',axes:[0,0,-1,0]}
  const stored = new Map()
  let time = 0
  const globals = {
    navigator:{getGamepads:()=>[null,pilot,second]}, Option:class {},
    performance:{now:()=>time},document:{hidden:false},
    localStorage:{setItem:(key,val)=>stored.set(key,val), getItem:key=>stored.get(key) ?? null}
  }
  for (const [k,v] of Object.entries(globals)) {
    const original = Object.getOwnPropertyDescriptor(globalThis,k)
    Object.defineProperty(globalThis,k,{value:v,configurable:true})
    t.after(()=>original ? Object.defineProperty(globalThis,k,original) : delete globalThis[k])
  }
  const radio = new Radio(element())
  assert.equal(radio.name,'FPV test')
  assert.equal(radio.poll(),null)
  radio.go.onclick()
  for (const move of moves) {
    pilot.axes = at(...move)
    for (let i=0; i<7; i++) {
      time+=100
      assert.equal(radio.poll(),null)
    }
  }
  assert.equal(radio.go.disabled,true)
  pilot.axes = home
  radio.poll()
  assert.equal(radio.go.disabled,false)
  radio.go.onclick()
  assert.equal(radio.ready,true)
  const restored = new Radio(element())
  assert.equal(restored.poll().throttle,0)
  restored.go.onclick()
  assert.equal(restored.poll(),null)
  restored.cancel()
  assert.equal(restored.ready,true)
  pilot.axes = at(2,NaN)
  assert.equal(restored.poll(),null)
  assert.equal(restored.ready,false)
  pilot.axes = home
  pilot.connected = false
  assert.equal(restored.poll(),null)
  assert.equal(restored.connected,false)
  pilot.connected = true
  assert.equal(restored.poll().roll,0)
  restored.devices.value = JSON.stringify([2,'Pad'])
  restored.devices.onchange()
  assert.equal(restored.name,'Pad')
  assert.equal(restored.poll(),null)
})
