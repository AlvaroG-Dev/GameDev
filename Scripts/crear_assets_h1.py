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

# --- Entrada de la capa Código (en el mismo IMC_Desfase) ---------------------

ia_capa, ia_capa_nueva = get_or_create("IA_CapaCodigo", "/Game/Input/Actions", unreal.InputAction, unreal.InputAction_Factory())
ia_capa.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
ia_capa.set_editor_property("action_description", "Capa Codigo: pulsar para entrar o salir")
eal.save_loaded_asset(ia_capa, only_if_is_dirty=False)
if ia_capa_nueva or imc_nuevo:
    imc.map_key(ia_capa, make_key("E"))
    imc.map_key(ia_capa, make_key("Gamepad_RightShoulder"))
    eal.save_loaded_asset(imc, only_if_is_dirty=False)
log("Entrada de la capa Codigo lista")

# --- Entrada del hackeo (H2) -------------------------------------------------

ia_hack, ia_hack_nueva = get_or_create("IA_Hackeo", "/Game/Input/Actions", unreal.InputAction, unreal.InputAction_Factory())
ia_hack.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
ia_hack.set_editor_property("action_description", "Hackeo: mantener para abrir la rueda, soltar para confirmar")
eal.save_loaded_asset(ia_hack, only_if_is_dirty=False)
if ia_hack_nueva or imc_nuevo:
    imc.map_key(ia_hack, make_key("RightMouseButton"))
    imc.map_key(ia_hack, make_key("Gamepad_LeftTrigger"))
    eal.save_loaded_asset(imc, only_if_is_dirty=False)
log("Entrada del hackeo lista")

# --- Interacción normal con F (H2) ------------------------------------------

ia_int, ia_int_nueva = get_or_create("IA_Interactuar", "/Game/Input/Actions", unreal.InputAction, unreal.InputAction_Factory())
ia_int.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
ia_int.set_editor_property("action_description", "Interactuar: abrir, coger, entrar")
eal.save_loaded_asset(ia_int, only_if_is_dirty=False)
if ia_int_nueva or imc_nuevo:
    imc.map_key(ia_int, make_key("F"))
    imc.map_key(ia_int, make_key("Gamepad_FaceButton_Left"))
    eal.save_loaded_asset(imc, only_if_is_dirty=False)
log("Entrada de interaccion lista")

# --- Materiales de los objetos hackeables (H2) -------------------------------

mel_obj = unreal.MaterialEditingLibrary


def material_simple(nombre, color, translucido=False, opacidad=1.0):
    ruta = "/Game/Hackeo/Materiales/" + nombre
    if eal.does_asset_exist(ruta):
        return
    m = asset_tools.create_asset(nombre, "/Game/Hackeo/Materiales", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    if translucido:
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    c = mel_obj.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, 0)
    c.set_editor_property("constant", color)
    mel_obj.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if translucido:
        o = mel_obj.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 200)
        o.set_editor_property("r", opacidad)
        mel_obj.connect_material_property(o, "", unreal.MaterialProperty.MP_OPACITY)
    mel_obj.recompile_material(m)
    eal.save_loaded_asset(m, only_if_is_dirty=False)
    log("Material " + ruta)


material_simple("M_HackFantasma", unreal.LinearColor(1.5, 0.0, 1.3, 1.0), translucido=True, opacidad=0.25)
material_simple("M_HackCongelado", unreal.LinearColor(0.0, 1.2, 1.5, 1.0))
material_simple("M_HackChispa", unreal.LinearColor(20.0, 9.0, 2.0, 1.0))
material_simple("M_HackBloqueo", unreal.LinearColor(3.0, 0.1, 0.1, 1.0))
material_simple("M_HackLuz", unreal.LinearColor(12.0, 8.0, 4.0, 1.0))

# --- Material de post-proceso de la capa Código ----------------------------

HLSL_CAPA = r"""
float2 uv = GetDefaultSceneTextureUV(Parameters, 14);
float2 px = View.BufferSizeAndInvSize.zw;
float tr = saturate(Transicion);
float g = saturate(Glitch);
float tt = floor(Tiempo * 24.0);

// Glitch: bandas horizontales desplazadas y aberracion cromatica
float banda = floor(uv.y * 48.0);
float rnd = frac(sin(banda * 12.9898 + tt * 78.233) * 43758.5453);
float desp = (rnd - 0.5) * 0.08 * g * step(0.5, rnd);
float2 uvg = uv + float2(desp, 0.0);
float ca = 0.006 * g;
float3 escena;
escena.r = SceneTextureLookup(uvg + float2(ca, 0.0), 14, false).r;
escena.g = SceneTextureLookup(uvg, 14, false).g;
escena.b = SceneTextureLookup(uvg - float2(ca, 0.0), 14, false).b;

// Bordes por profundidad y normales
float d0 = SceneTextureLookup(uvg, 1, false).r;
float3 n0 = SceneTextureLookup(uvg, 8, false).rgb;
float ed = 0.0;
float en = 0.0;
float2 offs[4] = { float2(1, 0), float2(-1, 0), float2(0, 1), float2(0, -1) };
for (int i = 0; i < 4; i++)
{
    float2 uvo = uvg + offs[i] * px * Grosor;
    float d = SceneTextureLookup(uvo, 1, false).r;
    float3 n = SceneTextureLookup(uvo, 8, false).rgb;
    ed += abs(d - d0);
    en += 1.0 - saturate(dot(n, n0));
}
float borde = max(step(UmbralProfundidad * d0, ed), step(UmbralNormal, en));
borde *= lerp(0.2, 1.0, saturate(1.0 - d0 / DistanciaMax));
if (d0 > 500000.0) { borde = 0.0; }

// Capa: gris pizarra con un poco de la luminancia de la escena y lineas de escaneo
float lum = dot(escena, float3(0.299, 0.587, 0.114));
float3 capa = ColorFondo.rgb + lum * 0.10;
float scan = step(0.5, frac(uv.y * View.BufferSizeAndInvSize.y * 0.25));
capa += ColorBorde.rgb * 0.025 * scan;

// Hackeables (stencil 1 normal, 2 apuntado, 3 glitch): relleno y bordes en magenta
float s = Stencil.r;
float hack = (s > 0.5 && s < 3.5) ? 1.0 : 0.0;
float apunt = (abs(s - 2.0) < 0.5) ? 1.0 : 0.0;
float glo = (abs(s - 3.0) < 0.5) ? 1.0 : 0.0;
float pulso = 0.5 + 0.5 * sin(Tiempo * 10.0);
capa = lerp(capa, ColorHackeable.rgb * (0.30 + 0.45 * apunt * pulso) + capa * 0.5, hack);
float3 colBorde = lerp(ColorBorde.rgb, ColorHackeable.rgb * (1.0 + 0.8 * apunt), hack);
capa = lerp(capa, colBorde * IntensidadBorde, saturate(borde));
// Glitch sobre el objeto hackeado
float rObj = frac(sin(floor(uv.y * 90.0) * 17.31 + tt * 3.7) * 9137.13);
capa = lerp(capa, lerp(float3(1.0, 1.0, 1.0), ColorBorde.rgb, step(0.5, rObj)), glo * step(0.35, rObj));

float3 res = lerp(escena, capa, tr);
// Destellos del glitch
res += g * step(0.92, rnd) * lerp(ColorBorde.rgb, ColorHackeable.rgb, step(0.96, rnd)) * 0.6;
return res;
"""

MAT_PATH = "/Game/PostProcess/M_PP_CapaCodigo"
mel = unreal.MaterialEditingLibrary
if eal.does_asset_exist(MAT_PATH):
    eal.delete_asset(MAT_PATH)
mat = asset_tools.create_asset("M_PP_CapaCodigo", "/Game/PostProcess", unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
mat.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)

custom = mel.create_material_expression(mat, unreal.MaterialExpressionCustom, -300, 0)
custom.set_editor_property("code", HLSL_CAPA)
custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
custom.set_editor_property("description", "CapaCodigo")

nombres = ["Stencil", "Transicion", "Glitch", "Tiempo", "ColorFondo", "ColorBorde", "ColorHackeable",
           "Grosor", "UmbralProfundidad", "UmbralNormal", "DistanciaMax", "IntensidadBorde",
           "SC", "SD", "SN"]
entradas = []
for nombre in nombres:
    ci = unreal.CustomInput()
    ci.set_editor_property("input_name", nombre)
    entradas.append(ci)
custom.set_editor_property("inputs", entradas)


def scene_tex(tex_id, y):
    node = mel.create_material_expression(mat, unreal.MaterialExpressionSceneTexture, -800, y)
    node.set_editor_property("scene_texture_id", tex_id)
    return node


def escalar(nombre, valor, y):
    node = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -800, y)
    node.set_editor_property("parameter_name", nombre)
    node.set_editor_property("default_value", valor)
    return node


def color(nombre, valor, y):
    node = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -800, y)
    node.set_editor_property("parameter_name", nombre)
    node.set_editor_property("default_value", valor)
    return node


conexiones = [
    (scene_tex(unreal.SceneTextureId.PPI_CUSTOM_STENCIL, -600), "Color", "Stencil"),
    (escalar("Transicion", 1.0, -450), "", "Transicion"),
    (escalar("Glitch", 0.0, -380), "", "Glitch"),
    (escalar("Tiempo", 0.0, -310), "", "Tiempo"),
    (color("ColorFondo", unreal.LinearColor(0.085, 0.10, 0.12, 1.0), -240), "", "ColorFondo"),
    (color("ColorBorde", unreal.LinearColor(0.0, 0.95, 1.0, 1.0), -60), "", "ColorBorde"),
    (color("ColorHackeable", unreal.LinearColor(1.0, 0.0, 0.85, 1.0), 120), "", "ColorHackeable"),
    (escalar("Grosor", 1.5, 300), "", "Grosor"),
    (escalar("UmbralProfundidad", 0.12, 370), "", "UmbralProfundidad"),
    (escalar("UmbralNormal", 0.6, 440), "", "UmbralNormal"),
    (escalar("DistanciaMax", 15000.0, 510), "", "DistanciaMax"),
    (escalar("IntensidadBorde", 1.6, 580), "", "IntensidadBorde"),
    # Solo para que el material enlace estas texturas de escena (se leen con SceneTextureLookup)
    (scene_tex(unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0, 700), "Color", "SC"),
    (scene_tex(unreal.SceneTextureId.PPI_SCENE_DEPTH, 820), "Color", "SD"),
    (scene_tex(unreal.SceneTextureId.PPI_WORLD_NORMAL, 940), "Color", "SN"),
]
for nodo, salida, entrada in conexiones:
    if not mel.connect_material_expressions(nodo, salida, custom, entrada):
        unreal.log_error("[H1] No se pudo conectar " + entrada)

mel.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(mat)
eal.save_loaded_asset(mat, only_if_is_dirty=False)
log("Material de la capa Codigo listo: " + MAT_PATH)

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
spawn(unreal.PlayerStart, start_loc, unreal.Rotator(roll=0, pitch=0, yaw=-90), "PlayerStart")

# Zona de pruebas junto a la salida: bloques para escalar (1,6 m y 2,1 m) y un hackeable.
cubo = eal.load_asset("/Engine/BasicShapes/Cube")
base = gen.get_punto_salida()


def bloque(label, offset, size, hackeable=False):
    a = spawn(unreal.StaticMeshActor, base + offset + unreal.Vector(0, 0, size.z * 0.5), label=label)
    a.set_folder_path("Pruebas")
    smc = a.static_mesh_component
    smc.set_static_mesh(cubo)
    a.set_actor_scale3d(unreal.Vector(size.x / 100.0, size.y / 100.0, size.z / 100.0))
    if hackeable:
        smc.set_render_custom_depth(True)
        smc.set_custom_depth_stencil_value(1)
    return a


bloque("Prueba_Escalada_160", unreal.Vector(0, 500, 0), unreal.Vector(300, 200, 160))
bloque("Prueba_Escalada_260", unreal.Vector(0, 750, 0), unreal.Vector(300, 300, 260))
bloque("Prueba_Escalada_210", unreal.Vector(-450, 500, 0), unreal.Vector(250, 250, 210))

# Mini golpe (H2): tienda en el tramo de calle al -Y de la salida (el generador lo deja despejado).
# Ruta A: anular la cámara trasera y abrir la puerta de servicio.
# Ruta B: subir con la carga de la grúa al tejado y bajar por la trampilla.


def hackeable(clase, label, offset, yaw=0.0, props=None):
    cls = unreal.load_class(None, "/Script/GameDev_MatrixGame." + clase)
    a = spawn(cls, base + offset, unreal.Rotator(roll=0, pitch=0, yaw=yaw), label)
    a.set_folder_path("Golpe")
    for k, v in (props or {}).items():
        a.set_editor_property(k, v)
    return a


def caja(label, centro_xy, z0, size):
    """Caja con la base en z0 (relativo a la salida)."""
    return bloque(label, unreal.Vector(centro_xy[0], centro_xy[1], z0), size)


# Tienda: x -500..500, y -2600..-1800, 4 m de alto, muros de 20 cm.
caja("Tienda_Frente_Izq", (-325, -1810), 0, unreal.Vector(350, 20, 400))
caja("Tienda_Frente_Der", (325, -1810), 0, unreal.Vector(350, 20, 400))
caja("Tienda_Frente_Dintel", (0, -1810), 280, unreal.Vector(300, 20, 120))
caja("Tienda_Fondo_Izq", (-405, -2590), 0, unreal.Vector(190, 20, 400))
caja("Tienda_Fondo_Der", (155, -2590), 0, unreal.Vector(690, 20, 400))
caja("Tienda_Fondo_Dintel", (-250, -2590), 240, unreal.Vector(120, 20, 160))
caja("Tienda_Lado_Izq", (-490, -2200), 0, unreal.Vector(20, 800, 400))
caja("Tienda_Lado_Der", (490, -2200), 0, unreal.Vector(20, 800, 400))
# Tejado (400-420) con un hueco de 140 x 140 para la trampilla en (-300, -2300).
caja("Tienda_Tejado_A", (0, -2485), 400, unreal.Vector(1000, 230, 20))
caja("Tienda_Tejado_B", (0, -2015), 400, unreal.Vector(1000, 430, 20))
caja("Tienda_Tejado_C", (-435, -2300), 400, unreal.Vector(130, 140, 20))
caja("Tienda_Tejado_D", (135, -2300), 400, unreal.Vector(730, 140, 20))
caja("Tienda_Mostrador", (0, -2350), 0, unreal.Vector(220, 60, 100))
hackeable("Trampilla", "Tienda_Trampilla", unreal.Vector(-300, -2300, 420))
hackeable("BolsaDinero", "Tienda_Botin", unreal.Vector(0, -2350, 100))
hackeable("PuertaHackeable", "Tienda_Persiana", unreal.Vector(0, -1800, 0), 90.0,
          {"tipo": unreal.TipoPuerta.PERSIANA, "ancho": 300.0, "alto": 280.0, "cerrada_con_llave": True, "alarma_al_abrir": True})
hackeable("PuertaHackeable", "Tienda_PuertaServicio", unreal.Vector(-250, -2600, 0), -90.0,
          {"tipo": unreal.TipoPuerta.PUERTA, "ancho": 120.0, "alto": 240.0, "cerrada_con_llave": True})
hackeable("CajeroHackeable", "Tienda_Cajero", unreal.Vector(350, -1800, 0), 90.0)

# Cámaras: una en el callejón trasero (vigila la puerta de servicio) y otra en la fachada (vigila el cajero).
caja("Poste_CamaraTrasera", (700, -2650), 0, unreal.Vector(20, 20, 330))
hackeable("CamaraSeguridad", "Camara_Callejon", unreal.Vector(700, -2650, 340), 177.0)
caja("Poste_CamaraFrente", (-650, -1650), 0, unreal.Vector(20, 20, 330))
hackeable("CamaraSeguridad", "Camara_Fachada", unreal.Vector(-650, -1650, 340), -8.0)

# Grúa de obra: la carga empieza abajo en (800, -700); Girar la lleva sobre el tejado.
hackeable("GruaObra", "Grua_Obra", unreal.Vector(800, -1900, 0), 90.0)

# Coche aparcado mirando hacia la valla del callejón oeste (Soltar freno la rompe).
hackeable("CocheAparcado", "Coche_Aparcado", unreal.Vector(-650, -1100, 55), -90.0)
for i, x in enumerate((-650, -950, -1150)):
    hackeable("BarreraLigera", "Valla_Oeste_%d" % i, unreal.Vector(x, -1750, 0), 90.0)

# Contenedor suelto para probar Lanzar y Congelar.
hackeable("ContenedorHackeable", "Contenedor_Suelto", unreal.Vector(450, -450, 129.5), 0.0)

# Punto de recogida a ~80 m y la misión.
hackeable("PuntoRecogida", "Punto_Recogida", unreal.Vector(0, -9800, 200))
objetivos = []
for id_, texto in (("Botin", "Saca el dinero de la caja de la tienda"), ("Recogida", "Llega al punto de recogida")):
    o = unreal.ObjetivoGolpe()
    o.set_editor_property("id", id_)
    o.set_editor_property("texto", texto)
    objetivos.append(o)
hackeable("MisionGolpe", "Mision_Tienda", unreal.Vector(0, 0, 300), 0.0,
          {"titulo": "Golpe a la tienda", "objetivos": objetivos})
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
