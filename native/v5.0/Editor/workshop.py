"""V5 saved industrial elements in flight metres."""
def build():
    import math as m, json, random, runpy, struct
    from pathlib import Path
    from collections import defaultdict
    import unreal as ue
    from array import array
    kit=runpy.run_path(str(Path(__file__).with_name('build_spots.py')))
    cache=kit['EXCHANGE']
    folder='/Game/RedLineFPV/Locations/grigny'
    dest=folder+'/Workshop'
    tag='RedLineGrignyWorkshop'
    assets=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    editor=ue.get_editor_subsystem(ue.EditorActorSubsystem)
    rnd=random.Random(516704)
    pick=rnd.choice
    U=rnd.uniform
    groups={}
    group=0
    static=array('f')
    def quad(mat,p,q,r,s,col,tile=1.8,cards=False):
        key=(mat,group)
        if key not in groups:groups[key]=(array('f'),array('f'),array('f'),array('f'),array('I'))
        P,N,T,C,I=groups[key]
        o=len(P)//3
        a,b,c=[q[i]-p[i] for i in range(3)]
        e,f,g=[s[i]-p[i] for i in range(3)]
        n=(b*g-c*f,c*e-a*g,a*f-b*e)
        scale=m.hypot(*n)
        if scale<1e-7:return
        u=1. if cards else m.hypot(a,b,c)/tile
        v=1. if cards else m.hypot(e,f,g)/tile
        P.extend((*p,*q,*r,*s))
        N.extend(tuple(k/scale for k in n)*4)
        T.extend((0.,v,u,v,u,0.,0.,0.))
        C.extend(tuple((((col>>k)&255)/255.)**2.2 for k in (16,8,0))*4)
        I.extend((o,o+1,o+2,o,o+2,o+3))
        static.extend((*p,*q,*r,*p,*r,*s))
    # Positive Y is height, x-z plane basis oriented so roof winding is up.
    def patch(mat,x,z,y,w,d,col,angle=0,tile=5):
        c,s=m.cos(angle),m.sin(angle)
        def at(i,j):return (x+i*w*c*.5-j*d*s*.5,y,z+i*w*s*.5+j*d*c*.5)
        quad(mat,at(-1,1),at(1,1),at(1,-1),at(-1,-1),col,tile)
    def block(mat,x,z,base,h,w,d,col,angle=0):
        c,s=m.cos(angle),m.sin(angle)
        def at(i,j,y):return (x+i*w*c*.5-j*d*s*.5,y,z+i*w*s*.5+j*d*c*.5)
        ring=[(-1,1),(1,1),(1,-1),(-1,-1)]
        for i,(a,b) in enumerate(ring):
            j,k=ring[(i+1)%4]
            quad(mat,at(a,b,base),at(j,k,base),at(j,k,h),at(a,b,h),col)
        quad(mat,*(at(i,j,h) for i,j in ring),col)

    # Grounded broken bricks, narrow oxide downpipes, junction boxes, bolts
    # and interrupted shutter rails. All roots sit on mapped bases or slabs.
    def pipe(x,z,base,top,radius,color,n=10):
        mat=6
        def point(i,h):
            a=-i*m.tau/n
            return (x+radius*m.cos(a),h,z+radius*m.sin(a))
        for i in range(n):
            quad(mat,point(i,base),point(i+1,base),point(i+1,top),point(i,top),color,.58)
    def rock(x,z,base,radius,depth,angle,mat,col):
        outline=[]
        for k in range(5):
            a=m.tau*(k+U(-.12,.12))/-5
            X=radius*m.cos(a)*U(.67,1.1)
            Z=radius*m.sin(a)*U(.56,.86)
            outline.append((X*m.cos(angle)-Z*m.sin(angle),Z*m.cos(angle)+X*m.sin(angle)))
        tip=[(x+a*.68,base+depth*U(.43,1.),z+b*.68) for a,b in outline]
        for k,(a,b) in enumerate(outline):
            u,v=outline[(k+1)%5]
            quad(mat,(x+a,base-.009,z+b),(x+u,base-.009,z+v),tip[(k+1)%5],tip[k],col,.94)
        quad(mat,tip[0],tip[1],tip[2],tip[3],col,.93)
        mid=tuple((a+b)*.5 for a,b in zip(tip[0],tip[3]))
        quad(mat,tip[3],tip[4],tip[0],mid,col,.93)
    patina=[0x8b684d,0x83624d,0xb29477,0x78574f,0xc2a87f]
    for group,(x,z,n,d,stories) in enumerate([(87,-20,5,4,3),(87,20,5,4,2),(45,-101,5,2,2),(-117,-56,5,3,2),(-84,16,3,3,2),(-24,-91,3,3,2),(-11,104,3,3,3),(16,71,4,2,2)]):
        E=4.8*stories
        for i in range(n+1):
            for j in range(d+1):
                X=x+6*i-3*n
                Z=z+6*j-3*d
                if X==90 and abs(Z)==8:continue
                s=1 if j>=d/2 else -1
                if j in (0,d) and i%2==0:
                    # The post's front face lies at z=0.25. Embed steel saddles into it.
                    axis=Z+s*.347
                    tube=pick(patina)
                    top=E-.11
                    pipe(X,axis,.64,top,.073,tube)
                    for k in range(2*stories):
                        y=1.+k*2.24
                        block(5,X,Z+s*.302,y-.041,y+.041,.207,.17,0x605349)
                        pipe(X,axis,y-.043,y+.044,.091,0xc59462)
                    # Rainhead terminates in the eave. Pipe base enters the concrete plinth.
                    block(6,X,Z+s*.309,E-.38,E+.024,.35,.31,tube)
                    for xx in [-.118,.118]:
                        block(5,X+xx,Z+s*.472,E-.286,E-.235,.026,.031,0x9e887a)
                elif rnd.random()<.38:
                    s=pick((-1,1))
                    h=U(1.26,1.83)
                    boxcolor=pick((0xc9ab78,0xa1a6a6,0x99897e,0x656769,0xd0b076))
                    block(5,X,Z+s*.316,h,h+.55,.412,.176,boxcolor)
                    block(6,X,Z+s*.41,h+.032,h+.52,.371,.031,0x71665e)
                    block(5,X,Z+s*.427,h+.046,h+.50,.36,.019,boxcolor)
                    for k in range(3):block(5,X,Z+s*.44,h+.09+k*.026,h+.105+k*.026,.218,.012,0x252124)
                    for dx in [-.115,-.036,.062]:
                        pipe(X+dx,Z+s*.302,.66,h+.05,.018,0x8e7863,6)
                    block(6,X,Z+s*.347,h+.539,h+.578,.465,.244,0xaa9472)
                if i in (0,n) and rnd.random()<.58:
                    # Thin, cut-off rebar in the exposed piers above the last deck.
                    for q in range(rnd.randint(2,5)):
                        pipe(X+U(-.152,.152),Z+U(-.157,.157),E-.021,E+U(.18,.61),.013,pick(patina),6)
                # Cap screws in concrete shoes and short lengths of torn angle iron.
                if rnd.random()<.34:
                    block(6,X,Z,.684,.711,.71,.71,pick(patina))
                    for dx in (-.302,.302):
                        for dz in (-.302,.302):pipe(X+dx,Z+dz,.707,.754,.025,0xac9178,6)
                if rnd.random()>.72: continue
                a=U(0,m.tau)
                for q in range(rnd.randrange(7,23)):
                    t=a+U(-1.15,1.15)
                    r=.55+rnd.random()**2*1.21
                    u,v=X+r*m.sin(t),Z+r*m.cos(t)
                    if abs(u-x)>3*n+.25 or abs(v-z)>3*d+.14:continue
                    size=U(.020,.104)
                    rock(u,v,.0264,size,U(.26,.91)*size,t,4,pick([0x6c6760,0x9c8266,0xa09179,0xdac9b2,0x8f8175]))
        # Steel caps in line with the real edges of the top storey crossbeams.
        for j in range(d+1):
            Z=z+6*j-3*d
            for i in range(n):
                if rnd.random()>.28:continue
                X=x+6*i-3*n+3.
                for q in range(6):
                    rock(X+U(-2.67,2.67),Z+U(-.071,.071),E+.076,U(.03,.106),U(.039,.082),U(0,3.),4,0x98867b)
    assert len(static)%9==0
    # The editor writes only the new geometry. A separate check appends it
    # to the original surface file once, regardless of editor reruns.
    (cache/'detail.tri').write_bytes(static.tobytes())
    ue.log('[RedLineFPV] Extra workshop collision faces '+str(len(static)//9))
    doc={'asset':{'version':'2.0','generator':'RedLine FPV'},'scene':0,'scenes':[{'nodes':[]}],'nodes':[],'meshes':[],'materials':[{'name':'ValleyBase'}],'accessors':[],'bufferViews':[]}
    payload=bytearray()
    bounds={}
    ids={}
    def channel(values,size,kind,coord=False):
        view={'buffer':0,'byteOffset':len(payload),'byteLength':len(values)*4}
        ref={'bufferView':len(doc['bufferViews']),'componentType':5125 if size==1 else 5126,'count':len(values)//size,'type':kind}
        if coord:
            ref['min']=[min(values[i::3]) for i in range(3)]
            ref['max']=[max(values[i::3]) for i in range(3)]
            bounds[name]=kit['box_from_corners'](kit['cm'](ref['min']),kit['cm'](ref['max']))
        doc['bufferViews'].append(view)
        doc['accessors'].append(ref)
        payload.extend(values.tobytes())
        return len(doc['accessors'])-1
    for i,((mat,_),(P,N,T,C,I)) in enumerate(sorted(groups.items())):
        name='grignydetail%03d'%i
        ids[name]=mat
        doc['nodes'].append({'name':name,'mesh':i})
        doc['scenes'][0]['nodes'].append(i)
        attrs={'POSITION':channel(P,3,'VEC3',True),'NORMAL':channel(N,3,'VEC3'),'TEXCOORD_0':channel(T,2,'VEC2'),'COLOR_0':channel(C,3,'VEC3')}
        doc['meshes'].append({'name':name,'primitives':[{'attributes':attrs,'indices':channel(I,1,'SCALAR'),'material':0}]})
    doc['buffers']=[{'byteLength':len(payload)}]
    raw=json.dumps(doc,separators=(',',':')).encode('utf8')
    raw+=b' '*((-len(raw))%4)
    target=cache/'GrignyWorks.glb'
    target.write_bytes(struct.pack('<4sIII4s',b'glTF',2,28+len(raw)+len(payload),len(raw),b'JSON')+raw+struct.pack('<I4s',len(payload),b'BIN\0')+payload)
    if not assets.does_directory_exist(dest):assets.make_directory(dest)
    materials={i:ue.load_asset(folder+'/Look/MI_grignyMat%03d'%i) for i in set(ids.values())}
    if not all(materials.values()):raise RuntimeError('Missing Grigny landscape material')
    meshes,quarter,scale=kit['inspect_meshes'](kit['import_glb'](target,dest),bounds)
    for actor in editor.get_all_level_actors():
        if actor.actor_has_tag(tag):editor.destroy_actor(actor)
    for name,mesh in meshes.items():
        item=editor.spawn_actor_from_class(ue.StaticMeshActor,ue.Vector(),ue.Rotator(yaw=quarter*90.))
        item.set_actor_label(name)
        item.set_folder_path('RedLineFPV/Workshop')
        item.set_editor_property('tags',[ue.Name(tag)])
        comp=item.get_component_by_class(ue.StaticMeshComponent)
        comp.set_mobility(ue.ComponentMobility.STATIC)
        comp.set_static_mesh(mesh)
        if scale!=1:item.set_actor_scale3d(ue.Vector(scale,scale,scale))
        comp.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)
        comp.set_editor_property('generate_overlap_events',False)
        comp.set_material(0,materials[ids[name]])
        comp.set_cast_shadow(True)
        kit['optional'](comp,affect_distance_field_lighting=False)
        placed=kit['extent_box'](*item.get_actor_bounds(False))
        if max(abs(a-b) for a,b in zip(placed,bounds[name]))>=5:
            raise RuntimeError('Bad Grigny valley transform '+name)
    ue.log('[RedLineFPV] Workshop placed and verified')
