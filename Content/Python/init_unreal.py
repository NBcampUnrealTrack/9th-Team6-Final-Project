import unreal

if "-run=" not in unreal.SystemLibrary.get_command_line().lower():
    from isekai_meshy_editor import register_menu

    register_menu()
