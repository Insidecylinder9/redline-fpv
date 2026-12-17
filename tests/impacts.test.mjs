import test from 'node:test'
import assert from 'node:assert/strict'
import {Session,tick} from '../sim/flight.mjs'
import {Quad} from '../sim/physics.mjs'
import {GROUND,resolveMotion} from '../sim/impacts.mjs'
import {contact,RADIUS} from '../sim/course.mjs'

const idle={throttle:0,roll:0,pitch:0,yaw:0}
const keys=new Set()
const hz=1/tick
const near=(a,b)=>assert.ok(Math.abs(a-b)<1e-8,`expected ${b}, got ${a}`)
const make=(solids=[],profile='precision',options={},usb=false)=>
  new Session(usb,solids,{profile,spot:'works',frame:'five',tilt:0,rates:100,wind:0,assist:'acro',...options})

// Solid bounds have already been expanded for the propeller radius by world().
const box=(x,y,z,w,h,d)=>({x,z,rx:w/2+RADIUS,rz:d/2+RADIUS,
  y0:y-h/2-RADIUS,y1:y+h/2+RADIUS})
const wall=box(10,5,0,.25,10,60)
const face=wall.x-wall.rx
function advance(s,count,input=idle){
  for(let i=0;i<count;i++){
    s.step(keys,input)
    assert.equal(s.crash,'')
    assert.ok(s.quad.pos[1]>=GROUND)
  }
}

test('God mode defaults on and preserves a glancing pass in each rate profile',()=>{
  for(const profile of ['precision','cinema','agile']){
    const s=make([wall],profile)
    assert.equal(s.god,true)
    const q=s.quad
    q.pos=[face-.01,4,0]
    q.vel=[21,0,-12]
    advance(s,1)
    assert.ok(q.pos[0]<face&&q.pos[0]>face-.01)
    assert.ok(q.vel[0]<0&&q.vel[0]>-21)
    assert.ok(q.vel[2]<-11)
    assert.equal(s.impacts,1)
    advance(s,hz-1)
    assert.equal(s.time,1)
    assert.equal(s.frames.length,61)
    assert.ok(q.pos[2]<-7)
    assert.equal(s.impacts,1)
  }
})

test('hard, inverted and fast skidding landings allow radio takeoff with God mode off',()=>{
  for(const attitude of [[0,0,0,1],[1,0,0,0],[0,0,1,0]]){
    const s=make([],'precision',{god:false},true)
    const q=s.quad
    q.pos=[-17,GROUND+.01,4]
    q.vel=[24,-20,2]
    q.q=attitude.slice()
    advance(s,1)
    near(q.pos[1],GROUND)
    near(q.vel[1],0)
    assert.ok(q.vel[0]>0&&q.vel[0]<24)
    advance(s,hz)
    assert.equal(s.impacts,0)
    near(q.pos[1],GROUND)
    near(Math.hypot(...q.q),1)
    assert.ok(q.q[0]**2+q.q[2]**2<1e-6)
    assert.ok(q.pos[0]>-16&&q.pos[2]<10)
    advance(s,hz/2,{...idle,throttle:.55})
    assert.ok(q.pos[1]>1&&q.vel[1]>0)
    assert.equal(s.god,false)
  }
})

test('contact on a flat roof supports a landing, but its underside still blocks flight',()=>{
  const deck=box(0,5,0,16,.4,16)
  const s=make([deck],'cinema',{god:false},true)
  const q=s.quad
  q.pos=[0,deck.y1+.01,0]
  q.vel=[0,-18,0]
  advance(s,hz)
  assert.ok(q.pos[1]>=deck.y1&&q.pos[1]<deck.y1+.002)
  assert.equal(s.impacts,0)
  advance(s,hz/2,{...idle,throttle:.53})
  assert.ok(q.pos[1]>deck.y1+1)
  q.pos=[0,deck.y0-.01,0]
  q.vel=[0,18,0]
  s.step(keys,idle)
  assert.equal(s.crash,'Structure strike')
  assert.ok(q.pos[1]<deck.y0&&q.vel[1]<0)
})

test('turning protection on at a paused strike releases the quad right there',()=>{
  const s=make([wall],'precision',{god:false})
  const q=s.quad
  q.pos=[face-.02,5,0]
  q.vel=[16,0,1]
  s.step(keys)
  assert.equal(s.crash,'Structure strike')
  const atHit=q.pos.slice()
  assert.equal(contact(atHit,s.solids),'')
  s.setGod(true)
  assert.equal(s.crash,'')
  assert.deepEqual(q.pos,atHit)
  advance(s,48)
  assert.ok(q.pos[0]<atHit[0]&&q.pos[0]>face-1)
  assert.equal(s.steps,49)
  assert.equal(s.frames.at(-1).steps,48)
})

test('altitude and radial limits return the drone to the play area without resetting it',()=>{
  const s=make()
  const q=s.quad
  q.pos=[18+139.99*.6,109.99,139.99*.8]
  q.vel=[6,11,8]
  advance(s,1)
  assert.equal(contact(q.pos,[]),'')
  assert.ok(q.vel[0]*.6+q.vel[2]*.8<0&&q.vel[1]<0)
  advance(s,24)
  const radius=Math.hypot(q.pos[0]-18,q.pos[2])
  assert.ok(radius<140&&radius>139)
  assert.ok(q.pos[1]<110&&q.pos[1]>109)
})

test('two perpendicular walls resolve in the same tick without adding kinetic energy',()=>{
  const corner=[wall,box(0,5,10,60,10,.25)]
  const q=new Quad()
  const prev=[face-.01,4,face-.01]
  q.pos=[face+.08,4,face+.08]
  q.vel=[44,2,44]
  const result=resolveMotion(q,prev,corner,true,tick)
  assert.equal(result.assisted,true)
  assert.equal(result.crash,'')
  assert.equal(contact(q.pos,corner),'')
  assert.ok(q.vel[0]<0&&q.vel[2]<0)
  near(q.vel[1],2)
  assert.ok(Math.hypot(...q.vel)<Math.hypot(44,2,44))
})

test('a pitched roof redirects normal velocity while preserving travel along the slope',()=>{
  // Long roof slab pitched 30 degrees around Z, as in the world transform.
  const c=Math.sqrt(.75),s=.5
  const roof={x:0,y:5,z:0,half:[6,.1,3],rx:6,rz:3.2,y0:1,y1:9,
    axes:[c,s,0,0,-s,c,0,0,0,0,1,0,0,0,0,1]}
  const point=d=>[-s*d,5+c*d,0]
  const q=new Quad()
  q.pos=point(.1+RADIUS-.01)
  q.vel=[17*s+11*c,-17*c+11*s,2]
  const result=resolveMotion(q,point(.1+RADIUS+.02),[roof],true,tick)
  assert.equal(result.crash,'')
  assert.equal(contact(q.pos,[roof]),'')
  near(result.impact,17)
  assert.ok(-s*q.vel[0]+c*q.vel[1]>0)
  near(c*q.vel[0]+s*q.vel[1],11)
  near(q.vel[2],2)
})

test('a slow scrape against a round silo removes inward speed without bouncing or sticking',()=>{
  const tank={...box(0,5,0,8,10,8),round:true}
  const point=r=>[r*.6,3,r*.8]
  const q=new Quad()
  q.pos=point(tank.rx-.001)
  q.vel=[-.6+4*.8,0,-.8-4*.6]
  const result=resolveMotion(q,point(tank.rx+.001),[tank],true,tick)
  assert.equal(result.crash,'')
  near(result.impact,1)
  near(q.vel[0]*.6+q.vel[2]*.8,0)
  near(q.vel[0]*.8-q.vel[2]*.6,4)
  assert.equal(contact(q.pos,[tank]),'')
})

test('rewind across a wall hit reproduces the same contact and subsequent flight',()=>{
  const s=make([box(22,5,0,.25,10,50)])
  s.quad.pos=[0,3,0]
  s.quad.vel=[18,0,1]
  advance(s,hz)
  assert.equal(s.impacts,0)
  advance(s,3*hz)
  assert.equal(s.impacts,1)
  const motion=()=>s.frames.map(({pos,vel,q,motors,steps})=>({pos,vel,q,motors,steps}))
  const original=structuredClone(motion())
  assert.ok(s.quad.vel[0]<0)
  s.rewind()
  assert.equal(s.time,1)
  assert.ok(s.quad.vel[0]>0)
  advance(s,3*hz)
  assert.deepEqual(motion(),original)
})
