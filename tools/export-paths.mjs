// A scratch run can set REDLINE_STAGE to a separate output root. Source
// modules, input textures and the offline font files always come from here.
import {resolve,sep} from 'node:path'
import {pathToFileURL} from 'node:url'
import {spots} from '../sim/spots.mjs'

export const outputRoot=process.env.REDLINE_STAGE
  ?pathToFileURL(resolve(process.env.REDLINE_STAGE)+sep):new URL('../',import.meta.url)

export function selectedSpots(args){
  const names=args.length?[...new Set(args)]:Object.keys(spots)
  for(const id of names)if(!Object.hasOwn(spots,id))throw Error('Unknown spot '+id)
  return names
}
