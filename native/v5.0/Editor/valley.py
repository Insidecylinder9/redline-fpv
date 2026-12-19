from pathlib import Path
import unreal as ue,runpy
levels=ue.get_editor_subsystem(ue.LevelEditorSubsystem)
assets=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
assert levels.load_level('/Game/Spots/grigny')
runpy.run_path(str(Path(__file__).with_name('outskirts.py')))['build']()
assert assets.save_directory('/Game/RedLineFPV/Locations/grigny/ValleyV5',True,True)
assert levels.save_current_level()
ue.log('[RedLineFPV] OUTSKIRTS SAVED')
