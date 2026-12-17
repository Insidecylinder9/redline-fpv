import { build } from 'esbuild'
import sharp from 'sharp'
import {readFile,writeFile,mkdir} from 'node:fs/promises'
import {createHash} from 'node:crypto'
import {resolve} from 'node:path'
import {fileURLToPath} from 'node:url'
import {spots} from '../sim/spots.mjs'
import {outputRoot} from './export-paths.mjs'
process.chdir(fileURLToPath(new URL('..',import.meta.url)))
const read=path=>readFile(path,'utf8')
const deps=['three','@fontsource/barlow','@fontsource/barlow-condensed','@fontsource/ibm-plex-mono']
const [template,css,assets,...licenses]=await Promise.all([read('sim/index.html'),Promise.all([read('sim/sim.css'), read('sim/radio.css')]).then(c=>c.join('\n')),read('data/assets.json'),...deps.map(async p=>p+'\n'+await read('node_modules/'+p+'/LICENSE'))])
const data=[...JSON.parse(assets),...JSON.parse(await read('data/surface-maps.json'))]
const images=Object.fromEntries(await Promise.all(data.map(async i=>{
  const src=await readFile(i.path)
  if(createHash('sha256').update(src).digest('hex')!==i.sha256)throw new Error('Asset mismatch '+i.path)
  const packed=i.id.endsWith('_arm')
  const buf=await sharp(src).resize({width: packed?512:i.id==='sky'?4096:2048,withoutEnlargement:true}).webp({quality:packed?82:88}).toBuffer()
  return [i.id,'data:image/webp;base64,'+buf.toString('base64')]
})))
const fonts=await Promise.all([['barlow-condensed',800],['barlow-condensed',600],['barlow',500],['barlow',700],['ibm-plex-mono',500]].map(async ([name,w])=>{
  const file=await readFile('node_modules/@fontsource/'+name+'/files/'+name+'-latin-'+w+'-normal.woff2')
  return '@font-face{font-family:'+name+';font-weight:'+w+';src:url(data:font/woff2;base64,'+file.toString('base64')+') format("woff2")}'
}))
const compiled=await build({entryPoints:[resolve('sim/main.mjs')],target:'es2022',bundle:true,minify:true,format:'iife',write:false,legalComments:'inline'})
const attribution=Object.values(spots).filter(s=>s.survey).map(({title,survey:s})=>
  title+'  |  '+s.title+' ('+s.year+')  |  '+s.license+'\n'+s.url+'\n\n').join('')+
  'Poly Haven  |  CC0 1.0  |  https://polyhaven.com/license\n'+[...new Set(data.map(a=>a.url))].join('\n')+'\n\n'+licenses.join('\n\n')
const html=template.replace('/* style */',()=>fonts.join('\n')+css)
  .replace('<!-- notices -->',()=>attribution.replaceAll('&','&amp;').replaceAll('<','&lt;'))
  .replace('/* script */',()=>'const ASSETS='+JSON.stringify(images)+';'+compiled.outputFiles[0].text.replace(/<\/script/gi,'<\\/script'))
// Preserve the old launch path for desktop shortcuts and saved file-URL settings.
await mkdir(new URL('docs/',outputRoot),{recursive:true})
const write=(file,content)=>writeFile(new URL(file,outputRoot),content)
await Promise.all([write('RedLine.html',html),write('Rotorline.html',html),
  write('docs/THIRD-PARTY.txt',attribution)])
console.log('RedLine.html  '+(Buffer.byteLength(html)/1048576).toFixed(2)+' MiB (also Rotorline.html)')
