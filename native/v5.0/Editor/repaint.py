"""Replace the authored tags only. No changes to the scanned booth or collision."""
from pathlib import Path
import unreal as u,runpy
work=Path(__file__).resolve().parents[1]
site='/Game/RedLineFPV/Locations/grigny'
dest=site+'/Paint'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
lib=u.MaterialEditingLibrary
if not assets.does_directory_exist(dest):assert assets.make_directory(dest)
ids=(40,41,42,43,44,45,50,51,52,53,54,55,56,57,58,59,49)
sources=[work/'Paint'/f'T_YardPaint{i:02}.png' for i in range(len(ids))]
tasks=[]
for source in sources:
    assert source.is_file(),source
    task=u.AssetImportTask()
    for prop,value in [('filename',source.as_posix()),('automated',True),('destination_path',dest),('replace_existing',True),('save',False)]:
        task.set_editor_property(prop,value)
    tasks.append(task)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
textures=[]
for f in sources:
    tex=u.load_asset(dest+'/'+f.stem)
    assert tex,f
    tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_BC7)
    tex.set_editor_property('srgb',True)
    for axis in ('address_x','address_y'):tex.set_editor_property(axis,u.TextureAddress.TA_CLAMP)
    assert assets.save_loaded_asset(tex,False)
    textures.append(tex)
builder=runpy.run_path(str(work/'Editor/build_spots.py'))
master=builder['make_master'](site+'/Look','BLEND_Two_Albedo_WeatheredPaint',{'doubleSided':True,'alphaMode':'BLEND'},{'Albedo':textures[0]}, {})
assert assets.save_loaded_asset(master,False)
for mid,tex in zip(ids,textures):
    mi=u.load_asset(site+'/Look/MI_grignyMat%03d'%mid)
    assert mi,mid
    lib.set_material_instance_parent(mi,master)
    assert lib.set_material_instance_texture_parameter_value(mi,'Albedo',tex)
    for name,value in [('Opacity',.94),('Roughness',.96),('Metallic',0.)]:
        assert lib.set_material_instance_scalar_parameter_value(mi,name,value)
    lib.update_material_instance(mi)
    assert assets.save_loaded_asset(mi,False)
    assert lib.get_material_instance_texture_parameter_value(mi,'Albedo')==tex
u.log('[RedLineFPV] Saved 17 weathered paint instances and checked the bindings')
