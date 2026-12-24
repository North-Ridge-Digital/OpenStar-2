# bring-up scenario 2: open a scene, look at the tree and take a screenshot. (Not a test: it only looks.)
set location $env(ARTIST_OPEN_SCENE)
set stack [$objects(app_control) get_editor_stack SCENE]
set result [$stack open SCENE_EDIT $location]
drv_log "open returned <$result>"
drv_wait 1000
set tree [drv_obj TREE_EDITOR]
set hlist [drv_var $tree TREE_EDITOR tree_hlist]
drv_log "entries: [$hlist info children]"
drv_shot explore2_open
drv_finish
