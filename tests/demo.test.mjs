import test from 'node:test'
import assert from 'node:assert/strict'
import { Quaternion, Texture, TextureLoader, Vector3 } from 'three'
import { contact, RADIUS } from '../sim/course.mjs'
import { demo } from '../sim/demo.mjs'
import { world } from '../sim/world.mjs'

test('24-second freestyle demo clears scenery and keeps the line of travel in view', async t => {
  // Use the real obstacle builder with empty textures so this also runs in Node.
  t.mock.method(TextureLoader.prototype,'loadAsync',async () => new Texture())
  const noop = () => {}
  const canvas = {
    strokeText:noop,save:noop,restore:noop,scale:noop,translate:noop,rotate:noop,transform:noop,arc:noop,fill:noop,clearRect:noop,fillRect:noop, fillText:noop, drawImage:noop, beginPath:noop,
    lineTo:noop, moveTo:noop, stroke:noop,
    createRadialGradient:() => ({addColorStop:noop})
  }
  const saved = {document:globalThis.document, ASSETS:globalThis.ASSETS}
  t.after(() => {
    for (const [key,value] of Object.entries(saved)) {
      if (value===undefined) delete globalThis[key]
      else globalThis[key]=value
    }
  })
  globalThis.document = {createElement:() => ({getContext:() => canvas})}
  const names = ['sky','metal','concrete','scrub','apron','floor','rock','brick','rust','crack','broken','grit']
  globalThis.ASSETS = Object.fromEntries(names.map(name => [name,name]))
  const {solids} = await world()
  assert.ok(solids.length>100)
  const frames = demo(solids)
  assert.equal(frames.length,24*60+1)
  const rad = Math.PI/180
  let previous, previousView
  const heights = []
  let hangar = false, gap = false
  for (const {pos,q,motors,tilt} of frames) {
    assert.equal(contact(pos,solids,false),'')
    const [x,y,z] = pos
    heights.push(y)
    assert.ok(y>RADIUS && y<110)
    if (Math.abs(x)<5 && y<6 && Math.abs(z+18)<1) hangar=true
    if (Math.abs(x-23)<1 && y>5 && y<8.9 && Math.abs(z-9)<2) gap=true
    assert.ok(Math.abs(Math.hypot(...q)-1)<1e-8)
    assert.equal(motors.length,4)
    assert.ok(motors.every(m => m>=0 && m<=1))
    assert.ok(tilt>=8 && tilt<=42)
    const view = new Quaternion(...q)
      .multiply(new Quaternion().setFromAxisAngle(new Vector3(1,0,0),tilt*rad))
    const forward = new Vector3(0,0,-1).applyQuaternion(view)
    assert.ok(Math.abs(Math.asin(forward.y))<40*rad)
    if (previous) {
      const motion = new Vector3(...pos).sub(previous)
      const speed = motion.length()*60
      assert.ok(speed>11 && speed<15)
      assert.ok(forward.angleTo(motion)<22*rad)
      assert.ok(view.angleTo(previousView)<2*rad)
    }
    previous = new Vector3(...pos)
    previousView = view
  }
  assert.ok(hangar && gap)
  const peak = Math.max(...heights)
  assert.ok(peak>27 && Math.min(...heights.slice(heights.indexOf(peak)))<6)
})
