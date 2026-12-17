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
for mat,targets in [('rusty_iron_02',[(6,.62,.69,.35),(7,.07,.47,.66)]),('rusty_metal_04',[(5,.14,.77,.36),(11,.37,.8,.32),(38,.4,.83,.25)])]:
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
# The exposed rim had an abrupt photo-to-concrete albedo step. Retain colour,
# tone down the original captured light and blend radially into deposition.
from pathlib import Path
code=(work/'Editor/build_spots.py').read_text()
code=code.replace('jitter_example','').replace("arg.set_editor_property('input_name',ue.Name('CaptureRGB'))","arg.set_editor_property('input_name',ue.Name('CaptureRGB'))\n        B=ue.CustomInput()\n        B.set_editor_property('input_name',ue.Name('LocationCm'))").replace("toneMap.set_editor_property('inputs',[arg])","toneMap.set_editor_property('inputs',[arg,B])")
code=code.replace("wire(color,toneMap,'CaptureRGB')","wire(color,toneMap,'CaptureRGB')\n        wire(world,toneMap,'LocationCm')")
code=code.replace('return c*(scale+.075','''float2 loc=LocationCm.xy*.01;
float r=length(loc);
float f=frac(sin(dot(floor(loc*5.),float2(151.,31.)))*1432.94);
float fall=smoothstep(11.93,15.18,r+f*.12);
float k=lerp(1.,.41,fall);
return k*c*(scale+.075''')
scope={'__file__':str(work/'Editor/build_spots.py'),'__name__':'relight'}
exec(compile(code,'Grigny_Relight','exec'),scope)
src=site+'/Look/'
first=u.load_asset(src+'MI_grignyMat065')
tex=lib.get_material_instance_texture_parameter_value(first,'Albedo')
assert tex
m=scope['make_master'](site+'/Look','OPAQUE_Two_Albedo_Survey',{'doubleSided':True},{'Albedo':tex})
assert assets.save_loaded_asset(m,False)
u.log('[RedLineFPV] Rebuilt rim')
