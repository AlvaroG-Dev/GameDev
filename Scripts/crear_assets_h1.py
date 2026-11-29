# Crea los assets del hito H1: entrada del Desfase y el mapa greybox.
#
# Uso (con el editor cerrado o abierto, no modifica assets existentes salvo los que crea):
#   UnrealEditor-Cmd.exe "<ruta>\GameDev_MatrixGame.uproject" -run=pythonscript -script="<ruta>\Scripts\crear_assets_h1.py" -unattended -nosplash
# Requiere los plugins PythonScriptPlugin y EditorScriptingUtilities (se pueden activar solo para ejecutarlo).

import unreal

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary


def log(msg):
    unreal.log("[H1] " + msg)


def get_or_create(name, folder, cls, factory):
    path = folder + "/" + name
    if eal.does_asset_exist(path):
        log("Ya existe " + path)
        return eal.load_asset(path), False
    log("Creando " + path)
    return asset_tools.create_asset(name, folder, cls, factory), True


def make_key(name):
    key = unreal.Key()
    key.set_editor_property("key_name", name)
    return key


# --- Entrada del Desfase ---------------------------------------------------

ia, _ = get_or_create("IA_Desfase", "/Game/Input/Actions", unreal.InputAction, unreal.InputAction_Factory())
ia.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
ia.set_editor_property("action_description", "Desfase (tiempo bala): pulsar para activar o desactivar")
eal.save_loaded_asset(ia, only_if_is_dirty=False)

imc, imc_nuevo = get_or_create("IMC_Desfase", "/Game/Input", unreal.InputMappingContext, unreal.InputMappingContext_Factory())
if imc_nuevo:
    imc.map_key(ia, make_key("Q"))
    imc.map_key(ia, make_key("Gamepad_LeftShoulder"))
    eal.save_loaded_asset(imc, only_if_is_dirty=False)
log("Entrada del Desfase lista")

# --- Mapa greybox ----------------------------------------------------------

MAP_PATH = "/Game/Maps/L_Atarazanas_Greybox"
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

if eal.does_asset_exist(MAP_PATH):
    log("El mapa ya existe, se abre y se rehace su contenido")
    les.load_level(MAP_PATH)
    for actor in eas.get_all_level_actors():
        eas.destroy_actor(actor)
else:
    log("Creando mapa " + MAP_PATH)
    les.new_level(MAP_PATH, False)


def spawn(cls, loc=unreal.Vector(0, 0, 0), rot=unreal.Rotator(0, 0, 0), label=None):
    actor = eas.spawn_actor_from_class(cls, loc, rot)
    if label:
        actor.set_actor_label(label)
    return actor


gen_cls = unreal.load_class(None, "/Script/GameDev_MatrixGame.GreyboxCityGenerator")
gen = spawn(gen_cls, label="GreyboxCity")
gen.set_folder_path("Ciudad")
gen.regenerar()

start_loc = gen.get_punto_salida() + unreal.Vector(0, 0, 120)
spawn(unreal.PlayerStart, start_loc, unreal.Rotator(roll=0, pitch=0, yaw=90), "PlayerStart")

# Atardecer bajo: sol a ~7 grados sobre el horizonte, cálido.
sun = spawn(unreal.DirectionalLight, unreal.Vector(0, 0, 3000), unreal.Rotator(roll=0, pitch=-7, yaw=-130), "Sol_Atardecer")
sun.set_folder_path("Iluminacion")
sun_comp = sun.get_component_by_class(unreal.DirectionalLightComponent)
sun_comp.set_mobility(unreal.ComponentMobility.MOVABLE)
sun_comp.set_editor_property("atmosphere_sun_light", True)
sun_comp.set_editor_property("intensity", 8.0)
sun_comp.set_editor_property("light_color", unreal.Color(r=255, g=196, b=150, a=255))

sky = spawn(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0), label="SkyAtmosphere")
sky.set_folder_path("Iluminacion")

skylight = spawn(unreal.SkyLight, unreal.Vector(0, 0, 500), label="SkyLight")
skylight.set_folder_path("Iluminacion")
sl_comp = skylight.get_component_by_class(unreal.SkyLightComponent)
sl_comp.set_mobility(unreal.ComponentMobility.MOVABLE)
sl_comp.set_editor_property("real_time_capture", True)

fog = spawn(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0), label="Niebla")
fog.set_folder_path("Iluminacion")
fog_comp = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
fog_comp.set_editor_property("fog_density", 0.008)
fog_comp.set_editor_property("fog_height_falloff", 0.2)

ppv = spawn(unreal.PostProcessVolume, unreal.Vector(0, 0, 0), label="PostProceso_Global")
ppv.set_folder_path("Iluminacion")
ppv.set_editor_property("unbound", True)

les.save_current_level()
log("Mapa guardado: " + MAP_PATH)
