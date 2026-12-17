import {guide} from '../sim/guides.mjs'
import test from 'node:test'
import assert from 'node:assert/strict'
import {readFile} from 'node:fs/promises'
import { Matrix4, Texture, TextureLoader } from 'three'
import { world } from '../sim/world.mjs'
import { launch, spots } from '../sim/spots.mjs'
import { Session, tick } from '../sim/flight.mjs'
import { GROUND } from '../sim/impacts.mjs'
import { fleet, radiusFor } from '../sim/airframes.mjs'
import { contact, RADIUS } from '../sim/course.mjs'
import {perimeter} from '../sim/packard-data.mjs'

// Each pair describes a clear route in world coordinates [x, height, z] in metres.
const lines={
  works:[...[-100.6,-87,-73.4].map(x=>[[x,2.5,35],[x,2.5,-35]]),
    [[-87,9.2,35],[-87,9.2,-35]],
    [[-87,5.35,35],[-87,5.35,-35]],
    [[-73.4,6.4,35],[-73.4,6.4,-35]],
    [[74,.18,3],[74,16.2,3]],
    [[74,16.2,3],[11,16.2,3]],
    [[51,27,3],[51,2,3]],
    [[51,16.2,16],[51,16.2,-14]],
    [[51,4,16],[51,4,-14]],
    [[31,2.5,26],[31,2.5,-3]],
    [[-52,3,-5.9],[-112,3,-5.9]],
    [[-52,9.2,9.7],[-112,9.2,9.7]],
    [[-52,9.2,-13.7],[-112,9.2,-13.7]],
    ...[[-87,-5.9],[-73.4,9.7],[-98.3,-13.7]].map(([x,z])=>[[x,26,z],[x,2.5,z]]),
    [[0,2.5,32],[0,2.5,-33]]],
  detroit:[
    [[18,2.5,87],[18,2.5,-96]],
    [[-24,11.1,0],[60,11.1,0]],
    [[-4.8,6.65,58],[-4.8,6.65,-60]],
    [[40.8,34,21.6],[40.8,2,21.6]],
    [[-4.8,31,-21.6],[-4.8,2,-21.6]],
    [[71.3,4,2],[71.3,4,-57]],
    [[39.6,2.6,-58],[39.6,2.6,-103]]],
  packard:[
    [[0,2.5,112],[0,2.5,-110]],
    [[-40,7.7,0],[40,7.7,0]],
    [[31,2.5,-4],[31,2.5,-125]],
    [[18,30,0],[18,7.7,0]],
    [[31.87,35,-62.655],[31.87,1,-62.655]],
    [[-32.13,35,-36.97],[-32.13,1,-36.97]]],
  tower:[
    ...[3,13].map(y=>[[-19,y,82],[-19,y,-67]]),
    ...[3,13].map(y=>[[-74,y,-4],[75,y,-4]]),
    [[-19,102,-4],[-19,1,-4]],
    [[97,3,62],[97,3,-66]],
    [[44.3,3,98],[44.3,3,-96]]],
  hotel:[
    [[18,2.5,46],[18,2.5,-75]],
    [[18,6,42],[18,6,-53]],
    [[-59,2.5,46],[-59,2.5,-33]],
    [[92,2.5,45],[92,2.5,-33]],
    [[18,31,-18],[18,1,-18]],
    [[-30,6,-22],[68,6,-22]],
    [[-6,30,-18],[-6,4.5,-18]],
    [[42,30,-18],[42,4.5,-18]],
    [[3,4.9,22.5],[16,4.9,22.5]]]
}

// Keep one occupied point beside each set of clear lines. A disappearing
// building should fail a test even if all of its approaches still pass.
const structures={
  works:[8,1.45,-18],      // service shed wall
  detroit:[18,8.76,0],     // center of bridge deck
  packard:[0,5.5,0],       // historic crossing above East Grand Boulevard
  tower:[-19,59,13.2],     // cooling tower throat
  hotel:[18,.6,29.37]      // south pool rim
}

async function obstacles(t,spot){
  // Keep the actual scene generators and collision transforms. Only texture
  // loading and canvas drawing need browser substitutes.
  t.mock.method(TextureLoader.prototype,'loadAsync',async()=>new Texture())
  const gradient=()=>({addColorStop(){}})
  const canvas=new Proxy({createRadialGradient:gradient,createLinearGradient:gradient},
    {get:(obj,key)=>obj[key]??(()=>{})})
  const assets='sky metal concrete scrub apron floor rock brick rust crack broken grit'
  for(const [key,value] of Object.entries({
    document:{createElement:()=>({getContext:()=>canvas})},
    ASSETS:Object.fromEntries(assets.split(' ').map(k=>[k,k]))
  })){
    const previous=globalThis[key]
    t.after(()=>{if(previous===undefined)delete globalThis[key];else globalThis[key]=previous})
    globalThis[key]=value
  }
  const {scene,solids,dispose}=await world(undefined,spot)
  try{
    if(spot==='packard'){
      // Procedural city blocks must stay beyond the measured factory wings,
      // including the outlying buildings a pilot sees from above the bridge.
      const city=scene.children.find(o=>o.isInstancedMesh&&o.material.name==='DetroitSkyline')
      assert.ok(city?.count>0,'Missing distant city')
      const transform=new Matrix4()
      for(let i=0;i<city.count;i++){
        city.getMatrixAt(i,transform)
        const m=transform.elements,x=m[12],z=m[14],r=m[0]/2
        assert.ok(Math.hypot(x-18,z)>=329.999)
        for(const [lo,hi,back,front] of perimeter)
          assert.ok(x+r<=lo||x-r>=hi||z+r<=back||z-r>=front,'City overlaps surveyed factory')
      }
    }
    assert.ok(solids.length>100)
    return solids
  }finally{dispose()}
}

test('each spot has a fallback launch and saved settings can survive a missing spot',()=>{
  for(const [spot,{launches}] of Object.entries(spots)){
    const first=Object.keys(launches)[0]
    assert.deepEqual(launch(spot,'missing'),launch(spot,first))
  }
  assert.deepEqual(launch('missing','missing'),launch('works','yard'))
})

test('map buttons and demo identifiers match the flight registry',async()=>{
  const html=await readFile(new URL('../sim/index.html',import.meta.url),'utf8')
  const tabs=[...html.matchAll(/<button data-spot="([^"]+)">([^<]+)<\/button>/g)]
  assert.deepEqual(tabs.map(t=>t[1]).sort(),Object.keys(spots).sort())
  assert.equal(tabs[0][1],'detroit')
  const used=new Set()
  for(const [,id,label] of tabs){
    assert.equal(label,spots[id].tab)
    for(const spawn of Object.keys(spots[id].launches)){
      assert.ok(!used.has(spawn),'Two separate demo routes share '+spawn)
      used.add(spawn)
    }
  }
  assert.equal(spots.packard.survey.year,2017)
})

const keys=new Set()
const idle={roll:0,pitch:0,yaw:0,throttle:0}
function checkLaunch(spot,spawn,frame,usb,solids){
  const label=[spot,spawn,frame,usb?'radio':'keyboard'].join(' ')
  const [,point,yaw=0,deck=0]=spots[spot].launches[spawn]
  const s=new Session(usb,solids,{spot,spawn,frame,profile:'precision',assist:'assist',
    wind:0,rates:100,tilt:0,god:false})
  const q=s.quad
  assert.ok(Math.abs(q.radius-radiusFor(fleet[frame]))<.0001,label)
  assert.deepEqual(q.q,[0,Math.sin(yaw/2),0,Math.cos(yaw/2)],label)
  assert.deepEqual(q.pos,usb?[point[0],deck?deck+q.radius+.01:GROUND,point[2]]:point,label)
  assert.equal(contact(q.pos,solids,q.radius),'',label)
  for(let i=0;i<.2/tick;i++)s.step(keys,idle)
  const rest=usb?(deck?deck+q.radius:GROUND):point[1]
  assert.ok(Math.abs(q.pos[1]-rest)<.001,label+' expected '+rest+', got '+q.pos[1])
  if(usb){
    // A vertical climb from the real deck or ground must reach the keyboard
    // start. Check tall launches without requiring a perfectly timed throttle.
    for(let y=rest+.05;y<point[1];y+=.08){
      assert.equal(contact([point[0],y,point[2]],solids,q.radius),'',label+' climb at '+y)
    }
    const lift={...idle,throttle:.55}
    for(let i=0;i<.35/tick;i++)s.step(keys,lift)
    assert.ok(q.pos[1]>rest+.3 && q.vel[1]>0,label+' takeoff')
  }else{
    const forward=new Set(['ArrowUp'])
    for(let i=0;i<.5/tick;i++)s.step(forward,idle)
    const travel=-(q.pos[0]-point[0])*Math.sin(yaw)-(q.pos[2]-point[2])*Math.cos(yaw)
    assert.ok(travel>.08,label+' forward flight')
  }
  assert.equal(s.crash,'',label)
  assert.equal(s.impacts,0,label)
}

for(const [spot,{title,launches}] of Object.entries(spots)){
  test(title+' supports every launch and flight corridor for all three sizes',async t=>{
    const solids=await obstacles(t,spot)
    for(const spawn of Object.keys(launches)){
      try{
        const frames=guide(spawn,solids)
        assert.ok(frames.length>300)
        assert.ok(frames.every(f=>[...f.pos,...f.q,...f.motors].every(Number.isFinite)))
      }catch(error){console.log(spawn,error.message);throw error}
    }
    for(const [frame,spec] of Object.entries(fleet)){
      for(const spawn of Object.keys(launches)){
        checkLaunch(spot,spawn,frame,false,solids)
        checkLaunch(spot,spawn,frame,true,solids)
      }
      const radius=frame==='five'?RADIUS:radiusFor(spec)
      assert.equal(contact(structures[spot],solids,radius),'Structure strike')
      for(const [start,end] of lines[spot]){
        const delta=end.map((v,i)=>v-start[i])
        const steps=Math.ceil(Math.hypot(...delta)/.08)
        for(let i=0;i<=steps;i++){
          const p=start.map((v,k)=>v+delta[k]*i/steps)
          const hit=contact(p,solids,radius)
          if(hit)assert.fail(frame+' '+hit+' at '+p+' on '+start+' to '+end)
        }
      }
    }
  })
}
