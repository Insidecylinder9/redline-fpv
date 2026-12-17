// USB HID reports can permute and invert axes. Sample them, never assume a Mode 2 gamepad.
const channels = ['throttle', 'roll', 'pitch', 'yaw']
const prompts = [
  'Throttle fully up', 'Throttle fully down',
  'Roll fully right', 'Roll fully left',
  'Pitch fully forward', 'Pitch fully back',
  'Yaw fully right', 'Yaw fully left'
]
const deadzone = 0.025
const bounded = x => Math.max(0, Math.min(1, x))
const endpoint = x => Number.isFinite(x) && Math.abs(x) <= 1.001
const neutral = (axes, baseline, ignore) => axes.every((x,i) => i === ignore || Math.abs(x - baseline[i]) < 0.105)
const usable = a => a && a.length >= 4 && a.every(endpoint)
const storageKey = id => 'rotorline.radio.v1.' + id
const preferredKey = 'rotorline.device.v1'

export function validMapping(profile, count) {
  if (!profile || profile.count !== count) return false
  const seen = new Set()
  return channels.every(key => {
    const axis = profile[key]
    if (!axis) return false
    const { index, low, center, high } = axis
    if (!Number.isInteger(index) || index < 0 || index >= count || seen.has(index)) return false
    seen.add(index)
    if (![low, high].every(endpoint) || Math.abs(high - low) < 0.7) return false
    if (key === 'throttle') return low * high < 0 && Math.min(Math.abs(low), Math.abs(high)) >= 0.3
    return endpoint(center) && (low-center)*(high-center) < 0 &&
      Math.min(Math.abs(low-center), Math.abs(high-center)) >= 0.35
  })
}

export function mapAxes(profile, axes) {
  const values = {}
  for (const key of channels) {
    const {index, low, center, high} = profile[key]
    const x = axes[index]
    if (key === 'throttle') {
      values[key] = bounded((x-low)/(high-low))
    } else {
      const positive = (x-center)*(high-center) > 0
      const amount = (x-center)/((positive ? high : low)-center)
      const y = bounded((amount-deadzone)/(1-deadzone))
      values[key] = y && !positive ? -y : y
    }
  }
  return values
}

export class Calibration {
  constructor(axes) {
    if (!usable(axes)) throw new Error('Four valid axes required')
    this.baseline = Array.from(axes)
    this.profile = {count: axes.length}
    this.step = 0
    this.resetHold()
  }

  resetHold(message = '') {
    this.hold = null
    this.progress = 0
    this.message = message
  }

  get done() { return this.step === prompts.length }

  advance(axes, now) {
    if (!usable(axes) || axes.length !== this.baseline.length) return this.resetHold('Check the USB connection.')
    if (this.done) return
    const key = channels[this.step >> 1]
    const returning = this.step % 2 === 1
    let index
    if (returning) {
      index = this.profile[key].index
    } else {
      let travel = 0
      for (let i = 0; i < axes.length; i++) {
        const d = Math.abs(axes[i] - this.baseline[i])
        if (d > travel) {
          index = i
          travel = d
        }
      }
      if (travel < 0.35) return this.resetHold()
      if (channels.some(ch => this.profile[ch]?.index === index))
        return this.resetHold('Return the previous stick first. Keep throttle down.')
    }

    if (!neutral(axes, this.baseline, index)) return this.resetHold('Move just one stick axis. Leave switches untouched.')
    const origin = this.baseline[index]
    const x = axes[index]
    if (key === 'throttle') {
      if (returning) {
        if (Math.abs(x-origin) > 0.08) return this.resetHold()
      } else {
        if (Math.abs(origin) < 0.3) return this.resetHold('Start again with throttle fully down and other sticks centered.')
        if (x * origin >= 0 || Math.abs(x) < 0.3 || Math.abs(x-origin) < 0.7) return this.resetHold()
      }
    } else {
      if (Math.abs(origin) > 0.3) return this.resetHold('Start again with roll, pitch and yaw centered.')
      if (Math.abs(x-origin) < 0.35) return this.resetHold()
      if (returning && (this.profile[key].high-origin)*(x-origin) >= 0) return this.resetHold()
    }

    // A brief excursion or a long gap between samples must not register a channel.
    const h = this.hold
    if (!h || h.index !== index || now-h.last > 150 || Math.abs(x-h.start) > 0.04) {
      this.hold = {index, start:x, time:now, last:now}
      this.progress = 0
      this.message = 'Hold steady…'
      return
    }
    h.last = now
    this.progress = bounded((now-h.time)/550)
    if (this.progress < 1) return
    if (!returning) {
      this.profile[key] = {index, high:x, ...(key==='throttle' ? {low:origin} : {center:origin})}
    } else if (key !== 'throttle') {
      this.profile[key].low = x
    }
    this.step++
    this.resetHold()
  }

  canSave(axes) {
    return this.done && usable(axes) && validMapping(this.profile, axes.length) && neutral(axes,this.baseline)
      && mapAxes(this.profile,axes).throttle <= 0.04
  }
}

function load(key) {
  try { return JSON.parse(localStorage.getItem(key)) } catch { return null }
}
function save(key, value) {
  try { localStorage.setItem(key, JSON.stringify(value)); return true } catch { return false }
}

const put = (node, value) => { if (node.textContent !== value) node.textContent = value }
const slot = pad => JSON.stringify([pad.index, pad.id])

export class Radio {
  constructor(element) {
    this.el = element
    element.innerHTML = `
      <div class="rc-status" aria-live="polite"></div>
      <select class="rc-devices" aria-label="USB controller"></select>
      <div class="rc-instruction" aria-live="polite"></div>
      <div class="rc-progress" hidden><i></i></div>
      <div class="rc-info"></div>
      <div class="rc-raw" aria-label="USB axis activity" hidden></div>
      <div class="rc-meters" hidden>${channels.map(key => `
        <div class="rc-channel"><span>${key}</span><small></small><div><i></i></div><output></output></div>
      `).join('')}</div>
      <div class="rc-actions"><button type="button" class="rc-go">Calibrate</button>
        <button type="button" class="rc-cancel" hidden>Cancel</button></div>`
    const get = name => element.querySelector('.rc-'+name)
    this.status = get('status')
    this.devices = get('devices')
    this.instruction = get('instruction')
    this.progress = get('progress')
    this.info = get('info')
    this.raw = get('raw')
    this.meters = get('meters')
    this.go = get('go')
    this.back = get('cancel')
    this.rows = [...this.meters.children].map(row => ({
      axis:row.querySelector('small'), bar:row.querySelector('i'), output:row.querySelector('output')
    }))
    this.connected = this.ready = false
    this.name = ''
    this.profiles = new Map()
    this.devices.onchange = () => {
      this.selected = this.devices.value
      this.active = null
      this.poll()
      if (this.connected) save(preferredKey, this.name)
    }
    this.go.onclick = () => {
      this.poll()
      if (!this.connected || !usable(this.axes)) return
      if (this.wizard) {
        if (!this.wizard.canSave(this.axes)) return
        this.profile = this.wizard.profile
        this.profiles.set(this.name, this.profile)
        this.temporary = !save(storageKey(this.name), this.profile)
        save(preferredKey, this.name)
        this.wizard = null
      } else {
        this.wizard = new Calibration(this.axes)
      }
      this.poll()
    }
    this.back.onclick = () => this.cancel()
    this.poll()
  }

  cancel() {
    this.wizard = null
    this.poll()
  }

  poll() {
    let pads = []
    let unavailable = false
    try {
      pads = Array.from(navigator.getGamepads()).filter(p => p && p.connected !== false && p.axes)
    } catch { unavailable = true }
    const list = JSON.stringify(pads.map(p => [p.index,p.id,p.axes.length]))
    if (list !== this.list) {
      this.list = list
      if (!this.selected && pads.length) {
        const preferred = load(preferredKey)
        const device = pads.find(p => p.id === preferred) ||
          pads.find(p => validMapping(this.profiles.get(p.id) || load(storageKey(p.id)),p.axes.length)) ||
          pads.find(p => p.axes.length >= 4) || pads[0]
        this.selected = slot(device)
      }
      // Never switch to an unrelated controller automatically on disconnect.
      this.devices.replaceChildren(new Option('Select a controller', ''), ...pads.map(p =>
        new Option(`${p.index+1} · ${p.id} · ${p.axes.length} axes`,slot(p))))
      this.devices.hidden = !pads.length
    }
    const pad = pads.find(p => slot(p) === this.selected)
    const identity = pad && JSON.stringify([pad.index, pad.id, pad.axes.length])
    if (identity !== this.active) {
      this.active = identity
      this.wizard = null
      this.profile = null
      this.temporary = false
      if (pad) {
        const saved = load(storageKey(pad.id))
        const profile = this.profiles.get(pad.id) || saved
        if (validMapping(profile, pad.axes.length)) {
          this.profile = profile
          this.temporary = JSON.stringify(profile) !== JSON.stringify(saved)
        }
      }
    }
    const selected = pad ? this.selected : ''
    if (this.devices.value !== selected) this.devices.value = selected
    this.connected = !!pad
    this.name = pad?.id || ''
    this.axes = pad?.axes
    const ok = usable(this.axes)
    if (!ok) this.wizard = null
    this.ready = !!(ok && this.profile && !this.wizard)
    const preview = this.wizard?.done ? this.wizard.profile : this.profile
    const values = ok && preview && (this.ready || this.wizard?.done) ? mapAxes(preview,this.axes) : null
    if (!this.el.closest('[hidden]') && this.el.getClientRects().length) {
      if (this.wizard && !document.hidden) this.wizard.advance(this.axes, performance.now())
      this.render(unavailable, pads.length, ok, preview, values)
    }
    return this.ready ? values : null
  }

  render(unavailable, count, ok, preview, values) {
    const w = this.wizard
    let status, title = '', tip = ''
    if (!this.connected) {
      status = unavailable ? 'Controller access unavailable' : count ? 'Select a USB controller' : 'Waiting for USB radio'
      tip = unavailable ? 'Open in a current desktop browser with gamepad access enabled.' :
        count ? 'The selected device is disconnected. Choose another above.' :
        'Connect a data cable, select USB Joystick on your radio and move a stick with this window active.'
    } else if (!ok) {
      status = 'Check controller'
      tip = 'Four usable analog axes are required. Check USB joystick mode and reconnect.'
    } else if (w && !w.done) {
      status = 'Calibration · ' + (w.step+1) + ' / 8'
      title = prompts[w.step]
      tip = w.message || (w.step < 2 ? 'Hold at the endpoint until the bar fills.' : 'Keep throttle down. Center the other sticks and hold at the endpoint.')
    } else if (w) {
      status = 'Check direction and travel'
      title = 'Test all four channels'
      tip = 'Right roll, forward pitch and right yaw should read +100%. Center the sticks and lower throttle to save.'
    } else if (this.ready) {
      status = this.temporary ? 'Calibrated for this session' : 'Radio calibrated'
      tip = 'Check travel before flying. To recalibrate, lower throttle and center the other sticks first.'
    } else {
      status = 'Radio connected'
      title = 'Lower throttle and center the other sticks'
      tip = 'Leave switches still. Follow each prompt and hold until the bar fills.'
    }
    put(this.status,status)
    put(this.instruction,title)
    this.instruction.hidden = !title
    put(this.info,tip)
    this.progress.hidden = !w || w.done
    if (w) this.progress.firstElementChild.style.width = (100*w.progress)+'%'
    this.go.hidden = !ok || (!!w && !w.done)
    this.go.disabled = !!w && !w.canSave(this.axes)
    put(this.go,w ? 'Save calibration' : this.ready ? 'Recalibrate' : 'Calibrate')
    this.back.hidden = !w
    this.raw.hidden = !ok || !!values
    if (!this.raw.hidden) {
      // Show movement even before channel assignments are known.
      if (this.raw.children.length !== this.axes.length) {
        this.raw.innerHTML = Array.from(this.axes, (_, i) =>
          '<span>A'+(i+1)+'<b><i></i></b></span>').join('')
      }
      this.axes.forEach((x, i) => {
        const dot = this.raw.children[i].lastElementChild.firstElementChild
        dot.style.left = Math.round(bounded((x+1)/2)*100)+'%'
      })
    }
    this.meters.hidden = !values
    if (values) channels.forEach((key,i) => {
      const value = Math.round(100 * values[key])
      const row = this.rows[i]
      put(row.axis,'A'+(preview[key].index+1))
      put(row.output,(value>0 && i ? '+' : '')+value+'%')
      row.bar.style.width = (i ? Math.abs(value)/2 : value)+'%'
      row.bar.style.left = (i ? 50+Math.min(value,0)/2 : 0)+'%'
    })
  }
}

