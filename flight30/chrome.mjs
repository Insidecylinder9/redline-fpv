// Original silver throws. Each gesture is a skeleton in a 145 x 130 cell.
// One shared light direction, with a narrow darker cut where strokes overlap.
export function chrome(c,index,r){
  const alphabet={
    A:'M1 128 Q14 56 53 10 Q81 -10 101 23 Q133 77 141 128 M21 97 Q64 77 121 84',
    E:'M141 0 Q53 -1 18 21 Q-4 66 10 126 Q61 134 141 113 M19 71 Q64 58 103 61',
    S:'M140 12 C76 -9 8 7 7 40 C7 72 145 38 139 89 Q128 145 1 117',
    N:'M4 128 Q-3 55 16 6 Q28 -5 67 59 Q114 137 135 122 Q150 100 145 0',
    O:'M76 1 C-25 -9 -23 144 70 131 C154 130 183 -2 68 2',
    K:'M18 1 Q-1 68 5 129 M141 1 Q93 42 26 71 Q83 69 143 124',
    V:'M1 4 Q13 91 46 121 Q73 148 91 101 L146 0',
    R:'M5 130 Q-2 42 21 9 C169 -25 169 58 63 72 Q109 83 145 126',
    U:'M6 1 C-22 195 140 144 143 16 Q144 69 136 128',
    Z:'M8 10 Q117 -3 143 5 Q128 37 10 121 Q46 135 144 112',
    F:'M6 130 Q5 56 22 15 Q65 -1 141 3 M7 80 Q59 60 113 62'
  }
  const variant=Math.floor(index/3)%5,word=['VOKS','RAZE','FUNK','NERO','ZANK'][variant]
  const rim=['#784e38','#455562','#704333','#3f535b','#695041'][variant]
  const ink=['#272427','#262629','#332e2b','#22272a','#302b2a'][variant]
  const fill=c.createLinearGradient(0,-34,18,169)
  for(const [t,col] of [[0,'#b7b4aa'],[.35,'#a8a9a3'],[.64,'#989993'],[1,'#86837e']])fill.addColorStop(t,col)
  const letters=[...word].map((ch,j)=>{
    const path=new Path2D(alphabet[ch].replace(/-?\d+/g,v=>(+v+(r()-.5)*5).toFixed(2)))
    return {ch,path,x:143+j*198+r()*7,y:120+8*r()-4,lean:-.09-r()*.135,angle:(r()-.5)*.115,d:82+r()*9}
  })
  c.save()
  c.beginPath();c.rect(55,46,914,282);c.clip()
  c.lineJoin='round';c.lineCap='round'
  function pass(g,width,colour,dx=0,dy=0,opacity=1,blur=0){
    c.save()
    c.translate(g.x+dx-65*g.lean,g.y+dy)
    c.transform(1,g.angle,g.lean,1,0,0)
    c.strokeStyle=colour;c.lineWidth=width;c.globalAlpha*=opacity
    if(blur){c.shadowBlur=blur;c.shadowColor=colour}
    c.stroke(g.path);c.restore()
  }
  // Broad traces of a first colour, followed by the dark outline. The cores
  // partially cover each other's contours where a new letter was cut in.
  for(const g of letters)pass(g,g.d+38,rim,-2,1,.61,8)
  for(const g of letters)pass(g,g.d+23,ink,-5,5,.88,4)
  for(const g of letters){
    pass(g,g.d+14,ink,0,0,.96,2)
    pass(g,g.d,fill,0,0,.98)
    pass(g,g.d-7,'#c7c5bb',1,-2,.19)
    // Narrow cut-back over the original stroke, without a hard vector edge.
    if(r()<.67)pass(g,g.d-14,'#878983',-.7,3,.16)
  }
  // Re-cut the negative spaces in a single pass with a fine cap.
  const cuts={A:'M54 66 Q63 32 76 33 L88 63 Z',R:'M46 23 Q90 4 93 26 Q87 46 44 43 Z M22 103 Q29 56 86 104',
    S:'M-11 70 Q10 93 73 87 M155 45 Q128 28 68 34',N:'M46 140 Q39 104 38 74 Q49 94 68 109 M88 21 L112 55 L114 -5',
    K:'M62 62 Q98 63 134 97 M38 2 L38 38 L64 12',E:'M139 21 Q121 28 67 32 M122 81 Q98 75 51 87',
    U:'M43 -15 Q40 76 55 76 Q73 80 86 13',F:'M139 33 Q101 26 69 37 M38 126 Q36 100 90 106',
    V:'M35 -11 Q45 22 57 52 Q67 40 78 12',Z:'M16 29 Q28 34 59 29 L4 74 M144 85 L101 87 L139 59'}
  for(const g of letters)if(cuts[g.ch]){
    const q={...g,path:new Path2D(cuts[g.ch])}
    pass(q,10,ink,0,0,.84,4)
    pass(q,4,ink,-1,1,.89)
  }
  // Thin runs start at real painted pixels, never at arbitrary points in
  // the surrounding wall. Streaks lose opacity along their lengths.
  for(const g of letters){
    const first=new DOMMatrix().translate(g.x-65*g.lean,g.y).multiply(new DOMMatrix([1,g.angle,g.lean,1,0,0]))
    const path=new Path2D();path.addPath(g.path,first)
    c.lineWidth=g.d
    for(let k=0;k<12;k++){
      const x=g.x-28+194*r()
      let y=307
      while(y>240&&!c.isPointInStroke(path,x,y))y-=2
      if(y<=240)continue
      const len=5+r()**3*45
      c.lineWidth=.7+r()*1.7;c.strokeStyle=k%4?'#242326ad':'#b0aca2aa'
      c.beginPath();c.moveTo(x,y-2);c.lineTo(x+r()*1.7,y+len);c.stroke()
      c.lineWidth=g.d
    }
  }
  c.restore()
}
