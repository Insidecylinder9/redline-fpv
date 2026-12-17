// Browser half of the exchange writer. Runs the same seeded scene builders,
// fonts and canvas painters as the simulator. No WebGL renderer is needed.
import * as T from 'three'
import {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js'
import {world} from '../sim/world.mjs'
import {spots} from '../sim/spots.mjs'

const requireValue=(flag,message)=>{if(!flag)throw Error(message)}
const id=i=>String(i).padStart(3,'0')
const align=n=>(n+3)&~3
const vec=color=>color.clone().convertLinearToSRGB().toArray()
const bounds=box=>({min:box.min.toArray(),max:box.max.toArray()})
const extent=(b,x,y,z)=>b.expandByPoint({x,y,z})

// Keep the game's UV basis. Flip the pixels, including tangent-space maps,
// instead of negating one UV derivative. This also preserves decal lettering.
// The host preflips file textures. Canvas textures need the equivalent here.
async function art(image){
  const sheet=document.createElement('canvas')
  const pot=n=>Math.min(2048,2**Math.ceil(Math.log2(n)))
  sheet.width=pot(image.width);sheet.height=pot(image.height)
  const ctx=sheet.getContext('2d')
  ctx.imageSmoothingQuality='high'
  ctx.translate(0,sheet.height);ctx.scale(1,-1)
  ctx.drawImage(image,0,0,sheet.width,sheet.height)
  const blob=await new Promise(resolve=>sheet.toBlob(resolve,'image/png'))
  requireValue(blob,'Canvas PNG encoding failed')
  return {blob,width:sheet.width,height:sheet.height}
}

// Mar Azul's GLSL swell cannot travel in core glTF. Sample the two main
// wave bands and the near-shore ripples into a seamless static normal tile.
function stillWater(){
  const c=document.createElement('canvas')
  c.width=c.height=512
  const ctx=c.getContext('2d'),pixels=ctx.createImageData(512,512)
  for(let j=0;j<512;j++)for(let i=0;i<512;i++){
    const x=i*Math.PI/256,z=j*Math.PI/256
    const a=.08*Math.sin(3*x-2*z)+.043*Math.cos(14*x+2*z)+.06*Math.sin(26*x+97*z)
    const b=.08*Math.cos(4*z+x)+.043*Math.sin(16*z-4*x)+.06*Math.sin(61*z+Math.sin(23*x))
    const scale=127.5/Math.hypot(a,b,1),p=(512*j+i)*4
    pixels.data[p]=128+a*scale;pixels.data[p+1]=128-b*scale
    pixels.data[p+2]=128+scale;pixels.data[p+3]=255
  }
  ctx.putImageData(pixels,0,0)
  const texture=new T.CanvasTexture(c)
  texture.wrapS=texture.wrapT=T.RepeatWrapping
  texture.repeat.set(66,31)
  return texture
}

// Small batches share a material across the site. Larger ones are separated
// into quadrants for culling. Importing static meshes at (0,0,0) preserves the
// complete layout even when the importer discards the glTF node hierarchy.
function collect(scene,spot,materialFor){
  const batches=new Map(),pos=new T.Vector3()
  const totals={instances:0,sourceTriangles:0,sourceVertices:0}
  scene.updateMatrixWorld()
  scene.traverseVisible(obj=>{
    if(!obj.isMesh)return
    const {geometry:g,material:m}=obj
    requireValue(!Array.isArray(m)&&g.attributes.normal,'Unexpected multi-material or unlit geometry')
    const count=obj.isInstancedMesh?obj.count:1
    const n=g.attributes.position.count,indices=g.index?.count??n
    if(spot==='hotel'&&!obj.isInstancedMesh&&g.type==='PlaneGeometry'&&n===4)m.normalMap=stillWater()
    const material=materialFor(m,g)
    const texture=m.map??m.normalMap
    const repeat=texture?.repeat??new T.Vector2(1,1)
    const tile=g.type==='BoxGeometry'&&m.userData.tileSize
    for(let j=0;j<count;j++){
      const matrix=new T.Matrix4(),color=new T.Color()
      if(obj.isInstancedMesh){
        obj.getMatrixAt(j,matrix)
        if(obj.instanceColor)obj.getColorAt(j,color)
      }
      color.multiply(m.color)
      matrix.premultiply(obj.matrixWorld)
      requireValue(matrix.determinant()>0,'Degenerate or mirrored geometry in '+spot+' '+g.type)
      pos.setFromMatrixPosition(matrix)
      let area='Site'
      if(!obj.isInstancedMesh)area=n>4?'Terrain':'Sea'
      else if(Math.hypot(pos.x-18,pos.z)>160)area='Backdrop'
      else if(count>=300)area=(pos.x<18?'W':'E')+(pos.z<0?'N':'S')
      const key=area+'_'+material
      if(!batches.has(key))batches.set(key,{area,material,vertices:0,indices:0,parts:[]})
      const batch=batches.get(key)
      batch.parts.push({g,matrix,color,repeat,tile,vertexColors:m.vertexColors})
      batch.vertices+=n;batch.indices+=indices
      totals.instances++;totals.sourceVertices+=n;totals.sourceTriangles+=indices/3
    }
  })
  return {batches,totals}
}

function flatten(batch,needsTangents){
  const n=batch.vertices,points=new Float32Array(n*3),normals=new Float32Array(n*3)
  const uv=new Float32Array(n*2),colors=new Float32Array(n*3)
  const ids=n<65535?new Uint16Array(batch.indices):new Uint32Array(batch.indices)
  const box=new T.Box3(),N=new T.Matrix3(),dims=new T.Vector3()
  const p=new T.Vector3(),normal=new T.Vector3(),tint=new T.Color()
  let v=0,k=0
  for(const {g,matrix,color,repeat,tile,vertexColors} of batch.parts){
    const a=g.attributes,count=a.position.count
    dims.setFromMatrixScale(matrix)
    N.getNormalMatrix(matrix)
    for(let i=0;i<count;i++){
      const j=v+i
      p.fromBufferAttribute(a.position,i).applyMatrix4(matrix).toArray(points,3*j)
      extent(box,points[j*3],points[j*3+1],points[j*3+2])
      normal.fromBufferAttribute(a.normal,i)
      // Mirrors the metre-scaled wall mapping in sim/surfaces.mjs.
      const u=tile?(Math.abs(normal.x)>.999?dims.z:dims.x)/tile:repeat.x
      const w=tile?(Math.abs(normal.y)>.999?dims.z:dims.y)/tile:repeat.y
      uv[j*2]=a.uv?a.uv.getX(i)*u:Number(i%3===1)
      uv[j*2+1]=a.uv?a.uv.getY(i)*w:Number(i%3===2)
      normal.applyNormalMatrix(N)
      if(!normal.lengthSq())normal.set(0,1,0)
      normal.toArray(normals,3*j)
      tint.copy(color)
      if(vertexColors&&a.color){
        tint.r*=a.color.getX(i);tint.g*=a.color.getY(i);tint.b*=a.color.getZ(i)
      }
      colors[3*j]=T.MathUtils.clamp(tint.r,0,1)
      colors[3*j+1]=T.MathUtils.clamp(tint.g,0,1)
      colors[3*j+2]=T.MathUtils.clamp(tint.b,0,1)
    }
    const len=g.index?.count??count
    for(let i=0;i<len;i++)ids[k++]=v+(g.index?g.index.getX(i):i)
    v+=count
  }
  const data={POSITION:points,NORMAL:normals,TEXCOORD_0:uv,COLOR_0:colors}
  if(needsTangents){
    const geo=new T.BufferGeometry()
    for(const [key,arr,size] of [['position',points,3],['normal',normals,3],['uv',uv,2]])
      geo.setAttribute(key,new T.BufferAttribute(arr,size))
    geo.setIndex(new T.BufferAttribute(ids,1))
    geo.computeTangents()
    const tangents=geo.attributes.tangent.array
    // The two seam vertices on some cylinder caps are unused by the index.
    // Give even those a well-formed unit frame for strict importers.
    for(let i=0;i<n;i++){
      p.fromArray(tangents,i*4)
      if(p.lengthSq()>.99)continue
      normal.fromArray(normals,i*3)
      if(Math.abs(normal.y)<.9)p.set(0,1,0)
      else p.set(1,0,0)
      p.cross(normal).normalize().toArray(tangents,i*4);tangents[i*4+3]=1
    }
    data.TANGENT=tangents
  }
  return {data,ids,box}
}

// Core glTF 2.0 only. No runtime extensions, instancing, transform uniforms,
// WebP images or external URIs. Reuse embedded textures across UV variants.
async function encode(source,spot){
  const {scene,sun}=source
  const gltf={asset:{version:'2.0',generator:'RedLine FPV static scene baker'},
    scene:0,scenes:[{name:spot,nodes:[]}],nodes:[],meshes:[],materials:[],textures:[],images:[],
    samplers:[{magFilter:9729,minFilter:9987,wrapS:10497,wrapT:10497},
              {magFilter:9729,minFilter:9987,wrapS:33071,wrapT:33071}],
    buffers:[],bufferViews:[],accessors:[]}
  const survey=spots[spot].survey
  if(survey)gltf.asset.extras={survey}
  const parts=[],textureIDs=new Map(),images=[],materials=new Map(),box=new T.Box3()
  let byteLength=0
  function view(data,target){
    const size=data.byteLength??data.size
    const index=gltf.bufferViews.push({buffer:0,byteOffset:byteLength,byteLength:size,target})-1
    parts.push(data)
    if(align(size)>size)parts.push(new Uint8Array(align(size)-size))
    byteLength+=align(size)
    return index
  }
  function attribute(data,field,bounds={}){
    const size={POSITION:3,NORMAL:3,TANGENT:4,COLOR_0:3,TEXCOORD_0:2,indices:1}[field]
    const componentType=data instanceof Float32Array?5126:data instanceof Uint16Array?5123:5125
    return gltf.accessors.push({
      bufferView:view(data,field==='indices'?34963:34962),componentType,count:data.length/size,
      type:size===1?'SCALAR':'VEC'+size,...bounds
    })-1
  }
  function texture(tex,role){
    if(!tex)return
    const image=tex.image
    const key=image.src||image
    if(!textureIDs.has(key)){
      requireValue(tex.flipY,'Unexpected source image orientation')
      requireValue((role==='albedo')===(tex.colorSpace===T.SRGBColorSpace),'Incorrect color space for '+role)
      const i=images.length,name=spot+'Tex'+id(i)
      const sampler=tex.wrapS===T.RepeatWrapping?0:1
      gltf.textures.push({name,source:i,sampler})
      images.push({image,name,role,sampler})
      textureIDs.set(key,i)
    }
    return {index:textureIDs.get(key)}
  }
  function materialFor(m,g){
    const arm=m.roughnessMap
    requireValue(!arm||arm===m.aoMap&&(!m.metalnessMap||m.metalnessMap===arm),'Expected packed ORM data')
    const baseColorTexture=texture(m.map,'albedo')
    const normal=texture(m.normalMap,'normal')
    const packed=texture(arm,'arm')
    const material={
      pbrMetallicRoughness:{baseColorFactor:[1,1,1,m.opacity],baseColorTexture,
        roughnessFactor:m.roughness??.91,metallicFactor:m.metalness??0,metallicRoughnessTexture:packed},
      normalTexture:normal&&{...normal,scale:m.normalScale.x},
      occlusionTexture:packed&&{...packed,strength:m.aoMapIntensity},
      alphaMode:m.alphaTest?'MASK':m.transparent?'BLEND':'OPAQUE',
      alphaCutoff:m.alphaTest||undefined,
      doubleSided:m.side===T.DoubleSide||g.type==='PlaneGeometry'||g.type==='CircleGeometry'
    }
    if(m.isMeshBasicMaterial&&!m.map)material.emissiveFactor=[.78,.64,.37]
    const key=JSON.stringify(material)
    if(!materials.has(key)){
      const index=gltf.materials.length
      gltf.materials.push({name:spot+'Mat'+id(index),...material})
      materials.set(key,index)
    }
    return materials.get(key)
  }
  const {batches,totals}=collect(scene,spot,materialFor)
  const meshInfo=[],textureInfo=[]
  for(const batch of batches.values()){
    const material=gltf.materials[batch.material]
    const {data,ids,box:local}=flatten(batch,!!material.normalTexture)
    const attributes={}
    for(const [field,a] of Object.entries(data))attributes[field]=attribute(a,field,field==='POSITION'?bounds(local):{})
    const i=gltf.meshes.length,name=spot+'Geo'+id(i)
    const indices=attribute(ids,'indices')
    gltf.meshes.push({name,primitives:[{attributes,indices,material:batch.material,mode:4}]})
    gltf.nodes.push({name,mesh:i});gltf.scenes[0].nodes.push(i)
    meshInfo.push({name,material:material.name,area:batch.area,...bounds(local),
      parts:batch.parts.length,vertices:batch.vertices,triangles:batch.indices/3})
    box.union(local)
  }
  for(const {image,name,role,sampler} of images){
    const file=image.src&&new URL(image.src).pathname.split('/').at(-1)
    const {blob,width,height}=file?{blob:await (await fetch(image.src)).blob(),width:image.width,height:image.height}:await art(image)
    gltf.images.push({name,mimeType:blob.type,bufferView:view(blob)})
    textureInfo.push({name,source:file||'canvas',role,encoding:role==='albedo'?'sRGB':'linear',
      wrap:sampler?'clamp':'repeat',width,height,bytes:blob.size})
  }
  gltf.buffers.push({byteLength})
  const json=new TextEncoder().encode(JSON.stringify(gltf))
  const textSize=align(json.length),totalBytes=28+textSize+byteLength
  const header=new Uint32Array([0x46546c67,2,totalBytes,textSize,0x4e4f534a])
  const binary=new Uint32Array([byteLength,0x004e4942])
  const glb=new Blob([header,json,new Uint8Array(textSize-json.length).fill(32),binary,...parts],
    {type:'model/gltf-binary'})
  const manifest={
    id:spot,title:spots[spot].title,units:'metres',up:'+Y',north:'-Z',east:'+X',
    bounds:bounds(box),sun:{position:sun.position.toArray(),color:vec(sun.color),intensity:sun.intensity},
    fog:{color:vec(scene.fog.color),density:scene.fog.density},
    sky:{file:'sky.jpg',rotationY:scene.backgroundRotation.y,intensity:scene.backgroundIntensity},
    view:spots[spot].view,launches:spots[spot].launches,survey,
    stats:{instances:totals.instances,vertices:totals.sourceVertices,triangles:totals.sourceTriangles,
      meshes:meshInfo.length,materials:gltf.materials.length,images:images.length,bytes:totalBytes},
    meshes:meshInfo,textures:textureInfo
  }
  return {manifest,glb}
}

async function check(glb,manifest){
  const {scene}=await new GLTFLoader().parseAsync(await glb.arrayBuffer(),'')
  let vertices=0,triangles=0,meshes=0
  const images=new Set()
  scene.traverse(obj=>{
    if(!obj.isMesh)return
    const {material:m,geometry:g}=obj
    for(const t of [m.map,m.normalMap,m.roughnessMap,m.metalnessMap,m.aoMap])if(t){
      requireValue(t.image?.width>0&&t.image?.height>0,'Missing image after GLTFLoader import')
      images.add(t.image)
    }
    vertices+=g.attributes.position.count;triangles+=g.index.count/3;meshes++
    g.dispose();m.dispose()
  })
  for(const [key,n] of Object.entries({vertices,triangles,meshes,images:images.size}))
    requireValue(n===manifest.stats[key],key+' changed in GLTFLoader: '+n+' vs '+manifest.stats[key])
  for(const image of images)image.close?.()
}

let binary
export async function bake(spot){
  await document.fonts.load('800 132px barlow-condensed')
  await document.fonts.ready
  const source=await world(undefined,spot)
  const {manifest,glb}=await encode(source,spot)
  source.dispose()
  await check(glb,manifest)
  binary=glb
  return manifest
}
export async function bytes(from,to){
  const reader=new FileReader()
  const done=new Promise((resolve,reject)=>{
    reader.onload=()=>resolve(reader.result.split(',')[1])
    reader.onerror=()=>reject(reader.error)
  })
  reader.readAsDataURL(binary.slice(from,to))
  return done
}

