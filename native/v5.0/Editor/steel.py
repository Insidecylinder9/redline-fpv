"""Replace roofing profiles on beams, hardware and track. Keep the roof corrugated."""
from pathlib import Path
import os,unreal as u,json,runpy
work=Path(__file__).resolve().parents[1]
site='/Game/RedLineFPV/Locations/grigny'
dest=site+'/Steel'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
lib=u.MaterialEditingLibrary
if not assets.does_directory_exist(dest):assert assets.make_directory(dest)
tasks=[]
for source in (work/'Steel').glob('*.jpg'):
    if assets.does_asset_exist(dest+'/'+source.stem):continue
    task=u.AssetImportTask()
    for prop,value in [('filename',source.as_posix()),('automated',True),('destination_path',dest),('replace_existing',False),('save',False)]:
        task.set_editor_property(prop,value)
    tasks.append(task)
if tasks:u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for mat,targets in [('rusty_iron_02',[(6,.62,.69,.35),(61,.57,.73,.31),(7,.07,.47,.66)]),('rusty_metal_04',[(5,.14,.77,.36),(10,.37,.8,.32),(38,.4,.83,.25),(62,.31,.62,.45),(63,.56,.78,.36)])]:
    textures={}
    for role,suffix,mode in [('Albedo','diff','TC_DEFAULT'),('Normal','nor_dx','TC_NORMALMAP'),('ARM','arm','TC_MASKS')]:
        full=dest+'/'+mat+'_'+suffix+'_2k'
        tex=u.load_asset(full)
        assert tex,full
        tex.set_editor_property('compression_settings',getattr(u.TextureCompressionSettings,mode))
        tex.set_editor_property('srgb',role=='Albedo')
        tex.set_editor_property('address_x',u.TextureAddress.TA_WRAP)
        tex.set_editor_property('address_y',u.TextureAddress.TA_WRAP)
        if role=='Normal':tex.set_editor_property('flip_green_channel',False)
        textures[role]=tex
        assert assets.save_loaded_asset(tex,False)
    for i,amplitude,rough,met in targets:
        mi=u.load_asset(site+'/Look/MI_grignyMat%03d'%i)
        assert mi
        for role,tex in textures.items():
            assert lib.set_material_instance_texture_parameter_value(mi,role,tex)
        for key,val in [('Relief',amplitude),('Roughness',rough),('Metallic',met)]:assert lib.set_material_instance_scalar_parameter_value(mi,key,val)
        lib.update_material_instance(mi)
        assert assets.save_loaded_asset(mi,False)
        u.log('[RedLineFPV] Steel '+mi.get_name()+' '+mat)
u.log('[RedLineFPV] Rebuilt rim and steelwork')
