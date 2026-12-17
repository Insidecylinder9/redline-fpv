import * as T from 'three'
import {RoomEnvironment} from 'three/addons/environments/RoomEnvironment.js'
import {world} from './world.mjs'
import {createDrone} from './showcase.mjs'
import {StickDisplay} from './sticks.mjs'
import {Quad,freestyleRate} from './physics.mjs'
import {guide} from './guides.mjs'
import {Radio} from './radio.mjs'
import {fleet,grams} from './airframes.mjs'
import {spots} from './spots.mjs'
import {Session,flightCSV,tick} from './flight.mjs'
import {place,Player} from './replay.mjs'
const $=id=>document.getElementById(id)
$('surveySource').href=spots.packard.survey.url
const show=(id,bool)=>$(id).hidden=!bool
const set=(id,str)=>{if($(id).textContent!==str)$(id).textContent=str}
const keys=new Set()
function read(key,def){
  try{return JSON.parse(localStorage.getItem('rl01.'+key))??def}catch{return def}
}
function save(key,val){try{localStorage.setItem('rl01.'+key,JSON.stringify(val))}catch{}}
const defaults={solver:'load',profile:'precision',mass:'750',spawn:'yard',assist:'assist',input:'auto',tilt:'0',fov:'110',rates:'100',quality:'1',wind:'0'}
const savedFlight=read('flight',{})
const cfg={frame:'five',spot:savedFlight.spawn?'works':'detroit',...defaults,...savedFlight}
cfg.rates=String(Math.min(100,Number(cfg.rates)))
if(!Object.hasOwn(spots,cfg.spot))cfg.spot='works'
if(!Object.hasOwn(fleet,cfg.frame))cfg.frame='five'
cfg.mass=String(grams(fleet[cfg.frame],cfg.mass))
const display=new StickDisplay($('sticks'))
let sticksOn=read('sticks',true)
cfg.god=cfg.god!==false
function syncGod(){
  for(const id of ['god','pauseGod']){
    $(id).setAttribute('aria-pressed',String(cfg.god))
    $(id).querySelector('span').textContent=cfg.god?'On':'Off'
  }
}
function toggleGod(){
  const resumeHit=!!session?.crash
  cfg.god=!cfg.god
  session?.setGod(cfg.god)
  save('flight',cfg)
  syncGod()
  if(resumeHit&&cfg.god){
    transition('pause')
    resume()
  }
  toast(cfg.god?'God mode on · recover from impacts':'God mode off · ground contact stays safe')
}
$('god').onclick=$('pauseGod').onclick=toggleGod
const radio=new Radio($('radioSetup'))
const player=new Player($('scene'),endReview,toast)
function endReview(){ if(!session)fitDrone();transition(session?'pause':'home') }
$('demo').onclick=()=>{
  player.open(guide(cfg.spawn,site.solids))
  site.target.removeFromParent()
  site.target=hangarModels.get(fleet.five).target;site.scene.add(site.target)
  show('csv',false)
  $('lens').value='smooth';$('speed').value='1'
  transition('replay')
}
let state='home',session,render,site,camera,craft,studio,camera2,model,reminder,acc=0
let hud=true,sound=read('sound',true),audio,voicing,buzz,frameTime=0,last=0,sampleFPS=60
function toast(msg){
  clearTimeout(reminder);set('notice',msg);show('notice',true)
  reminder=setTimeout(()=>show('notice',false),2400)
}
function audioStart(){
  if(!sound||!window.AudioContext)return
  if(!audio){
    audio=new AudioContext()
    voicing=audio.createGain();voicing.gain.value=0
    const filter=audio.createBiquadFilter()
    filter.type='lowpass';filter.frequency.value=1700
    filter.connect(voicing).connect(audio.destination)
    buzz=Array.from({length:4},()=>{
      const tone=audio.createOscillator()
      tone.type='sawtooth';tone.connect(filter);tone.start();return tone
    })
  }
  audio.resume().catch(()=>{})
}
function silence(){if(voicing)voicing.gain.setTargetAtTime(0,audio.currentTime,.03)}
function engine(){
  if(!voicing||!sound)return
  const q=session.quad
  let sum=0
  for(const [i,m] of q.motors.entries()){
    buzz[i].frequency.setTargetAtTime(60+m*(761+i*2.4)*5.1/session.frame.prop,audio.currentTime,.018);sum+=m
  }
  voicing.gain.setTargetAtTime(.017*Math.min(1,sum*.55),audio.currentTime,.035)
}
function soundButton(){
  $('sound').classList.toggle('off',!sound)
  $('sound').title=sound?'Mute audio':'Enable audio'
}
$('sound').onclick=()=>{
  sound=!sound;save('sound',sound);soundButton()
  if(!sound)silence()
  if(state==='flight'){audioStart();toast(sound?'Audio on':'Audio off')}
}
$('full').onclick=()=>{(document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen()).catch(()=>toast('Fullscreen unavailable'))}
const hangarModels=new Map()
function fitDrone(frame=fleet[cfg.frame]){
  if(!hangarModels.has(frame)){
    const display=createDrone(frame)
    const target=display.clone()
    for(const obj of target.children.filter(m=>m.material?.opacity===.9))obj.visible=false
    const offset=frame.base/2000/Math.SQRT2
    const disk=new T.CircleGeometry(frame.prop*.0127,40)
    const rotor=new T.MeshStandardMaterial({color:frame.accent,opacity:.38,transparent:true,side:T.DoubleSide})
    for(const x of [-offset,offset])for(const z of [-offset,offset]){
      const mesh=new T.Mesh(disk,rotor)
      mesh.rotation.x=-Math.PI/2;mesh.position.set(x,.0019*frame.base/239,z);target.add(mesh)
    }
    target.traverse(o=>o.castShadow=false)
    hangarModels.set(frame,{display,target})
  }
  model?.removeFromParent()
  site.target?.removeFromParent()
  const pair=hangarModels.get(frame)
  model=pair.display;studio.add(model)
  site.target=pair.target;site.target.visible=false;site.scene.add(site.target)
  camera2.position.set(.31,.225,-.47).multiplyScalar((frame.base/239)**.7)
  camera2.lookAt(0,0,0)
}
function selectSpot(){
  const place=spots[cfg.spot]
  const n=[...document.querySelectorAll('[data-spot]')].findIndex(el=>el.dataset.spot===cfg.spot)+1
  set('siteName',place.title.replace(' ','\n'))
  $('siteName').classList.toggle('longName',place.title.split(' ').some(word=>word.length>6))
  set('location','Bando 0'+n+'   /   '+place.place)
  set('info',place.info)
  $('spawn').replaceChildren(...Object.entries(place.launches).map(([key,[name]])=>new Option(name,key)))
  if(!Object.hasOwn(place.launches,cfg.spawn))cfg.spawn=Object.keys(place.launches)[0]
  $('spawn').value=cfg.spawn
  set('demo','▶   Watch 5″ line')
  document.querySelectorAll('[data-spot]').forEach(el=>{
    const on=el.dataset.spot===cfg.spot
    el.classList.toggle('on',on);el.setAttribute('aria-pressed',on)
  })
}
async function changeSite(spot){
  if(spot===cfg.spot||!$('loading').hidden||state!=='home')return
  show('loading',true);set('progress','Loading '+spots[spot].title+'…')
  try{
    const fresh=await world(render,spot)
    site.target.removeFromParent()
    site.dispose()
    site=fresh;cfg.spot=spot
    cfg.spawn=read('spawn.'+spot,'')
    selectSpot();fitDrone();syncSettings();resize()
    save('flight',cfg)
  }catch(e){console.error(e);toast('Unable to load '+spots[spot].title)}
  finally{show('loading',false)}
}
document.querySelectorAll('[data-spot]').forEach(el=>el.onclick=()=>changeSite(el.dataset.spot))
document.querySelectorAll('[data-frame]').forEach(el=>el.onclick=()=>{
  if(!site||!$('loading').hidden||state!=='home')return
  save('mass.'+cfg.frame,cfg.mass)
  cfg.frame=el.dataset.frame
  cfg.mass=String(grams(fleet[cfg.frame],read('mass.'+cfg.frame,null)))
  fitDrone();syncSettings();save('flight',cfg)
  craft.render(studio,camera2)
})
function settings(tab){
  show('settings',true)
  for(const id of ['radio','flight','controls','notices'])show(id,id===tab)
  show('tabs',tab!=='notices')
  document.querySelectorAll('[data-tab]').forEach(el=>el.classList.toggle('on',el.dataset.tab===tab))
  $('settings').firstElementChild.scrollTop=0
  keys.clear()
  syncSettings()
}
function closeSetup(){
  radio.cancel();show('settings',false)
  resize()
}
$('close').onclick=$('done').onclick=closeSetup
$('settings').onmousedown=e=>{if(e.target===$('settings'))closeSetup()}
document.querySelectorAll('[data-tab]').forEach(el=>el.onclick=()=>settings(el.dataset.tab))
$('setup').onclick=()=>settings('radio')
$('tune').onclick=$('pauseTune').onclick=()=>settings('flight')
$('credits').onclick=()=>settings('notices')
$('keys').onclick=()=>settings('controls')
function syncSettings(){
  syncGod()
  const frame=fleet[cfg.frame]
  $('mass').min=frame.min;$('mass').max=frame.max
  for(const key of Object.keys(defaults))$(key).value=cfg[key]
  for(const [key,suffix] of Object.entries({mass:' g',tilt:'°',fov:'°',rates:'%',wind:' m/s'}))set(key+'Out',cfg[key]+suffix)
  const cinema=cfg.profile==='cinema'
  const factor=(cinema?.53:1)*cfg.rates/100
  const max=freestyleRate(1)*180/Math.PI,agile=cfg.profile==='agile'
  const hover=Math.round(100*new Quad(+cfg.mass/1000,frame).hover)
  const note=cfg.solver==='classic'?(cfg.frame==='five'?'Original five-inch flight model.':'Fixed drag adapted to this airframe.'):'Less braking at low power, more at high power.'
  set('modelNote',note+' Physics changes apply on your next flight.')
  set('frameName',frame.name.toUpperCase())
  set('massLabel',frame.size+'  /  '+frame.pack+'  /  '+cfg.mass+' G')
  document.querySelectorAll('[data-frame]').forEach(el=>{
    const on=el.dataset.frame===cfg.frame
    el.classList.toggle('on',on);el.setAttribute('aria-pressed',on)
  })
  set('hoverTip','Estimated hover at '+hover+'% throttle.')
  set('actual',frame.name+' · Acro tilt '+((cinema?10:20)+Number(cfg.tilt))+'° · Roll and pitch '+Math.round(factor*(agile?660:max))+'°/s · Yaw '+Math.round(factor*(agile?460:max))+'°/s · Hover ≈ '+hover+'%. Input device and mass apply on a new flight.')
}
for(const key of Object.keys(defaults))$(key).oninput=()=>{
  cfg[key]=$(key).value;save('flight',cfg);syncSettings()
  if(key==='spawn'&&site&&state==='home'){save('spawn.'+cfg.spot,cfg.spawn);hangar()}
}
$('defaults').onclick=()=>{
  const {spawn,frame}=cfg
  Object.assign(cfg,defaults,{spawn,mass:String(fleet[frame].mass)})
  save('flight',cfg);syncSettings()
}
function transition(next){
  state=next
  show('sticks',false)
  $('sticks').classList.toggle('reviewing',next==='replay')
  keys.clear();acc=0
  if(document.activeElement instanceof HTMLElement)document.activeElement.blur()
  document.body.classList.toggle('home',state==='home')
  show('stop',next==='pause');show('hud',hud&&next==='flight');show('player',next==='replay')
  show('notice',false)
  site.target.visible=false
  if(next!=='flight')silence()
  if(next==='home'){
    session=null;resize()
  }
  if(next==='flight'){audioStart();flightView()}
  if(next==='pause'){
    set('phase',spots[cfg.spot].title.toUpperCase()+'   /   '+session.frame.size)
    show('returnLine',!!session.marker)
    set('headline',session.crash||'Paused')
    show('resume',!session.crash)
    $('retry').disabled=session.frames.length<3
    $('review').disabled=session.frames.length<3
    $('retry').classList.toggle('primary',!!session.crash)
    set('message',session.crash?'Press G to recover here with God mode, or retry the approach.':'Review up to 60 seconds of flight or jump back three seconds.')
  }
}
function startFlight(){
  const data=radio.poll()
  if(cfg.input!=='keyboard' && (cfg.input==='usb'||radio.connected) && !data){
    if(state==='flight')transition('pause')
    settings('radio');toast('Calibrate the radio or select Keyboard in Flight');return
  }
  const usb=cfg.input!=='keyboard'&&!!data
  if(usb&&data.throttle>.1){toast('Lower throttle to start');return}
  session=new Session(usb,site.solids,cfg)
  hud=true
  transition('flight')
  toast(cfg.spawn==='gallery'&&usb?'Skybridge · climb to 16 m before entering':usb?'USB radio · estimated hover '+Math.round(session.quad.hover*100)+'%':session.assist?'Hovering · ↑ to fly forward · W to climb':'Acro · W / S adjust throttle')
}
function resume(retry=false){
  if(session.usb&&!radio.poll()){
    if(state==='flight')transition('pause')
    settings('radio');return
  }
  if(retry){
    if(session.frames.length<3)return
    session.rewind()
  }
  if(session.crash)return
  transition('flight')
  if(retry)toast('Line restored')
}
function returnToLine(){
  if(!session.marker){toast('Press B during flight to mark an approach');return}
  if(session.usb&&!radio.poll()){transition('pause');settings('radio');return}
  session.returnToMarker();transition('flight');toast('Approach restored')
}
$('returnLine').onclick=returnToLine
$('csv').onclick=()=>{
  if(!session)return
  const a=document.createElement('a')
  a.href=URL.createObjectURL(new Blob([flightCSV(session.frames)],{type:'text/csv'}))
  a.download=['RedLine-FPV',cfg.spot,cfg.frame,session.solver,Date.now()].join('-')+'.csv'
  a.click();setTimeout(()=>URL.revokeObjectURL(a.href),30000)
}
function review(){
  if(session.frames.length<3)return
  if(state==='flight')transition('pause')
  show('csv',true);player.open(session.frames);transition('replay')
}
$('fly').onclick=$('reset').onclick=startFlight
$('resume').onclick=()=>resume()
$('retry').onclick=()=>resume(true)
$('review').onclick=review
$('leave').onclick=()=>transition('home')
window.addEventListener('keydown',e=>{
  const code=e.code
  if(!$('settings').hidden){if(code==='Escape')closeSetup();return}
  if(e.altKey||e.ctrlKey||e.metaKey||e.repeat)return
  if(code==='KeyG'&&state!=='replay'&&$('loading').hidden){
    e.preventDefault();toggleGod();return
  }
  if(state==='home'){
    if(code==='Enter'&&site&&$('loading').hidden&&document.activeElement===document.body)startFlight()
    return
  }
  if(code==='KeyI'){
    sticksOn=!sticksOn;save('sticks',sticksOn);show('sticks',false)
  }
  if(state==='replay'){
    if(code==='Escape'&&!player.recorder)endReview()
    return
  }
  if(code==='Space'&&document.activeElement?.tagName==='BUTTON')return
  if(code==='Escape'||code==='Space'){
    e.preventDefault()
    if(state==='flight')transition('pause')
    else if(!session.crash)resume()
    return
  }
  if(code==='KeyB'&&state==='flight'){session.mark();toast('Approach marked · F to return')}
  if(code==='KeyF'){returnToLine();return}
  if(code==='KeyR')startFlight()
  if(code==='KeyT')resume(true)
  if(code==='KeyV')review()
  if(state==='flight'){
    if(code==='KeyH'){hud=!hud;show('hud',hud);show('notice',false)}
    if(code==='KeyM')$('sound').click()
    if(code.startsWith('Arrow'))e.preventDefault()
    keys.add(code)
  }
})
window.addEventListener('keyup',e=>keys.delete(e.code))
window.addEventListener('blur',()=>{keys.clear();if(state==='flight')transition('pause')})
function osd(){
  const s=session,q=s.quad
  set('stats',Math.round(Math.hypot(...q.vel)*3.6)+' KM/H   '+(q.pos[1]-.18).toFixed(1)+' M\nTHR  '+Math.round(s.input.throttle*100)+'%   CAM  '+s.tilt+'°')
  set('topRight',(s.usb?'USB':'KEYS')+'  /  '+(s.assist?'ASSIST':'ACRO')+'\n'+(s.solver==='classic'?'CLASSIC   ':'')+Math.round(sampleFPS)+' FPS')
  set('hint',s.time<14?(s.usb?'':'↑ ↓ PITCH   ← → ROLL   A D YAW   W S LIFT\n')+'SPACE PAUSE   B MARK   T RETRY   V REPLAY   I STICKS   H HUD':'')
  set('topLeft',spots[cfg.spot].title.toUpperCase()+'   /   '+s.frame.size+(s.god?'   /   GOD MODE':'')+(s.marker?'\nF   RETURN TO MARKER':''))
}
function flightView(){
  site.clock.value=session.time
  place(camera,session.quad,session.tilt);projection()
  render.render(site.scene,camera)
  if(hud)osd()
  const active=state==='flight'&&hud&&sticksOn
  show('sticks',active)
  if(active)display.draw(session.sticks)
}
function projection(){
  const fov=state==='replay'&&$('lens').value==='follow'?75:+cfg.fov
  camera.aspect=innerWidth/innerHeight
  camera.fov=2*Math.atan(Math.tan(fov*Math.PI/360)/camera.aspect)*180/Math.PI
  camera.updateProjectionMatrix()
}
function resize(){
  if(!site||!model)return
  render.setPixelRatio(Math.min(devicePixelRatio*cfg.quality,2))
  render.setSize(innerWidth,innerHeight,false)
  if(state==='home'){
    const w=$('craft').clientWidth,h=$('craft').clientHeight
    craft.setSize(w,h,false)
    camera2.aspect=w/h
    camera2.fov=Math.max(21.5,2*Math.atan(.30/camera2.aspect)*180/Math.PI)
    camera2.updateProjectionMatrix()
    hangar()
  }else if(state!=='replay')flightView()
}
function hangar(){
  site.clock.value=0
  const previews={
    hall:[[-80,8.5,49],[-87,8,0]],
    tower:[[48,10,37],[24,8,4]],
    gallery:[[83,18,23],[48,12,3]],
    yard:[[-6,10.5,44],[9,6,-2]]
  }
  const spot=spots[cfg.spot]
  const [from,to]=cfg.spot==='works'?(previews[cfg.spawn]||previews.yard):(spot.hangar??spot.view)
  camera.position.set(...from)
  camera.lookAt(...to)
  camera.aspect=innerWidth/innerHeight;camera.fov=46;camera.updateProjectionMatrix()
  render.render(site.scene,camera)
}
window.addEventListener('resize',resize)
function animate(now){
  let delta=Math.min(.08,Math.max(0,(now-last)/1000));last=now
  const sticks=radio.poll()
  if(state==='home'){
    const kb=cfg.input==='keyboard'||(!radio.connected&&cfg.input==='auto')
    set('inputState',kb?'Keyboard  /  '+(cfg.assist==='assist'?'assisted':'acro'):radio.ready?'Radio  /  Acro':'Radio  /  Setup required')
    set('connect',radio.ready?'Radio ready':radio.connected?'Calibrate radio':'Radio setup')
    if(now>frameTime+32){
      frameTime=now
      model.rotation.y=-.05+Math.sin(now*.00037)*.12
      model.rotation.z=.05+Math.sin(now*.00092)*.028
      model.position.y=Math.sin(now*.0012)*.005
      craft.render(studio,camera2)
    }
  }else if(state==='flight'){
    if(session.usb&&!sticks){
      transition('pause');set('message','Radio disconnected. Reconnect your calibrated device or start a new keyboard flight.')
    }else{
      acc+=delta
      if(delta>0)sampleFPS=sampleFPS*.93+.07/delta
      while(acc>=tick){
        session.step(keys,sticks);acc-=tick
        if(session.crash){transition('pause');break}
      }
      flightView()
      if(state==='flight')engine()
    }
  }else if(state==='replay'){
    projection()
    player.render(delta,camera,site.target)
    site.clock.value=player.t+(player.frames[0].steps||0)*tick
    const inputs=player.frames[Math.round(player.t*60)]?.sticks
    show('sticks',!!inputs&&sticksOn)
    if(inputs&&sticksOn)display.draw(inputs)
    render.render(site.scene,camera)
  }
  requestAnimationFrame(animate)
}
async function init(){
  selectSpot();soundButton();syncSettings()
  set('progress','Loading '+spots[cfg.spot].title+'…')
  render=new T.WebGLRenderer({canvas:$('scene'),antialias:true, powerPreference:'high-performance'})
  render.toneMapping=T.ACESFilmicToneMapping;render.toneMappingExposure=1.05
  render.shadowMap.enabled=true;render.shadowMap.type=T.PCFSoftShadowMap
  camera=new T.PerspectiveCamera(65,1,.035,1200)
  await Promise.all([document.fonts.load('800 30px barlow-condensed'),document.fonts.ready])
  site=await world(render,cfg.spot)
  craft=new T.WebGLRenderer({canvas:$('craft'),antialias:true,alpha:true})
  craft.setPixelRatio(Math.min(devicePixelRatio*1.25,2))
  craft.toneMapping=T.ACESFilmicToneMapping
  studio=new T.Scene()
  const pmrem=new T.PMREMGenerator(craft),room=new RoomEnvironment()
  studio.environment=pmrem.fromScene(room).texture;studio.environmentIntensity=.62
  room.dispose();pmrem.dispose()
  for(const [col,intensity,x,y,z] of [[0xfff3df,1.95,-1,2,-2],[0xa3c1ff,2.52,1,1,1],[0xffeedc,.57,1,0,-1]]){
    const light=new T.DirectionalLight(col,intensity);light.position.set(x,y,z);studio.add(light)
  }
  camera2=new T.PerspectiveCamera(24.5,1,.01,10)
  if(cfg.frame!=='five')fitDrone(fleet.five)
  fitDrone()
  resize();craft.render(studio,camera2)
  show('loading',false)
  requestAnimationFrame(animate)
}
init().catch(e=>{console.error(e);set('progress','Unable to load. Use Edge or Chrome with WebGL 2 enabled. '+e.message)})
