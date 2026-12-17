"""Native post-process pass. Run only against the isolated comparison copy."""
from pathlib import Path
import unreal as u

def member(t, needle):
    match=[getattr(t,k) for k in dir(t) if k.replace('_','').lower()==needle]
    if len(match)!=1:raise ValueError((needle,dir(t)))
    return match[0]
def edit(obj,**params):
    for k,v in params.items():
        obj.set_editor_property(k,v)
    return obj

def main():
    assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    assert levels.load_level('/Game/Spots/grigny')
    volume=next(a for a in actors.get_all_level_actors() if isinstance(a,u.PostProcessVolume) and a.get_actor_label()=='Flight exposure')
    lib=u.MaterialEditingLibrary
    path='/Game/RedLineFPV/Optics'
    if not assets.does_directory_exist(path): assert assets.make_directory(path)
    material_path=path+'/M_RedLineDigital'
    mat=(u.load_asset(material_path) if assets.does_asset_exist(material_path) else
        u.AssetToolsHelpers.get_asset_tools().create_asset('M_RedLineDigital',path,u.Material,u.MaterialFactoryNew()))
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
    for j,(name,value) in enumerate([('LensMix',.56),('Fringe',.19),('Sensor',.008),('EdgeFalloff',.155),('Detail',.065)]):
        param=edit(lib.create_material_expression(mat,u.MaterialExpressionScalarParameter,-940,180+j*158),parameter_name=name,default_value=value)
        assert lib.connect_material_expressions(param,'',lens,name)
    assert lib.connect_material_property(lens,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    issues=lib.recompile_material(mat)
    assert not issues, str(issues)
    assert assets.save_loaded_asset(mat,False)
    settings=volume.get_editor_property('settings')
    for field,val in [('auto_exposure_speed_up',4.3),('auto_exposure_speed_down',2.6),('auto_exposure_bias',-.22),
                      ('auto_exposure_low_percent',58.),('auto_exposure_high_percent',83.),
                      ('local_exposure_highlight_contrast_scale',.62),('local_exposure_shadow_contrast_scale',.66),
                      ('vignette_intensity',.08),('bloom_intensity',.175)]:
        settings.set_editor_property(field,val)
        settings.set_editor_property('override_'+field,True)
    mix=u.WeightedBlendable()
    edit(mix,weight=1.,object=mat)
    edit(settings,weighted_blendables=edit(u.WeightedBlendables(),array=[mix]))
    edit(volume,settings=settings)
    assert levels.save_current_level()
    u.log('[RedLineFPV] Saved Grigny FPV lens')
if __name__=='__main__':main()
