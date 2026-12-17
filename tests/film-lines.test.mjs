import test from 'node:test'
import assert from 'node:assert/strict'
import { Texture, TextureLoader, Quaternion, Vector3 } from 'three'
import { world } from '../sim/world.mjs'
import { contact, RADIUS } from '../sim/course.mjs'
import { filmLines } from '../sim/film-lines.mjs'

test('film lines cross the turbine, suspended gallery and tower without contact',async t=>{
  t.mock.method(TextureLoader.prototype,'loadAsync',async()=>new Texture())
  const canvas=new Proxy({createRadialGradient:()=>({addColorStop(){}})},{get:(o,k)=>o[k]??(()=>{})})
  for(const [key,val] of Object.entries({
    document:{createElement:()=>({getContext:()=>canvas})},
    ASSETS:Object.fromEntries('sky metal concrete scrub apron floor rock brick rust crack broken grit'.split(' ').map(x=>[x,x]))
  })){
    const previous=globalThis[key]
    t.after(()=>{if(previous===undefined)delete globalThis[key];else globalThis[key]=previous})
    globalThis[key]=val
  }
  const {solids}=await world()
  const {turbine,bridge}=filmLines(solids)
  for(const frames of [turbine,bridge]){
    assert.equal(frames.length,721)
    let last,view
    for(const {pos,q,tilt,motors,sticks} of frames){
      assert.equal(contact(pos,solids,false),'')
      assert.ok(pos[1]>RADIUS)
      assert.ok(motors.every(n=>n>=0&&n<=1))
      assert.ok(sticks.throttle>=0&&sticks.throttle<=1)
      for(const key of ['pitch','roll','yaw'])assert.ok(Math.abs(sticks[key])<=1)
      const p=new Vector3(...pos)
      const camera=new Quaternion(...q).multiply(new Quaternion().setFromAxisAngle(new Vector3(1,0,0),tilt*Math.PI/180))
      if(last){
        const delta=p.clone().sub(last)
        assert.ok(delta.length()*60>10&&delta.length()*60<19)
        assert.ok(camera.angleTo(view)<2*Math.PI/180)
        assert.ok(new Vector3(0,0,-1).applyQuaternion(camera).angleTo(delta)<17*Math.PI/180)
      }
      last=p;view=camera
    }
  }
  const i=turbine.findIndex(f=>f.pos[2]<=7)
  const [a,b]=[turbine[i-1],turbine[i]].map(f=>new Vector3(...f.pos))
  assert.ok(a.lerp(b,(7-a.z)/(b.z-a.z)).distanceTo(new Vector3(-87,5.35,7))<.06)
  assert.ok(Math.max(...turbine.map(f=>f.pos[1]))>30)
  const corridor=bridge.slice(0,420).filter(({pos:[x]})=>x>=14&&x<=74)
  assert.ok(corridor.length>230)
  assert.ok(corridor.every(({pos:[,y,z]})=>Math.hypot(y-16.2,z-3)<.45))
  assert.ok(Math.min(...bridge.map(f=>f.pos[1]))<2)
  assert.ok(bridge.at(-1).pos[1]>7)
})
