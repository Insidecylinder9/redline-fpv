from pathlib import Path
import json, os
import unreal as u
lab=Path(__file__).resolve().parents[1]
doc=json.loads((lab/'Exchange/grigny.json').read_text())
meta={r['name'].lower():r for r in doc['meshes']}
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.EditorActorSubsystem)
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
target='/Game/Spots/grigny'
assert levels.load_level(target)
base='/Game/RedLineFPV/Locations/grigny/Look/MI_grignyMat000'
floor=u.load_asset(base)
assert floor
removed=changed=0
for act in editor.get_all_level_actors():
    if not isinstance(act,u.StaticMeshActor):continue
    c=act.get_component_by_class(u.StaticMeshComponent)
    sm=c.get_editor_property('static_mesh')
    if not sm:continue
    key=sm.get_name().lower()[-12:]
    match=next((v for k,v in meta.items() if k in sm.get_name().lower()),None)
    if match==None: continue
    if match['min'][0]<-760:
        assert editor.destroy_actor(act)
        removed+=1
    elif match['area'].startswith('Floor') and match['material'] in ('grignyMat001','grignyMat002','grignyMat005'):
        c.set_material(0,floor)
        changed+=1
assert changed>0
assert levels.save_current_level()
u.log('[RedLineFPV] Polish saved, removed terrain '+str(removed)+' unified floor '+str(changed))
