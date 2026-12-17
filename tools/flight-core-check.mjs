// Run node tools/export-flight.mjs first. Set CXX to a C++17 compiler
// (or Zig), then node tools/flight-core-check.mjs. A prebuilt checker may
// instead be passed as the first argument. All build output stays in temp.
import assert from 'node:assert/strict'
import { spawnSync } from 'node:child_process'
import { mkdtemp, readFile, rm } from 'node:fs/promises'
import { tmpdir } from 'node:os'
import { basename, join, resolve } from 'node:path'
import { fileURLToPath } from 'node:url'
import { Session, tick } from '../sim/flight.mjs'
import { RADIUS, surface } from '../sim/course.mjs'
import { launch, spots } from '../sim/spots.mjs'
import {outputRoot} from './export-paths.mjs'

const frames=['micro','five','heavy'], profiles=['precision','cinema','agile']
const commands=[], expected=[]
let session,solids,scenario,checkedTicks=0
const line=(...values)=>commands.push(values.join(' '))
const vec=(name,count)=>Array.from({length:count},(_,i)=>name+'['+i+']')
const axes=['roll','pitch','yaw','throttle']
const fields=['steps','crash','impacts','tilt','mass','radius','hover','hoverSpeed',
  ...vec('pos',3),...vec('vel',3),...vec('q',4),...vec('omega',3),...vec('motors',4),
  ...vec('alpha',3),...vec('setpoint',3),
  ...['sticks','keys','input'].flatMap(group=>axes.map(axis=>group+'.'+axis))]
const contactFields=['kind','depth',...vec('normal',3)]
const kind=message=>['','Structure strike','Outside flight area'].indexOf(message)
function compareState(){
  const s=session,q=s.quad
  const values=[s.steps,kind(s.crash),s.impacts,s.tilt,q.mass,q.radius??RADIUS,q.hover,q.hoverSpeed,
    ...q.pos,...q.vel,...q.q,...q.omega,...q.motors,...q._alpha,...q._setpoint,
    ...[s.sticks,s.keys,s.input].flatMap(group=>axes.map(axis=>group[axis]))]
  expected.push({label:scenario+' at tick '+s.steps,fields,values})
}

function loadWorld(data){
  solids=data
  line('world',solids.length)
  for(const b of solids)line(b.x,b.z,b.rx,b.rz,b.y0,b.y1,+!!b.round,+!!b.axes,
    ...(b.axes?[b.y,...b.half,...b.axes]:[]))
}
function reset(label,overrides={}){
  const cfg={frame:'five',profile:'precision',solver:'load',assist:'assist',mass:0,rates:100,
    tilt:0,wind:0,god:true,usb:false,spot:'works',spawn:'yard',...overrides}
  scenario=label
  const {point,yaw,deck}=launch(cfg.spot,cfg.spawn)
  session=new Session(cfg.usb,solids,cfg)
  line('reset',frames.indexOf(cfg.frame),profiles.indexOf(cfg.profile),+(cfg.solver==='classic'),
    +cfg.usb,+(cfg.assist==='assist'),+cfg.god,cfg.mass,cfg.rates,cfg.wind,cfg.tilt,...point,yaw,deck)
  compareState()
}
function state(pos,vel,q=[0,0,0,1]){
  Object.assign(session.quad,{pos:[...pos],vel:[...vel],q:[...q]})
  line('state',...pos,...vel,...q)
}
function step(count,roll=0,pitch=0,yaw=0,throttle=0){
  const keyboard=new Set()
  for(const [v,pos,neg] of [[roll,'ArrowRight','ArrowLeft'],[pitch,'ArrowUp','ArrowDown'],
    [yaw,'KeyD','KeyA'],[throttle,'KeyW','KeyS']]){
    if(v)keyboard.add(v>0?pos:neg)
  }
  const pilot={roll,pitch,yaw,throttle}
  line('step',count,roll,pitch,yaw,throttle)
  for(let i=0;i<count&&!session.crash;i++){
    session.step(keyboard,pilot)
    ++checkedTicks
  }
  compareState()
}
function probe(p){
  const hit=surface(p,solids,session.quad.radius)
  line('surface',...p)
  expected.push({label:scenario+' at '+p,fields:contactFields,
    values:[kind(hit?.kind??''),hit?.depth??0,...(hit?.n??[0,0,0])]})
}

// Six airframe/solver combinations, three rate profiles. Exercise motor lag,
// saturated reversals, nonzero wind, a copied snapshot, and both key modes.
assert.equal(tick,1/480)
loadWorld([])
for(const frame of frames)for(const solver of ['load','classic'])for(const profile of profiles){
  const cfg={frame,solver,profile,wind:-2.7,rates:88,tilt:3}
  const label=[frame,solver,profile].join(' ')
  reset(label+' radio',{...cfg,usb:true,mass:profile==='agile'?9999:profile==='cinema'?1:0})
  step(96)
  step(231,0,0,0,.62)
  step(57,.3,-.19,.56,.43)
  const saved=session.snapshot()
  line('save')
  for(let i=0;i<8;i++)step(30,i%2?1:-1,.55,i%3?.91:-.63,i%2?1:.03)
  session.restore(saved)
  line('restore')
  step(117,-.25,.16,-.3,.41)
  for(const assist of ['assist','acro']){
    reset(label+' '+assist,{...cfg,assist})
    step(130,0,0,0,1)
    step(95,1,1,-1)
    step(49,-1,0,1,-1)
    step(140)
  }
}

const box=(x,y,z,w,h,d)=>({x,z,rx:w/2+RADIUS,rz:d/2+RADIUS,
  y0:y-h/2-RADIUS,y1:y+h/2+RADIUS})
loadWorld([box(10,5,0,.25,10,60),box(0,5,10,60,10,.25)])
reset('normal mode corner',{god:false})
const face=10-solids[0].rx
state([face-.01,4,face-.01],[44,2,44])
step(1)
assert.equal(session.crash,'Structure strike')
session.setGod(true)
line('god',1)
step(90)
assert.equal(session.impacts,1)
reset('ceiling and cylindrical flight boundary')
state([18+139.99*.6,109.99,139.99*.8],[6,11,8])
step(1)
step(24)
assert.equal(session.impacts,1)
reset('hard inverted landing',{usb:true,god:false})
state([-17,.19,4],[24,-20,2],[1,0,0,0])
step(1)
step(480)
step(240,0,0,0,.55)
assert.ok(session.quad.pos[1]>1&&!session.crash)
const c=Math.sqrt(.75)
loadWorld([{x:0,y:5,z:0,half:[6,.1,3],rx:6,rz:3.2,y0:1,y1:9,
  axes:[c,.5,0,0,-.5,c,0,0,0,0,1,0,0,0,0,1]}])
reset('pitched roof rebound')
const d=.1+RADIUS+.01
state([-.5*d,5+c*d,0],[17*.5+11*c,-17*c+11*.5,2])
step(1)
assert.equal(session.impacts,1)
loadWorld([{...box(0,5,0,8,10,8),round:true}])
reset('silo scrape')
const r=solids[0].rx+.001
state([r*.6,3,r*.8],[-.6+4*.8,0,-.8-4*.6])
step(1)
step(25)
loadWorld([box(0,5,0,16,.4,16)])
reset('roof landing and underside strike',{usb:true,god:false})
state([0,solids[0].y1+.01,0],[0,-18,0])
step(128)
assert.equal(session.crash,'')
state([0,solids[0].y0-.01,0],[0,18,0])
step(1)
assert.equal(session.crash,'Structure strike')

// Load the exact production exports. In addition to flights at all launch
// sites, sample centers and near-edge points through the real collision code.
const maps=await Promise.all(Object.keys(spots).map(async spot=>{
  const url=new URL('native/v1.0/Content/FlightData/'+spot+'.json',outputRoot)
  return [spot,JSON.parse(await readFile(url,'utf8'))]
}))
for(const [spot,data] of maps){
  const spawns=Object.keys(spots[spot].launches)
  assert.deepEqual(data.launches,spawns.map(id=>launch(spot,id)),spot+' launch data is stale')
  assert.ok(data.solids.length>100)
  loadWorld(data.solids)
  for(const frame of frames){
    for(const spawn of spawns)for(const usb of [false,true]){
      reset([spot,spawn,frame,usb?'radio':'keyboard'].join(' '),{spot,spawn,frame,usb,god:false})
      step(96)
      if(usb)step(168,0,0,0,.55)
      else step(240,0,1)
      assert.equal(session.crash,'')
    }
    for(let i=0;i<solids.length;i+=Math.ceil(solids.length/120)){
      const b=solids[i],y=(b.y0+b.y1)/2
      probe([b.x,y,b.z])
      probe([b.x+b.rx-.02,y,b.z])
      probe([b.x,b.y1-.03,b.z])
    }
  }
}

function run(command,args,options={}){
  const result=spawnSync(command,args,{encoding:'utf8',windowsHide:true,maxBuffer:64*1024*1024,...options})
  if(result.error)throw result.error
  if(result.status!==0)throw new Error(command+' exited '+result.status+'\n'+result.stderr+'\n'+result.stdout)
  return result.stdout
}
async function replay(){
  const input=commands.join('\n')+'\n'
  if(process.argv[2])return run(resolve(process.argv[2]),[],{input})
  const dir=await mkdtemp(join(tmpdir(),'redline-native-'))
  try{
    const compiler=process.env.CXX || 'c++'
    const name=basename(compiler).toLowerCase().replace(/\.exe$/,'')
    const output=join(dir,process.platform==='win32'?'flight-check.exe':'flight-check')
    const source=fileURLToPath(new URL('flight-core-check.cpp',import.meta.url))
    const args=['cl','clang-cl'].includes(name)?
      ['/nologo','/EHsc','/std:c++17','/fp:precise','/O2',source,'/Fe:'+output]:
      [...(name==='zig'?['c++']:[]),'-std=c++17','-O2','-ffp-contract=off','-Wall','-Wextra',source,'-o',output]
    run(compiler,args,{cwd:dir})
    return run(output,[],{input})
  }finally{await rm(dir,{recursive:true,force:true})}
}

const output=(await replay()).trim().split(/\r?\n/)
assert.equal(output.length,expected.length,'native trace length')
let maxError=0,comparisons=0
for(const [i,{label,fields:names,values}] of expected.entries()){
  const row=output[i].trim().split(/\s+/).map(Number)
  assert.equal(row.length,values.length,label)
  for(let j=0;j<values.length;j++){
    const error=Math.abs(values[j]-row[j])
    if(!(error<2e-8))assert.fail(label+' '+names[j]+' expected '+values[j]+', received '+row[j])
    maxError=Math.max(maxError,error)
    ++comparisons
  }
}
console.log('C++17 / JS parity passed for '+checkedTicks+' physics ticks, '+maps.length+
  ' maps and '+comparisons+' scalar comparisons. Largest absolute error '+maxError.toExponential(3)+'.')
