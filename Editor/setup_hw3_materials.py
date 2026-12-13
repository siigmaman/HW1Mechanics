"""Author the HW3 materials and torch action in the UE 5.8 editor."""
import unreal as ue

assets = ue.EditorAssetLibrary
graph = ue.MaterialEditingLibrary


def asset(folder, name, cls, factory):
    path = folder + "/" + name
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    return ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, cls, factory)


def node(mat, cls, x, y, **properties):
    expr = graph.create_material_expression(mat, cls, x, y)
    for name, value in properties.items():
        expr.set_editor_property(name, value)
    return expr


def connect(source, target, pin):
    if not graph.connect_material_expressions(source, "", target, pin):
        raise RuntimeError("Could not connect " + target.get_name() + "." + pin)


def output(expr, prop):
    if not graph.connect_material_property(expr, "", prop):
        raise RuntimeError("Could not connect material output " + str(prop))


def material(name):
    mat = asset("/Game/HW3/Materials", name, ue.Material, ue.MaterialFactoryNew())
    mat.modify()
    graph.delete_all_material_expressions(mat)
    mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    return mat


ghost = material("M_Ghost")
ghost.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
ghost.set_editor_property("used_with_skeletal_mesh", True)
rim = node(ghost, ue.MaterialExpressionFresnel, -650, 0, exponent=2.2, base_reflect_fraction=0.28)
cold = node(ghost, ue.MaterialExpressionConstant3Vector, -960, -460,
            constant=ue.LinearColor(0.35, 3.2, 5.0, 1))
hot = node(ghost, ue.MaterialExpressionConstant3Vector, -960, -300,
           constant=ue.LinearColor(7.5, 1.15, 0.18, 1))
damage = node(ghost, ue.MaterialExpressionScalarParameter, -960, -140,
              parameter_name="Damage", default_value=0.0)
tint = node(ghost, ue.MaterialExpressionLinearInterpolate, -650, -300)
connect(cold, tint, "A")
connect(hot, tint, "B")
connect(damage, tint, "Alpha")
glow = node(ghost, ue.MaterialExpressionMultiply, -340, -240)
connect(tint, glow, "A")
connect(rim, glow, "B")
output(glow, ue.MaterialProperty.MP_EMISSIVE_COLOR)

position = node(ghost, ue.MaterialExpressionLocalPosition, -1180, 230)
noise = node(ghost, ue.MaterialExpressionNoise, -940, 230, scale=0.052,
             levels=2, output_min=0.0, output_max=1.0)
connect(position, noise, "")
dissolve = node(ghost, ue.MaterialExpressionScalarParameter, -940, 480,
                parameter_name="Dissolve", default_value=0.0)
mask = node(ghost, ue.MaterialExpressionStep, -640, 280)
connect(dissolve, mask, "Y")
connect(noise, mask, "X")
opacity = node(ghost, ue.MaterialExpressionMultiply, -340, 90)
connect(rim, opacity, "A")
connect(mask, opacity, "B")
output(opacity, ue.MaterialProperty.MP_OPACITY)

ember = material("M_Ember")
tint = node(ember, ue.MaterialExpressionConstant3Vector, -650, -120,
            constant=ue.LinearColor(1.0, 0.205, 0.026, 1))
strength = node(ember, ue.MaterialExpressionScalarParameter, -650, 100,
                parameter_name="Glow", default_value=10.0)
emission = node(ember, ue.MaterialExpressionMultiply, -350, 0)
connect(tint, emission, "A")
connect(strength, emission, "B")
output(emission, ue.MaterialProperty.MP_EMISSIVE_COLOR)

for mat in (ghost, ember):
    graph.recompile_material(mat)
    if not assets.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Could not save " + mat.get_path_name())

action = asset("/Game/Input/Actions", "IA_Torch", ue.InputAction, ue.InputAction_Factory())
context = assets.load_asset("/Game/Input/IMC_Default")
key = ue.Key()
key.set_editor_property("key_name", ue.Name("F"))
if not any(m.action == action and m.key == key for m in context.mappings):
    context.modify()
    context.map_key(action, key)
for obj in (action, context):
    if not assets.save_loaded_asset(obj, only_if_is_dirty=False):
        raise RuntimeError("Could not save " + obj.get_path_name())
ue.log("HW3_MATERIALS_AND_INPUT_SAVED")
