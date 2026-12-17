// Original painted pieces. Local cap height 200. Each stroke follows a
// hand-drafted outline including the kicks and return cuts of the letters.
const outlines={
 S:'M24 12L170 -3L146 39L59 52L52 72L143 79L165 107L125 186L-15 211L18 160L101 146L108 124L12 117L-2 83Z',
 E:'M-13 16L174 -7L153 36L62 53L54 81L147 54L117 105L51 118L41 153L160 119L125 178L-17 206L16 54Z',
 A:'M-17 202L56 43L39 23L131 -7L158 171L182 190L108 205L104 150L47 166L31 193ZM63 126L100 115L92 58Z',
 R:'M-7 12L122 -4L166 26L137 101L97 116L176 191L108 201L49 130L33 187L-16 210L16 46ZM58 89L107 72L115 43L66 48Z',
 K:'M-2 12L68 -4L52 79L124 3L179 1L91 100L170 189L111 204L48 128L31 190L-16 205L18 40Z',
 N:'M-10 16L58 -1L105 105L123 9L181 -5L145 174L158 188L97 204L52 96L34 187L-17 205L16 47Z',
 O:'M-7 154L28 30L132 -5L170 31L139 166L24 207ZM48 143L96 132L115 49L72 63Z',
 X:'M-17 22L48 -3L78 67L129 -2L180 1L106 98L166 177L104 202L73 136L18 207L-25 187L42 103Z',
 I:'M5 18L173 -1L141 42L106 51L82 148L153 131L119 184L-11 206L14 161L36 157L58 59L-11 75Z',
 F:'M-11 14L178 -6L154 38L66 52L56 91L138 63L112 118L46 130L31 189L-10 210L17 49Z',
 T:'M-5 18L186 -7L156 42L112 48L78 179L20 204L59 57L-15 77Z',
 L:'M4 11L85 -5L46 151L170 107L129 177L-10 210L27 41Z',
 V:'M-6 16L65 -4L54 139L122 4L181 1L77 186L13 208L18 43Z',
 W:'M-5 22L48 2L33 133L79 59L108 48L113 123L151 3L195 -3L131 184L88 201L74 130L25 198L-10 207Z'
}
const pieces=[
 ['SEAR','#78382f','#b17858','#ccb889','#38302c'],
 ['KNOX','#385759','#73928b','#c7b089','#2c3234'],
 ['RIFT','#b3a585','#d2c4aa','#733d31','#343331'],
 ['LATE','#946434','#c9a568','#7b9a91','#353131'],
 ['OVER','#434d58','#7a858b','#bcb29b','#282c30'],
 ['WAKE','#426368','#8a9686','#a8624b','#292a2b']
]
export function burner(c,index,r){
 if(index%3||index<0||index>15)return
 const [word,low,high,edge,ink]=pieces[index/3]
 c.save()
 c.translate(512,190)
 c.scale(1.193,.969)
 c.transform(1,(index%2?-.036:.033),-.065,1,0,0)
 c.translate(-335,-99)
 c.lineJoin='round'
 c.lineCap='round'
 const part=Array.from(word,(ch,i)=>{
   const path=new Path2D()
   const m=new DOMMatrix().translate(4+i*165,(i%2?5:-4)+r()*7).rotate(-3+r()*6).scale(1,.94+r()*.05)
   path.addPath(new Path2D(outlines[ch]),m)
   return path
 })
 function outline(p,color,w,alpha=1){
   c.globalAlpha=alpha;c.lineWidth=w;c.strokeStyle=color;c.stroke(p)
 }
 function mark(p,color,alpha=1){
   c.globalAlpha=alpha;c.fillStyle=color;c.fill(p,'evenodd')
 }
 // A dry, uneven cap around the silhouette. No plaque or solid wall fill.
 for(const p of part){
   for(let i=0;i<5;i++){
     c.save();c.translate(r()*5-2,r()*5-2)
     outline(p,edge,31+r()*15,.048);c.restore()
   }
   outline(p,edge,28,.74)
 }
 for(let j=9;j>=0;j-=3){
   c.save();c.translate(j*.9,j)
   for(const p of part){outline(p,ink,15,.91);mark(p,ink,.9)}
   c.restore()
 }
 for(const [i,p] of part.entries()){
   c.save()
   outline(p,ink,10,.98)
   mark(p,low,.93)
   c.clip(p,'evenodd')
   const grad=c.createLinearGradient(15,4,35,164)
   grad.addColorStop(0,high);grad.addColorStop(.58,high);grad.addColorStop(1,low)
   c.globalAlpha=.91;c.fillStyle=grad;c.fillRect(-90,-26,860,270)
   mark(new Path2D('M-60 140L338 71L285 104L761 31L752 45L213 125L249 102L-50 159Z'),low,.56)
   mark(new Path2D('M-60 179L555 91L465 113L740 68L740 73L452 121L495 108L-60 186Z'),edge,.67)
   // Small overshoots remain inside the mask of the current letter.
   for(let j=0;j<68;j++){
     const x=165*i-28+210*r(),y=11+r()*192
     c.fillStyle=j%3?ink:high;c.globalAlpha=.09+r()*.15
     c.fillRect(x,y,.8+r()*4,.4+r()*2.3)
   }
   c.save();c.translate(2.9,3.8);outline(p,'#e0d3ad',5,.69);c.restore()
   outline(p,ink,2.6,.92)
   c.restore()
   for(let j=0;j<3;j++){
     c.save();c.translate(r()*3-1.5,r()*3-1.5);outline(p,ink,.7+2*r(),.26);c.restore()
   }
 }
 // Fine pressure changes along the lower sweep and two fast end cuts.
 const sweep=new Path2D('M-21 221Q162 191 392 170Q577 154 710 102L674 131Q481 168 374 177Q153 198 -21 221Z')
 outline(sweep,ink,4,.83);mark(sweep,edge,.84)
 outline(new Path2D('M-35 71L59 21M-32 81L16 55M620 197L697 150'),ink,3,.8)
 c.restore()
}
