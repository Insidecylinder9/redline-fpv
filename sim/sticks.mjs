// Mode 2, viewed from the pilot's side of the transmitter.
const clamp = (n,lo) => Number.isFinite(n) ? Math.min(1,Math.max(lo,n)) : 0
const lifetime = 210

export class StickDisplay {
  constructor(canvas) {
    canvas.width = 660
    canvas.height = 300
    this.ctx = canvas.getContext('2d')
    this.history = []
    this.draw({})
    this.history.length = 0
  }

  draw({roll,pitch,yaw,throttle} = {}) {
    const c = this.ctx
    const now = performance.now()
    const sample = {
      time:now,
      axes:[clamp(yaw,-1),2*clamp(throttle,0)-1,clamp(roll,-1),clamp(pitch,-1)]
    }
    const trail = this.history
    while (trail.length && (now-trail[0].time>lifetime || trail.length>=40)) trail.shift()
    trail.push(sample)
    c.save()
    c.setTransform(3,0,0,3,0,0)
    c.clearRect(0,0,220,100)
    c.lineCap = c.lineJoin = 'round'
    for (let i=0;i<2;i++) {
      c.save()
      c.translate(50+i*120,50)
      c.beginPath()
      c.roundRect(-48,-48,96,96,14)
      c.fillStyle='rgba(8,12,19,.53)'
      c.fill()
      c.strokeStyle='rgba(255,255,255,.84)'
      c.lineWidth=1.6
      c.stroke()
      c.beginPath()
      c.moveTo(-41,0)
      c.lineTo(41,0)
      c.moveTo(0,-41)
      c.lineTo(0,41)
      c.strokeStyle='rgba(255,255,255,.38)'
      c.lineWidth=1.1
      c.stroke()
      c.beginPath()
      for (let side=0;side<4;side++) {
        for (const x of [-20,0,20]) {
          c.moveTo(x,-47)
          c.lineTo(x,x===0 ? -40 : -44)
        }
        c.rotate(Math.PI/2)
      }
      c.strokeStyle='rgba(255,255,255,.78)'
      c.lineWidth=1.65
      c.stroke()
      const axis = i*2
      let x,y
      for (const point of trail) {
        const px = 38*point.axes[axis], py = -38*point.axes[axis+1]
        if (x!==undefined && (x!==px || y!==py)) {
          const fade = 1-(now-point.time)/lifetime
          c.beginPath()
          c.moveTo(x,y)
          c.lineTo(px,py)
          c.strokeStyle=`rgba(255,135,76,${.72*fade*fade})`
          c.lineWidth=1.5+2.8*fade
          c.stroke()
        }
        x=px
        y=py
      }
      c.beginPath()
      c.arc(x,y,6.2,0,Math.PI*2)
      c.fillStyle='#ff591e'
      c.shadowColor='rgba(0,0,0,.55)'
      c.shadowBlur=6
      c.fill()
      c.shadowBlur=0
      c.strokeStyle='#fff'
      c.lineWidth=2.1
      c.stroke()
      c.restore()
    }
    c.restore()
  }
}
