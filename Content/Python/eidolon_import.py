"""Brings the files in Art/ into Unreal as /Game/Eidolon. Run by update.ps1 when they change; nothing here needs clicking.
What happened is written to Saved/EidolonImport.txt."""
import os
import traceback
import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'Art')
RESULT = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'Saved', 'EidolonImport.txt')
HEROES = {'Warrior': ('IronSword',), 'Paladin': ('IronHammer', 'WoodShield'),
          'Priest': ('PlainStaff',), 'Mage': ('CrookedStaff',), 'Druid': ('GnarledStaff',), 'Ranger': ('WoodArrow', 'Longbow', 'BowString'),
          'Warden': ('Cleaver',), 'Guard': ('GuardSword', 'GuardShield')}  # what each one carries
INTO = HERO = ''


def hero(name):
    """The hero whose files come next."""
    global INTO, HERO
    HERO, INTO = name, '/Game/Eidolon/' + name


def bring(name, options=None):
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', os.path.join(ART, HERO, name))
    task.set_editor_property('destination_path', INTO)
    task.set_editor_property('destination_name', name.rsplit('.', 1)[0])
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', True)
    if options:
        task.set_editor_property('options', options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset = unreal.load_asset(INTO + '/' + name.rsplit('.', 1)[0])
    if not asset:
        raise RuntimeError('Unreal did not import ' + name)
    return asset


def fbx(skeletal, painted=False):
    ui = unreal.FbxImportUI()
    ui.set_editor_property('automated_import_should_detect_type', False)
    ui.set_editor_property('import_mesh', True)
    ui.set_editor_property('import_as_skeletal', skeletal)
    ui.set_editor_property('mesh_type_to_import', unreal.FBXImportType.FBXIT_SKELETAL_MESH if skeletal else unreal.FBXImportType.FBXIT_STATIC_MESH)
    ui.set_editor_property('import_animations', False)
    ui.set_editor_property('import_materials', False)
    ui.set_editor_property('import_textures', False)
    if skeletal:
        ui.set_editor_property('create_physics_asset', False)
    data = ui.get_editor_property('skeletal_mesh_import_data' if skeletal else 'static_mesh_import_data')
    data.set_editor_property('normal_import_method', unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    if not skeletal:
        data.set_editor_property('combine_meshes', True)
        data.set_editor_property('auto_generate_collision', False)
        if painted:
            data.set_editor_property('vertex_color_import_option', unreal.VertexColorImportOption.REPLACE)
            data.set_editor_property('generate_lightmap_u_vs', False)
    return ui


def material(name, build):
    """Made once. Delete the material in the Content Browser to have it made again."""
    if unreal.EditorAssetLibrary.does_asset_exist(INTO + '/' + name):
        return
    made = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, INTO, unreal.Material, unreal.MaterialFactoryNew())
    build(made)
    unreal.MaterialEditingLibrary.recompile_material(made)
    unreal.EditorAssetLibrary.save_loaded_asset(made)


def skin(colour, normal, surface):
    lib, prop, kind = unreal.MaterialEditingLibrary, unreal.MaterialProperty, unreal.MaterialSamplerType

    def build(made):
        made.set_editor_property('used_with_skeletal_mesh', True)

        def sample(texture, y, sampler):
            node = lib.create_material_expression(made, unreal.MaterialExpressionTextureSample, -400, y)
            node.set_editor_property('texture', texture)
            node.set_editor_property('sampler_type', sampler)
            return node
        lib.connect_material_property(sample(colour, -300, kind.SAMPLERTYPE_COLOR), 'RGB', prop.MP_BASE_COLOR)
        lib.connect_material_property(sample(normal, 300, kind.SAMPLERTYPE_NORMAL), 'RGB', prop.MP_NORMAL)
        packed = sample(surface, 0, kind.SAMPLERTYPE_MASKS)
        lib.connect_material_property(packed, 'G', prop.MP_ROUGHNESS)
        lib.connect_material_property(packed, 'B', prop.MP_METALLIC)
    return build


def plain(colour, metal, rough):
    lib, prop = unreal.MaterialEditingLibrary, unreal.MaterialProperty

    def build(made):
        node = lib.create_material_expression(made, unreal.MaterialExpressionConstant3Vector, -400, -200)
        node.set_editor_property('constant', unreal.LinearColor(colour[0], colour[1], colour[2], 1.0))
        lib.connect_material_property(node, '', prop.MP_BASE_COLOR)
        for value, y, where in ((metal, 0, prop.MP_METALLIC), (rough, 200, prop.MP_ROUGHNESS)):
            node = lib.create_material_expression(made, unreal.MaterialExpressionConstant, -400, y)
            node.set_editor_property('r', value)
            lib.connect_material_property(node, '', where)
    return build


def pictures(name):
    """The three textures of a character, or of a weapon painted like one."""
    packing = unreal.TextureCompressionSettings
    colour = bring(name + 'Colour.jpg')
    normal = bring(name + 'Normal.png')
    normal.set_editor_property('srgb', False)
    normal.set_editor_property('compression_settings', packing.TC_NORMALMAP)
    normal.set_editor_property('flip_green_channel', True)  # the model's normals point the other way up from Unreal's
    surface = bring(name + 'Surface.png')
    surface.set_editor_property('srgb', False)
    surface.set_editor_property('compression_settings', packing.TC_MASKS)
    for texture in (normal, surface):
        unreal.EditorAssetLibrary.save_loaded_asset(texture)
    return colour, normal, surface


def dress(name, carried):
    hero(name)
    looks = pictures(name)
    painted = [one for one in carried if os.path.exists(os.path.join(ART, name, one + 'Colour.jpg'))]
    # Unreal puts the skeleton in a file of its own, and saving the mesh does not save it.
    skeleton = bring(name + '.fbx', fbx(True)).get_editor_property('skeleton')
    if not skeleton:
        raise RuntimeError('Unreal imported the ' + name + ' without a skeleton')
    unreal.EditorAssetLibrary.save_loaded_asset(skeleton, False)
    for thing in carried:
        bring(thing + '.fbx', fbx(False))
    material('M_' + name, skin(*looks))
    for thing in painted:
        material('M_' + thing, skin(*pictures(thing)))
    material('M_Iron', plain((.23, .235, .245), 1.0, .48))
    material('M_Leather', plain((.055, .033, .021), 0.0, .8))
    material('M_Wood', plain((.16, .085, .042), 0.0, .7))

    folder = os.path.join(os.path.dirname(ART), 'Content', 'Eidolon', name)
    wanted = [name, name + '_Skeleton', name + 'Colour', name + 'Normal', name + 'Surface', 'M_' + name, 'M_Iron', 'M_Leather', 'M_Wood'] + list(carried)
    wanted += [part for one in painted for part in (one + 'Colour', one + 'Normal', one + 'Surface', 'M_' + one)]
    lost = [one for one in wanted if not os.path.exists(os.path.join(folder, one + '.uasset'))]
    if lost:
        raise RuntimeError('These were imported but not saved: ' + ', '.join(lost))


def castle_look(slot, colour=None, normal=None, surface=None):
    """Stone, wood and cloth tinted by the colour painted on the mesh. Its root was stored, so it is squared here."""
    lib, prop, kind = unreal.MaterialEditingLibrary, unreal.MaterialProperty, unreal.MaterialSamplerType

    def build(made):
        def node(what, x, y):
            return lib.create_material_expression(made, what, x, y)

        def number(value, x, y):
            one = node(unreal.MaterialExpressionConstant, x, y)
            one.set_editor_property('r', value)
            return one

        def times(a, b, x, y):
            one = node(unreal.MaterialExpressionMultiply, x, y)
            lib.connect_material_expressions(a[0], a[1], one, 'A')
            lib.connect_material_expressions(b[0], b[1], one, 'B')
            return one, ''

        if slot in ('Roof', 'Leaf'):
            made.set_editor_property('two_sided', True)
        if slot == 'Leaf':
            made.set_editor_property('used_with_instanced_static_meshes', True)
        if slot in ('Timber', 'Stuff'):
            made.set_editor_property('used_with_instanced_static_meshes', True)
        if slot == 'Water':
            tint = node(unreal.MaterialExpressionConstant3Vector, -400, -200)
            tint.set_editor_property('constant', unreal.LinearColor(.02, .06, .07, 1.0))
            lib.connect_material_property(tint, '', prop.MP_BASE_COLOR)
            lib.connect_material_property(number(.06, -400, 0), '', prop.MP_ROUGHNESS)
            return
        paint = node(unreal.MaterialExpressionVertexColor, -900, -300), ''
        paint = times(paint, paint, -700, -300)
        if slot == 'Glow':
            made.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
            glow = times(paint, (number(5.0, -700, -100), ''), -450, -300)
            lib.connect_material_property(glow[0], glow[1], prop.MP_EMISSIVE_COLOR)
            return

        def sample(texture, y, sampler):
            one = node(unreal.MaterialExpressionTextureSample, -900, y)
            one.set_editor_property('texture', texture)
            one.set_editor_property('sampler_type', sampler)
            return one
        # The textures under painted things are grey, half as bright as white.
        strength = 3.4 if slot in ('Ground', 'Leaf') else 2.2 if slot in PAINTED else 1.0
        base = times(times((sample(colour, 0, kind.SAMPLERTYPE_COLOR), 'RGB'), paint, -450, -200), (number(strength, -450, 0), ''), -250, -200)
        lib.connect_material_property(base[0], base[1], prop.MP_BASE_COLOR)
        lib.connect_material_property(sample(normal, 300, kind.SAMPLERTYPE_NORMAL), 'RGB', prop.MP_NORMAL)
        packed = sample(surface, 600, kind.SAMPLERTYPE_MASKS)
        lib.connect_material_property(packed, 'R', prop.MP_AMBIENT_OCCLUSION)
        lib.connect_material_property(packed, 'G', prop.MP_ROUGHNESS)
        lib.connect_material_property(packed, 'B', prop.MP_METALLIC)
    return build


PAINTED = ('Stuff', 'Gold', 'Iron', 'Timber', 'Leaf', 'Rock', 'Marble', 'Cloth', 'Ground')


def castle():
    """The castle: its textures, a material for each, and the pieces it is built from. Made by Art/Tools/castle.py."""
    hero('Castle')
    packing = unreal.TextureCompressionSettings
    files = sorted(os.listdir(os.path.join(ART, 'Castle')))
    wanted = []
    for slot in [one[:-len('Colour.jpg')] for one in files if one.endswith('Colour.jpg')]:
        colour, normal, surface = bring(slot + 'Colour.jpg'), bring(slot + 'Normal.jpg'), bring(slot + 'Surface.jpg')
        for texture, how in ((normal, packing.TC_NORMALMAP), (surface, packing.TC_MASKS)):
            texture.set_editor_property('srgb', False)
            texture.set_editor_property('compression_settings', how)
            unreal.EditorAssetLibrary.save_loaded_asset(texture)
        material('M_' + slot, castle_look(slot, colour, normal, surface))
        wanted += [slot + 'Colour', slot + 'Normal', slot + 'Surface', 'M_' + slot]
    for slot in ('Glow', 'Water'):
        material('M_' + slot, castle_look(slot))
        wanted.append('M_' + slot)
    for piece in [one for one in files if one.endswith('.fbx')]:
        bring(piece, fbx(False, True))
        wanted.append(piece[:-4])
    folder = os.path.join(os.path.dirname(ART), 'Content', 'Eidolon', 'Castle')
    lost = [one for one in wanted if not os.path.exists(os.path.join(folder, one + '.uasset'))]
    if lost:
        raise RuntimeError('These were imported but not saved: ' + ', '.join(lost))


def run():
    for name, carried in HEROES.items():
        dress(name, carried)
    castle()


try:
    run()
    text = 'ok ' + os.environ.get('EIDOLON_ART', '')
except Exception:
    text = 'failed\n' + traceback.format_exc()
    unreal.log_error(text)
os.makedirs(os.path.dirname(RESULT), exist_ok=True)
with open(RESULT, 'w') as handle:
    handle.write(text)
