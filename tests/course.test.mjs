import test from 'node:test'
import assert from 'node:assert/strict'
import { contact, surface, RADIUS } from '../sim/course.mjs'
import { fleet, radiusFor } from '../sim/airframes.mjs'

test('box, cylinder, vertical extent and flight boundaries remain active in free flight', () => {
  const box = {x:12,z:1,rx:2,rz:2,y0:0,y1:8}
  const cylinder = {...box,round:true}
  const corner = [13.9,3,2.9]
  assert.equal(contact(corner,[box]), 'Structure strike')
  assert.equal(contact(corner,[cylinder]), '')
  assert.equal(contact([13,3,2],[cylinder]), 'Structure strike')
  assert.equal(contact([12,8.1,1],[box]), '')
  assert.equal(contact([18,5,141],[]), 'Outside flight area')
  assert.equal(contact([18,111,1],[]), 'Outside flight area')
  assert.equal(contact([18,5,139],[]), '')
})

test('an obstacle uses each frame’s actual propeller radius along its sides and top',()=>{
  const wall={x:0,z:0,rx:1+RADIUS,rz:1+RADIUS,y0:-RADIUS,y1:2+RADIUS}
  for(const shape of [wall,{...wall,round:true}]){
    const edge=[1.15,1,0]
    assert.equal(contact(edge,[shape],radiusFor(fleet.micro)),'')
    assert.equal(contact(edge,[shape]),'Structure strike')
    assert.equal(contact([1.22,1,0],[shape]),'')
    assert.equal(contact([1.22,1,0],[shape],radiusFor(fleet.heavy)),'Structure strike')
    for(const frame of Object.values(fleet)){
      const r=radiusFor(frame)
      for(const [axis,face] of [[0,1],[1,2],[2,1]]){
        const p=[0,1,0]
        p[axis]=face+r+.001
        assert.equal(surface(p,[shape],r),null)
        p[axis]-=.002
        const hit=surface(p,[shape],r)
        assert.equal(hit.n[axis],1)
        assert.ok(Math.abs(hit.depth-.001)<1e-8)
      }
    }
  }
})

test('an angled beam changes clearance by the hull radius along its face normal',()=>{
  const c=Math.sqrt(.5)
  const beam={x:0,y:6,z:0,half:[4,.1,2],rx:3.2,rz:2.2,y0:2.8,y1:9.2,
    axes:[c,c,0,0,-c,c,0,0,0,0,1,0,0,0,0,1]}
  const point=d=>[-c*d,6+c*d,0]
  for(const frame of Object.values(fleet)){
    const r=radiusFor(frame)
    assert.equal(surface(point(.101+r),[beam],r),null)
    const hit=surface(point(.099+r),[beam],r)
    assert.ok(Math.abs(hit.n[0]+c)<1e-8 && Math.abs(hit.n[1]-c)<1e-8)
    assert.ok(Math.abs(hit.depth-.001)<1e-8)
  }
})
