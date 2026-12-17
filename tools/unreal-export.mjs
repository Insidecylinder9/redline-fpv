// node tools/unreal-export.mjs [works detroit tower hotel packard]
// Uses the repository's existing dependencies, local assets and installed Edge.
// No build of the game and no network access. Use BROWSER=chrome if preferred.
import {chromium} from 'playwright-core'
import {build} from 'esbuild'
import sharp from 'sharp'
import {createHash} from 'node:crypto'
import {fileURLToPath} from 'node:url'
import {tmpdir} from 'node:os'
import {resolve,join} from 'node:path'
import {readFile,writeFile,copyFile,mkdtemp,mkdir,rm} from 'node:fs/promises'
import assert from 'node:assert/strict'
import {outputRoot,selectedSpots} from './export-paths.mjs'

const root=fileURLToPath(new URL('../',import.meta.url))
const exchange=fileURLToPath(new URL('native/v1.0/Exchange/',outputRoot))
const origin='https://rotorline.invalid'
const digest=b=>createHash('sha256').update(b).digest('hex')
const json=async file=>JSON.parse(await readFile(join(root,file),'utf8'))

async function assets(){
  const [primary,surfaces,font,bundle]=await Promise.all([
    json('data/assets.json'),json('data/surface-maps.json'),
    readFile(join(root,'node_modules/@fontsource/barlow-condensed/files/barlow-condensed-latin-800-normal.woff2')),
    build({entryPoints:[join(root,'tools','unreal-bake.mjs')],bundle:true,write:false,
      target:'es2022',format:'iife',globalName:'Baker',minify:true})
  ])
  const resources=new Map(),paths={}
  const add=(path,contentType,body)=>resources.set(path,{contentType,body})
  add('/font.woff2','font/woff2',font)
  add('/bake.js','text/javascript',bundle.outputFiles[0].text)
  const files=[...primary,...surfaces]
  for(const a of files)paths[a.id]='/'+a.path
  // Limit peak memory on machines with a large number of logical cores.
  for(let i=0;i<files.length;i+=4)await Promise.all(files.slice(i,i+4).map(async a=>{
    const pixels=await readFile(join(root,a.path))
    assert.equal(digest(pixels),a.sha256,'Asset hash mismatch for '+a.path)
    const src=sharp(pixels)
    // Keep native map resolution. 4:4:4 preserves separate packed channels.
    // The background is a conventional, unflipped standalone panorama.
    const image=a.id==='sky'?src.resize(4096,2048):src.flip()
    const data=await image.jpeg({quality:95,chromaSubsampling:'4:4:4'}).toBuffer()
    add(paths[a.id],'image/jpeg',data)
  }))
  add('/','text/html',`<!doctype html><html><head><meta charset="utf-8">
    <link rel="icon" href="data:,">
    <style>@font-face{font-family:barlow-condensed;font-weight:800;src:url('/font.woff2')}</style>
    <script>globalThis.ASSETS=${JSON.stringify(paths)}</script>
    <script src="/bake.js"></script></head></html>`)
  return {resources,sky:resources.get(paths.sky).body}
}

async function capture(browser,resources,spot,stage){
  const page=await browser.newPage({serviceWorkers:'block'})
  const errors=[]
  page.on('pageerror',e=>errors.push(e.message))
  page.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(0,300))})
  await page.route('**/*',async route=>{
    const url=new URL(route.request().url())
    const entry=url.origin===origin&&resources.get(url.pathname)
    if(entry)return route.fulfill(entry)
    errors.push('Unmapped URL '+url.origin+url.pathname)
    return route.abort()
  })
  try{
    await page.goto(origin+'/')
    const manifest=await page.evaluate(spot=>Baker.bake(spot),spot)
    const size=manifest.stats.bytes
    const buf=Buffer.alloc(size),chunk=1024*1024
    for(let i=0;i<size;i+=chunk){
      const text=await page.evaluate(([from,to])=>Baker.bytes(from,to),[i,i+chunk])
      const n=buf.write(text,i,'base64')
      assert.equal(n,Math.min(chunk,size-i),'Incomplete GLB chunk')
    }
    assert.deepEqual(errors,[])
    assert.equal(buf.readUInt32LE(0),0x46546c67)
    assert.equal(buf.readUInt32LE(8),buf.length)
    manifest.sha256=digest(buf)
    await Promise.all([writeFile(join(stage,spot+'.glb'),buf),
      writeFile(join(stage,spot+'.json'),JSON.stringify(manifest,null,2)+'\n')])
    console.log(spot,manifest.stats,manifest.sha256.slice(0,12))
  }finally{await page.close()}
}

async function main(){
  const ids=selectedSpots(process.argv.slice(2))
  const {resources,sky}=await assets()
  const stage=await mkdtemp(join(tmpdir(),'rotorline-static-'))
  try{
    await writeFile(join(stage,'sky.jpg'),sky)
    const browser=await chromium.launch({channel:process.env.BROWSER||'msedge',headless:true})
    try{
      for(const spot of ids)await capture(browser,resources,spot,stage)
    }finally{await browser.close()}
    // Only publish after every requested scene passed a GLTFLoader round trip.
    await mkdir(exchange,{recursive:true})
    const oldSky=await readFile(join(exchange,'sky.jpg')).catch(e=>{if(e.code!=='ENOENT')throw e})
    if(!oldSky?.equals(sky))await copyFile(join(stage,'sky.jpg'),join(exchange,'sky.jpg'))
    for(const file of ids.flatMap(s=>[s+'.glb',s+'.json']))
      await copyFile(join(stage,file),join(exchange,file))
    console.log('Published',ids.join(', '),'in',exchange)
  }finally{await rm(stage,{recursive:true,force:true})}
}

if(process.argv[1]&&resolve(process.argv[1])===fileURLToPath(import.meta.url))await main()

