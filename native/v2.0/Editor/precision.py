from pathlib import Path
import json,os,unreal as u
lab=Path(__file__).resolve().parents[1]
doc=json.loads((lab/'Exchange/grigny.json').read_text())
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
sm=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
lib=u.MaterialEditingLibrary
src='/Game/RedLineFPV/Locations/grigny/'
def member(t,needle):
    return next(getattr(t,k) for k in dir(t) if k.replace('_','').lower()==needle)
parent=u.load_asset(src+'Look/M_OPAQUE_Two_Albedo')
lib.set_material_usage(parent,member(u.MaterialUsage,'matusagenanite'))
lib.recompile_material(parent)
assert assets.save_loaded_asset(parent,False)
u.log('[RedLineFPV] Saved master shader with Nanite support')
n=0
for item in doc['meshes']:
    if item['area']!='Scan':continue
    obj=u.load_asset(src+item['name'])
    assert obj
    conf=sm.get_nanite_settings(obj)
    conf.set_editor_property('enabled', True)
    conf.set_editor_property('fallback_target', member(u.NaniteFallbackTarget,'percenttriangles'))
    conf.set_editor_property('fallback_percent_triangles',1.)
    conf.set_editor_property('fallback_relative_error',0.)
    conf.set_editor_property('position_precision',5)
    sm.set_nanite_settings(obj,conf,True)
    assert assets.save_loaded_asset(obj,False)
    n+=obj.get_num_triangles(0)
u.log('[RedLineFPV] Saved scan with full fallback triangles '+str(n))
