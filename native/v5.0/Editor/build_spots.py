"""Build the RedLine FPV maps with UE5's full editor, including content-only projects.

UnrealEditor-Cmd.exe Project.uproject -unattended -nosplash -nosound -ExecutePythonScript="C:/.../Unreal/Editor/build_spots.py"
Set REDLINE_SPOT to a single map ID for an incremental build. The Python
Editor Script, Editor Scripting Utilities and Interchange plugins must be on.
The editor must have a renderer. Use a fresh process since new_level changes
the open world. The game supplies the pawn and flight collision separately.

With regular CPython, running this script preflights GLBs and alignment math
without launching UE or writing anything.

https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python
https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/InterchangeManager?application_version=5.7
https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/LevelEditorSubsystem
https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-atmosphere-component-in-unreal-engine
"""
import gc
import hashlib
import json
import math
import os
from pathlib import Path
import re
import struct
import traceback

try:
    import unreal as ue
except ModuleNotFoundError:
    ue = None


EXCHANGE = Path(__file__).resolve().parents[1] / 'Exchange'
STAMP = 'RedLineFPVEnvironment'
# All locations are in the same metre frame as sim/spots.mjs. The two cameras
# are editor references, never auto-activated. The pilot owns the runtime view.
SHOTS = {
    'leipzig': ((-23, 1.7, 0), ((-43, 26., 28), (0,16.,0)), ((-19,9.,1.), (5,9.,1.))),
    'grigny': ((-8, 1.62, 0), ((-7, 4.7, 9), (3, .6, -2)), ((-7, 1.1, 0), (8, .4, 0))),
    'works': ((0, 2.5, 32), ((-6, 10.5, 44), (9, 6, -2)), ((-87, 3.4, 28), (-86, 4, -15))),
    'detroit': ((18, 2.5, 42), ((12.6, 6.1, 32), (19.5, 9, 0)), ((-22, 11.1, 0), (44, 11.1, 0))),
    'tower': ((-19, 3.2, 82), ((66, 44, 117), (-8, 33, -4)), ((-19, 13, 18), (-19, 23, -9))),
    'hotel': ((18, 2.5, 43), ((47, 15, 51), (10, 7, -16)), ((-59, 6.6, 34), (-59, 2.1, -15))),
}
# Incident lux, temperature K, source diameter, skylight gain, near haze,
# Mie scale, cloud base (km), cloud thickness (km), saturation and exposure trim.
LOOK = {
    'leipzig': (20500, 6170, 2.75, 1.06, .014, .004, 1.68, 2.8, .92, -.16),
    'grigny': (38800, 5370, 1.14, 1.86, .0178, .0058, 1.73, 2.31, .89, -.18),
    'works':   (73500, 5150, .78, 1.07, .0100, .0048, 2.5, 1.5, .97, .15),
    'detroit': (51000, 4680, 1.03, 1.18, .0155, .0068, 1.8, 2.1, .92, .10),
    'tower':   (35500, 6250, 1.43, 1.24, .0190, .0082, 1.3, 2.8, .86, .24),
    'hotel':   (94000, 5750, .57, 1.01, .0075, .0036, 3.2, 1.1, 1.03, .05),
}


def log(message):
    (ue.log if ue else print)('[RedLineFPV] ' + message)


def require(ok, reason):
    if not ok:
        raise RuntimeError(reason)


def cm(point):
    x, y, z = point
    return -100 * z, 100 * x, 100 * y


def box_from_corners(a, b):
    return tuple(min(u, v) for u, v in zip(a, b)) + tuple(max(u, v) for u, v in zip(a, b))


def transformed(box, quarter, scale):
    def turn(x, y, z):
        u, v = ((x, y), (-y, x), (-x, -y), (y, -x))[quarter]
        return scale * u, scale * v, scale * z
    return box_from_corners(turn(*box[:3]), turn(*box[3:]))


def alignment(expected, observed):
    """Infer the importer's yaw and unit conversion on independent, asymmetric sectors."""
    require(expected.keys() == observed.keys(), 'Source and imported mesh sets differ')

    def error(quarter, scale):
        return max(abs(a - b) for key, box in observed.items()
                   for a, b in zip(transformed(box, quarter, scale), expected[key]))

    candidates = sorted((error(q, s), q, s) for q in range(4) for s in (1., 100., .01))
    delta, quarter, scale = candidates[0]
    require(delta < 5., f'GLB placement mismatch, best sector bound error {delta:.2f} cm')
    require(candidates[1][0] > 5., 'Ambiguous GLB mapping, need asymmetric sectors')
    return quarter, scale, delta


def read_spot(spot):
    """Only the GLB header and JSON chunk are needed. Keep the geometry off the Python heap."""
    path = EXCHANGE / (spot + '.glb')
    with path.open('rb') as f:
        magic, version, size, chunk, kind = struct.unpack('<4sIII4s', f.read(20))
        require((magic, version, kind) == (b'glTF', 2, b'JSON') and size == path.stat().st_size,
                f'Incomplete glTF 2 binary {path}')
        doc = json.loads(f.read(chunk))
    manifest = json.loads(path.with_suffix('.json').read_text(encoding='utf-8-sig'))
    require(manifest['id'] == spot and manifest['units'] == 'metres', 'Unexpected exchange metadata')
    digest = hashlib.sha256()
    with path.open('rb') as stream:
        for buf in iter(lambda: stream.read(1024 * 1024), b''):
            digest.update(buf)
    require(manifest['sha256'] == digest.hexdigest(), 'GLB digest mismatch for ' + spot)
    sectors = {}
    expected = {}
    for mesh in doc['meshes']:
        name = mesh['name'].lower()
        require(name not in sectors and len(mesh['primitives']) == 1, f'Expected one material per sector {name}')
        prim = mesh['primitives'][0]
        attrs = prim['attributes']
        require({'POSITION', 'NORMAL', 'COLOR_0', 'TEXCOORD_0'} <= attrs.keys(), f'Missing vertex data on {name}')
        position = doc['accessors'][attrs['POSITION']]
        expected[name] = box_from_corners(cm(position['min']), cm(position['max']))
        sectors[name] = prim['material']
    require(len(expected) == manifest['stats']['meshes'], 'Stale manifest for ' + spot)
    require(all(not any(k in n for k in ('translation', 'scale', 'rotation', 'matrix'))
                for n in doc['nodes']), 'Expected baked world geometry with identity node transforms')
    return path, manifest, doc, expected, sectors


def optional(obj, **values):
    # Optional quality controls are occasionally renamed between engine versions.
    for key, value in values.items():
        try:
            obj.set_editor_property(key, value)
        except Exception as exc:
            ue.log_warning(f'[RedLineFPV] {key} uses engine default ({exc})')


def configure_import():
    """Load each material sector as its own mesh and preserve colour and tiled UV precision."""
    generic = ue.InterchangeGenericAssetsPipeline()
    mesh = generic.get_editor_property('mesh_pipeline')
    common = generic.get_editor_property('common_meshes_properties')
    # 5.9 defaults to DoNotCombine. Setting the old combine_static_meshes
    # boolean invalidates the override stack on current engine builds.
    common.set_editor_property('vertex_color_import_option', ue.InterchangeVertexColorImportOption.IVCIO_REPLACE)
    optional(common, bake_meshes=True, recompute_normals=False, recompute_tangents=True,
             use_mikk_t_space=True, use_full_precision_u_vs=True)
    # Dynamic lighting only. Neither lightmap chart generation nor collision
    # hulls on a disconnected sector are appropriate for the quad.
    optional(mesh, collision=False, generate_lightmap_u_vs=False, build_nanite=False,
             max_lumen_mesh_cards=32, build_reversed_index_buffer=False)
    optional(generic, asset_type_sub_folders=False, scene_name_sub_folder=False,
             use_source_name_for_asset=False)
    materials = generic.get_editor_property('material_pipeline')
    optional(materials, import_materials=True, identify_duplicate_materials=False,
             material_import=ue.InterchangeMaterialImportOption.IMPORT_AS_MATERIAL_INSTANCES)
    return [generic, ue.InterchangeGLTFPipeline()]


def import_glb(path, directory):
    # Keep pipeline objects alive until the synchronous import has completed.
    if not hasattr(ue, 'InterchangeManager') or not hasattr(ue, 'ImportAssetParameters'):
        # Some editor distributions expose the stock Interchange translator
        # only through Asset Tools. get_objects waits for completion.
        task = ue.AssetImportTask()
        task.set_editor_property('filename', str(path))
        task.set_editor_property('destination_path', directory)
        task.set_editor_property('automated', True)
        task.set_editor_property('replace_existing', True)
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        return list(task.get_objects())
    manager = ue.InterchangeManager.get_interchange_manager_scripted()
    source = ue.InterchangeManager.create_source_data(str(path))
    params = ue.ImportAssetParameters()
    params.set_editor_property('is_automated', True)
    params.set_editor_property('replace_existing', True)
    try:
        pipelines = configure_import()
        params.set_editor_property('override_pipelines', [ue.SoftObjectPath(p.get_path_name()) for p in pipelines])
    except Exception as exc:
        ue.log_warning(f'[RedLineFPV] Using project glTF pipeline stack ({exc})')
    assets = manager.import_asset(directory, source, params)
    if not assets and params.get_editor_property('override_pipelines'):
        ue.log_warning('[RedLineFPV] No assets returned, retrying with project glTF pipeline')
        params.set_editor_property('override_pipelines', [])
        assets = manager.import_asset(directory, source, params)
    require(assets, f'No assets returned for {path}. Check the Interchange glTF translator.')
    return list(assets)


def xyz(v):
    return v.x, v.y, v.z


def extent_box(origin, extent):
    center, half = xyz(origin), xyz(extent)
    return tuple(x - d for x, d in zip(center, half)) + tuple(x + d for x, d in zip(center, half))


def inspect_meshes(assets, expected):
    meshes = {}
    bounds = {}
    triangles = 0
    for asset in assets:
        if not isinstance(asset, ue.StaticMesh):
            continue
        raw = asset.get_name().lower()
        matches = [k for k in expected if re.search(re.escape(k) + r'(?![0-9])', raw)]
        require(len(matches) == 1 and matches[0] not in meshes, f'Unexpected imported sector name {raw}')
        key = matches[0]
        box = asset.get_bounds()
        bounds[key] = extent_box(box.origin, box.box_extent)
        require(asset.get_num_tex_coords(0) > 0, 'Missing UVs on ' + raw)
        require(asset.get_num_sections(0) == 1, 'Unexpected number of sections on ' + raw)
        triangles += asset.get_num_triangles(0)
        meshes[key] = asset
    missing = expected.keys() - meshes.keys()
    require(not missing, f'Missing {len(missing)} sectors including {sorted(missing)[:5]}')
    quarter, scale, delta = alignment(expected, bounds)
    log(f'{len(meshes)} sectors, {triangles} triangles, yaw correction {quarter*90} deg, '
        f'scale {scale:g}, maximum bound error {delta:.3f} cm')
    return meshes, quarter, scale


def generated_asset(directory, name, kind, factory):
    path = directory + '/' + name
    if ue.EditorAssetLibrary.does_asset_exist(path):
        return ue.load_asset(path)
    obj = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, directory, kind, factory())
    require(obj is not None, 'Cannot create ' + path)
    return obj


def make_master(directory, key, desc, maps, textures):
    """Explicitly multiply COLOR_0 into albedo, including on bare concrete and leaves.

    A single master per shader layout keeps the shader count independent of
    sector count. Expose both the textures and physical controls in its instances.
    """
    m = generated_asset(directory, 'M_' + key, ue.Material, ue.MaterialFactoryNew)
    lib = ue.MaterialEditingLibrary
    lib.delete_all_material_expressions(m)
    mode = desc.get('alphaMode', 'OPAQUE')
    m.set_editor_property('two_sided', desc.get('doubleSided', False))
    if mode == 'MASK':
        m.set_editor_property('blend_mode', ue.BlendMode.BLEND_MASKED)
        m.set_editor_property('opacity_mask_clip_value', desc.get('alphaCutoff', .5))
    elif mode == 'BLEND':
        m.set_editor_property('blend_mode', ue.BlendMode.BLEND_TRANSLUCENT)
        if hasattr(ue.TranslucencyLightingMode, 'TLM_SURFACE_PER_PIXEL_LIGHTING'):
            optional(m, translucency_lighting_mode=ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)

    def node(kind, x, y, **attrs):
        n = lib.create_material_expression(m, getattr(ue, 'MaterialExpression' + kind), x, y)
        for k, value in attrs.items():
            n.set_editor_property(k, value)
        return n

    def wire(n, target, socket, pin=''):
        require(lib.connect_material_expressions(n, pin, target, socket), f'Cannot wire {key} {pin} to {socket}')

    def output(n, name):
        require(lib.connect_material_property(n, '', getattr(ue.MaterialProperty, 'MP_' + name)),
                f'Cannot connect {name} on {key}')

    def parameter(name, y, value):
        return node('ScalarParameter', -790, y, parameter_name=name, default_value=value)

    def times(a, b, y, pin=''):
        product = node('Multiply', -410, y)
        wire(a, product, 'A', pin)
        wire(b, product, 'B')
        return product

    samplers = {'Albedo': 'COLOR', 'ARM': 'MASKS', 'Normal': 'NORMAL'}
    samples = {role: node('TextureSampleParameter2D', -1210, i*520, parameter_name=role,
                          texture=tex, sampler_type=getattr(ue.MaterialSamplerType, 'SAMPLERTYPE_' + samplers[role]))
               for i, (role, tex) in enumerate(maps.items())}
    color = node('VertexColor', -790, -65)
    if 'Albedo' in samples:
        color = times(samples['Albedo'], color, 0)
    if mode=='OPAQUE' or key.endswith('_WeatheredPaint'):
        # Water gathers in large broken patches, fading at the pit and up the posts.
        # Coordinates here are Unreal cm. Input world position makes it continuous
        # over separate material sections without adding a screen-space effect.
        def custom(source):
            k=node('Custom',-540,-460)
            arg=ue.CustomInput()
            arg.set_editor_property('input_name',ue.Name('Site'))
            k.set_editor_property('inputs',[arg])
            k.set_editor_property('output_type',next(getattr(ue.CustomMaterialOutputType,name) for name in dir(ue.CustomMaterialOutputType) if name.lower().replace('_','')=='cmotfloat1'))
            k.set_editor_property('code',source)
            wire(world,k,'Site')
            return k
        world=node('WorldPosition',-890,-440)
        noise="""
struct Patina {
  float hash(float2 p) {
    float3 q=frac(p.xyx*float3(.1031,.1030,.0973));
    q+=dot(q,q.yxz+33.33);
    return frac((q.x+q.y)*q.z);
  }
  float value(float2 p) {
    float2 z=floor(p), w=frac(p); w=w*w*(3.-2.*w);
    return lerp(lerp(hash(z),hash(z+float2(1,0)),w.x),lerp(hash(z+float2(0,1)),hash(z+1.),w.x),w.y);
  }
};
Patina grime;
float3 s=float3(Site)*.01;
"""
    if mode=='OPAQUE':
        surface=custom(noise+"""
float radius=length(s.xy);
float apron=smoothstep(56.,68.,radius);
float2 p=s.xy;
float2 axis=float2(.806*p.x-.592*p.y,.592*p.x+.806*p.y);
float cover=grime.value(p*.158)*.43+grime.value(p*.565)*.31+grime.value(axis*1.6)*.17+grime.value(p*7.3)*.09;
float rut=grime.value(axis*float2(.125,1.55));
float spread=max(length(ddx(p)),length(ddy(p)));
float edge=lerp(grime.value(p*27.6),.5,smoothstep(.006,.06,spread));
float runoff=cover+.11*(rut-.5)+.055*(edge-.5);
float trim=smoothstep(.532,.65,runoff);
float puddle=smoothstep(.592,.624+min(.04,spread*.17),runoff);
float floorMask=1.-smoothstep(.025,.112,abs(s.z+lerp(.043,.009,apron)));
float drip=smoothstep(.37,.82,grime.value(s.xy*.175))*.6+.4;
float radial=lerp(.48+.38*drip,.97,apron);
return floorMask*(puddle*.72+trim*.28)*radial*smoothstep(12.,17.,radius)*(1.-smoothstep(156.,183.,radius));
""")
        variation=custom(noise+"""
float2 p=s.xy+float2(.38,1.)*s.z;
float d=length(s.xy);
float bearing=atan2(s.y,s.x);
float a=frac(bearing*7.63943727+.5)-.5;
float track=abs(abs(a)*d*.13089969-.755);
float floorMask=(1.-smoothstep(.02,.155,abs(s.z+.04)))*smoothstep(12.,17.,d)*(1.-smoothstep(51.,55.,d));
float soot=smoothstep(.24,.91,grime.value(s.xy*.51)*.58+grime.value(s.xy*2.4)*.42);
float stain=floorMask*(1.-smoothstep(.026,.27+soot*.57,track))*(.23+.55*soot);
float foot=sqrt(pow(min(abs(d-17.5),abs(d-39.5)),2)+pow((.5-abs(a))*d*.13089969,2));
float falloff=(1.-smoothstep(.32,.85+soot,foot))*floorMask;
float spread=max(length(ddx(p)),length(ddy(p)));
float crag=grime.value(p*5.1)*.12+lerp(grime.value(p*14.4),.5,smoothstep(.018,.074,spread))*.06;
float streak=(1.-smoothstep(0.,.48,abs(d-56.63)))*(1.-smoothstep(.0,1.65,s.z))*grime.value(float2(bearing*383.,s.z*.66));

float haze=grime.value(p*.24)*.58+grime.value(p*1.72)*.25+grime.value(p*7.3)*.17;
float rise=1.-smoothstep(.05,1.32,abs(s.z)+haze*.38);
float wear=grime.value(s.xy*1.4)*.62+grime.value(s.xy*8.)*.38;
float delta=abs(frac((d+.021*wear)/3.62)-.5)*3.62;
float joint=floorMask*(1.-smoothstep(.002,.015+spread,delta))*saturate(.019/(spread+.002));
float coat=(smoothstep(.52,.72,wear)*.16+.53*joint);
float edgeDust=smoothstep(12.,13.3,d)*(1.-smoothstep(14.5,17.,d))*(1.-smoothstep(.07,.21,abs(s.z)));
float mineral=1.-coat*floorMask-edgeDust*(.07+.3*wear);
// Fine spalls, rain streaks, mineral bleeds and a dark tidal mark on masonry.
float exposed=smoothstep(55.,65.,d);
float ground=1.-smoothstep(.07,.16,abs(s.z));
float3 dx=ddx(s),dy=ddy(s);
float3 g=cross(dx,dy);
float vertical=1.-smoothstep(.20,.63,abs(g.z)/max(length(g),1.e-8));
float u=abs(g.x)>abs(g.y)?s.y:s.x;
float seep=grime.value(float2(u*4.,s.z*.44))*.62+grime.value(float2(u*16.,s.z*1.14))*.38;
float edge=smoothstep(.50,.75,seep+.13*(haze-.5));
float storms=.11*edge+.28*edge*(1.-smoothstep(.2,1.9,s.z))+.12*smoothstep(.50,.66,wear);
float wheel=min(abs(abs(s.x)-1.05),abs(abs(s.y)-1.05));
float tracks=(1.-smoothstep(.031,.21,wheel))*smoothstep(.20,.65,wear);
float patches=grime.value(s.xy*.108)*.52+grime.value(s.xy*.57)*.35+wear*.13;
float oil=smoothstep(.525,.707,patches);
float ash=smoothstep(.492,.546,patches)*(1.-smoothstep(.546,.6,patches));
mineral*=1.-exposed*(vertical*storms+ground*(.29*oil+.25*tracks-.07*ash));
return mineral*saturate(.34+haze*.76+crag+lerp(grime.value(p*47.1),.5,smoothstep(.006,.024,spread))*.094-.19*rise)*(1.-stain)*(1.-falloff*.6)*(1.-streak*.45);
""")
        tone=node('LinearInterpolate',-166,-246,const_a=1.,const_b=.38)
        wire(surface,tone,'Alpha')
        color=times(times(color,variation,-120),tone,-215)
    strata={
      'Survey':('rough_plaster_broken',1.62,.23,.19),
      'Masonry':('chipped_concrete',1.8,.55,.49),
      'Brick':('rough_plaster_brick_02',2.72,.48,.59),
      'Mortar':('concrete_floor_damaged_01',3.08,.68,.58),
      'Paving':('concrete_floor_damaged_01',4.25,.57,.68),
      'Aggregate':('concrete_debris',2.17,.68,.69),
      'Steel':('rusty_metal_04',2.8,.39,.3),
      'Patina':('rusty_iron_02',1.87,.36,.43)}
    grade=key.split('_')[-1]
    if grade in strata:
        tile,metres,normalGain,dirtGain=strata[grade]
        if grade=='Survey':
            lib.set_material_usage(m,next(getattr(ue.MaterialUsage,k) for k in dir(ue.MaterialUsage) if k.replace('_','').lower()=='matusagenanite'))
        def shader(code,parameters,size):
            expr=node('Custom',-170,-880)
            ports=[]
            for name in parameters:
                arg=ue.CustomInput()
                arg.set_editor_property('input_name',ue.Name(name))
                ports.append(arg)
            expr.set_editor_property('inputs',ports)
            expr.set_editor_property('output_type',next(getattr(ue.CustomMaterialOutputType,k)
                for k in dir(ue.CustomMaterialOutputType) if k.replace('_','').lower()=='cmotfloat'+str(size)))
            expr.set_editor_property('code',code)
            for name,link in parameters.items():
                wire(link,expr,name)
            return expr
        uv=shader("""
float3 p=float3(Site)*.01;
float3 n=abs(cross(ddx(p),ddy(p)));
float2 xy=(n.z>=max(n.x,n.y)) ? float2(p.x,-p.y) : ((n.x>n.y)?float2(p.y,-p.z):float2(p.x,-p.z));
return (xy+float2(1.383,.57)) / """+str(metres)+""";""",{'Site':world},2)
        def surf(suffix,kind):
            path='/Game/RedLineFPV/PolySurface/'+tile+'_'+suffix+'_2k'
            tex=ue.load_asset(path)
            require(tex,path)
            sample=node('TextureSample',-740,-1210,texture=tex,sampler_type=getattr(ue.MaterialSamplerType,'SAMPLERTYPE_'+kind))
            wire(uv,sample,'UVs')
            return sample
        chips=surf('diff','COLOR')
        packed=surf('arm','MASKS')
        relief=surf('nor_dx','NORMAL')
        fracture=shader(noise+"""
float2 st=s.xy+float2(.81,-.67)*s.z;
float cell=grime.value(st*.57)*.55+grime.value(st*1.54)*.29+grime.value(st*9.2)*.16;
float run=grime.value(float2(s.x+.73*s.y,s.z)*float2(9.,.38))*.66+grime.value(st*1.9)*.34;
float inv=1.-smoothstep(.1,1.49,max(0.,s.z)+cell*.41);
float3 a=max(0.,Base.rgb);
float3 d=max(0.,Granules.rgb);
float lum=dot(d,float3(.2126,.7152,.0722));
float lost=smoothstep(.32,.715,cell+(.72-Map.r)*.30);
float streak=smoothstep(.52,.86,run)*.24;
float value=clamp(1.+(lum-""" + str({'Survey':.26,'Paving':.09,'Mortar':.09,'Steel':.19,'Masonry':.174,'Brick':.13,'Patina':.065,'Aggregate':.28}[grade]) + """)*2.8,.40,1.79);
float amount="""+str(dirtGain)+""";
float3 pigment=lerp(lum.xxx,d,.53);
float glaze=1.-smoothstep(.2,1.8,s.z);
float3 base=a*lerp(1.,value,.78*amount+.24);
float sit=inv*(.19+.35*smoothstep(.43,.6,cell));
float mixAmt=amount*(.105+.52*lost);
float3 c=lerp(base,pigment*min(1.,dot(a,float3(.3,.54,.16))*4.3+.09),mixAmt);
c*=1.-(.42*streak+sit*.54);
float3 g=cross(ddx(s),ddy(s));
float vertical=1.-smoothstep(.1,.73,abs(g.z)/max(.00001,length(g)));
float streakU=abs(g.x)>abs(g.y)?s.y:s.x;
float2 wall=float2(streakU,s.z);
float limestone=grime.value(wall*float2(12.7,.71))*.31+grime.value(wall*float2(4.4,.31))*.41+grime.value(wall*.51)*.28;
float wash=vertical*smoothstep(.556,.746,limestone);
float pit=vertical*smoothstep(.64,.9,grime.value(wall*37.+limestone))*saturate(1.-max(length(ddx(wall)),length(ddy(wall)))*25.);
c=lerp(c,c*float3(.69,.585,.52),wash);
c*=1.-.21*pit;
c+=float3(.016,.014,.012)*vertical*smoothstep(.64,.778,1.-limestone+.087*glaze);
c*=lerp(1.,clamp(Map.r,.38,1.),.75);
return c;
""",{'Base':color,'Site':world,'Granules':chips,'Map':packed},3)
        color=fracture
        if 'Normal' not in samples:
            small=shader('return normalize(float3(Pores.xy*'+str(normalGain)+',max(.55,Pores.z)));',{'Pores':relief},3)
            output(small,'NORMAL')
    if key.endswith('_Survey'):
        color=shader(noise+"""
float3 c=CaptureRGB.rgb;
float l=dot(c,float3(.2126,.7152,.0722));
float2 uv=float2(s.x+.52*s.y,s.z);
float drips=grime.value(uv*float2(12.83,.65))*.48+grime.value(uv*float2(3.4,.42))*.52;
float age=smoothstep(.5,.77,drips);
float chalk=smoothstep(.38,.78,grime.value(uv*1.37));
float sat=(max(max(c.r,c.g),c.b)-min(min(c.r,c.g),c.b))/max(.038,l);
float3 weathered=lerp(c,l.xxx,.13*smoothstep(.36,.86,sat))*float3(.991,1.,1.021)*1.07/(1.+l*.61);
return lerp(weathered,weathered*float3(.85,.78,.69),age)+.0019*chalk;
""",{'Site':world,'CaptureRGB':color},3)
    if mode=='OPAQUE' and not key.endswith('_Survey'):
        # A subtle ochre wash in wet hollows and lichen patchiness away from the dome.
        pigment = node('Custom',-265,-1280)
        plugs=[]
        for name in ['Pigment','Site']:
            arg=ue.CustomInput()
            arg.set_editor_property('input_name',ue.Name(name))
            plugs.append(arg)
        pigment.set_editor_property('inputs',plugs)
        pigment.set_editor_property('output_type',next(getattr(ue.CustomMaterialOutputType,k) for k in dir(ue.CustomMaterialOutputType) if k.replace('_','').lower()=='cmotfloat3'))
        pigment.set_editor_property('code',noise+"""
float r=length(s.xy);
float patches=grime.value(s.xy*.189)*.54+grime.value(s.xy*.87)*.27+grime.value(s.xy*5.72)*.19;
float moss=smoothstep(.52,.724,patches)*smoothstep(10.,46.,r)*(1.-smoothstep(.05,.54,abs(s.z)));
float colorMask=smoothstep(11.,57.,r)*(1.-smoothstep(0.,5.,s.z));
float3 col=Pigment.rgb;
return col*lerp(float3(1.,1.,1.),float3(.76,.78,.51),moss)+moss*.004+colorMask*.0015;
""")
        wire(color,pigment,'Pigment')
        wire(world,pigment,'Site')
        color=pigment
    if key.endswith('_WeatheredPaint'):
        aging=node('Custom',160,-780)
        args=[]
        for name in ('Paint','Site'):
            arg=ue.CustomInput()
            arg.set_editor_property('input_name',ue.Name(name))
            args.append(arg)
        aging.set_editor_property('inputs',args)
        aging.set_editor_property('output_type',next(getattr(ue.CustomMaterialOutputType,k) for k in dir(ue.CustomMaterialOutputType) if k.replace('_','').lower()=='cmotfloat3'))
        aging.set_editor_property('code',noise+"""
float2 uv=float2(s.x+s.y*.64,s.z);
float mineral=grime.value(uv*float2(3.7,.56))*.6+grime.value(uv*float2(12.,4.))*.4;
float lum=dot(Paint.rgb,float3(.2126,.7152,.0722));
return lerp(Paint.rgb,lum.xxx,.13+.21*mineral)*(.77+.25*mineral);
""")
        wire(color,aging,'Paint')
        wire(world,aging,'Site')
        color=aging
    output(color, 'BASE_COLOR')

    if mode != 'OPAQUE':
        alpha = parameter('Opacity', 130, 1.)
        if 'Albedo' in samples:
            alpha = times(samples['Albedo'], alpha, 140, 'A')
        if key.endswith('_WeatheredPaint'):
            loss=custom(noise+"""
float2 p=float2(s.x+.69*s.y,s.z);
float runoff=grime.value(p*float2(6.2,.5))*.6+grime.value(p*float2(21.,1.1))*.4;
float stains=smoothstep(.54,.78,grime.value(p*.8)*.6+grime.value(p*3.8)*.4);
float salt=1.-smoothstep(.22,1.43,s.z);
float patch=grime.value(p*float2(2.89,3.3))*.54+grime.value(p*float2(16.,13.))*.29+grime.value(p*52.)*.17;
float chip=smoothstep(.64,.77,patch);
return saturate(.96-.36*stains-.39*smoothstep(.57,.84,runoff)-.19*salt-.72*chip);
""")
            alpha=times(alpha,loss,210)
        output(alpha, 'OPACITY_MASK' if mode == 'MASK' else 'OPACITY')
    for role, pin, y, initial in [('Roughness', 'G', 320, .9), ('Metallic', 'B', 465, .0)]:
        value = parameter(role, y, initial)
        if 'ARM' in samples:
            value = times(samples['ARM'], value, y, pin)
        if grade in strata and role=='Roughness':
            value=shader("""
return clamp(BaseR*.68+Stone.g*.32,.20,.99);
""",{'BaseR':value,'Stone':packed},1)
        if role=='Roughness' and mode=='OPAQUE':
            damp = node('LinearInterpolate',-80,440,const_b=.109)
            wire(value,damp,'A')
            wire(surface,damp,'Alpha','')
            value = damp
        output(value, role.upper())
    if 'ARM' in samples:
        ao = node('LinearInterpolate', -410, 630, const_a=1.)
        wire(samples['ARM'], ao, 'B', 'R')
        wire(parameter('Occlusion', 630, .7), ao, 'Alpha')
        output(ao, 'AMBIENT_OCCLUSION')
    if 'Normal' in samples:
        blend = node('LinearInterpolate', -410, 860)
        wire(node('Constant3Vector', -790, 805, constant=ue.LinearColor(0, 0, 1, 1)), blend, 'A')
        wire(samples['Normal'], blend, 'B')
        wire(parameter('Relief', 975, 1.), blend, 'Alpha')
        if grade in strata:
            blend=shader("""
float3 n=normalize(float3(NativeN.xy+Pores.xy*"""+str(normalGain)+""",max(.2,NativeN.z)*max(.58,Pores.z)));
return n;
""",{'NativeN':blend,'Pores':relief},3)
        if mode=='OPAQUE':
            wetNormal=node('LinearInterpolate',-350,1140)
            wire(blend,wetNormal,'A')
            wire(node('Constant3Vector',-690,1340,constant=ue.LinearColor(0,0,1,1)),wetNormal,'B')
            wire(surface,wetNormal,'Alpha')
            blend=wetNormal
        norm = node('Normalize', -205, 860)
        wire(blend, norm, '')
        output(norm, 'NORMAL')
    if 'emissiveFactor' in desc:
        # Small warm fixture lenses need enough luminance to read at daylight EV.
        output(times(color, parameter('Lamp', 1150, 1900.), 1150), 'EMISSIVE_COLOR')
    errors = lib.recompile_material(m)
    require(not errors, f'Material {key} failed to compile ({errors})')
    return m


def build_materials(directory, doc, assets, meshes, sectors):
    lib = ue.MaterialEditingLibrary
    textures = {}
    for obj in assets:
        if isinstance(obj, ue.Texture2D):
            for img in doc['images']:
                if img['name'].lower() in obj.get_name().lower():
                    textures[img['name']] = obj
    # On reimport Interchange may return only assets whose payload changed.
    # Recover unchanged texture references from the native material instances.
    if len(textures) < len(doc['images']):
        checked = set()
        for key, mesh in meshes.items():
            mat = mesh.get_material(0)
            if not mat or sectors[key] in checked:
                continue
            checked.add(sectors[key])
            for tex in lib.get_material_used_textures(mat):
                for img in doc['images']:
                    if img['name'].lower() in tex.get_name().lower():
                        textures.setdefault(img['name'], tex)
    masters, instances = {}, {}
    source_files={x['name']:x['source'] for x in json.loads((EXCHANGE/'grigny.json').read_text(encoding='utf8'))['textures']}
    layers={'floor.jpg':'Mortar','concrete.jpg':'Masonry','brick.jpg':'Brick','crack.jpg':'Mortar','apron.jpg':'Paving','grit.jpg':'Aggregate','metal.jpg':'Steel','rust.jpg':'Patina'}

    compression = {'Albedo': 'TC_DEFAULT', 'ARM': 'TC_MASKS', 'Normal': 'TC_NORMALMAP'}
    configured = set()
    for idx, desc in enumerate(doc['materials']):
        pbr = desc['pbrMetallicRoughness']
        maps = {}
        for role, slot in [('Albedo', pbr.get('baseColorTexture')), ('ARM', pbr.get('metallicRoughnessTexture')),
                           ('Normal', desc.get('normalTexture'))]:
            if slot is None:
                continue
            image = doc['textures'][slot['index']]['source']
            name = doc['images'][image]['name']
            if name not in textures:
                ue.log_warning(f'[RedLineFPV] Using imported glTF material for {desc["name"]}, cannot identify {name}')
                break
            tex = textures[name]
            maps[role] = tex
            if name not in configured:
                tex.set_editor_property('compression_settings', getattr(ue.TextureCompressionSettings, compression[role]))
                tex.set_editor_property('srgb', role == 'Albedo')
                sampler = doc['samplers'][doc['textures'][slot['index']]['sampler']]
                for coord, channel in [('address_x', 'wrapS'), ('address_y', 'wrapT')]:
                    mode = ue.TextureAddress.TA_WRAP if sampler[channel] == 10497 else ue.TextureAddress.TA_CLAMP
                    tex.set_editor_property(coord, mode)
                if desc.get('extras',{}).get('scanned',False):
                    # Keep all five sets of Leipzig atlases resident.
                    # Keep all ten mip transitions available during fast dives.
                    tex.set_editor_property('never_stream',True)
                    tex.set_editor_property('lod_bias',0)
                    tex.set_editor_property('address_x',ue.TextureAddress.TA_CLAMP)
                    tex.set_editor_property('address_y',ue.TextureAddress.TA_CLAMP)
                    if role=='Albedo':tex.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_BC7)
                configured.add(name)
        else:
            mode = desc.get('alphaMode', 'OPAQUE')
            cutoff = str(round(desc.get('alphaCutoff', .5) * 100)) if mode == 'MASK' else ''
            key = mode + cutoff + ('_Two' if desc.get('doubleSided') else '_One')
            key += ''.join('_' + role for role in maps)
            if 'emissiveFactor' in desc:
                key += '_Lit'
            if desc.get('extras',{}).get('scanned',False):
                key+='_Survey'
            if desc.get('extras',{}).get('weathered',False):
                key+='_WeatheredPaint'
            if mode=='OPAQUE' and 'Albedo' in maps and not key.endswith('_Survey'):
                texid=doc['textures'][pbr['baseColorTexture']['index']]['source']
                kind=layers.get(source_files[doc['images'][texid]['name']])
                if kind:key+='_'+kind
            if key not in masters:
                masters[key] = make_master(directory, key, desc, maps, textures)
            child = generated_asset(directory, 'MI_' + desc['name'], ue.MaterialInstanceConstant,
                                    ue.MaterialInstanceConstantFactoryNew)
            lib.set_material_instance_parent(child, masters[key])
            for role, tex in maps.items():
                require(lib.set_material_instance_texture_parameter_value(child, role, tex), 'Texture parameter ' + role)
            values = {'Metallic': pbr['metallicFactor'], 'Roughness': pbr['roughnessFactor']}
            if mode != 'OPAQUE':
                values['Opacity'] = pbr['baseColorFactor'][3]
            if 'Normal' in maps:
                values['Relief'] = desc['normalTexture'].get('scale', 1.)
            if 'ARM' in maps:
                values['Occlusion'] = desc.get('occlusionTexture', {}).get('strength', 1.)
            for role, value in values.items():
                require(lib.set_material_instance_scalar_parameter_value(child, role, value), 'Scalar parameter ' + role)
            lib.update_material_instance(child)
            instances[idx] = child
    log(f'Built {len(masters)} shared shaders for {len(instances)} materials')
    return instances


def spawn(kind, label, folder, point=(0, 0, 0), rotation=None):
    editor = ue.get_editor_subsystem(ue.EditorActorSubsystem)
    actor = editor.spawn_actor_from_class(kind, ue.Vector(*cm(point)), rotation or ue.Rotator())
    require(actor, 'Cannot place ' + label)
    actor.set_actor_label(label)
    actor.set_folder_path('RedLineFPV/' + folder)
    actor.set_editor_property('tags', [ue.Name(STAMP)])
    return actor


def face(point, target):
    return ue.MathLibrary.find_look_at_rotation(ue.Vector(*cm(point)), ue.Vector(*cm(target)))


def dress(meshes, quarter, scale, instances, sectors, doc, expected):
    for key, mesh in meshes.items():
        mid = sectors[key]
        desc = doc['materials'][mid]
        translucent = desc.get('alphaMode') == 'BLEND'
        actor = spawn(ue.StaticMeshActor, mesh.get_name(), 'Surfaces' if translucent else 'Geometry',
                      rotation=ue.Rotator(yaw=quarter * 90.))
        comp = actor.get_component_by_class(ue.StaticMeshComponent)
        comp.set_mobility(ue.ComponentMobility.STATIC)
        comp.set_static_mesh(mesh)
        if scale != 1:
            actor.set_actor_scale3d(ue.Vector(scale, scale, scale))
        comp.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)
        comp.set_editor_property('generate_overlap_events', False)
        if mid in instances:
            comp.set_material(0, instances[mid])
        material = comp.get_material(0)
        require(material and 'DefaultMaterial' not in material.get_name(), 'Untextured sector ' + key)
        if translucent:
            comp.set_cast_shadow(False)
            optional(comp, affect_distance_field_lighting=False)
        # A second check in world space catches editor pivot offsets, snapping
        # or a change in actor transform conventions before saving the map.
        placed = extent_box(*actor.get_actor_bounds(False))
        error = max(abs(a - b) for a, b in zip(placed, expected[key]))
        require(error < 5., f'World placement of {key} differs by {error:.2f} cm')


def component(kind, part, label, point=(0, 0, 0), rotation=None):
    return spawn(kind, label, 'Daylight', point, rotation).get_component_by_class(part)


def daylight(spot, manifest):
    lux, kelvin, angle, ambient, density, mie, base, depth, saturation, bias = LOOK[spot]
    # The GLB intentionally excludes lights. Preserve the solar azimuth and
    # elevation of the original composition, calibrating intensity in lux.
    origin = (0, 0, 0)
    sun = component(ue.DirectionalLight, ue.DirectionalLightComponent, 'Sun', (0, 74, 0),
                    face(manifest['sun']['position'], origin))
    sun.set_mobility(ue.ComponentMobility.MOVABLE)
    sun.set_intensity(lux)
    sun.set_editor_property('atmosphere_sun_light', True)
    optional(sun, use_temperature=True, temperature=kelvin, light_source_angle=angle,
             light_source_soft_angle=.28, shadow_bias=.21, contact_shadow_length=.048,
             volumetric_scattering_intensity=1.12, cast_volumetric_shadow=True,
             dynamic_shadow_distance_movable_light=22000., dynamic_shadow_cascades=4,
             cast_cloud_shadows=True, cloud_shadow_extent=5., cloud_shadow_strength=.16)
    air = component(ue.SkyAtmosphere, ue.SkyAtmosphereComponent, 'Atmosphere')
    optional(air, mie_scattering_scale=mie, mie_anisotropy=.78, multi_scattering_factor=1.,
             )
    # The engine's default volume material works without content packs.
    clouds = component(ue.VolumetricCloud, ue.VolumetricCloudComponent, 'Cloud shelf', (0, 45, 0))
    optional(clouds, layer_bottom_altitude=base, layer_height=depth,
             view_sample_count_scale=.65, shadow_view_sample_count_scale=.45,
             reflection_view_sample_count_scale_value=.3)
    mist = component(ue.ExponentialHeightFog, ue.ExponentialHeightFogComponent, 'Low haze')
    mist.set_editor_property('fog_density', density)
    mist.set_editor_property('enable_volumetric_fog', True)
    optional(mist, fog_height_falloff=.21, start_distance=1460., fog_max_opacity=.87,
             volumetric_fog_distance=17300., volumetric_fog_scattering_distribution=.23,
             volumetric_fog_extinction_scale=.87, fog_inscattering_luminance=ue.LinearColor(0, 0, 0, 1),
             directional_inscattering_luminance=ue.LinearColor(0, 0, 0, 1))
    sky = component(ue.SkyLight, ue.SkyLightComponent, 'Sky fill', (0, 98, 0))
    sky.set_mobility(ue.ComponentMobility.MOVABLE)
    sky.set_intensity(ambient)
    # One capture on level load, avoiding a cloud recapture every frame in FPV.
    sky.set_real_time_capture(False)
    optional(sky, cubemap_resolution=256, sky_distance_threshold=75000.,
             lower_hemisphere_is_black=True, lower_hemisphere_color=ue.LinearColor(.02, .018, .016, 1))
    sky.recapture_sky()
    grade = spawn(ue.PostProcessVolume, 'Flight exposure', 'Daylight')
    grade.set_editor_property('unbound', True)
    settings = grade.get_editor_property('settings')
    # The project uses EV100 and software Lumen. The low end permits shaded
    # interiors while limiting how much the sky blooms on exit from a dive.
    overrides = {
        'dynamic_global_illumination_method': ue.DynamicGlobalIlluminationMethod.LUMEN,
        'reflection_method': ue.ReflectionMethod.LUMEN,
        'auto_exposure_method': ue.AutoExposureMethod.AEM_HISTOGRAM,
        'auto_exposure_min_brightness': 4.5, 'auto_exposure_max_brightness': 15.,
        'auto_exposure_speed_up': 5.5, 'auto_exposure_speed_down': 3.75,
        'auto_exposure_bias': bias, 'auto_exposure_low_percent': 65., 'auto_exposure_high_percent': 88.,
        'local_exposure_highlight_contrast_scale': .83, 'local_exposure_shadow_contrast_scale': .82,
        'local_exposure_detail_strength': .95, 'bloom_intensity': .23, 'lens_flare_intensity': 0.,
        'vignette_intensity': .15, 'scene_fringe_intensity': 0.,
        'color_saturation': ue.Vector4(1, 1, 1, saturation),
        'color_contrast': ue.Vector4(1, 1, 1, 1.04), 'color_gain_shadows': ue.Vector4(.945, .994, 1.032, .99), 'color_gain_highlights': ue.Vector4(1.02, 1., .975, 1.),
    }
    for field, value in overrides.items():
        try:
            settings.set_editor_property(field, value)
            settings.set_editor_property('override_' + field, True)
        except Exception as exc:
            ue.log_warning(f'[RedLineFPV] Postprocess {field} using project default ({exc})')
    grade.set_editor_property('settings', settings)


def cameras(spot, manifest):
    start, establishing, detail = SHOTS[spot]
    launch = next(iter(manifest['launches'].values()))
    require(tuple(launch[1]) == start, 'Primary launch changed in exchange data')
    spawn(ue.PlayerStart, 'FPV launch', 'Flight', start)
    for title, shot, fov in [('Approach', establishing, 83.), ('Line check', detail, 96.)]:
        eye, target = shot
        camera = spawn(ue.CameraActor, title, 'Flight', eye, face(eye, target))
        comp = camera.get_component_by_class(ue.CameraComponent)
        comp.set_field_of_view(fov)
        comp.set_editor_property('constrain_aspect_ratio', False)
    eye, target = establishing
    ue.get_editor_subsystem(ue.UnrealEditorSubsystem).set_level_viewport_camera_info(
        ue.Vector(*cm(eye)), face(eye, target))


def build(spot, source):
    path, manifest, doc, expected, sectors = source
    target = '/Game/Spots/' + spot
    directory = '/Game/RedLineFPV/Locations/' + spot
    levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    editor = ue.get_editor_subsystem(ue.EditorActorSubsystem)
    library = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    for folder in ('/Game/Spots', directory, directory + '/Look'):
        if not library.does_directory_exist(folder):
            require(library.make_directory(folder), 'Cannot create ' + folder)
    if library.does_asset_exist(target):
        require(levels.load_level(target), 'Cannot load ' + target)
    else:
        require(levels.new_level(target), 'Cannot create ' + target)
    gc.collect()
    ue.SystemLibrary.collect_garbage()
    assets = import_glb(path, directory)
    meshes, quarter, scale = inspect_meshes(assets, expected)
    instances = build_materials(directory + '/Look', doc, assets, meshes, sectors)
    sm=ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    count=0
    for item in manifest['meshes']:
        if item['area']!='Scan':continue
        mesh=meshes[item['name'].lower()]
        config=sm.get_nanite_settings(mesh)
        config.set_editor_property('enabled', True)
        config.set_editor_property('fallback_target',next(getattr(ue.NaniteFallbackTarget,k) for k in dir(ue.NaniteFallbackTarget) if k.replace('_','').lower()=='percenttriangles'))
        config.set_editor_property('fallback_percent_triangles',1.)
        config.set_editor_property('fallback_relative_error',0.)
        config.set_editor_property('position_precision',5)
        sm.set_nanite_settings(mesh,config,True)
        count+=int(sm.get_nanite_settings(mesh).get_editor_property('enabled'))
    log('Nanite scan sectors: '+str(count))
    require(library.save_directory(directory, True, True), 'Could not save assets for ' + target)
    # Rebuild only generated actors. Keep hand-authored additions intact.
    old = [a for a in editor.get_all_level_actors() if ue.Name(STAMP) in a.get_editor_property('tags')]
    if old:
        require(editor.destroy_actors(old), 'Failed to replace prior environment')
    dress(meshes, quarter, scale, instances, sectors, doc, expected)
    daylight(spot, manifest)
    cameras(spot, manifest)
    editor.set_selected_level_actors([])
    require(levels.save_current_level(), 'Failed saving ' + target)
    log('Saved ' + target)


def run():
    selected = os.getenv('REDLINE_SPOT', '').strip().lower()
    require(not selected or selected in SHOTS, 'Unknown REDLINE_SPOT ' + selected)
    for spot in ([selected] if selected else SHOTS):
        data = read_spot(spot)
        if ue:
            build(spot, data)
        else:
            expected = data[3]
            for q in range(4):
                for s in (1., 100., .01):
                    observed = {k: transformed(b, (4-q) % 4, 1./s) for k, b in expected.items()}
                    require(alignment(expected, observed)[:2] == (q, s), 'Failed placement preflight')
            log(f'{spot} preflight passed for {len(expected)} sectors and 12 transform cases')


if __name__ == '__main__':
    try:
        run()
    except Exception:
        if ue:
            ue.log_error(traceback.format_exc())
        raise
