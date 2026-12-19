"""Native post-process pass. Run only against the isolated comparison copy."""
from pathlib import Path
import unreal as u
import unreal as ue

def member(t, needle):
    match=[getattr(t,k) for k in dir(t) if k.replace('_','').lower()==needle]
    if len(match)!=1:raise ValueError((needle,dir(t)))
    return match[0]
def edit(obj,**params):
    for k,v in params.items():
        obj.set_editor_property(k,v)
    return obj

def original_sky(assets,actors,lib):
    # Project a calibrated, infinite sky through the camera ray. This sphere
    # never collides. Its radiance is captured with the scene by the sky light.
    path='/Game/RedLineFPV/OpticsV5'
    name='M_Cloudlight'
    sky=(ue.load_asset(path+'/'+name) if assets.does_asset_exist(path+'/'+name) else
         ue.AssetToolsHelpers.get_asset_tools().create_asset(name,path,ue.Material,ue.MaterialFactoryNew()))
    lib.delete_all_material_expressions(sky)
    edit(sky,two_sided=True,shading_model=ue.MaterialShadingModel.MSM_UNLIT)
    try:sky.set_editor_property('is_sky',True)
    except Exception as ex:ue.log_warning(str(ex))
    def expr(kind,x,y,**props):
        return edit(lib.create_material_expression(sky,getattr(ue,'MaterialExpression'+kind),x,y),**props)
    def wire(a,b,target):
        assert lib.connect_material_expressions(a,'',b,target),target
    def code(arg,body,x):
        return expr('Custom',x,0,inputs=[edit(ue.CustomInput(),input_name=ue.Name(arg))],output_type=member(ue.CustomMaterialOutputType,'cmotfloat3'),code=body)
    ray=expr('CameraVectorWS',-1100,0)
    # Align the 38-degree solar elevation with the Grigny study's afternoon key.
    rot=code('FromPixel',"""
float3 d=-normalize(FromPixel);
float2 q=float2(d.x*.8899-d.y*.4561,d.x*.4561+d.y*.8899);
const float2 a=float2(.5851,-.811);
return float3(q.x*a.x-q.y*a.y,q.x*a.y+q.y*a.x,d.z);
""",-900)
    wire(ray,rot,'FromPixel')
    cube=ue.load_asset('/Game/RedLineFPV/PolySurface/kloofendal_38d_partly_cloudy_puresky_4k')
    assert cube
    sample=expr('TextureSampleParameterCube',-670,0,parameter_name='Clouds',texture=cube,sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    wire(rot,sample,'UVs')
    light=code('SkyRGB',"""
float3 hdr=max(SkyRGB.rgb,0.);
float y=dot(hdr,float3(.2126,.7152,.0722));
float3 col=lerp(y.xxx,hdr,.78);
return col*float3(.98,.995,1.015)*6430./(1.+y*.073);
""",-370)
    wire(sample,light,'SkyRGB')
    assert lib.connect_material_property(light,'',ue.MaterialProperty.MP_EMISSIVE_COLOR)
    issues=lib.recompile_material(sky)
    assert not issues,str(issues)
    assert assets.save_loaded_asset(sky,False)
    for obj in actors.get_all_level_actors():
        if obj.get_actor_label()=='Captured sky':assert actors.destroy_actor(obj)
        elif obj.get_actor_label()=='Cloud shelf':
            obj.get_component_by_class(ue.VolumetricCloudComponent).set_visibility(False)
    mesh=ue.load_asset('/Engine/BasicShapes/Sphere')
    assert mesh
    dome=actors.spawn_actor_from_class(ue.StaticMeshActor,ue.Vector(0,0,0),ue.Rotator())
    dome.set_actor_label('Captured sky')
    dome.set_folder_path('RedLineFPV/Daylight')
    dome.set_editor_property('tags',[ue.Name('RedLineFPVEnvironment')])
    comp=dome.get_component_by_class(ue.StaticMeshComponent)
    comp.set_mobility(ue.ComponentMobility.STATIC)
    comp.set_static_mesh(mesh)
    comp.set_material(0,sky)
    comp.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)
    comp.set_editor_property('cast_shadow',False)
    comp.set_editor_property('affect_distance_field_lighting',False)
    dome.set_actor_scale3d(ue.Vector(7550,7550,7550))
    for obj in actors.get_all_level_actors():
        if obj.get_actor_label()=='Sky fill':
            ambient=obj.get_component_by_class(ue.SkyLightComponent)
            ambient.set_intensity(1.61)
            ambient.recapture_sky()
    # Light through the surviving window and roof apertures. Short, diffuse
    # rectangular sources stand in for local indirect skylight under thick floors.
    for obj in actors.get_all_level_actors():
        label=obj.get_actor_label()
        if label.startswith('Window bounce '):assert actors.destroy_actor(obj)
        elif label=='Sun':
            key=obj.get_component_by_class(ue.DirectionalLightComponent)
            key.set_intensity(24600.)
            edit(key,temperature=6040.,light_source_angle=1.74,light_source_soft_angle=.26,indirect_lighting_intensity=1.27,contact_shadow_length=.044)
        elif label=='Low haze':
            fog=obj.get_component_by_class(ue.ExponentialHeightFogComponent)
            edit(fog,fog_density=.024,fog_height_falloff=.136,volumetric_fog_extinction_scale=.76,start_distance=1280.,volumetric_fog_scattering_distribution=.24)
    def position(x,y,z):return ue.Vector(-z*100.,x*100.,y*100.)
    def fill(index,start,target,power,size,spread,reach):
        a,b=position(*start),position(*target)
        actor=actors.spawn_actor_from_class(ue.RectLight,a,ue.MathLibrary.find_look_at_rotation(a,b))
        actor.set_actor_label('Window bounce '+str(index))
        actor.set_folder_path('RedLineFPV/Daylight')
        actor.set_editor_property('tags',[ue.Name('RedLineFPVEnvironment')])
        c=actor.get_component_by_class(ue.RectLightComponent)
        c.set_mobility(ue.ComponentMobility.MOVABLE)
        edit(c,source_width=size,source_height=spread,attenuation_radius=reach,
             use_temperature=True,temperature=7950.,cast_shadows=False,
             specular_scale=.035,indirect_lighting_intensity=.24,volumetric_scattering_intensity=.06)
        c.set_intensity(power)
    # Soft indirect light only, with the sun responsible for contact shadows.
    fill('pit',(0.,11.3,0.),(0.,0.,0.),8000.,1000.,1000.,2150.)
    fill('gantry',(-51.,8.5,0.),(-52.,0.,0.),4000.,840.,600.,1740.)
    fill('bridge',(93.,6.,-1.),(87.,0.,-1.),3150.,540.,580.,1320.)
    fill('shaft',(0.,11.,-90.),(0.,0.,-90.),5200.,480.,540.,1640.)
    ue.log('[RedLineFPV] 4K cloud dome bound')



def main():
    assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    assert levels.load_level('/Game/Spots/grigny')
    volume=next(a for a in actors.get_all_level_actors() if isinstance(a,u.PostProcessVolume) and a.get_actor_label()=='Flight exposure')
    lib=u.MaterialEditingLibrary
    path='/Game/RedLineFPV/OpticsV5'
    if not assets.does_directory_exist(path): assert assets.make_directory(path)
    material_path=path+'/M_GrignyLens'
    mat=(u.load_asset(material_path) if assets.does_asset_exist(material_path) else
        u.AssetToolsHelpers.get_asset_tools().create_asset('M_GrignyLens',path,u.Material,u.MaterialFactoryNew()))
    assert mat
    lib.delete_all_material_expressions(mat)
    edit(mat, material_domain=u.MaterialDomain.MD_POST_PROCESS,blendable_location=member(u.BlendableLocation,'blscenecoloraftertonemapping'))
    scene=lib.create_material_expression(mat,u.MaterialExpressionSceneTexture,-940,-60)
    edit(scene,scene_texture_id=member(u.SceneTextureId,'ppipostprocessinput0'))
    lens=lib.create_material_expression(mat,u.MaterialExpressionCustom,-420,-40)
    params=[edit(u.CustomInput(),input_name=u.Name(k)) for k in ('FrameRGB','LensMix','Fringe','Sensor','EdgeFalloff','Detail')]
    edit(lens,description='RedLine FPV digital camera',inputs=params,
         output_type=member(u.CustomMaterialOutputType,'cmotfloat3'),
         code=Path(__file__).with_name('lens.hlsl').read_text(encoding='utf-8-sig'))
    assert lib.connect_material_expressions(scene,'',lens,'FrameRGB')
    for j,(name,value) in enumerate([('LensMix',.53),('Fringe',.53),('Sensor',.021),('EdgeFalloff',.224),('Detail',.229)]):
        param=edit(lib.create_material_expression(mat,u.MaterialExpressionScalarParameter,-940,180+j*158),parameter_name=name,default_value=value)
        assert lib.connect_material_expressions(param,'',lens,name)
    assert lib.connect_material_property(lens,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    issues=lib.recompile_material(mat)
    assert not issues, str(issues)
    assert assets.save_loaded_asset(mat,False)
    original_sky(assets,actors,lib)
    settings=volume.get_editor_property('settings')
    for field,val in [('auto_exposure_speed_up',6.1),('auto_exposure_speed_down',4.4),('auto_exposure_bias',-.07),
                      ('auto_exposure_low_percent',58.),('auto_exposure_high_percent',84.),
                      ('local_exposure_highlight_contrast_scale',.55),('local_exposure_shadow_contrast_scale',.58),
                      ('vignette_intensity',.13),('bloom_intensity',.31),('auto_exposure_min_brightness',5.8),('local_exposure_detail_strength',1.12)]:
        settings.set_editor_property(field,val)
        settings.set_editor_property('override_'+field,True)
    if not assets.does_asset_exist(path+'/T_Meter'):
        task=edit(u.AssetImportTask(),filename=(Path(__file__).resolve().parents[1]/'Exchange/T_Meter.png').as_posix(),automated=True,destination_path=path,save=False)
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    meter=u.load_asset(path+'/T_Meter')
    assert meter
    edit(meter,srgb=False)
    assert assets.save_loaded_asset(meter,False)
    settings.set_editor_property('auto_exposure_meter_mask',meter)
    settings.set_editor_property('override_auto_exposure_meter_mask',True)
    mix=u.WeightedBlendable()
    edit(mix,weight=1.,object=mat)
    edit(settings,weighted_blendables=edit(u.WeightedBlendables(),array=[mix]))
    edit(volume,settings=settings)
    assert levels.save_current_level()
    u.log('[RedLineFPV] Saved Grigny FPV lens')
if __name__=='__main__':main()
