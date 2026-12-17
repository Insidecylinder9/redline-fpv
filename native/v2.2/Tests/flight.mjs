import {Vector3,Matrix4,Quaternion,CatmullRomCurve3} from 'three'
import {writeFile} from 'node:fs/promises'
import {join} from 'node:path'
const out=join(process.cwd(),'Saved')
const shots=[
 // From deep under the eaves to the near rail. The exit points to the operator cab.
 [[-43,2.25,.15],[-36,1.85,-.24],[-29,1.01,.12],[-22,.87,.09],[-15,.84,-.15],[-11,.64,-.05],[-5,.62,-.15],[.7,1.43,.08],[4.4,2.8,.31],[8.7,3.58,.82],[12,3.29,-2.65],[12.7,2.66,-6]],
 // Drop down the side of the turntable toward the pit, lift around the cabin.
 [[-4.3,5.6,12.5],[-6.7,3.41,8.9],[-5.82,1.06,5.9],[-3.3,.42,4.08],[.6,.14,4.55],[4,.48,5.55],[7.2,1.37,5.15],[9,1.48,3.1],[8.57,1.27,-.2],[7.95,1.43,-3.27],[6.8,1.6,-6.87],[3.8,2.1,-9.4],[0,2.87,-10.3]],
 // Under the trusses, bank over the radial tracks and then recover down the center.
 [[0,3.65,-33],[.09,2.85,-28],[-.05,2.06,-22],[.08,2.2,-17],[.3,3.5,-12.5],[3.14,5.68,-7.5],[7.36,6.25,-2.73],[8.15,5.86,.84],[5.1,4.19,3.49],[1.42,2.49,3.14],[-4.6,1.74,.9],[-9.5,1.5,.06],[-15.46,1.28,.32],[-22.7,1.7,.04]]
]
const V=(...p)=>new Vector3(...p)
const rows=[],up=V(0,1,0)
for(const [shot,list] of shots.entries()){
 const curve=new CatmullRomCurve3(list.map(p=>V(...p)))
 curve.arcLengthDivisions=2000
 const len=curve.getLength(), N=240
 console.log('Take',shot+1,'metres',len.toFixed(1))
 const at=x=>curve.getPointAt(Math.max(0,Math.min(1,x/len)))
 const dir=x=>at(x+1.78).sub(at(x-1.78)).normalize()
 for(let i=0;i<N;i++){
   let t=i/(N-1)
   let s=len*(shot===0?t+.057*Math.sin(t*Math.PI):t)
   const p=at(s),fw=dir(s+.64)
   const right=fw.clone().cross(up).normalize()
   let lookAhead=dir(s+1.55).lerp(fw,.48).normalize()
   const accel=(len/8)**2*dir(s+1.6).sub(dir(s-1.6)).dot(right)/3.2
   const roll=-Math.atan(accel/9.81)*.52+.021*Math.sin(t*9.8)+.006*Math.sin(i*.146)
   lookAhead.y=lookAhead.y*.61-(shot===0?.045:shot===1?.126:.215)+.019*Math.sin(t*13)
   const q=new Quaternion().setFromRotationMatrix(new Matrix4().lookAt(p,p.clone().add(lookAhead),up))
   q.multiply(new Quaternion().setFromAxisAngle(V(0,0,1),roll)).normalize()
   rows.push([shot,...[-p.z*100,p.x*100,p.y*100,q.z,-q.x,-q.y,q.w].map(n=>n.toFixed(10))].join(','))
 }
}
await writeFile(join(out,'full.csv'),rows.join('\n')+'\n')
