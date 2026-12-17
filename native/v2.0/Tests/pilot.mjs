import {Vector3} from 'three'
import {writeFile} from 'node:fs/promises'
import {join} from 'node:path'
const path=process.cwd()
const pts=[[-58,2,0],[-53,2.35,0],[-48,2,0],[-35,1.1,0],[-24,1.2,0],[-17,1.15,0],[-11,1.27,0],[-6,.97,0],[0,1.4,.08],[4,2.4,.1],[8,3.45,-.8],[11,3.7,-4],[10,3,-9.5],[6,2.25,-13],[1,1.92,-14.15],[-5,1.45,-13.42],[-11,1.35,-9.5],[-14,2.5,-3],[-13,3.8,3],[-10,4.6,9],[-4,3.7,13.3],[3,2.13,13.4],[8,1.52,10.7],[12,1.48,6],[13.82,1.82,1.6],[13.3,2.23,-5],[10,2.25,-11],[4,2.5,-15],[0,2.5,-17]]
import {Curve} from 'three'
// Reuse the pilot guide's uniform cubic B-spline.
const p=pts.map(x=>new Vector3(...x))
class Line extends Curve{
 getPoint(t){
  const n=p.length-3,i=Math.min(n-1,Math.floor(t*n)),u=n*t-i,v=1-u
  return new Vector3().addScaledVector(p[i],v**3/6).addScaledVector(p[i+1],(4-6*u*u+3*u**3)/6).addScaledVector(p[i+2],(4-6*v*v+3*v**3)/6).addScaledVector(p[i+3],u**3/6)
 }
}
let c=new Line();c.arcLengthDivisions=5000
const rows=[],total=22,speed=c.getLength()/total
for(let j=0;j<total*480;j++){
  const t=j/480/total
  rows.push([...c.getPointAt(t).toArray(),...c.getTangentAt(t).multiplyScalar(speed).toArray(),...c.getTangentAt(Math.min(1,t+.22/total)).toArray()].join(' '))
}
await writeFile(join(path,'guide.txt'),rows.join('\n'))
console.log(c.getLength(),speed)
