import * as T from 'three'
import {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js'
export const photos=new WeakMap()
export async function turntable(scene){
  const raw=await (await fetch('/scan.glb')).arrayBuffer()
  const header=new DataView(raw), n=header.getUint32(12,true)
  const doc=JSON.parse(new TextDecoder().decode(new Uint8Array(raw,20,n)))
  const {scene:model,parser}=await new GLTFLoader().parseAsync(raw,'')
  const align=new T.Matrix4().set(
    .99989164,-.00204510,-.01457842,0,
    .00256982,.99934613,.03606540,0,
    .01449513,-.03609896,.99924309,0,0,0,0,1)
  align.multiply(new T.Matrix4().makeTranslation(.067316,-.35205113,.001026))
  const factor=5.97716127
  align.premultiply(new T.Matrix4().makeScale(factor,factor,factor))
  model.updateMatrixWorld(true)
  let count=0,tris=0
  model.traverse(o=>{
    if(!o.isMesh)return
    const t=o.material.map
    const id=parser.associations.get(o.material).materials
    const im=doc.images[doc.textures[doc.materials[id].pbrMetallicRoughness.baseColorTexture.index].source]
    const v=doc.bufferViews[im.bufferView]
    photos.set(t.image,new Blob([new Uint8Array(raw,28+n+(v.byteOffset||0),v.byteLength)],{type:im.mimeType}))
    t.flipY=true // packed directly from native glTF JPEG; no image conversion or UV flip
    const mat=new T.MeshStandardMaterial({map:t,roughness:.81,side:T.DoubleSide})
    const mesh=new T.Mesh(o.geometry,mat)
    mesh.matrixAutoUpdate=false
    mesh.matrix.multiplyMatrices(align,o.matrixWorld)
    mesh.matrixWorldNeedsUpdate=true
    mesh.geometry.userData.scan=true
    scene.add(mesh)
    count++;tris+=o.geometry.index.count/3
  })
  if(count!==47||tris!==824310)throw Error('Unexpected source scan '+count+' '+tris)
}
