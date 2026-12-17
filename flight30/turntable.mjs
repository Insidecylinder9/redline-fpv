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
  const keep=new Uint8Array(await (await fetch('/scan.mask')).arrayBuffer())
  let count=0,tris=0,retained=0
  model.traverse(o=>{
    if(!o.isMesh)return
    const t=o.material.map
    const id=parser.associations.get(o.material).materials
    const im=doc.images[doc.textures[doc.materials[id].pbrMetallicRoughness.baseColorTexture.index].source]
    const v=doc.bufferViews[im.bufferView]
    photos.set(t.image,new Blob([new Uint8Array(raw,28+n+(v.byteOffset||0),v.byteLength)],{type:im.mimeType}))
    t.flipY=true // packed directly from native glTF JPEG; no image conversion or UV flip
    const mat=new T.MeshStandardMaterial({map:t,roughness:.81,side:T.DoubleSide})
    const g=o.geometry,old=g.index.array,ids=[],remap=new Map(),geo=new T.BufferGeometry()
    for(let j=0;j<old.length;j+=3){
      if(!keep[tris+j/3])continue
      for(let k=0;k<3;k++){
        let vid=old[j+k]
        if(!remap.has(vid))remap.set(vid,remap.size)
        ids.push(remap.get(vid))
      }
    }
    for(const k of ['position','normal','uv']){
      const att=g.attributes[k],d=att.itemSize
      const values=new Float32Array(remap.size*d)
      for(const [src,dst] of remap)for(let n=0;n<d;n++)values[dst*d+n]=att.getComponent(src,n)
      geo.setAttribute(k,new T.BufferAttribute(values,d))
    }
    geo.setIndex(ids);retained+=ids.length/3
    // Some source atlas charts sit whole tiles from the origin. Subtract
    // one constant integer offset per mesh so seam-crossing edges interpolate
    // exactly as before under the original repeat sampler.
    const uv=geo.attributes.uv
    let minU=Infinity,minV=Infinity
    for(let j=0;j<uv.count;j++){
      minU=Math.min(minU,uv.getX(j));minV=Math.min(minV,uv.getY(j))
    }
    const tileU=Math.floor(minU),tileV=Math.floor(minV)
    for(let j=0;j<uv.count;j++)uv.setXY(j,uv.getX(j)-tileU,uv.getY(j)-tileV)
    const mesh=new T.Mesh(geo,mat)
    mesh.matrixAutoUpdate=false
    mesh.matrix.multiplyMatrices(align,o.matrixWorld)
    geo.applyMatrix4(mesh.matrix);mesh.matrix.identity()
    // Preserve the painted vertical faces. Below the apron, suppress only
    // the low-resolution fringe, never the pit face or the bridge. At the
    // outside edge the survey is below both slab surfaces, avoiding double
    // hits and z-fighting. All atlas seams use identical world coordinates.
    const pos=geo.attributes.position
    for(let j=0;j<pos.count;j++){
      const x=pos.getX(j),z=pos.getZ(j),y=pos.getY(j),r=Math.hypot(x,z)
      if(r>12.27){
        const blend=T.MathUtils.smoothstep(r,12.27,13.18)
        const sink=T.MathUtils.smoothstep(r,12.94,13.94)
        const h=y+blend*(Math.min(.031,y)-y)
        const target=Math.min(-.112,h)
        pos.setY(j,h+sink*(target-h))
      }else if(r<11.85 && Math.abs(x)<9.2 && Math.abs(z)<1.83 && y>-.34){
        // Ease bumpy deck fragments into the tread plates beside the track.
        const edge=T.MathUtils.smoothstep(Math.abs(z),.93,1.32)
        const end=1-T.MathUtils.smoothstep(Math.abs(x),8.35,9.2)
        pos.setY(j,y+edge*end*(Math.min(y,-.119)-y))
      }
    }
    mesh.matrixWorldNeedsUpdate=true
    mesh.geometry.userData.scan=true
    scene.add(mesh)
    count++;tris+=o.geometry.index.count/3
  })
  if(count!==47||tris!==824310||retained!==817114)throw Error('Unexpected source scan '+count+' '+tris)
}
