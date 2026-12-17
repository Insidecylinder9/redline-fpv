import * as T from 'three'
import {ambientVolume,mappedSurface,lightIndustrialScene} from './surfaces.mjs'
import {yard} from './yard.mjs'
import {hall} from './hall.mjs'
import {patina,wallArt} from './decay.mjs'
import {detroit} from './detroit.mjs'
import {tower} from './tower.mjs'
import {hotel} from './hotel.mjs'
import {packard} from './packard.mjs'
import {perimeter as packardOutline} from './packard-data.mjs'
import {RADIUS} from './course.mjs'
const V=T.Vector3, P=Math.PI, orange=0xff5316, white=0xfaf6e7, dark=0x20232a
let seed=48271
function random(){seed=seed*16807%2147483647;return seed/2147483647}
function canvasMap(w,h,build){
  const c=document.createElement('canvas'); c.width=w;c.height=h
  const ctx=c.getContext('2d');build(ctx,w,h)
  const t=new T.CanvasTexture(c);t.colorSpace=T.SRGBColorSpace;t.anisotropy=8;return t
}
function paint(text,bg='#232630',fg='#ffefda'){
  return canvasMap(1024,160,(c,w,h)=>{
    c.fillStyle=bg;c.fillRect(0,0,w,h)
    c.fillStyle=fg;c.font='800 132px barlow-condensed';c.textBaseline='middle';c.textAlign='center'
    c.fillText(text,w*.5,h*.455,w*.93)
    for(let i=0;i<900;i++){c.fillStyle='rgba(40,30,20,.13)';c.fillRect(random()*w,random()*h,random()*6,2)}
  })
}
export async function world(renderer,spot='works') {
  seed=48271
  const scene=new T.Scene(),solids=[],loader=new T.TextureLoader(),clock={value:0}
  const tex=Object.fromEntries(await Promise.all(Object.entries(ASSETS).map(async ([key,v])=>{
    let t=await loader.loadAsync(v)
    t.colorSpace=key.endsWith('_nor_gl')||key.endsWith('_arm')?T.NoColorSpace:T.SRGBColorSpace
    if(key!=='sky'){t.wrapS=t.wrapT=T.RepeatWrapping;t.anisotropy=8}
    return [key,t]
  })))
  const sky=tex.sky
  sky.mapping=T.EquirectangularReflectionMapping
  scene.background=sky
  scene.backgroundRotation.y=-2.83
  scene.backgroundIntensity=1.19
  const env=canvasMap(512,256,(c,w,h)=>c.drawImage(sky.image,0,0,w,h))
  env.mapping=T.EquirectangularReflectionMapping
  scene.environment=env;scene.environmentIntensity=.65
  scene.environmentRotation.y=scene.backgroundRotation.y
  scene.fog=new T.FogExp2(0xe6d4c4,.0027)
  const sun = new T.DirectionalLight(0xffd5ac,4.25)
  sun.position.set(-103,79,-76)
  if(spot==='tower'){
    scene.fog=new T.FogExp2(0xbcbfc4,.0037);sun.color.set(0xffead3);sun.intensity=3.6
  }else if(spot==='hotel'){
    sun.color.set(0xffecbf);scene.fog=new T.FogExp2(0xc2d8ed,.0028);sun.position.set(-60,114,88)
  }else if(spot==='detroit'){
    scene.fog=new T.FogExp2(0xd9bca2,.0034);sun.position.set(-73,61,117)
  }else if(spot==='packard'){
    // The evening sun rakes across the boulevard from behind the launch.
    sun.position.set(-101,42,91);sun.color.set(0xffbd84);sun.intensity=4.05
    scene.fog=new T.FogExp2(0xe4b99b,.0036)
    scene.backgroundIntensity=1.04
  }
  sun.castShadow=true
  Object.assign(sun.shadow.camera,{left:-134,right:134,top:98,bottom:-98,near:.1,far:350})
  sun.shadow.mapSize.set(4096,4096);sun.shadow.bias=-.000065;sun.shadow.normalBias=.038;sun.shadow.radius=2
  sun.shadow.autoUpdate=false;sun.shadow.needsUpdate=true
  scene.add(sun,new T.HemisphereLight(0xd8e6ff,0xcba987,1.52))
  const cuboid=new T.BoxGeometry(),tube=new T.CylinderGeometry(.5,.5,1,32), panel=new T.PlaneGeometry()
  const basic=new T.MeshStandardMaterial({roughness:.86})
  const grounding=new T.MeshBasicMaterial({map:canvasMap(128,128,(c,w,h)=>{
    const grad=c.createRadialGradient(64,64,5,64,64,64)
    grad.addColorStop(0,'rgba(15,8,6,.73)');grad.addColorStop(.67,'rgba(15,8,6,.4)');grad.addColorStop(1,'rgba(15,8,6,0)')
    c.fillStyle=grad;c.fillRect(0,0,w,h)
  }),transparent:true,depthWrite:false})
  const glass=new T.MeshStandardMaterial({color:0x7792a2,metalness:.76,roughness:.17,envMapIntensity:1.5})
  const lamp=new T.MeshBasicMaterial({color:0xffedc6})
  const batch=new Map()
  const tmp=new T.Object3D()
  function put(geo,mat,x,y,z,w,h,d,color,rx=0,ry=0,rz=0,cast=true){
    if(!mat?.isMaterial)throw new TypeError('Invalid surface at '+[x,y,z].join(', '))
    const key=geo.id+'_'+mat.id+'_'+cast
    if(!batch.has(key))batch.set(key,{geo,mat,cast,list:[]})
    tmp.rotation.set(rx,ry,rz,'YXZ');tmp.position.set(x,y,z);tmp.scale.set(w,h,d);tmp.updateMatrix()
    batch.get(key).list.push([tmp.matrix.clone(),new T.Color(color)])
  }
  function box(x,y,z,w,h,d,color,mat=basic,angle=0,rx=0,rz=0){
    put(cuboid,mat,x,y,z,w,h,d,color,rx,angle,rz)
  }
  function solid(x,y,z,w,h,d,round=false){
    solids.push({x,z,rx:w*.5+RADIUS,rz:d*.5+RADIUS,y0:y-h/2-RADIUS,y1:y+h/2+RADIUS,round})
  }
  function block(x,y,z,w,h,d,col,mat){
    solid(x,y,z,w,h,d);box(x,y,z,w,h,d,col,mat)
  }
  // One transform for drawing and collision. Store a broad-phase envelope
  // and test the sphere against the box in its own coordinate system.
  function incline(x,y,z,w,h,d,color,mat=basic,angle=0,rx=0,rz=0){
    box(x,y,z,w,h,d,color,mat,angle,rx,rz)
    const e=new T.Matrix4().makeRotationFromEuler(tmp.rotation).elements
    const half=[w/2,h/2,d/2]
    const extent=i=>RADIUS+Math.abs(e[i])*w/2+Math.abs(e[i+4])*h/2+Math.abs(e[i+8])*d/2
    solids.push({x,y,z,rx:extent(0),rz:extent(2),y0:y-extent(1),y1:y+extent(1),half,axes:e})
  }
  function cylinder(x,y,z,r,h,color,mat=basic){
    put(tube,mat,x,y,z,r*2,h,r*2,color)
  }
  function beam(a,b,r,color,draw=box){
    const va=new V(...a),vb=new V(...b),m=va.clone().lerp(vb,.5),d=va.distanceTo(vb)
    const dir=vb.sub(va).normalize()
    draw(m.x,m.y,m.z,r,d,r,color,basic,0,Math.atan2(dir.z,dir.y),-Math.asin(Math.min(1,Math.max(-1,dir.x))))
  }
  const strut=(a,b,r,color)=>beam(a,b,r,color,incline)
  function tile(name,w=1,h=1,props={}){
    return mappedSurface(tex,name,w,h,props)
  }
  function floor(x,z,w,d,mat,color=0xffffff,height=.02){
    put(panel,mat,x,height,z,w,d,1,color,-P/2,0,0,false)
  }
  function sign(x,y,z,w,h,mat,a=0){put(panel,mat,x,y,z,w,h,1,0xffffff,0,a,0,false)}
  function banner(str,bg,fg){return new T.MeshStandardMaterial({map:paint(str,bg,fg),side:T.DoubleSide})}
  const label=banner('S I E R R A   /   0 3','#73392a','#e8d8b7')
  const metal=tile('metal',4,1,{metalness:.28,roughness:.64})
  const slab=tile('crack',3,1),iron=tile('metal',1,1),depot=tile('metal',8,2)
  const brick=tile('brick',4,2), rust=tile('rust',3,2), split=tile('concrete',2,2)
  const dust=tile('scrub',100,100)
  floor(0,0,2200,2200,dust,0xe2bcc1,0)
  if(spot!=='works'){
    const generate={detroit,tower,hotel,packard}[spot]
    generate({block,box,beam,strut,incline,cylinder,solid,sign,floor,banner,metal,iron,slab,tile,basic,glass,brick,rust,canvasMap,put,solids,spray:wallArt(canvasMap,random)})
    if(spot==='detroit'||spot==='packard'){
      const windows=canvasMap(256,512,(c,w,h)=>{
        c.fillStyle='#807778';c.fillRect(0,0,w,h)
        for(let y=4;y<h;y+=18)for(let x=3;x<w;x+=14){
          c.fillStyle=random()<.035?'#ddb890':random()<.4?'#504b4b':'#38414a';c.fillRect(x,y,10,12)
        }
      })
      const city=new T.MeshLambertMaterial({name:'DetroitSkyline',map:windows})
      for(let i=0;i<177;i++){
        const a=random()*P*2,d=(spot==='packard'?330:181)+random()*300,h=9+random()**3*(d*.14+48*Math.max(0,-Math.cos(a)))
        const x=18+Math.sin(a)*d,z=Math.cos(a)*d,w=15+random()*30
        // The measured western wings reach beyond 330 m. Keep even the
        // corners of the distant city blocks outside those footprints.
        if(spot==='packard'&&packardOutline.some(([x0,x1,z0,z1])=>
          x+w/2>x0&&x-w/2<x1&&z+w/2>z0&&z-w/2<z1))continue
        box(x,h*.5,z,w,h,w,0xcbd3df,city)
        box(x,h+1,z,w*.6,2.8,w*.6,0x826f62)
      }
    }
    if(spot==='hotel'){
      // Short wind ripples ride over a longer swell. Perturb the reflected sky
      // normal in world coordinates without moving the landing surface.
      const water=new T.MeshStandardMaterial({color:0x25759a,roughness:.18,metalness:.34,envMapIntensity:1.2})
      water.onBeforeCompile=shader=>{
        shader.uniforms.seaTime=clock
        shader.fragmentShader='uniform float seaTime;\n'+shader.fragmentShader.replace('#include <normal_fragment_maps>',`
          vec3 loc=cameraPosition-transpose(mat3(viewMatrix))*vViewPosition;
          vec2 p=loc.xz;
          float t=seaTime;
          float fade=1.-smoothstep(20.,110.,length(vViewPosition));
          vec2 wave=.08*vec2(sin(.59*p.x-.31*p.y+t),cos(.78*p.y+.05*p.x+1.24*t));
          wave+=.043*vec2(cos(2.7*p.x+.4*p.y-1.8*t),sin(3.2*p.y-.86*p.x+1.8*t));
          wave+=fade*.06*vec2(sin(p.x*5.4+p.y*19.+2.1*t),sin(p.y*12.+sin(p.x*4.6)-t*3.));
          normal=normalize(mat3(viewMatrix)*vec3(wave.x,1.,wave.y));
          float beach=1.-smoothstep(.25,2.,-82.-p.y+.32*sin(p.x*1.12+sin(t))+.36*sin(t));
          diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.65,.75,.81),beach*.58);
        `)
      }
      const sea=new T.Mesh(new T.PlaneGeometry(2100,1000),water)
      sea.rotation.x=-Math.PI/2;sea.position.set(0,.03,-582);scene.add(sea)
    }
  }else{
  const hardstand=tile('apron',6,6)

  floor(17,0,136,142,hardstand,0xe1dada,.023)
  floor(-81,0,64,102,tile('grit',10,16),0xd8c6bd,.018)
  floor(0,-18,16,25,tile('floor',3,5),0xffffff,.032)
  // Painted approach markings and paired taxi lines.
  for(const x of [-4.7,4.7,51,51.28,-32,-32.3,76]){
    floor(x,0,.13,134,basic,0xe1bb62,.041)
  }
  for(let z=-65;z<69;z+=6){
    floor(0,z,.16,2.85,basic,0xece0c4,.045)
    floor(-28,z,.13,3.4,basic,0xece0c4,.045)
  }
  for(let z=-63;z<66;z+=4)floor(-42,z,10,.1,basic,0xe1bb62,.042)
  // Open-ended service shed with exposed trusses and clerestory glazing.
  for(const [x,z] of [[0,-18],[-31,40],[70,23]]){
    for(const side of [-1,1]){
      const xx=x+8*side
      block(xx,1.45,z,.3,2.9,24,0xbfb3a6,slab)
      block(xx,4.15,z,.22,2.5,24,0xf2dfcb,rust)
      for(let j=-11;j<=11;j+=2)if(j!==-3 && j!==5 && j!==7)block(xx,6.3,z+j,.12,1.8,2,0xffffff,glass)
      block(xx,7.48,z,.3,.58,24,0xffffff,iron)
      incline(x+side*4.13,8.67,z,8.7,.19,25.15,0xb3bdc1,depot,0,0,-side*.245)
      for(let n=-12;n<=12;n+=2){
        block(xx,4,z+n,.38,8,.15,dark)
        if(n%4===0){
          strut([xx,7.62,z+n],[x,9.65,z+n],.24,0x34343a)
          strut([xx,6.2,z+n],[xx-side*2.2,7.55,z+n],.14,0x393637)
        }
      }
    }

    for(let n=-12;n<=12;n+=4){
      block(x,7.54,z+n,16,.25,.26,dark)
      for(const s of [-1,1]){
        strut([x+s*5.3,7.54,z+n],[x+s*2,9,z+n],.14,0x534949)
        strut([x+s*2,9,z+n],[x,7.54,z+n],.14,0x534949)
        box(x+s*4,7.35,z+n,2.2,.07,.12,white,n%8===0?lamp:iron)
      }
    }
    for(const side of [-1,1]){
      const front=z+side*12.32
      block(x,7.43,front,16,.69,.32,0x3c4047)
      sign(x,7.95,front+side*.19,8.8,1.34,label,side<0?P:0)
      for(const s of [-1,1]){
        for(let k=0;k<6;k++)box(x+s*8,.35+k*.56,front,.52,.56,.5,k%2?dark:0xf7b131)
      }
    }
  }
  // A concrete skeleton with clear vertical shafts and staggered decks.
  function skeleton(x,z,levels){
    for(let i=0;i<levels;i++){
      let y=4.7*i
      for(let j=0;j<=3;j++)for(let k=0;k<=2;k++){
        block(x+j*6,y+2.35,z+k*6,.52,4.7,.52,0xdad6cf,slab)
      }
      block(x+4.45,y+4.5,z+6,10,.42,13,0xe8e3dc,slab)
      block(x+14,y+4.5,z+(i%2?9:3),9.2,.42,7,0xe8e3dc,slab)
      box(x+4.5,y+4.49,z+6,9.98,.4,12.98,0xbab4aa,split)
    }
  }
  skeleton(17,0,4);skeleton(-46,-39,3);skeleton(68,-66,2)
  // Silos with welded seams, hoops, conical caps and inspection ladders.
  for(const [x,z,h] of [[23,-25,18],[32,-25,15],[-22,2,22],[-31,2,22],[-40,2,22],[65,53,16],[75,53,13]]){
    const r=3.85
    solid(x,h/2+.06,z,r*2,h+.12,r*2,true);cylinder(x,h/2,z,r,h,0xf9f3e8,depot)
    floor(x,z,14,14,grounding)
    for(let y=.4;y<h;y+=2.4)cylinder(x,y,z,r+.06,.09,0x474349)
    cylinder(x,h-2,z,r+.04,1.4,0xc78a72,rust)
    cylinder(x,h,z,r+.16,.25,0x413d3b)
    for(let s of [-1,1])box(x+s*.34,h*.51,z+r+.17,.055,h+.94,.055,dark)
    for(let y=.3;y<h+.9;y+=.43)box(x,y,z+r+.18,.7,.045,.055,0x333239)
  }
  function container(x,z,n,col){
    let y=1.34+n*2.62
    block(x,y,z,6.1,2.6,2.45,col,iron)
    for(const s of [-1,1]){
      for(const t of [-1,1]){
        box(x,y+1.25*s,z+1.22*t,6.2,.126,.12,col)
        box(x+3*s,y,z+1.22*t,.12,2.6,.12,col)
        box(x+3.07*s,y,z+.65*t,.065,2.38,.065,0x959087)
      }
      for(let i=-2.75;i<=2.76;i+=.25)box(x+i,y,z+1.23*s,.073,2.36,.055,col)
    }
    if(!n)floor(x,z,11,5,grounding)
  }
  for(const [x,z,n] of [[-12,7,2],[-19,7,1],[-15,12,1],[9,35,1],[17,35,2],[24,35,1],[35,-7,2],[42,-7,1],[-30,-19,2],[-45,14,2],[4,-61,2],[-3,-61,1],[58,-62,3],[64,-62,2],[69,-24,1],[79,3,1],[37,62,2],[46,62,2],[53,62,1],[-18,60,3]]){
    for(let j=0;j<n;j++)container(x,z,j,[0x904f37,0xabbed2,0x335274,0xd19b55,0xf6e6da][Math.floor(random()*5)])
  }
  // Utility poles framing the perimeter. Thin cables are non-solid scenery.
  for(const x of [-60,93]){
    for(let z=-90;z<=90;z+=30){
      block(x,6,z,.35,12,.35,0x594435)
      box(x,11.45,z,4.5,.18,.23,0x514131)
      if(z===90) continue
      for(const dx of [-2,0,2]){
        cylinder(x+dx,11.71,z,.108,.4,0x282732)
        for(let j=0;j<10;j++){
          const pt=i=>[x+dx,11.9-1.36*Math.sin(i*P/10),z+i*3]
          beam(pt(j),pt(j+1),.038,dark)
        }
      }
    }
  }
  function mast(x,z,h){
    solid(x,h+2.06,z,.165,5.12,.165,true)
    for(let i=0;i<h;i+=3){
      const r=y=>1.5-1.2*y/h
      for(const s of [-1,1])for(const t of [-1,1]){
        const p=(u,v,y)=>[x+r(y)*u,y,z+r(y)*v]
        const col=i%12<6?0xcc4726:0xe5e4df
        strut(p(s,t,i),p(s,t,i+3),.14,col)
        strut(p(s,t,i),p(-s,t,i+3),.078,col)
        strut(p(s,t,i),p(s,-t,i+3),.078,col)
        if(t===1)strut(p(s,t,i),p(s,-t,i),.1,col)
      }
    }
    cylinder(x,h+2,z,.078,5,0xbbbdc2)
    cylinder(x,h+4.6,z,.15,.35,0xff461f,new T.MeshBasicMaterial())
  }
  mast(-14,-47,39);mast(71,-3,30);mast(-57,53,24)
  // Freight sheds and industrial stacks beyond the yard.
  for(let i=0;i<11;i++){
    const x=-98+i*21,z=-102+(i%3)*8,h=6+random()*9
    block(x,h/2,z,20,h,22,0xc8c6c5,depot)
    box(x,h,z,20.5,.36,22.5,0x4f4541)
    box(x,h*.8,z+11,19,2.2,.15,0xffffff,glass)
    for(let j=-9;j<10;j+=2)box(x+j,h*.8,z+11.1,.1,2.3,.06,dark)
    if(i%4===0)for(const s of [-1,1]){
      solid(x+s*4,14,z,2,28,2,true)
      cylinder(x+s*4,14,z,1,28,0x9b6a50,metal)
      cylinder(x+s*4,26,z,1.05,2,0xdcc6aa)
    }
  }
  hall({block,box,beam,strut,incline,cylinder,solid,sign,floor,banner,metal,iron,slab,tile,basic,glass,brick,canvasMap,put})
  yard({block,box,beam,strut,incline,cylinder,solid,sign,floor,banner,metal,iron,slab,tile,basic,glass,brick,rust,canvasMap})
  patina({canvasMap,random,sign,box,block,beam,cylinder,floor,tile,basic,solids,solid,put})
  }
  emit(scene)
  function emit(group){
    for(const {geo,mat,cast,list} of batch.values()){
      const surface=geo!==cuboid&&mat.userData.tileSize?mat.clone():mat
      const obj=new T.InstancedMesh(geo,surface,list.length)
      list.forEach(([matrix,color],i)=>{obj.setMatrixAt(i,matrix);obj.setColorAt(i,color)})
      obj.castShadow=cast;obj.receiveShadow=true
      group.add(obj)
    }
    batch.clear()
  }
  const volume=renderer?ambientVolume(solids):null
  if(volume)lightIndustrialScene(scene,volume)
  scenery(scene,tex,spot)
  function dispose(){
    const resources=new Set([volume,scene.background,scene.environment,sun.shadow,...Object.values(tex)])
    scene.traverse(o=>{
      if(o.isInstancedMesh)resources.add(o)
      if(o.geometry)resources.add(o.geometry)
      if(o.material){
        resources.add(o.material)
        for(const t of Object.values(o.material))if(t?.isTexture)resources.add(t)
      }
    })
    for(const item of resources)item?.dispose()
  }
  return {scene,solids,sun,dispose,clock}
}

function hash(x,z){
  let r=Math.sin(81.37*x+53.71*z)*17007.16
  return r-Math.floor(r)
}
function noise(x,z){
  let i=Math.floor(x),j=Math.floor(z),dx=x-i,dz=z-j
  dx=dx*dx*(3-2*dx);dz=dz*dz*(3-2*dz)
  return T.MathUtils.lerp(T.MathUtils.lerp(hash(i,j),hash(i+1,j),dx),T.MathUtils.lerp(hash(i,j+1),hash(i+1,j+1),dx),dz)
}
function relief(x,z){
  let d=Math.hypot(x-18,z)
  let a=Math.max(0,d-143)
  return Math.min(1,a/43)*(noise(x/43,z/43)*9+noise(x/10,z/10)*2.2)+
    Math.min(225,Math.max(0,a-46)*.68)*(.15+noise(x/136,z/136)*.76+noise(x/56,z/56)*.16+noise(x/15,z/15)*.075)
}
function scenery(scene,tex,spot){
  const coast=(x,z)=>spot==='hotel'&&z< -82&&Math.abs(x-18)<114+(-82-z)*.75
  const altitude=(x,z)=>coast(x,z)?-20:relief(x,z)*(spot==='packard'
    ?.024*T.MathUtils.smoothstep(Math.hypot(x-18,z),380,455)
    :({tower:.35,detroit:.024,hotel:.63}[spot]??1))
  const land=new T.PlaneGeometry(1600,1600,355,355);land.rotateX(-P/2)
  const heights=land.attributes.position,colors=[]
  for(let i=0;i<heights.count;i++){
    const x=heights.getX(i),z=heights.getZ(i),h=altitude(x,z)
    heights.setY(i,h-.24)
    const f=noise(x/33,z/33)*.38+.47
    colors.push(f,f*.85,f*.85)
  }
  land.setAttribute('color',new T.Float32BufferAttribute(colors,3));land.computeVertexNormals()
  tex.rock.repeat.set(48,48)
  const hills=new T.Mesh(land,new T.MeshLambertMaterial({map:tex.rock,vertexColors:true}))
  scene.add(hills)
  // Layered branch silhouettes, crossed at different angles for low-altitude passes.
  for(let j=0;j<3;j++){
    const pine=canvasMap(320,640,(c,w,h)=>{
      c.fillStyle='#3d342f';c.fillRect(154,45,12,h-45)
      function twig(x,y,len,a,depth){
        const xx=x+Math.cos(a)*len,yy=y+Math.sin(a)*len
        c.lineWidth=depth*1.3+1.8;c.beginPath();c.moveTo(x,y);c.lineTo(xx,yy);c.stroke()
        if(depth>0)for(let i=1;i<=5;i++)twig(x+(xx-x)*i/5,y+(yy-y)*i/5,len*(.12+random()*.3),a+(random()-.69)*2,depth-1)
      }
      for(let y=564;y>12;y-=3){
        let len=(10+y*.18)*(.2+.88*random())
        c.strokeStyle=['#555247','#363a35','#272d2c','#635f4d'][Math.floor(random()*4)]
        const a=-.18+random()*.86
        twig(160,y,len,random()<.5?a:P-a,3)
      }
    })
    const forest=new T.InstancedMesh(new T.PlaneGeometry(),new T.MeshLambertMaterial({map:pine,alphaTest:.48,side:T.DoubleSide}),2200)
    let tmp=new T.Object3D()
    for(let i=0;i<1100;i++){
      const a=random()*P*2,r=(spot==='packard'?385:148)+random()**1.45*252
      const x=18+r*Math.sin(a),z=r*Math.cos(a),h=5+random()*17
      tmp.position.set(x,altitude(x,z)+h*.47-.9,z);tmp.scale.set(h*(.35+random()*.28),h,1)
      for(let k=0;k<2;k++){
        tmp.rotation.y=a+k*P/2;tmp.updateMatrix()
        forest.setMatrixAt(2*i+k,tmp.matrix)
        forest.setColorAt(2*i+k,new T.Color().setScalar(.33+random()*.62))
      }
    }
    scene.add(forest)
  }
}
