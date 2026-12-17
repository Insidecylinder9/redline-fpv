import test from 'node:test'
import assert from 'node:assert/strict'
import {Quad, G, MAX_FORCE, motorCommand, motorThrust, freestyleRate} from '../sim/physics.mjs'
import {Session,tick} from '../sim/flight.mjs'

const near=(x,y,tol=1e-8)=>assert.ok(Math.abs(x-y)<tol,x+' differs from '+y)
test('six measured command points scale by test voltage and invert over the full throttle range',()=>{
  const data=[[25.18,564],[25.12,785],[25.08,1047],[25.04,1248],[24.97,1452],[24.95,1678]]
  data.forEach(([v,g],i)=>near(motorThrust((i+5)/10),.00980665*g*(22.2/v)**2))
  for(let i=0;i<=1000;i++){
    near(motorCommand(motorThrust(i/1000)),i/1000)
    if(i>0)assert.ok(motorThrust(i/1000)>motorThrust((i-1)/1000))
  }
  near(MAX_FORCE,13.027992,1e-6)
})
test('mass changes hover and thrust acceleration, never initial gravitational acceleration',()=>{
  const weights=[.55,.652,.736,.75,.95]
  let previous=0
  for(const mass of weights){
    const q=new Quad(mass)
    assert.ok(q.hover>previous)
    previous=q.hover
    q.step(tick,{})
    near(q.vel[1]/tick,-9.80665)
    q.reset();q.motors.fill(1)
    q.step(tick,{throttle:1})
    near(q.vel[1]/tick,4*MAX_FORCE/mass-G)
    q.reset();q.motors.fill(q.hoverSpeed)
    for(let i=0;i<480;i++)q.step(tick,{throttle:q.hover})
    near(q.pos[1],1.2)
  }
  near(new Quad().hover,.326989524,1e-8)
})
test('750 g default. A throttle cut spools down and a pullout recovers before impact',()=>{
  const q=new Quad()
  near(q.mass,.75)
  q.reset([0,15,0]);q.motors.fill(q.hoverSpeed)
  for(let i=0;i<480;i++)q.step(tick,{})
  assert.ok(q.pos[1]>15-G/2&&q.pos[1]<11)
  assert.ok(q.vel[1]<-8&&q.vel[1]>-G)
  let low=q.pos[1]
  for(let i=0;i<240;i++){q.step(tick,{throttle:.82});low=Math.min(low,q.pos[1])}
  assert.ok(q.vel[1]>0&&low>5&&low<11)
})
test('default radio profile follows the published rate curve and avoids abrupt roll overcorrection',()=>{
  near(freestyleRate(.5)*180/Math.PI,139.58275862)
  near(freestyleRate(1)*180/Math.PI,457.77777778)
  for(const stick of [.2,1,-.2,-1]){
    const s=new Session(true,[],{tilt:0,rates:100,wind:0})
    const q=s.quad
    q.motors.fill(q.hoverSpeed)
    const input={roll:stick,pitch:0,yaw:0,throttle:q.hover}
    let peak=0,time90=Infinity
    for(let i=0;i<240;i++){
      s.controls(null,input);q.step(tick,s.input)
      const fraction=-q.omega[2]/freestyleRate(stick)
      peak=Math.max(peak,fraction)
      if(fraction>.9)time90=Math.min(time90,(i+1)*tick)
    }
    near(-q.omega[2],freestyleRate(stick),.001)
    assert.ok(peak<1.05&&time90<.060)
    tlog(stick,peak,time90)
  }
  function tlog(s,p,t){if(s>0)console.log(s+' roll, overshoot '+(100*(p-1)).toFixed(2)+'%, 90% in '+(1000*t).toFixed(1)+' ms')}
})
test('practice remains active well past the one-minute replay buffer',()=>{
  const s=new Session(false,[],{assist:'assist',tilt:0,wind:0,rates:100})
  const keys=new Set()
  for(let i=0;i<480*301;i++)s.step(keys)
  assert.equal(s.crash,'')
  assert.equal(s.time,301)
  assert.equal(s.frames.length,3601)
  assert.equal('lap' in s,false)
  near(s.quad.pos[1],2.5)
})
