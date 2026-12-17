import {build} from 'esbuild'
import {chromium} from 'playwright-core'
import {mkdir,writeFile} from 'node:fs/promises'
import {join} from 'node:path'
const out=join(process.argv[2] || 'native/v3.0','Paint')
await mkdir(out,{recursive:true})
const code=(await build({entryPoints:['flight30/paint.mjs'],bundle:true,format:'iife',globalName:'Marks',write:false})).outputFiles[0].text
const browser=await chromium.launch({channel:process.env.BROWSER || 'msedge',headless:true})
try{
  const page=await browser.newPage()
  await page.addScriptTag({content:code})
  for(let i=0;i<17;i++){
    const png=await page.evaluate(n=>Marks.paint(n).toDataURL('image/png').split(',')[1],i)
    await writeFile(join(out,'T_YardPaint'+String(i).padStart(2,'0')+'.png'),Buffer.from(png,'base64'))
    console.log(i,png.length)
  }
}finally{await browser.close()}
