import {fleet} from './airframes.mjs'
// The display model is built in millimetres, then scaled to game metres.
// X right, Y up, nose -Z. Everything, including the decals, is procedural.
import * as T from 'three'
import { RoundedBoxGeometry } from 'three/addons/geometries/RoundedBoxGeometry.js'
import { mergeGeometries } from 'three/addons/utils/BufferGeometryUtils.js'

const PI = Math.PI, TAU = PI * 2
const V = (x, y, z) => new T.Vector3(x, y, z)
const motorOffset = 84.5
const motorReach = motorOffset * Math.SQRT2
const propRadius = 5.1 * 25.4 / 2

function texture(w, h, paint) {
  const canvas = document.createElement('canvas')
  canvas.width = w
  canvas.height = h
  paint(canvas.getContext('2d'))
  const map = new T.CanvasTexture(canvas)
  map.anisotropy = 8
  map.colorSpace = T.SRGBColorSpace
  map.wrapS = map.wrapT = T.RepeatWrapping
  return map
}

function weave() {
  return texture(128, 128, c => {
    for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) {
      c.save()
      c.translate(x * 8 + 4, y * 8 + 4)
      const side = (x + y) % 4 < 2
      if (side) c.rotate(PI / 2)
      for (let i = -4; i < 4; i++) {
        const v = (side ? 27 : 48) + (i % 2 ? 2 : 7) - i * i
        c.fillStyle = `rgb(${v},${v+4},${v+9})`
        c.fillRect(i, -4, 1, 8)
      }
      c.restore()
    }
  })
}

function label(frame) {
  return texture(768, 512, c => {
    c.fillStyle = '#17191f'
    c.fillRect(0, 0, 768, 512)
    c.fillStyle = '#ff5816'
    c.fillRect(34, 32, 700, 12)
    c.font = 'italic 900 56px Arial'
    c.fillText('RedLine FPV', 33, 110)
    c.fillStyle = '#fafbff'
    c.font = 'italic 1000 205px Arial'
    c.fillText('RL / '+frame.pack, 22, 300, 680)
    c.font = 'bold 46px Arial'
    c.fillText(frame.label, 42, 374)
    for (let i = 0; i < 53; i++)
      c.fillRect(44 + i * 8, 411, 2 + ((i * 7) % 5), 55)
    c.fillStyle = '#ff5816'
    c.font = 'bold 48px Arial'
    c.fillText('100 C', 543, 458)
  })
}

function noseMark() {
  return texture(512, 196, c => {
    c.fillStyle = '#191b21'
    c.fillRect(0,0,512,196)
    c.fillStyle = '#ff5219'
    c.beginPath()
    for (let i=0; i<3; i++) {
      const x = 33+i*43
      c.moveTo(x,149)
      c.lineTo(x+25,149)
      c.lineTo(x+65,52)
      c.lineTo(x+40,52)
    }
    c.fill()
    c.fillStyle = '#f1f4ff'
    c.font = 'italic 900 57px Arial'
    c.fillText('RedLine FPV',195,119,291)
  })
}

// A swept blade with varying chord, pitch and camber along its radius.
function bladeGeometry(hand,propRadius) {
  const positions = [], uvs = [], indices = []
  const stations = 36, section = 20
  let sweptRadius = 0
  for (let i = 0; i <= stations; i++) {
    const t = i / stations
    const radius = 4.2 + t * (propRadius - 4.2)
    const chord = (6 + 12 * Math.sin(PI * Math.pow(t, 0.72) * 0.83)) *
      Math.sqrt(1 - 0.99 * Math.pow(t, 18))
    const twist = 0.67 - 0.45 * Math.sqrt(t)
    for (let j = 0; j < section; j++) {
      const a = TAU * j / section, u = Math.cos(a)
      const camber = chord * 0.085 * (1 - u * u)
      const y = u * chord * Math.sin(twist) / 2 + camber + Math.sin(a) * (0.95 - t * 0.65)
      const z = hand * (u * chord * Math.cos(twist) / 2 + 3 * Math.sin(PI * t) - 8.5 * t ** 5)
      sweptRadius = Math.max(sweptRadius, Math.hypot(radius, z))
      positions.push(radius, y, z)
      uvs.push(t, (1 - hand*u) / 2)
      if (i < stations) {
        const k = i * section + j, n = i * section + ((j + 1) % section)
        indices.push(k, n, k + section, n, n + section, k + section)
      }
    }
  }
  if (hand > 0) indices.reverse()
  const geometry = new T.BufferGeometry()
  geometry.setAttribute('position', new T.Float32BufferAttribute(positions, 3))
  geometry.setAttribute('uv', new T.Float32BufferAttribute(uvs, 2))
  geometry.setIndex(indices)
  // The outermost swept corner, including the chord, sets the disk radius.
  geometry.scale(propRadius / sweptRadius, 1, propRadius / sweptRadius)
  geometry.computeVertexNormals()
  return geometry
}

export function createDrone(frame=fleet.five) {
  const size=frame.base/239
  const standard = (color, roughness, metalness = 0, options = {}) =>
    new T.MeshStandardMaterial({color, roughness, metalness, ...options})
  const carbon = standard(0xffffff, 0.38, 0.43, {map: weave()})
  const rubber = standard(0x101319, 0.79)
  const strap = standard(0x22242a, 0.9)
  const wrap = standard(0x21242b, 0.39, 0.16)
  const black = standard(0x161a23, 0.31, 0.78)
  const alloy = standard(0x536078, 0.27, 0.82)
  const steel = standard(0xb7becc, 0.22, 0.9)
  const brass = standard(0xfca73d, 0.27, 0.78)
  const copper = standard(0xe16a27, 0.25, 0.72)
  const binding = standard(frame.accent, 0.52, 0.15)
  const lead = standard(0xc41e12, 0.44)
  const jack = standard(0xffae18, 0.45)
  const decal = standard(0xffffff, 0.54, 0.08, {map:label(frame)})
  const logo = standard(0xffffff, 0.6, 0.09, {map:noseMark()})
  const pcb = standard(0x213842, 0.4, 0.29)
  const led = new T.MeshBasicMaterial({ color:0x59ddff })
  const bladeMap = texture(1024, 192, c => {
    c.scale(2,2)
    const amber = c.createLinearGradient(0,0,0,96)
    amber.addColorStop(0,frame.colors[0])
    amber.addColorStop(0.2,frame.colors[1])
    amber.addColorStop(0.7,frame.colors[2])
    amber.addColorStop(1,frame.colors[3])
    c.fillStyle = amber
    c.fillRect(0, 0, 512, 96)
    c.font = 'italic 900 21px Arial'
    c.fillStyle = '#fff3dc'
    c.fillText('RedLine FPV   '+frame.prop+' × '+frame.pitch,67,54,352)
    c.fillStyle = '#ffb88c'
    c.fillRect(455, 0, 3, 96)
    c.fillRect(464, 0, 9, 96)
  })
  const prop = standard(0xffffff, 0.22, 0.18, {
    map:bladeMap, transparent:true, opacity:0.90, side:T.DoubleSide,
    emissive:0x8e1a00, emissiveIntensity:0.46
  })
  const glass = new T.MeshPhysicalMaterial({
    color:0x0b153d, metalness:0.62, roughness:0.11,
    clearcoat:0.63, clearcoatRoughness:0.05, iridescence:0.21, iridescenceIOR:1.4
  })

  const model = new T.Group()
  function group(parent, x, y, z) {
    const g = new T.Group()
    parent.add(g)
    g.position.set(x, y, z)
    return g
  }
  function mesh(parent, g, m, x, y, z) {
    const item = new T.Mesh(g, m)
    item.position.set(x, y, z)
    parent.add(item)
    return item
  }
  function box(p,m,x,y,z,w,h,d,r=0) {
    return mesh(p, r ? new RoundedBoxGeometry(w,h,d,1,r) : new T.BoxGeometry(w,h,d), m,x,y,z)
  }
  function cyl(p,m,x,y,z,r,h,n=32,top=r) {
    return mesh(p, new T.CylinderGeometry(top,r,h,n),m,x,y,z)
  }
  function ring(p,m,x,y,z,r,t) {
    const band = mesh(p,r<3 ? new T.TorusGeometry(r,t,5,12) : new T.TorusGeometry(r,t,7,36),m,x,y,z)
    band.rotation.x = PI / 2
    return band
  }
  function wire(p,m,r,points) {
    const path = new T.CatmullRomCurve3(points.map(a => V(...a)))
    return mesh(p,new T.TubeGeometry(path,points.length*4,r,8),m,0,0,0)
  }
  function screw(p,x,y,z) {
    cyl(p,black,x,y,z,2.85,0.6,20)
    cyl(p,alloy,x,y+0.7,z,2.25,1.2,18,1.94)
    cyl(p,rubber,x,y+1.35,z,1.1,0.12,6)
  }

  // Frame. Carbon plate faces have geometric cutouts and machined edges.
  function plate(height, thickness, slotLength) {
    const points = [[-13,-58],[13,-58],[18,-53],[18,-26],[22,-18],[22,18],
      [17,29],[17,51],[13,55],[-13,55],[-17,51],[-17,29],[-22,18],[-22,-18],
      [-18,-26],[-18,-53]]
    const poly = new T.Shape(points.map(([x,z]) => new T.Vector2(x,-z)))
    for (const s of [-1,1]) {
      const hole = new T.Path()
      hole.absellipse(0, s*25, 8, slotLength, 0, TAU, false)
      poly.holes.push(hole)
    }
    const g = new T.ExtrudeGeometry(poly, {depth:thickness, bevelThickness:0.28, bevelSize:0.26, bevelSegments:1})
    g.rotateX(-PI/2)
    mesh(model,g,carbon,0,height,0)
  }
  plate(-7, 2, 11)
  plate(21, 2, 12)
  box(model,carbon,0,0,0,44,2.2,49,1)
  box(model,rubber,0,-9,0,33,2.3,58,1)
  box(model,rubber,0,24,0,32,2.5,74,1.2)
  for (const side of [-1,1]) {
    for (const z of [-47,-23,23,46]) {
      const x = side * 14
      cyl(model,black,x,9,z,2.65,24,10)
      for (const y of [-2.5,19]) cyl(model,alloy,x,y,z,3.15,1.6,18)
      screw(model,x,23.5,z)
    }
    for (const z of [-15,15]) screw(model,side*18,1.5,z)
    box(model,black,side*13,8,-45,2.6,26,22,1.1)
    box(model,rubber,side*13,8,-55,3.6,27,4.1,1.7)
    box(model,binding,side*14.35,14,-47,0.7,3.8,17).rotation.x = -0.35
    for (const z of [-50,-46,-42])
      box(model,alloy,side*14.42,1.5,z,0.4,2.9,1).rotation.x = -0.35
    cyl(model,steel,side*15.2,10,-44,2.5,1,16).rotation.z = PI/2
    cyl(model,rubber,side*15.8,10,-44,1.2,0.4,6).rotation.z = PI/2
  }

  // Electronic stack with edge connectors, solder joints and spacers.
  for (const y of [4,11,17]) {
    box(model,pcb,0,y,0,36,1.25,36,0.6)
    box(model,black,0,y+1.6,0,11,2.2,11).rotation.y=PI/4
    for (const s of [-1,1]) {
      for (let i=-2; i<=2; i++) {
        box(model,black,s*12,y+1.5,i*5,5,1.8,3.5)
        box(model,i%2 ? steel : brass,s*17,y+0.6,i*5,2,0.65,2.4)
      }
      for(const z of [-15,15]) {
        cyl(model,rubber,s*15,y+2,z,2.6,5.7,12)
        cyl(model,binding,s*15,y+2,z,2.7,1.7,12)
      }
    }
  }
  box(model,steel,17,13,1,6,3.5,8,0.8)
  box(model,rubber,20.1,13,1,0.25,2.1,6.7)
  for (const z of [7,10]) box(model,led,18.25,17.7,z,1.2,1.5,1.5)
  box(model,alloy,0,9,35,25,10,24,1.8)
  for (let i=0;i<6;i++) box(model,black,0,14,25+i*4,25.5,1.1,2)
  for (const s of [-1,1]) {
    wire(model,s===1 ? lead : jack,0.8,[[12*s,9,-41],[13*s,11,-32],[15*s,4,-27],[12*s,6,-18]])
    wire(model,rubber,1.1,[[15*s,8,17],[18*s,9,24],[15*s,13,33],[10*s,12,36]])
  }

  // FPV camera. Local +Y is the optical axis, pitched above the horizon.
  const camera = group(model,0,9,-46)
  camera.rotation.x = -1.26
  box(camera,wrap,0,0,0,21,17,21,3.2)
  for (const [y,r,h,m] of [[8,10.8,5,black],[11,10.3,2,alloy],[13,10.8,3,black],
    [15,10.4,1.5,binding],[17,10.8,3,black],[18.7,9.7,0.8,alloy],[19.3,8.7,0.8,black]])
    cyl(camera,m,0,y,0,r,h,48)
  for (let i=0; i<28; i++) {
    const a = TAU*i/28
    box(camera,alloy,10.8*Math.sin(a),13,10.8*Math.cos(a),0.68,2,0.42).rotation.y=a
  }
  const lens = mesh(camera,new T.SphereGeometry(7.9,36,18),glass,0,19.4,0)
  lens.scale.y=0.38
  ring(camera,alloy,0,21.9,0,4.3,0.12)
  for(const s of [-1,1]) {
    box(model,black,s*10,-3.6,-56,8,2.6,7,1.1)
    box(model,black,s*10,20,-56,8,2.6,7,1.1)
  }
  ring(camera,black,0,19.7,0,8.25,0.7)

  // Six-cell pack and retaining straps. Label faces the hero camera.
  box(model,wrap,0,45,1,36,39,77,4)
  for (const z of [-35,37]) {
    box(model,rubber,0,45,z,36.6,39.4,6,2.9)
    for (let i=0;i<6;i++) box(model,wrap,0,29.8+i*6.1,z+(z<0?-3:3),29,5.6,1.3,0.6)
  }
  mesh(model,new T.PlaneGeometry(28,10.7),logo,0,45,-38.8).rotation.y=PI
  for (const z of [-25,27]) {
    box(model,strap,0,43.5,z,39.5,46,12,5.7)
    for (const a of [-1,1]) {
      const u=z+a*4.55
      wire(model,rubber,0.50,[[-19.55,22,u],[-19.55,50,u],[-19.55,61,u],
        [-17.9,64.7,u],[-14,66.5,u],[14,66.5,u],[17.9,64.7,u],
        [19.55,61,u],[19.55,50,u],[19.55,22,u]])
    }
    box(model,black,20,37,z,2.4,13,14,1.0)
    box(model,strap,21,37,z,1.8,8,10,0.8)
    for(let i=0;i<3;i++) box(model,binding,1+i*3,66.7,z,1.55,0.32,6).rotation.y=-0.35
  }
  for (const side of [-1,1]) {
    mesh(model,new T.PlaneGeometry(37,25),decal,18.15*side,46,1).rotation.y=side*PI/2
    box(model,binding,18.12*side,31,1,0.4,1.1,37)
  }
  const topLabel = mesh(model,new T.PlaneGeometry(36,24),decal,0,64.61,1)
  topLabel.rotation.set(-PI/2,0,PI/2)
  for (const s of [-1,1]) {
    wire(model,s===1 ? lead : rubber,2.1,[[s*4,49,36],[s*5,51,47],[s*8,46,59],[s*5,34,62]])
    wire(model,s===1 ? lead : rubber,2.1,[[s*5,20,62],[s*7,11,60],[s*5,9,50],[s*6,6,39]])
  }
  box(model,jack,0,26,62,17,15,9,2)
  box(model,black,0,27,62,17.4,1.2,9.3)
  box(model,rubber,0,17,62,16,5,8,1)

  // Stubby antenna, rear mount and paired receiver wires.
  const mast = group(model,-11,14,48)
  mast.rotation.x=0.91
  cyl(mast,brass,0,7,0,4,12,6)
  cyl(mast,rubber,0,31,0,2.1,46)
  cyl(mast,black,0,48,0,3.2,12)
  cyl(mast,wrap,0,57,0,5.1,7,24,9)
  cyl(mast,rubber,0,64,0,9,9)
  cyl(mast,binding,0,67,0,9.1,1.6)
  cyl(mast,wrap,0,70,0,9,4,24,6)
  for (const s of [-1,1]) {
    wire(model,rubber,1.35,[[9*s,5,46],[20*s,0,58],[32*s,-6,76],[44*s,-11,96]])
    wire(model,binding,1.48,[[42*s,-10.2,93],[45*s,-11.4,98]])
  }

  // Arms, motor wiring and outrunners. Each cage exposes copper windings.
  for (const sx of [-1,1]) for (const sz of [-1,1]) {
    const arm = group(model,0,0,0)
    arm.rotation.y = Math.atan2(sx,sz)
    const root = 14.2
    box(arm,carbon,0,-2,(root+motorReach)/2,15,5.8,motorReach-root,2.8)
    box(arm,carbon,0,-2,29,19,6,20,2.8)
    cyl(arm,carbon,0,-2,motorReach,14.9,5.8)
    cyl(arm,rubber,0,-7,motorReach,13.6,4.2,24,15)
    cyl(arm,binding,0,-5.7,motorReach,15.1,1.4)
    for (const s of [-1,0,1]) {
      const x=s*2.65
      wire(arm,rubber,1.28,[[x,5,22],[x,6.5,31],[x,2.25,44],
        [x,2.25,motorReach-25],[x,4,motorReach-17],[x,4,motorReach-10]])
      cyl(arm,brass,x,5,23,1.5,2,12)
    }
    for (const z of [46,motorReach-37]) {
      box(arm,rubber,0,-0.6,z,16.5,9.3,10,2.6)
      box(arm,alloy,0,4.13,z,6,0.16,1.5)
    }
    for (const s of [-1,1]) screw(arm,6.8*s,1.1,28)

    const motor = group(model,motorOffset*sx,0,motorOffset*sz)
    cyl(motor,black,0,2.6,0,12.8,3.2,40)
    cyl(motor,alloy,0,4.1,0,13,1.5,40)
    cyl(motor,black,0,9,0,11,10,32)
    for (let i=0;i<12;i++) {
      const coil = group(motor,0,0,0)
      coil.rotation.y=TAU*i/12
      const winding = cyl(coil,copper,0,8,10.6,2.15,7,10)
      winding.scale.z=0.95
      for (const y of [5.5,6.75,8]) ring(coil,copper,0,y,10.6,2.17,0.28)
      if (!(i%2)) {
        box(coil,black,0,7,12.65,2.65,5.7,1.65,0.6).rotation.z=0.22
        box(coil,alloy,0,15.25,8.6,3.75,1.65,8,0.7).rotation.y=0.21
      }
    }
    cyl(motor,black,0,11.3,0,13.8,5.2,48)
    cyl(motor,alloy,0,14.1,0,13.8,1.1,48,12.8)
    ring(motor,binding,0,9.3,0,13.65,0.41)
    ring(motor,black,0,14.8,0,12.2,0.87)
    cyl(motor,black,0,16,0,6.6,3.2,32,5)
    cyl(motor,brass,0,18,0,4.6,1.8,24)
    cyl(motor,prop,0,20.9,0,7.5,5.6,32,6.7)
    const blade = bladeGeometry(sx*sz,propRadius*frame.prop/5.1/size)
    for (let i=0;i<3;i++)
      mesh(motor,blade,prop,0,20.9,0).rotation.y=TAU*i/3 + 0.29*sx + 0.58*sz
    cyl(motor,steel,0,24,0,5.45,0.9,24)
    cyl(motor,black,0,26,0,4.7,3.55,6,4.45)
    cyl(motor,steel,0,28,0,2.5,1.2,20)
    cyl(motor,rubber,0,28.64,0,1.37,0.15,6)
  }

  // Bake the fixed display pose down to one draw per material.
  model.updateMatrixWorld(true)
  const batches = new Map()
  model.traverse(o => {
    if (!o.isMesh) return
    const geometry = o.geometry.index ? o.geometry.toNonIndexed() : o.geometry.clone()
    geometry.applyMatrix4(o.matrixWorld)
    if (o.material === carbon) {
      const {position,uv} = geometry.attributes
      for (let i=0; i<position.count; i++) {
        const x=position.getX(i), z=position.getZ(i), y=position.getY(i)
        uv.setXY(i, (x+z+y)/31, (x-z-y)/31)
      }
    }
    if (!batches.has(o.material)) batches.set(o.material, [])
    batches.get(o.material).push(geometry)
  })
  const result = new T.Group()
  result.name='RedLine FPV '+frame.name+' display quad'
  for (const [m, geos] of batches) {
    const g = mergeGeometries(geos)
    g.translate(0,-19,0)
    g.scale(size*.001,size*.001,size*.001)
    const item = mesh(result,g,m,0,0,0)
    item.castShadow = !m.transparent
    item.receiveShadow = true
  }
  return result
}
