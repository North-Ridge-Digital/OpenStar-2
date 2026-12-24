# Opens a scene in the scene editor the way the Scene database does (pool_manager.itk edit_entry: `$editor_stack open $pool_editor(SCENE) <location>`,
# which for the scene editor is `open SCENE_EDIT <location>`). Sourced through --eval-file after startup.itk finished.
# The scene location comes from the environment variable ARTIST_OPEN_SCENE ("SCENE*domestic/Foo").
global objects
set location $env(ARTIST_OPEN_SCENE)
# ARTIST_STUB=1: from here on the engine answers every GUI command it does not reconstruct with 0 (bring-up aid: lists the whole command sequence of the open)
if {[info exists env(ARTIST_STUB)]} {set env(VIDELICET_GUI_STUB_PENDING) 1}
set stack [$objects(app_control) get_editor_stack SCENE]
artist_log "open_scene: stack=$stack location=$location"
set result [$stack open SCENE_EDIT $location]
artist_log "open_scene: open returned <$result>"
update
