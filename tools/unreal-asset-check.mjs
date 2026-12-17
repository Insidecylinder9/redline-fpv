// Independent geometric and shading checks of the baked exchange files.
// node tools/unreal-asset-check.mjs [--report] [spot ...]
// Complements unreal-export.test.mjs, which decodes images and tests accessor
// layout. This pass follows indexed triangles through to their actual materials.
import assert from 'node:assert/strict'
import { createHash } from 'node:crypto'
import { mkdir,readFile,writeFile } from 'node:fs/promises'
import {outputRoot,selectedSpots} from './export-paths.mjs'

const root=new URL('native/v1.0/',outputRoot)
const read=path=>readFile(new URL(path,root))
const json=async path=>JSON.parse(await read(path))
const hull=.1843 // metres of five-inch hull expansion in world().solids
const ue=([x,y,z])=>[-100*z,100*x,100*y]
const clean=values=>values.map(v=>+v.toFixed(6))

// Fixed, recognizable centers in game metres. Select the indicated local
// face of each collision volume, then find a containing triangle in the GLB.
// A center locator (rather than an array offset) survives collider reordering.
const landmarks={
  works:[
    ['East service shed wall',[8,1.45,-18],'+x'],
    ['Power hall column',[-93.8,7.4,5.8],'-z'],
    ['Turbine ring segment',[-88.96,5.35,7],'+z'],
    ['Gallery cross member',[35.6,13.77,3],'+y']
  ],
  detroit:[
    ['Clock bridge floor',[18,8.76,0],'+y'],
    ['Clock bridge ceiling',[18,13.31,0],'-y'],
    ['West lift house',[-4.8,19.93,39.2],'+z'],
    ['East assembly column',[30,9,46.8],'-x']
  ],
  packard:[
    ['East Grand Boulevard bridge deck',[.5,5.38,.25],'+y'],
    ['Remaining bridge roof',[-4,10.02,.25],'-y'],
    ['North drive corner column',[22.37,9.135,4.72],'-x'],
    ['South drive corner column',[-22.38,9.205,5.28],'+x'],
    ['West boulevard notice board',[-18.68,1.83,27],'+z'],
    ['East boulevard notice board',[18.68,1.83,16],'-z']
  ],
  hotel:[
    ['Pool rim',[18,.6,29.37],'+y'],
    ['Rooftop hotel sign',[18,21.86,-9.73],'+z'],
    ['East arcade lintel',[92,6.93,29],'-z'],
    ['Stage platform',[-59,.51,-13.7],'+y'],
    ['Diving tower pier',[7.2,3.58,21],'-x']
  ],
  tower:[
    ['Cooling tower throat',[-19.846561,58.5,13.232147],'+z',.022],
    ['South mural barrier',[-29,1.08,69],'+z'],
    ['Turbine house south lintel',[97,14.82,36],'-z'],
    ['West stack cap',[70,30.5,-68],'+y']
  ]
}

function locate(solids,[name,center,face,tolerance=.0001]){
  const index=solids.findIndex(b=>Math.hypot(b.x-center[0],(b.y0+b.y1)/2-center[1],b.z-center[2])<.00001)
  assert.notEqual(index,-1,'Missing collider for '+name)
  const b=solids[index],axis='xyz'.indexOf(face[1]),direction=face[0]==='+'?1:-1
  const half=b.half??[b.rx-hull,(b.y1-b.y0)/2-hull,b.rz-hull]
  const normal=[0,1,2].map(k=>direction*(b.axes?b.axes[4*axis+k]:Number(axis===k)))
  const point=[b.x,(b.y0+b.y1)/2,b.z].map((value,k)=>value+normal[k]*half[axis])
  return {name,index,face,normal,point,tolerance,match:null}
}

// Project the face center into a triangle plane. Its barycentric coordinates
// distinguish a true surface match from a nearby plane or bounding box.
function matchSurface(probe,mesh,triangle,x,y,z,ex,ey,ez,fx,fy,fz,nx,ny,nz){
  const n=probe.normal
  if(nx*n[0]+ny*n[1]+nz*n[2]<.9999)return
  const px=probe.point[0]-x,py=probe.point[1]-y,pz=probe.point[2]-z
  const dist=px*nx+py*ny+pz*nz
  if(Math.abs(dist)>probe.tolerance||Math.abs(dist)>=(probe.match?.errorM??Infinity))return
  const ee=ex*ex+ey*ey+ez*ez,ef=ex*fx+ey*fy+ez*fz,ff=fx*fx+fy*fy+fz*fz
  const pe=px*ex+py*ey+pz*ez,pf=px*fx+py*fy+pz*fz
  const denom=ee*ff-ef*ef
  if(denom<=0)return
  const u=(ff*pe-ef*pf)/denom,v=(ee*pf-ef*pe)/denom
  if(u<-.00001||v<-.00001||u+v>1.00001)return
  const hit=[x+u*ex+v*fx,y+u*ey+v*fy,z+u*ez+v*fz]
  probe.match={mesh,triangle,errorM:Math.abs(dist),surfaceM:clean(hit),unrealCm:clean(ue(hit))}
}

function unpack(bytes){
  assert.equal(bytes.readUInt32LE(0),0x46546c67)
  assert.equal(bytes.readUInt32LE(4),2)
  assert.equal(bytes.readUInt32LE(8),bytes.length)
  const length=bytes.readUInt32LE(12)
  const doc=JSON.parse(bytes.subarray(20,20+length))
  const view=i=>{
    const v=doc.bufferViews[i],offset=28+length+(v.byteOffset??0)
    assert.equal(v.buffer,0)
    assert.ok(offset+v.byteLength<=bytes.length)
    return bytes.subarray(offset,offset+v.byteLength)
  }
  const data=(i,type)=>{
    const a=doc.accessors[i],v=view(a.bufferView)
    assert.equal(a.type,type)
    const ctor={5123:Uint16Array,5125:Uint32Array,5126:Float32Array}[a.componentType]
    const values=new ctor(v.buffer,v.byteOffset+(a.byteOffset??0),a.count*({VEC2:2,VEC3:3,VEC4:4,SCALAR:1})[type])
    assert.ok(values.every(Number.isFinite))
    return values
  }
  return {doc,view,data}
}

async function audit(spot){
  const [bytes,manifest,flight]=await Promise.all([
    read('Exchange/'+spot+'.glb'),json('Exchange/'+spot+'.json'),
    json('Content/FlightData/'+spot+'.json')
  ])
  const {doc,view,data}=unpack(bytes)
  const sha256=createHash('sha256').update(bytes).digest('hex')
  assert.equal(sha256,manifest.sha256)
  assert.deepEqual([manifest.units,manifest.east,manifest.up,manifest.north],['metres','+X','+Y','-Z'])
  const points=landmarks[spot].map(l=>locate(flight.solids,l))
  const sun=manifest.sun.position.map(v=>v/Math.hypot(...manifest.sun.position))
  const referenced=new Set(),materials=new Set()
  const stats={triangles:0,albedo:0,normalMap:0,packedORM:0,anyImage:0,vertexColor:0,tinted:0,
    tintedWithAlbedo:0,vertexOnly:0,facingSun:0,awayFromSun:0,upwardTerrain:0}
  const smoothing=[]
  const image=(ref,role)=>{
    if(!ref)return false
    assert.equal(ref.texCoord??0,0)
    const index=doc.textures[ref.index].source,meta=doc.images[index]
    assert.equal(manifest.textures[index].role,role)
    assert.equal(meta.uri,undefined)
    const blob=view(meta.bufferView)
    assert.equal(blob.length,manifest.textures[index].bytes)
    assert.ok((meta.mimeType==='image/jpeg'&&blob.readUInt16BE(0)===0xffd8)||
      (meta.mimeType==='image/png'&&blob.readUInt32BE(0)===0x89504e47))
    referenced.add(index)
    return true
  }

  for(const id of doc.scenes[doc.scene].nodes){
    const node=doc.nodes[id],mesh=doc.meshes[node.mesh]
    assert.deepEqual(Object.keys(node).sort(),['mesh','name'],'Unexpected node transform')
    const info=manifest.meshes[node.mesh]
    const terrain=info.area==='Terrain'
    for(const pr of mesh.primitives){
      assert.equal(pr.mode??4,4)
      const m=doc.materials[pr.material],pbr=m.pbrMetallicRoughness
      assert.equal(m.name,info.material)
      materials.add(pr.material)
      const hasColor=image(pbr.baseColorTexture,'albedo')
      const hasNormal=image(m.normalTexture,'normal')
      const hasPacked=image(pbr.metallicRoughnessTexture,'arm')
      assert.equal(hasPacked,image(m.occlusionTexture,'arm'))
      const textured=hasColor||hasNormal||hasPacked
      const a=pr.attributes,p=data(a.POSITION,'VEC3'),norm=data(a.NORMAL,'VEC3')
      const rgb=data(a.COLOR_0,'VEC3'),uv=data(a.TEXCOORD_0,'VEC2'),ids=data(pr.indices,'SCALAR')
      if(hasNormal)assert.equal(data(a.TANGENT,'VEC4').length,p.length*4/3)
      assert.equal(rgb.length,p.length)
      assert.equal(norm.length,p.length)
      assert.equal(uv.length,p.length*2/3)
      assert.ok(rgb.every(v=>v>=0&&v<=1))
      const count=ids.length/3
      stats.triangles+=count
      stats.vertexColor+=count
      if(hasColor)stats.albedo+=count
      if(hasNormal)stats.normalMap+=count
      if(hasPacked)stats.packedORM+=count
      if(textured)stats.anyImage+=count
      else stats.vertexOnly+=count

      for(let k=0;k<ids.length;k+=3){
        const i=ids[k]*3,j=ids[k+1]*3,l=ids[k+2]*3
        const x=p[i],y=p[i+1],z=p[i+2]
        const ex=p[j]-x,ey=p[j+1]-y,ez=p[j+2]-z,fx=p[l]-x,fy=p[l+1]-y,fz=p[l+2]-z
        const gx=ey*fz-ez*fy,gy=ez*fx-ex*fz,gz=ex*fy-ey*fx
        const mag=Math.sqrt(gx*gx+gy*gy+gz*gz)
        if(!(mag>1e-9))throw Error(mesh.name+' invalid or degenerate triangle '+k/3)
        const nx=gx/mag,ny=gy/mag,nz=gz/mag
        const alignment=nx*(norm[i]+norm[j]+norm[l])+ny*(norm[i+1]+norm[j+1]+norm[l+1])+nz*(norm[i+2]+norm[j+2]+norm[l+2])
        if(terrain){
          if(!(ny>0&&norm[i+1]>0&&norm[j+1]>0&&norm[l+1]>0))throw Error(mesh.name+' downward terrain face')
          ++stats.upwardTerrain
        }
        if(alignment<=0){
          const distance=Math.hypot(x-18,z)
          if(!terrain||!m.doubleSided||distance<140)throw Error(mesh.name+' reversed face '+k/3)
          smoothing.push({mesh:mesh.name,triangle:k/3,distanceM:+distance.toFixed(2)})
        }
        if(nx*sun[0]+ny*sun[1]+nz*sun[2]>0)++stats.facingSun
        else ++stats.awayFromSun
        const u=2*ids[k],v=2*ids[k+1],w=2*ids[k+2]
        const det=(uv[v]-uv[u])*(uv[w+1]-uv[u+1])-(uv[v+1]-uv[u+1])*(uv[w]-uv[u])
        if(textured&&!det)throw Error(mesh.name+' collapsed UV triangle '+k/3)
        if(Math.min(rgb[i],rgb[i+1],rgb[i+2],rgb[j],rgb[j+1],rgb[j+2],rgb[l],rgb[l+1],rgb[l+2])<.9999){
          ++stats.tinted
          if(hasColor)++stats.tintedWithAlbedo
        }
        if(terrain)continue
        for(const probe of points)matchSurface(probe,mesh.name,k/3,x,y,z,ex,ey,ez,fx,fy,fz,nx,ny,nz)
      }
    }
  }
  assert.equal(referenced.size,doc.images.length)
  assert.equal(materials.size,doc.materials.length)
  assert.equal(stats.triangles,manifest.stats.triangles)
  assert.ok(stats.tintedWithAlbedo&&stats.facingSun&&stats.awayFromSun&&stats.packedORM&&stats.upwardTerrain)
  for(const point of points)assert.ok(point.match,'Missing oriented face on '+spot+' '+point.name)
  console.log(spot,stats.triangles,'triangles,',points.length,'collider faces,',smoothing.length,'distant cliff smoothing exceptions')
  return {spot,sha256,images:referenced.size,materials:materials.size,triangleCounts:stats,
    remoteCliffSmoothing:smoothing,landmarks:points.map(({name,face,index,point,tolerance,match})=>(
      {name,face,collider:index,expectedM:clean(point),toleranceM:tolerance,...match}))}
}

const requested=process.argv.slice(2).filter(a=>a!=='--report')
const ids=selectedSpots(requested)
for(const spot of ids)assert.ok(landmarks[spot]?.length,'Missing collider landmarks for '+spot)
const maps=await Promise.all(ids.map(audit))
if(process.argv.includes('--report')){
  const dir=new URL('QA/',root)
  await mkdir(dir,{recursive:true})
  const report={scope:'GLB and FlightData before engine import. Unreal coordinates are predicted centimeters.',
    conversion:'[X,Y,Z] metres to [-100 Z, 100 X, 100 Y] cm',
    notes:['Facing sun counts geometric orientations before occlusion.',
      'Tinted counts triangles with a nonwhite vertex. Albedo, normal and packed texture counts overlap.',
      'The tower shell uses a box approximation. Other landmarks allow 0.1 mm for float rounding.',
      'Remote smoothing exceptions have upward faces and upward vertex normals on opposite slopes.'],maps}
  const name=requested.length?'asset-check-'+ids.join('-')+'.json':'asset-check.json'
  await writeFile(new URL(name,dir),JSON.stringify(report,null,2)+'\n')
}

