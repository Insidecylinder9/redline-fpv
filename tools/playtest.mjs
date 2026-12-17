// Integrated, offline player-build checks. Render a preview at each spawn.
import {chromium} from 'playwright-core'
import {strict as assert} from 'node:assert'
import {pathToFileURL} from 'node:url'
import {resolve} from 'node:path'
import {spots} from '../sim/spots.mjs'
import {fleet} from '../sim/airframes.mjs'
import {mkdir} from 'node:fs/promises'
const browser=await chromium.launch({channel:process.env.BROWSER||'msedge',headless:true,args:['--enable-gpu','--ignore-gpu-blocklist']})
const issues=[]
const target=process.argv[2]||resolve(process.env.REDLINE_STAGE||'.','RedLine.html')
const preview=process.env.REDLINE_PREVIEW_DIR||resolve(process.env.REDLINE_STAGE||'.','docs/preview')
try{
  const p=await browser.newPage({viewport:{width:1440,height:900},offline:true})
  p.on('pageerror',e=>{issues.push(e.message);console.log(e.message)})
  p.on('console',m=>{if(m.type()==='error')issues.push(m.text().slice(0,1400))})
  p.on('request',r=>{if(/^https?:/i.test(r.url()))issues.push(r.url())})
  await mkdir(preview,{recursive:true})
  const snap=key=>p.screenshot({path:resolve(preview,'line-'+key+'.jpg'),quality:93})
  const press=k=>p.keyboard.press(k)
  const sel=id=>p.locator('#'+id)
  p.setDefaultTimeout(20000)
  await p.addInitScript(()=>Object.defineProperty(navigator,'getGamepads',{value:()=>[]}))
  await p.goto(pathToFileURL(resolve(target)).href)
  await sel('loading').waitFor({state:'hidden'})
  const tabs=await p.locator('[data-spot]').evaluateAll(buttons=>buttons.map(b=>b.dataset.spot))
  assert.deepEqual([...tabs].sort(),Object.keys(spots).sort())
  assert.equal(tabs[0],'detroit')
  for(const spot of [...tabs,tabs[0]]){
    const name=({tower:'heavy',hotel:'micro'})[spot]||'five'
    const begin=Date.now()
    await p.click('[data-spot='+spot+']')
    await sel('loading').waitFor({state:'hidden'})
    assert.equal((await sel('siteName').innerText()).replace(/\s+/g,' ').toLowerCase(),spots[spot].title.toLowerCase())
    await p.click('[data-frame='+name+']')
    assert.equal(await sel('mass').inputValue(),String(fleet[name].mass))
    console.log('Load',spot,Date.now()-begin,'ms')
    if(spot==='packard'){
      await snap('packard-menu')
      assert.equal(await sel('surveySource').getAttribute('href'),spots.packard.survey.url)
      for(const width of [820,390,320,1440]){
        await p.setViewportSize({width,height:width===820?640:900})
        const clipped=await p.locator('#spots button').evaluateAll(buttons=>
          buttons.filter(b=>b.scrollWidth>b.clientWidth+1||b.getBoundingClientRect().right>innerWidth).map(b=>b.textContent))
        assert.deepEqual(clipped,[],'Map names at width '+width)
      }
    }
    for(const spawn of Object.keys(spots[spot].launches)){
      await p.selectOption('#spawn',spawn)
      await p.click('#demo')
      await sel('play').waitFor()
      assert.equal(await sel('csv').isVisible(),false)
      const duration=Number(await sel('seek').getAttribute('max'))
      await sel('seek').fill(String(Math.min(duration,({canal:6.15,spill:5.1,bridge:4.55,stage:5.25,lobby:4.2})[spawn]??duration*.48).toFixed(2)))
      await p.waitForTimeout(180)
      await snap(spawn)
      await p.click('#exit')
    }
    await p.click('#fly')
    await sel('hud').waitFor()
    await p.keyboard.down('ArrowUp')
    await p.waitForTimeout(810)
    await p.keyboard.up('ArrowUp')
    await press('b');await p.waitForTimeout(300);await press('f')
    await p.waitForTimeout(700)
    const info=await sel('topRight').innerText()
    assert.ok((await sel('topLeft').innerText()).includes('RETURN TO MARKER'))
    assert.ok(!/NaN/.test(await sel('stats').innerText()))
    console.log(name,info.replaceAll('\n',' '),(await sel('stats').innerText()).replaceAll('\n',' '))
    await press('Space');await p.click('#leave')
    assert.deepEqual(issues,[])
  }
  await p.reload()
  await sel('loading').waitFor({state:'hidden'})
  assert.equal(await sel('spawn').inputValue(),'columns')
  await p.selectOption('#spawn','bridge')
  await p.click('#god');await p.click('#fly')
  await p.keyboard.down('ArrowRight')
  await sel('stop').waitFor()
  await p.keyboard.up('ArrowRight')
  assert.match(await sel('headline').innerText(),/Structure strike/i)
  await press('g')
  await sel('hud').waitFor()
  await p.waitForTimeout(500)
  assert.ok((await sel('topLeft').innerText()).includes('GOD MODE'))
  assert.deepEqual(issues,[])
  console.log('Offline maps, hangar, launches, marker, previews, persistence and in-place crash recovery passed')
}finally{console.log(issues);await browser.close()}
