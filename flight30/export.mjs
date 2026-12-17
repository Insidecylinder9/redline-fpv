import {chromium} from 'playwright-core'
import {build} from 'esbuild'
import sharp from 'sharp'
import {createHash} from 'node:crypto'
import {fileURLToPath} from 'node:url'
import {tmpdir} from 'node:os'
import {resolve,join} from 'node:path'
import {readFile,writeFile,copyFile,mkdtemp,mkdir,rm} from 'node:fs/promises'
import assert from 'node:assert/strict'

const root=fileURLToPath(new URL('../',import.meta.url))
const origin='https://redline.invalid'
const digest=b=>createHash('sha256').update(b).digest('hex')
const json=async file=>JSON.parse(await readFile(join(root,file),'utf8'))

async function assets(family,scanFile,maskFile){
  const refined=family==='refine'||family==='flight30'
  // Reuse the original environment kit with a different scene factory.
  // Fail on incompatible revisions of world.mjs instead of silently mixing maps.
  const substitutions=[
    ["from './packard.mjs'", "from '../"+family+"/shell.mjs'"],
    ["if(spot==='detroit'||spot==='packard'){","if(false){"],
    ['floor(0,0,2200,2200,dust,0xe2bcc1,0)',''],
    ['sun.position.set(-101,42,91)',refined?'sun.position.set(76,65,41)':'sun.position.set(-85,70,47)']
  ]
  if(refined)substitutions.push(['  scenery(scene,tex,spot)',''])
  const plugin={name:'RedLineGrigny',setup(bundle){
    bundle.onResolve({filter:/^redline:turntable$/},()=>({path:join(root,family,'turntable.mjs')}))
    bundle.onLoad({filter:/world[.]mjs$/},async ({path})=>{
      let contents=await readFile(path,'utf8')
      for(const [before,after] of substitutions){
        assert.ok(contents.includes(before),'Incompatible sim/world.mjs: '+before)
        contents=contents.replace(before,after)
      }
      return {contents,loader:'js'}
    })
  }}
  const [primary,surfaces,font,bundle]=await Promise.all([
    json('data/assets.json'),json('data/surface-maps.json'),
    readFile(join(root,'node_modules/@fontsource/barlow-condensed/files/barlow-condensed-latin-800-normal.woff2')),
    build({entryPoints:[join(root,'flight30','bake.mjs')],bundle:true,write:false,
      plugins:[plugin],define:{REDLINE_REFINED:JSON.stringify(refined)},
      target:'es2022',format:'iife',globalName:'Baker',minify:true})
  ])
  const resources=new Map(),paths={}
  const add=(path,contentType,body)=>resources.set(path,{contentType,body})
  const scan=await readFile(scanFile)
  assert.equal(digest(scan),'bda199513da8b222ca2dfd797050c770a1d24fd3aab53e66df6fe6e8e0dbbd37',
    'Unexpected Grigny scan. Use the exact archived GLB linked in refine/README.md')
  if(refined){
    const mask=await readFile(maskFile)
    assert.equal(digest(mask),'77095fd7e247b958aa9c35baf5506452195caf14454d1b334b52dfc7c4fd3c56',
      'Unexpected mask. Generate it with refine/clean.py using the original V2 flight geometry')
    add('/scan.mask','application/octet-stream',mask)
  }
  add('/scan.glb','model/gltf-binary',scan)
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

export async function exportGrigny(family,args=process.argv.slice(2)){
  assert.ok(family==='refine'||family==='flight30'||family==='reality')
  const refined=family==='refine'||family==='flight30'
  const usage='node '+family+'/export.mjs <source.glb> <output-directory>'+(refined?' <scan.mask>':'')
  if(args[0]==='--help'){console.log(usage);return}
  if(args.length!==(refined?3:2))throw Error(usage)
  const [scanFile,output,maskFile]=args.map(a=>resolve(a))
  const exchange=join(output,'Exchange')
  if(scanFile===join(exchange,'grigny.glb'))throw Error('Choose a different source and output location')
  const {resources,sky}=await assets(family,scanFile,maskFile)
  const stage=await mkdtemp(join(tmpdir(),'redline-grigny-'))
  try{
    const channel=process.env.BROWSER||'msedge'
    const browser=await chromium.launch({channel,headless:true})
    try{await capture(browser,resources,'grigny',stage)}finally{await browser.close()}
    await mkdir(exchange,{recursive:true})
    await Promise.all([
      writeFile(join(exchange,'sky.jpg'),sky),
      ...['grigny.glb','grigny.json'].map(file=>copyFile(join(stage,file),join(exchange,file)))
    ])
    console.log('Wrote',exchange)
  }finally{await rm(stage,{recursive:true,force:true})}
}

await exportGrigny('flight30')
