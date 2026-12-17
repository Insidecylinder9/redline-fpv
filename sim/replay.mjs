import * as T from 'three'
const byId=id=>document.getElementById(id)
const vec=a=>new T.Vector3().fromArray(a)
const quat=a=>new T.Quaternion().fromArray(a)
const xAxis=new T.Vector3(1,0,0)
export function place(camera,pose,tilt){
  camera.position.fromArray(pose.pos)
  camera.quaternion.fromArray(pose.q).multiply(new T.Quaternion().setFromAxisAngle(xAxis,tilt*Math.PI/180))
}
function at(frames,s){
  const i=Math.max(0, Math.min(frames.length-1,s*60)),a=frames[Math.floor(i)],b=frames[Math.ceil(i)],u=i%1
  return {pos:vec(a.pos).lerp(vec(b.pos),u).toArray(),q:quat(a.q).slerp(quat(b.q),u).toArray(),tilt:T.MathUtils.lerp(a.tilt,b.tilt,u)}
}
export function replayPose(frames,seconds,lens,camera,drone){
  const pose=at(frames,seconds)
  drone.visible=lens==='follow'
  if(drone.visible){
    drone.position.fromArray(pose.pos)
    drone.quaternion.fromArray(pose.q)
    const heading=vec(at(frames,seconds+.12).pos).sub(vec(at(frames,seconds-.18).pos))
    heading.y=0
    if(heading.length()<.15){
      heading.set(0,0,-1).applyQuaternion(drone.quaternion);heading.y=0
    }
    camera.position.copy(drone.position).addScaledVector(heading.normalize(),-1.65)
    camera.position.y+=.58
    camera.lookAt(drone.position)
  }else if(lens==='smooth'){
    let total=0
    const stable=quat(pose.q)
    // A centred quaternion filter so replay roll and yaw don't lag the action.
    for(let i=-10;i<=10;i++){
      const weight=11-Math.abs(i)
      total+=weight
      stable.slerp(quat(at(frames,seconds+i/60).q),weight/total)
    }
    pose.q=stable.toArray()
    place(camera,pose,pose.tilt)
  }else place(camera,pose,pose.tilt)
}

export class Player {
  constructor(canvas,exit,notify){
    this.canvas=canvas
    this.notify=notify
    byId('exit').onclick=()=>{if(!this.recorder)exit()}
    byId('save').onclick=()=>this.export()
    byId('play').onclick=()=>this.play(!this.playing)
    byId('seek').oninput=()=>{this.t=+byId('seek').value;this.play(false)}
  }
  open(frames){
    this.frames=frames
    this.max=(frames.length-1)/60
    this.t=0
    byId('seek').max=this.max
    this.controls(false)
    this.play(true)
  }
  controls(busy){
    for(const id of ['exit','speed','seek','play','lens'])byId(id).disabled=busy
    byId('save').textContent=busy?'End export':'Export WebM'
    byId('save').disabled=!window.MediaRecorder || !this.canvas.captureStream
  }
  play(running){
    if(running&&this.t>=this.max)this.t=0
    this.playing=running
    byId('play').textContent=running?'Pause':'Play'
  }
  render(dt,camera,drone){
    if(this.playing) this.t=Math.min(this.max,this.t+dt*Number(byId('speed').value))
    replayPose(this.frames,this.t,byId('lens').value,camera,drone)
    byId('time').textContent=this.t.toFixed(1)+' / '+this.max.toFixed(1)+' s'
    byId('seek').value=this.t
    if(this.t>=this.max){
      this.play(false)
      if(this.recorder?.state==='recording')this.recorder.stop()
    }
  }
  export(){
    if(this.recorder){
      if(this.recorder.state==='recording')this.recorder.stop()
      return
    }
    let stream
    try{
      const mimeType=['video/webm;codecs=vp9','video/webm;codecs=vp8','video/webm'].find(t=>MediaRecorder.isTypeSupported(t))
      if(!mimeType)throw new Error('Unsupported WebM')
      stream=this.canvas.captureStream(60)
      const parts=[]
      const recorder=new MediaRecorder(stream,{mimeType,videoBitsPerSecond:18000000})
      recorder.ondataavailable=e=>{if(e.data.size)parts.push(e.data)}
      recorder.onstop=()=>{
        stream.getTracks().forEach(t=>t.stop())
        this.recorder=null;this.controls(false);this.play(false)
        if(!parts.length){this.notify('No frames captured. Try another browser.');return}
        const a=document.createElement('a')
        a.href=URL.createObjectURL(new Blob(parts,{type:mimeType}));a.download='RedLine-FPV-'+Date.now()+'.webm'
        a.click();setTimeout(()=>URL.revokeObjectURL(a.href),45000)
        this.notify('Silent WebM prepared for download')
      }
      this.t=0;this.play(true)
      recorder.start(1000)
      this.recorder=recorder;this.controls(true)
      this.notify('Recording entire replay · keep this tab visible')
    }catch{
      stream?.getTracks().forEach(t=>t.stop())
      this.notify('WebM unavailable in this browser')
    }
  }
}

