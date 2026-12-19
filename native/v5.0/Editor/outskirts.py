"""Grigny distant rail valley. Grouped, vertex-tinted scenery outside the flight area.
Call build() from the editor with /Game/Spots/grigny loaded. The caller saves.
No actors or assets are changed by merely importing this module.
"""

def build():
    import math as m, json, random, runpy, struct
    from pathlib import Path
    from collections import defaultdict
    import unreal as ue
    from array import array
    kit=runpy.run_path(str(Path(__file__).with_name('build_spots.py')))
    cache=kit['EXCHANGE']
    folder='/Game/RedLineFPV/Locations/grigny'
    dest=folder+'/ValleyV5'
    tag='RedLineGrignyValley'
    assets=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    editor=ue.get_editor_subsystem(ue.EditorActorSubsystem)
    rnd=random.Random(563622)
    pick=rnd.choice
    U=rnd.uniform
    # Sample the original three ridges, including all 512 radial slices.
    # Work in source glTF metres and Y up. Only the small terrain streams are read.
    bins=defaultdict(list)
    with (cache/'grigny.glb').open('rb') as f:
        magic,version,total,n,kind=struct.unpack('<4sIII4s',f.read(20))
        g=json.loads(f.read(n))
        f.read(8)
        start=f.tell()
        def stream(slot,fmt):
            a=g['accessors'][slot]
            view=g['bufferViews'][a['bufferView']]
            f.seek(start+view.get('byteOffset',0)+a.get('byteOffset',0))
            return list(struct.iter_unpack(fmt,f.read(a['count']*struct.calcsize(fmt))))
        primitive=next(mesh['primitives'][0] for mesh in g['meshes'] if mesh['name']=='grignyGeo186')
        pos=stream(primitive['attributes']['POSITION'],'<fff')
        indices=stream(primitive['indices'],{5123:'<H',5125:'<I'}[g['accessors'][primitive['indices']]['componentType']])
        for i in range(0,len(indices),3):
            a,b,c=[pos[entry[0]] for entry in indices[i:i+3]]
            x,y,z=a
            if max(m.hypot(v[0],v[2]) for v in (a,b,c))<180:continue
            s,t,u=b[0]-x,b[1]-y,b[2]-z
            j,k,l=c[0]-x,c[1]-y,c[2]-z
            den=s*l-u*j
            if abs(den)<1e-6:continue
            for ix in range(m.floor(min(x,b[0],c[0])/24),m.floor(max(x,b[0],c[0])/24)+1):
                for iz in range(m.floor(min(z,b[2],c[2])/24),m.floor(max(z,b[2],c[2])/24)+1):
                    bins[ix,iz].append((x,y,z,s,t,u,j,k,l,den))
    def ground(x,z):
        h=-.7
        for a,b,c,s,t,u,j,k,l,d in bins.get((m.floor(x/24),m.floor(z/24)),()):
            e=((x-a)*l-(z-c)*j)/d
            if not 0<=e<=1:continue
            w=((z-c)*s-(x-a)*u)/d
            if 0<=w<=1-e:h=max(h,b+e*t+w*k)
        return h
    # Each group results in one static draw per visible sector/material.
    groups={}
    nearest=1.e9
    def quad(mat,p,q,r,s,col,tile=5.,cards=False):
        nonlocal nearest
        # The minimum projected radius of a convex quad is bounded below
        # by its support distance along the normalized face-centre vector.
        x,z=sum(a[0] for a in (p,q,r,s)),sum(a[2] for a in (p,q,r,s))
        length=m.hypot(x,z)
        radius=min((a[0]*x+a[2]*z)/length for a in (p,q,r,s))
        if radius<168.5:raise RuntimeError('scenery entered the flying volume')
        nearest=min(radius,nearest)
        key=(mat,int(m.atan2(z,x)%(2*m.pi)*2/m.pi))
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
        T.extend((0.,0.,u,0.,u,v,0.,v) if cards else (0.,v,u,v,u,0.,0.,0.))
        C.extend(tuple((((col>>k)&255)/255.)**2.2 for k in (16,8,0))*4)
        I.extend((o,o+1,o+2,o,o+2,o+3))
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
    contacts=defaultdict(list)
    roofs=[]
    def contact(x,z,w,d,a,amount):
        c,s=m.cos(a),m.sin(a)
        r=max(w,d)*1.24
        for ix in range(m.floor((x-r)/16),m.floor((x+r)/16)+1):
            for iz in range(m.floor((z-r)/16),m.floor((z+r)/16)+1):
                contacts[ix,iz].append((x,z,w,d,c,s,amount))
    def tree(x,z,h):
        y=ground(x,z)-max(.53,h*.084)
        a=U(0,m.pi)
        k=pick((0x95985f,0x939b65,0x837e54,0xac9869,0x889065,0x707952,0x8a895c))
        w=h*U(.26,.57)
        contact(x-.16*h,z+.14*h,w*1.5,w*1.37,a,.50)
        count=3 if m.hypot(x,z)<365 else 2
        for j in range(count):
            theta=a+j*m.pi/count
            dx,dz=m.cos(theta)*w,m.sin(theta)*w
            ox,oz=-m.sin(theta)*h*U(-.12,.12),m.cos(theta)*h*U(-.12,.12)
            quad(71,(x-dx,y,z-dz),(x+dx,y,z+dz),(x+dx+ox,y+h,z+dz+oz),(x-dx+ox,y+h,z-dz+oz),k,cards=True)
    # Service line, ballast, twin rail pairs, signal masts and freight consist.
    # This short corridor recedes into the wooded cut at either end.
    for side in (-1,1):
        x=side*267.
        last=None
        for z in range(-166,177,4):
            if ground(x,z)>.5:continue
            block(1,x,z,-1.2,-.52,15.,4.,0x79756f)
            for u in (-3.3,3.3):
                for v in (-.75,.75):patch(5,x+u+v,z,-.44,.135,4.,0xcbc0ab)
                for k in (-1.6,-.8,0,.8,1.6):
                    patch(3,x+u,z+k,-.485,2.8,.23,0x453b34)
            if z%32==-6:
                for k in (-6,6):block(5,x+k,z,-1.1,8,.28,.28,0x807970)
                block(5,x,z,7.7,8.,12.3,.3,0x92897a)
                for i in (-3.3,3.3):
                    block(5,x+i,z,6.55,7.78,.22,.22,0x484541)
                    if last is not None and z-last==32:
                        # A contact wire and sagging carrier attach to each portal.
                        block(5,x+i,(last+z)*.5,6.50,6.60,.10,32.,0x393731)
                        for j in range(4):
                            q=last+j*8
                            y0=7.7-.79*m.sin(j*m.pi*.25)
                            y1=7.7-.79*m.sin((j+1)*m.pi*.25)
                            for k in (-1,1):
                                u=x+i+k*.047
                                h1,h2=(q,q+8) if k==1 else (q+8,q)
                                v1,v2=(y0,y1) if k==1 else (y1,y0)
                                quad(5,(u,v1,h1),(u,v1+.105,h1),(u,v2+.105,h2),(u,v2,h2),0x494942)
                            if j:block(5,x+i,q,6.55,y0+.05,.066,.066,0x494942)
                last=z
        for i in range(-7,8):
            z=15*i
            if max(ground(x,z+k) for k in (-7,0,7))>-.55:continue
            u=x+side*3.3
            block(5,u,z,-.58,.36,2.35,13.65,0x423731)
            block(5,u,z,.34,U(2.7,3.8),3.,13.35,pick((0x794838,0x575d5e,0x893e32,0x63716b,0x814c3e)))
    def house(x,z,a,w,d,h,industry):
        c,s=m.cos(a),m.sin(a)
        def place(u,v):return (x+u*c-v*s,z+u*s+v*c)
        def at(u,v,y):
            X,Z=place(u,v)
            return X,y,Z
        floors=[ground(*place(i*w/2,j*d/2)) for i in (-1,0,1) for j in (-1,0,1)]
        if max(floors)-min(floors)>h*.35:return
        y=max(floors)
        top=y+h
        base=min(floors)-1.2
        wall=pick((0x908c84,0x9b8974,0xb2a486,0xa38e75,0x8c817a,0x948e88))
        roof=pick((0x7a4331,0x7e4735,0x673a2b,0x854436,0x454341,0x57473f))
        if industry:roof=pick((0x605f5a,0x535952,0x75706c,0x4d504d))
        roofs.append((x,z,w,d,c,s))
        contact(x-.31*h,z+.21*h,w*.67+3.,d*.66+2.7,a,.83)
        ridge=top+d*(.083 if industry else .187)
        block(4,x,z,base,top,w,d,wall,a)
        W,D=w/2+.30,d/2+.29
        for sign in (-1.,1.):
            u=sign*W
            quad(5,at(-u,sign*D,top-.1),at(u,sign*D,top-.1),at(u,0,ridge),at(-u,0,ridge),roof)
            # Closed gable halves and masonry chimney.
            q=sign*w*.5
            quad(4,at(q,d/2*sign,top),at(q,-d/2*sign,top),at(q,-.16*sign,ridge),at(q,.16*sign,ridge),wall)
            if industry:
                for u in (-.32,0,.32):
                    xi=u*w
                    quad(5,at(xi-sign*.5,sign*D*.87,top+.13*(ridge-top)),at(xi+sign*.5,sign*D*.87,top+.13*(ridge-top)),at(xi+sign*.5,sign*D*.14,top+.86*(ridge-top)+.03),at(xi-sign*.5,sign*D*.14,top+.86*(ridge-top)+.03),0x838584)
            count=max(2,int(w/(7.8 if industry else 3.5)))
            for j in range(count):
                for floor in range(1 if industry else max(1,int(h/3.))):
                    level=top-2.24-3.*floor
                    dx=(w*(j+.5)/count-w*.5)
                    edge=sign*(d/2+.07)
                    span=sign*(2.4 if industry else .71)
                    quad(3,at(dx-span,edge,level),at(dx+span,edge,level),at(dx+span,edge,level+1.43),at(dx-span,edge,level+1.43),pick((0x374041,0x474542,0x554f49,0x303938)))
        if not industry:
            block(4,*place(-w*.3,d*.12),top-.2,ridge+1.,.8,.67,0x79655a,a)
    # Broken terraces below the foothills and a row of repair sheds by the rail line.
    a=.127
    gx,gz=m.cos(a),m.sin(a)
    for ix in range(-8,9):
        for iz in range(-8,9):
            x=ix*55*m.cos(a)-iz*55*m.sin(a)
            z=ix*55*m.sin(a)+iz*55*m.cos(a)
            d=m.hypot(x,z)
            if d<287 or d>490 or (abs(abs(x)-267)<41 and abs(z)<205):continue
            if U(0,1)<.29:continue
            if d<370 and rnd.random()<.36:
                house(x,z,a, U(28,43),U(14,26),U(6,12),True)
                continue
            for i in (-1,0,1):
                for k in (-1,1):
                    if rnd.random()<.25:continue
                    p=i*16+U(-.6,.6);v=k*U(9,14)
                    house(x+p*m.cos(a)-v*m.sin(a),z+p*m.sin(a)+v*m.cos(a),a+U(-.041,.041),U(8,13),U(6,10),pick((3.7,6.4,6.8,9.4)),False)
    for side in (-1,1):
        for z in range(-119,120,44):
            house(side*293,z,m.pi/2,38,18,U(5,10),True)
        for z in range(-142,145,14):
            if ground(side*253,z)<1. and rnd.random()<.67:
                for j in range(7):tree(side*U(244,254),z+U(-11,11),U(3.,13.))
    # Mixed height wooded spurs following the existing terrain. No opaque wall cards.
    buildings=defaultdict(list)
    for entry in roofs:
        x,z=entry[:2]
        for ix in range(m.floor((x-30)/30),m.floor((x+30)/30)+1):
            for iz in range(m.floor((z-30)/30),m.floor((z+30)/30)+1):
                buildings[ix,iz].append(entry)
    def reserved(x,z):
        if (abs(abs(x)-267)<9 and abs(z)<191):return True
        if m.hypot(x,z)<458 and abs((z*gx-x*gz+27.5)%55-27.5)<3.9:return True
        for X,Z,w,d,c,s in buildings.get((m.floor(x/30),m.floor(z/30)),()):
            if abs((x-X)*c+(z-Z)*s)<w*.5+2.5 and abs((z-Z)*c-(x-X)*s)<d*.5+2.5:return True
        return False
    for _ in range(670):
        a=U(0,2*m.pi);d=U(215,760);w=U(12,58);b=U(0,2*m.pi)
        peak=U(7,19)
        for j in range(rnd.randrange(14,34)):
            x=d*m.cos(a)+m.cos(b)*U(-w,w);z=d*m.sin(a)+m.sin(b)*U(-w,w)
            if m.hypot(x,z)<202 or reserved(x,z):continue
            tree(x,z,peak*U(.34,1.))
    # Unify the valley floor and the leading faces of the three original ridges.
    # The radial samples use the same 512 meridians as the source topography.
    # Stable world UVs remove radial stripes. Each vertex picks up low-frequency
    # meadow/soil variation and attenuates close to tree trunks and foundations.
    def meadow(x,z,y,r):
        life=.35*m.sin(.045*x+.036*z)+.41*m.sin(.023*z-.018*x)+.19*m.cos(.097*z+.13*x)+.16*m.cos(.51*x-.34*z)
        wash=max(0.,min(1.,.47+life*.69))
        light=1.+.16*m.sin(.076*x-.059*z)+.14*m.sin(.041*x+.019*z)-.23*m.sin(.26*z+.12*x)
        ao=.0
        for X,Z,w,d,c,s,v in contacts.get((m.floor(x/16),m.floor(z/16)),()):
            a=((x-X)*c+(z-Z)*s)/w;b=((z-Z)*c-(x-X)*s)/d
            ao=max(ao,v*min(1.,max(0.,1.28-a*a-b*b)))
        light*=1.-ao
        return tuple((v*light/255.)**2.2 for v in (96.-wash*42.,84.-wash*17.,59.-wash*14.))
    rad=list(range(197,380,4))+list(range(382,582,7))+list(range(586,852,11))
    previous=None
    for j in range(513):
        t=2*m.pi*j/512.
        ct,st=m.cos(t),m.sin(t)
        points=[]
        for r in rad:
            x,z=r*ct,r*st
            y=ground(x,z)+.077
            points.append(((x,y,z),meadow(x,z,y,r)))
        if previous is not None:
            key=(73,(j-1)//128)
            if key not in groups:groups[key]=(array('f'),array('f'),array('f'),array('f'),array('I'))
            P,N,T,C,I=groups[key]
            for row in (previous,points):
                offset=len(P)//3
                for (x,y,z),color in row:
                    P.extend((x,y,z));N.extend((0.,1.,0.));C.extend(color)
                    T.extend(((x*.865-z*.501)/12.,(z*.865+x*.501)/12.))
            for i in range(len(rad)-1):
                a=offset-len(rad)+i;b=offset+i
                I.extend((a,b,b+1,a,b+1,a+1))
        previous=points
    # Streets lie just above the scrub and disappear at the foothill cuts.
    # Pads and darker edges at each lot connect the roofs into settlements.
    for j in range(-8,9):
        for i in range(-475,475,5):
            for axis in (0,1):
                if axis and j%3:continue
                u,v=(j*55+27.5,i) if axis else (i,j*55)
                x=u*gx-v*gz;z=u*gz+v*gx
                if not 261<m.hypot(x,z)<472 or (abs(abs(x)-267)<41 and abs(z)<200):continue
                a=.127+axis*m.pi/2
                c,s=m.cos(a),m.sin(a)
                def corner(i,k):
                    X=x+i*c-k*s;Z=z+i*s+k*c
                    return X,ground(X,Z)+.16+.023*axis,Z
                ends=[corner(-2.5,2.9),corner(2.5,2.9),corner(2.5,-2.9),corner(-2.5,-2.9)]
                if max(p[1] for p in ends)-min(p[1] for p in ends)<1.05:
                    quad(1,*ends,0x66625f,5)
    nearest=min(nearest,196.97)
    # Encode one material per quadrant in the existing project's exchange conventions.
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
        name='grignyhill%03d'%i
        ids[name]=mat
        doc['nodes'].append({'name':name,'mesh':i})
        doc['scenes'][0]['nodes'].append(i)
        attrs={'POSITION':channel(P,3,'VEC3',True),'NORMAL':channel(N,3,'VEC3'),'TEXCOORD_0':channel(T,2,'VEC2'),'COLOR_0':channel(C,3,'VEC3')}
        doc['meshes'].append({'name':name,'primitives':[{'attributes':attrs,'indices':channel(I,1,'SCALAR'),'material':0}]})
    doc['buffers']=[{'byteLength':len(payload)}]
    raw=json.dumps(doc,separators=(',',':')).encode('utf8')
    raw+=b' '*((-len(raw))%4)
    target=cache/'GrignyValley.glb'
    target.write_bytes(struct.pack('<4sIII4s',b'glTF',2,28+len(raw)+len(payload),len(raw),b'JSON')+raw+struct.pack('<I4s',len(payload),b'BIN\0')+payload)
    ue.log('[RedLineFPV] Valley %d groups, %d triangles, conservative radius %.1f m'%(len(groups),sum(len(g[-1])//3 for g in groups.values()),nearest))
    if not assets.does_directory_exist(dest):assets.make_directory(dest)
    materials={i:ue.load_asset(folder+'/Look/MI_grignyMat%03d'%i) for i in set(ids.values())}
    if not all(materials.values()):raise RuntimeError('Missing Grigny landscape material')
    meshes,quarter,scale=kit['inspect_meshes'](kit['import_glb'](target,dest),bounds)
    for actor in editor.get_all_level_actors():
        if actor.actor_has_tag(tag):editor.destroy_actor(actor)
    for name,mesh in meshes.items():
        item=editor.spawn_actor_from_class(ue.StaticMeshActor,ue.Vector(),ue.Rotator(yaw=quarter*90.))
        item.set_actor_label(name)
        item.set_folder_path('RedLineFPV/Outskirts')
        item.set_editor_property('tags',[ue.Name(tag)])
        comp=item.get_component_by_class(ue.StaticMeshComponent)
        comp.set_mobility(ue.ComponentMobility.STATIC)
        comp.set_static_mesh(mesh)
        if scale!=1:item.set_actor_scale3d(ue.Vector(scale,scale,scale))
        comp.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)
        comp.set_editor_property('generate_overlap_events',False)
        comp.set_material(0,materials[ids[name]])
        comp.set_cast_shadow(ids[name] in (4,5,71))
        kit['optional'](comp,affect_distance_field_lighting=False)
        placed=kit['extent_box'](*item.get_actor_bounds(False))
        if max(abs(a-b) for a,b in zip(placed,bounds[name]))>=5:
            raise RuntimeError('Bad Grigny valley transform '+name)
    ue.log('[RedLineFPV] Valley placed and verified')
