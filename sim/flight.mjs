import {Quad,Classic,stickRate,rateStick,freestyleRate,G,motorCommand} from './physics.mjs'
import {launch} from './spots.mjs'
import {fleet,grams} from './airframes.mjs'
import {GROUND,resolveMotion} from './impacts.mjs'
const clamp=(x,lo,hi)=>Math.max(lo,Math.min(hi,x))
export const tick=1/480
const fields=['pos','vel','omega','q','motors','_alpha','_setpoint']
export class Session {
  sticks={pitch:0,roll:0,yaw:0,throttle:0}
  frames=[]
  time=0
  steps=0
  input={pitch:0,roll:0,yaw:0,throttle:0}
  keys={pitch:0,roll:0,yaw:0,throttle:0}
  crash=''
  impacts=0
  get god(){return this.cfg.god!==false}
  setGod(on){
    this.cfg.god=!!on
    if(on&&this.crash)this.crash=''
  }
  constructor(usb,solids,settings){
    this.cfg=settings
    this.solver=settings.solver==='classic'?'classic':'load'
    const frame=this.frame=fleet[settings.frame]||fleet.five
    const mass=grams(frame,settings.mass)/1000
    this.quad=this.solver==='classic'&&frame===fleet.five?new Classic(mass):new Quad(mass,frame,this.solver==='classic')
    this.usb=usb
    this.solids=solids
    const {point,yaw,deck}=launch(settings.spot,settings.spawn)
    this.quad.reset(usb?[point[0],deck?deck+(this.quad.radius||.1843)+.01:GROUND,point[2]]:point,yaw)
    if(!usb){
      this.quad.motors.fill(this.quad.hoverSpeed)
      this.keys.throttle=this.input.throttle=this.quad.hover
    }
    this.sticks.throttle=this.input.throttle
    this.sample()
  }
  get assist(){return !this.usb && this.cfg.assist==='assist'}
  get tilt(){return (this.assist?8:(this.cfg.profile==='cinema'?10:20))+Number(this.cfg.tilt)}
  get factor(){return (this.cfg.profile==='cinema'?.53:1)*Number(this.cfg.rates)/100}
  controls(keys,radio){
    const q=this.quad,a=this.input,k=this.keys
    if(!this.usb){
      const axis=(pos,neg)=>+keys.has(pos)-+keys.has(neg)
      const filter=(val,target)=>val+(target-val)*(1-Math.exp(-tick*10))
      k.pitch=filter(k.pitch,axis('ArrowUp','ArrowDown'))
      k.roll=filter(k.roll,axis('ArrowRight','ArrowLeft'))
      k.yaw=filter(k.yaw,axis('KeyD','KeyA'))
      const lift=axis('KeyW','KeyS')
      if(this.assist){
        // Stabilize the attitude by tracking world up in body coordinates.
        const [x,y,z,w]=q.q
        const up=1-2*(x*x+z*z)
        const roll=-Math.atan2(2*(x*y+w*z),up)
        const pitch=Math.asin(clamp(2*(y*z-w*x),-1,1))
        const scale=this.cfg.profile==='cinema'?.55:1
        a.pitch=rateStick((k.pitch*.69*scale-pitch)*5)
        a.roll=rateStick((k.roll*.69*scale-roll)*5)
        a.yaw=rateStick(k.yaw*1.8*this.factor,'yaw')
        const acc=clamp((lift*4*scale-q.vel[1])*5,-8.5,21)
        a.throttle=k.throttle=motorCommand(q.mass*(G+acc)/(4*this.frame.power*Math.max(.42,up)))
        Object.assign(this.sticks,k)
        return
      }
      k.throttle=clamp(k.throttle+lift*tick*.34,0,1)
    }
    const sticks=this.usb?radio:k
    Object.assign(this.sticks,sticks)
    a.throttle=sticks.throttle
    for(const axis of ['roll','yaw','pitch']){
      const s=this.usb?sticks[axis]:sticks[axis]*.64
      const rate=this.cfg.profile==='agile'?stickRate(s,axis):freestyleRate(s)
      a[axis]=rateStick(rate*this.factor,axis)
    }
  }
  step(keys,radio){
    this.controls(keys,radio)
    const q=this.quad
    const prev=q.pos.slice()
    q.step(tick,this.input,[Number(this.cfg.wind),0,0])
    this.steps++
    this.time=this.steps*tick
    const hit=resolveMotion(q,prev,this.solids,this.god,tick)
    if(hit?.assisted){
      if(hit.impact>1.2)this.impacts++
      if(hit.crash){this.crash=hit.crash;return}
    }
    if(this.steps%8===0)this.sample()
  }
  snapshot(){
    const frame={steps:this.steps,sticks:{...this.sticks},keys:{...this.keys},input:{...this.input},tilt:this.tilt}
    for(const field of fields)frame[field]=[...this.quad[field]]
    return frame
  }
  sample(){
    this.frames.push(this.snapshot())
    if(this.frames.length>3601)this.frames.shift()
  }
  // Use the most recent full 60 Hz sample so the restored replay stays on-grid.
  mark(){this.marker=this.frames.at(-1)}
  returnToMarker(){
    if(!this.marker)return false
    this.restore(this.marker)
    this.frames=[this.marker]
    return true
  }
  rewind(){
    this.restore(this.frames[Math.max(0,this.frames.length-181)])
    this.frames.length=Math.max(1,this.frames.length-180)
  }
  restore(f){
    for(const field of fields)this.quad[field]=[...f[field]]
    this.sticks={...f.sticks};this.keys={...f.keys};this.input={...f.input}
    this.steps=f.steps;this.time=this.steps*tick;this.crash=''
  }
}

export function flightCSV(frames){
  const columns='time_s,stick_throttle,stick_roll,stick_pitch,stick_yaw,command_throttle,target_roll_dps,target_pitch_dps,target_yaw_dps,roll_dps,pitch_dps,yaw_dps,x_m,y_m,z_m,vx_mps,vy_mps,vz_mps,motor_fl,motor_fr,motor_rr,motor_rl,tilt_deg'
  const degrees=180/Math.PI
  const rows=frames.map(({steps,sticks,input,omega,pos,vel,motors,tilt})=>[
    (steps-frames[0].steps)*tick,sticks.throttle,sticks.roll,sticks.pitch,sticks.yaw,input.throttle,
    stickRate(input.roll)*degrees,stickRate(input.pitch)*degrees,stickRate(input.yaw,'yaw')*degrees,
    -omega[2]*degrees,-omega[0]*degrees,-omega[1]*degrees,...pos,...vel,...motors,tilt
  ].map(x=>x.toFixed(6)).join(','))
  return [columns,...rows].join('\r\n')+'\r\n'
}
