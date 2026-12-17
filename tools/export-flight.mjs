// Run with node tools/export-flight.mjs [spot ...]. Export only the collision bounds
// and launch table. Material generation runs headlessly to retain the exact
// seeded sequence and solid order in sim/world.mjs.
import { mkdir, writeFile } from 'node:fs/promises'
import { Texture, TextureLoader } from 'three'
import { launch, spots } from '../sim/spots.mjs'
import { world } from '../sim/world.mjs'
import {outputRoot,selectedSpots} from './export-paths.mjs'

const ids=selectedSpots(process.argv.slice(2))
const output=new URL('native/v1.0/Content/FlightData/',outputRoot)
await mkdir(output,{recursive:true})
TextureLoader.prototype.loadAsync=async()=>new Texture()
const gradient=()=>({addColorStop(){}})
const canvas=new Proxy({createRadialGradient:gradient,createLinearGradient:gradient},
  {get:(obj,key)=>obj[key]??(()=>{})})
globalThis.document={createElement:()=>({getContext:()=>canvas})}
const names='sky metal concrete scrub apron floor rock brick rust crack broken grit'
globalThis.ASSETS=Object.fromEntries(names.split(' ').map(name=>[name,name]))

// world resets a shared random seed on entry. Build each scene sequentially.
for(const spot of ids){
  const spec=spots[spot]
  const launches=Object.keys(spec.launches).map(id=>launch(spot,id))
  const {solids,dispose}=await world(undefined,spot)
  try{
    if(!solids.length || !launches.length)throw new Error('Empty scene '+spot)
    for(const b of solids){
      const values=[b.x,b.z,b.rx,b.rz,b.y0,b.y1]
      if(b.axes){
        if(b.axes.length!==16 || b.half?.length!==3)throw new Error('Malformed oriented solid in '+spot)
        values.push(b.y,...b.axes,...b.half)
      }
      if(!values.every(Number.isFinite))throw new Error('Invalid collision bounds in '+spot)
    }
    await writeFile(new URL(spot+'.json',output),JSON.stringify({solids,launches})+'\n')
    console.log(spot,solids.length,'solids,',launches.length,'launches')
  }finally{dispose()}
}

