import * as T from 'three'

// A low-resolution volume of industrial structure occupancy. Mip levels
// approximate near and far occluders in static, indirect light. No temporal
// filter or screen-space history to smear during a flip.
export function ambientVolume(solids){
  const side=512, rows=80, size=side*side
  const voxels=new Uint8Array(size*rows)
  for(const b of solids){
    const x0=Math.max(0,Math.floor((b.x-b.rx)*2)+256)
    const x1=Math.min(511,Math.ceil((b.x+b.rx)*2)+256)
    const z0=Math.max(0,Math.floor((b.z-b.rz)*2)+256)
    const z1=Math.min(511,Math.ceil((b.z+b.rz)*2)+256)
    const y1=Math.min(rows-1,Math.floor(b.y1*2))
    for(let j=Math.max(0,Math.floor(b.y0*2));j<=y1;j++){
      const y=(j+.5)/2
      for(let k=z0;k<=z1;k++){
        const dz=(k-255.5)/2-b.z
        for(let i=x0;i<=x1;i++){
          const dx=(i-255.5)/2-b.x
          if(Math.abs(dx)>b.rx+.04||Math.abs(dz)>b.rz+.04)continue
          if(b.round&&dx*dx+dz*dz>b.rx*b.rx)continue
          if(b.axes){
            const e=b.axes,dy=y-b.y
            if(Math.abs(dx*e[0]+dy*e[1]+dz*e[2])>b.half[0]+.25||
              Math.abs(dx*e[4]+dy*e[5]+dz*e[6])>b.half[1]+.25||
              Math.abs(dx*e[8]+dy*e[9]+dz*e[10])>b.half[2]+.25)continue
          }
          voxels[i+side*k+size*j]=255
        }
      }
    }
  }
  const data=new T.Data3DTexture(voxels,side,side,rows)
  data.format=T.RedFormat;data.type=T.UnsignedByteType
  data.generateMipmaps=true
  data.minFilter=T.LinearMipmapLinearFilter;data.magFilter=T.LinearFilter
  data.unpackAlignment=1;data.needsUpdate=true
  return data
}

export function mappedSurface(tex,name,w,h,props={}){
  function repeat(key){
    if(!tex[key])return null
    const t=tex[key].clone()
    t.repeat.set(w,h);t.needsUpdate=true
    return t
  }
  const map=repeat(name), normalMap=repeat(name+'_nor_gl'), packed=repeat(name+'_arm')
  const gain={apron:.66,metal:.63,rust:.54,crack:.47,concrete:.58,floor:.5,brick:.8,grit:.48}[name]||.55
  const metal=name==='rust'||name==='metal'
  const mat=new T.MeshStandardMaterial({
    map,normalMap,normalScale:new T.Vector2(gain,gain),
    roughness:packed?.94:.86,metalness:metal?.54:0,
    roughnessMap:packed,metalnessMap:metal?packed:null,
    aoMap:packed,aoMapIntensity:.74,...props
  })
  // Size the tiling on box faces in metres, including narrow sides and undersides.
  mat.userData.tileSize={brick:1.48,crack:3.5,metal:2.8,rust:3,concrete:4.5,broken:2.6}[name]
  return mat
}

export function lightIndustrialScene(scene,volume){
  const seen=new Set()
  scene.traverse(obj=>{
    if(!obj.isInstancedMesh || !obj.material.isMeshStandardMaterial)return
    const m=obj.material
    if(seen.has(m))return
    seen.add(m)
    const tile=m.userData.tileSize
    const isCube=tile&&obj.geometry.type==='BoxGeometry'
    // Cylinders and boxes can share a material in the original batching.
    // Leave round wall UVs from the mesh and adjust only flat, axial faces.
    m.customProgramCacheKey=()=> 'works-ao-3-'+(isCube?tile:0)
    m.onBeforeCompile=shader=>{
      shader.uniforms.yardOcclusion={value:volume}
      const uv=isCube?`
        vec3 dims=vec3(length(instanceMatrix[0].xyz),length(instanceMatrix[1].xyz),length(instanceMatrix[2].xyz));
        vec3 face=abs(normal);
        vec2 faceSize=face.x>.999?dims.zy:(face.y>.999?dims.xz:dims.xy);
        if(max(face.x,max(face.y,face.z))>.999){
          vec2 aligned=uv*faceSize/${tile.toFixed(3)};
          vMapUv=aligned;
          #ifdef USE_NORMALMAP
            vNormalMapUv=aligned;
          #endif
          #ifdef USE_AOMAP
            vAoMapUv=aligned;
          #endif
          #ifdef USE_ROUGHNESSMAP
            vRoughnessMapUv=aligned;
          #endif
          #ifdef USE_METALNESSMAP
            vMetalnessMapUv=aligned;
          #endif
        }
      `:''
      shader.vertexShader='varying vec3 worksPosition;\n'+shader.vertexShader
        .replace('#include <uv_vertex>','#include <uv_vertex>\n'+uv)
        .replace('#include <project_vertex>',`
          worksPosition=(modelMatrix*instanceMatrix*vec4(transformed,1.)).xyz;
          #include <project_vertex>
        `)
      shader.fragmentShader='varying vec3 worksPosition;\nuniform highp sampler3D yardOcclusion;\n'+shader.fragmentShader
        .replace('#include <aomap_fragment>',`
          #include <aomap_fragment>
          vec3 metric=vec3(1./256.,1./256.,1./40.);
          vec3 cell=worksPosition.xzy*metric+vec3(.5,.5,0.);
          vec3 outward=inverseTransformDirection(normal,viewMatrix).xzy;
          vec3 away=outward*metric;
          float small=textureLod(yardOcclusion,cell+away*.56,1.1).r;
          float large=textureLod(yardOcclusion,cell+away*1.35+vec3(0.,0.,.018),2.7).r;
          float cover=textureLod(yardOcclusion,cell+vec3(0.,0.,.12),4.4).r;
          float contactShade=clamp(1.0-.76*small-.64*large-.6*cover,.31,1.0);
          reflectedLight.indirectDiffuse*=contactShade;
          reflectedLight.indirectSpecular*=mix(.35,1.,contactShade);
          reflectedLight.directDiffuse*=mix(.84,1.,contactShade);
        `)
    }
  })
}
