import test from 'node:test'
import assert from 'node:assert/strict'
import {readFile} from 'node:fs/promises'
import {createHash} from 'node:crypto'
import {Quad,Classic,driveLevel,G} from '../sim/physics.mjs'
import {fleet} from '../sim/airframes.mjs'
import {Session,tick,flightCSV} from '../sim/flight.mjs'

const near=(a,b,epsilon=1e-8)=>assert.ok(Math.abs(a-b)<epsilon,a+' vs '+b)
const settings={assist:'assist',wind:0,tilt:0,rates:100}
test('Classic 0.3 stays byte-for-byte intact and the five-inch preset selects it',async()=>{
  const source=await readFile(new URL('../sim/physics-v03.mjs',import.meta.url))
  assert.equal(createHash('sha256').update(source).digest('hex'),'a15ebc69f2caf0d0db6e5f5d38a50521177de248ab5eb493ce56fe945093fd49')
  const old=new Session(true,[],{...settings,solver:'classic'})
  const current=new Session(true,[],settings)
  assert.equal(old.quad.constructor,Classic)
  assert.equal(current.quad.constructor,Quad)
  assert.equal(current.frame.name,'Bando Thrasher')
  near(old.quad.hover,current.quad.hover)
  const compare=new Quad(.75,fleet.five,true)
  compare.reset(old.quad.pos)
  for(let i=0;i<480;i++){
    const input={throttle:.47,pitch:.1*Math.sin(i),roll:.5*Math.cos(i*.04),yaw:-.21}
    compare.step(tick,input)
    old.quad.step(tick,input)
  }
  for(const k of ['q','vel','pos','motors','omega'])assert.deepEqual(old.quad[k],compare[k])
})

test('planar drag uses rotor drive after the motor lag and leaves vertical braking untouched',()=>{
  for(const power of [.06,.3,.6,.85,1]){
    const modern=new Quad(),old=new Classic()
    for(const q of [modern,old]){
      q.vel=[12,-5,0]
      q.motors.fill(q.hoverSpeed)
      for(let j=0;j<200;j++)q.step(tick,{throttle:power})
      q.vel=[12,-5,0]
      q.step(tick,{throttle:power})
    }
    const drive=driveLevel(modern.motors)
    near(modern.vel[0],12-12*tick*(drive*.5+.007*13)/.750)
    near(old.vel[0],12-12*tick*(.30+.007*13)/.750)
    near(modern.vel[1],old.vel[1])
    if(power<.5)assert.ok(modern.vel[0]>old.vel[0])
    if(power>.7)assert.ok(modern.vel[0]<old.vel[0])
  }
})

for(const [id,frame] of Object.entries(fleet)){
  test(frame.name+' hovers at both weight limits, coasts and tolerates aggressive reversals',()=>{
    for(const grams of [frame.min,frame.mass,frame.max])for(const fixed of [true,false]){
      const q=new Quad(grams/1000,frame,fixed)
      near(q.mass,grams/1000)
      q.step(tick,{})
      near(q.vel[1],-G*tick)
      q.reset();q.motors.fill(q.hoverSpeed)
      for(let i=0;i<2400;i++)q.step(tick,{throttle:q.hover})
      near(q.pos[1],1.2)
      const rate=q.hover
      for(let i=0;i<4800;i++){
        q.step(tick,{roll:Math.sign(Math.sin(.034*i)),pitch:Math.sin(i*.09),yaw:Math.cos(.067*i),throttle:rate+.35*Math.cos(.03*i)})
        assert.ok(q.motors.every(m=>m>=0&&m<=1))
        assert.ok(q.vel.every(Number.isFinite))
        assert.ok(Math.hypot(...q.omega)<35)
        near(Math.hypot(...q.q),1)
      }
    }
    const s=new Session(false,[],{...settings,frame:id})
    assert.equal(s.quad.mass,frame.mass/1000)
  })
}
test('a bookmark reproduces the same bank, inertia, controller and motor states after replay buffer expiry',()=>{
  const s=new Session(false,[],{...settings})
  const keys=new Set(['ArrowRight'])
  assert.equal(s.returnToMarker(),false)
  for(let i=0;i<96;i++)s.step(keys)
  s.mark()
  const run=()=>{
    for(let i=0;i<192;i++)s.step(keys)
    return s.snapshot()
  }
  const expected=run()
  for(let i=0;i<480*61;i++)s.step(new Set())
  assert.ok(!s.frames.includes(s.marker))
  for(let j=0;j<2;j++){
    assert.equal(s.returnToMarker(),true)
    assert.equal(s.frames.length,1)
    assert.deepEqual(run(),expected)
  }
})
test('CSV reports 60 Hz pilot-sign values and actual stick input for the USB radio',()=>{
  const s=new Session(true,[],settings)
  for(let i=0;i<120;i++)s.step(null,{roll:.5,yaw:-.5,pitch:.3,throttle:.6})
  const [header,...rows]=flightCSV(s.frames).trim().split('\r\n')
  assert.equal(rows.length,16)
  const columns=header.split(',')
  const result=Object.fromEntries(rows.at(-1).split(',').map((v,i)=>[columns[i],Number(v)]))
  assert.ok(Object.values(result).every(Number.isFinite))
  near(result.time_s,.25);near(result.stick_roll,.5);near(result.target_roll_dps,139.582759,.000002)
  near(result.target_yaw_dps,-139.582759,.000002)
  assert.ok(result.roll_dps>0&&result.yaw_dps<0&&result.pitch_dps>0)
})

