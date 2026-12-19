"""Update only material instances and the light rig on the existing survey. Never move flight surfaces."""
import unreal as u, json,struct,runpy
from pathlib import Path
work=Path(__file__).resolve().parents[1]
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
site='/Game/RedLineFPV/Locations/grigny/Look'
lib=u.MaterialEditingLibrary
builder=runpy.run_path(str(work/'Editor/build_spots.py'))
doc=json.loads((work/'Exchange/grigny.json').read_text(encoding='utf-8'))
with (work/'Exchange/grigny.glb').open('rb') as f:
    f.seek(12);n=struct.unpack('<I',f.read(4))[0];f.seek(20);g=json.loads(f.read(n))
srcs={x['name']:x['source'] for x in doc['textures']}
layers={'concrete.jpg':'Masonry','brick.jpg':'Brick','crack.jpg':'Mortar','floor.jpg':'Mortar','apron.jpg':'Paving','grit.jpg':'Aggregate','metal.jpg':'Steel','rust.jpg':'Patina','broken.jpg':'Masonry'}
paint={40,41,42,43,44,45,50,51,52,53,54,55,56,57,58,59,49}
masters={}
total=0
for i,desc in enumerate(g['materials']):
    if i not in paint and desc.get('alphaMode','OPAQUE')!='OPAQUE':continue
    pbr=desc['pbrMetallicRoughness']
    mi=u.load_asset(site+'/MI_grignyMat%03d'%i)
    assert mi,i
    maps={}
    for role,slot in [('Albedo',pbr.get('baseColorTexture')),('ARM',pbr.get('metallicRoughnessTexture')),('Normal',desc.get('normalTexture'))]:
        if slot is not None:
            tex=lib.get_material_instance_texture_parameter_value(mi,role)
            assert tex,(i,role)
            maps[role]=tex
    key='Pilot_'+desc.get('alphaMode','OPAQUE')+('_Two' if desc.get('doubleSided') else '_One')+''.join('_'+k for k in maps)
    if i in paint:key+='_WeatheredPaint'
    elif desc.get('extras',{}).get('scanned',False):key+='_Survey'
    elif 'Albedo' in maps:
        grade=layers.get(srcs[g['images'][g['textures'][pbr['baseColorTexture']['index']]['source']]['name']])
        if grade:key+='_'+grade
    if 'emissiveFactor' in desc:key+='_Lit'
    if key not in masters:
        master=builder['make_master'](site,key,desc,maps,{})
        assert assets.save_loaded_asset(master,False)
        masters[key]=master
        u.log('[RedLineFPV] Rebuilt '+key)
    lib.set_material_instance_parent(mi,masters[key])
    for role,tex in maps.items():
        assert lib.set_material_instance_texture_parameter_value(mi,role,tex)
    lib.update_material_instance(mi)
    assert assets.save_loaded_asset(mi,False)
    total+=1
u.log('[RedLineFPV] Updated %d bindings across %d independent surface types'%(total,len(masters)))
runpy.run_path(str(work/'Editor/camera.py'))['main']()
u.log('[RedLineFPV] FINISHED GRIGNY PILOT')
