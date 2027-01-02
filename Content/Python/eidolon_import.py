"""Brings the files in Art/ into Unreal as /Game/Eidolon. Run by update.ps1 when they change; nothing here needs clicking.
What happened is written to Saved/EidolonImport.txt."""
import os
import traceback
import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'Art')
RESULT = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'Saved', 'EidolonImport.txt')
HEROES = {'Warrior': ('IronSword',), 'Paladin': ('IronHammer', 'WoodShield'),
          'Priest': ('PlainStaff',), 'Mage': ('CrookedStaff',), 'Druid': ('GnarledStaff',), 'Ranger': ('WoodArrow', 'Longbow', 'BowString'),
          'Warden': ('Cleaver',), 'Guard': ('GuardSword', 'GuardShield'),  # what each one carries
          'Rusk': ('GreatAxe',), 'Gristle': ('CaskMallet',), 'Brannoc': ('BoarSpear',), 'Ysolde': ('CantorStaff',), 'Malreth': ('KingSword',),
          'Mudgett': ('Pitchfork',), 'Grole': ('MeatHook',), 'Harrow': ('SpikedMaul',), 'Vael': ('GraveStaff',),
          # The ordinary enemies.
          'Watchman': ('Cutlass', 'PlainStaff'), 'Gardener': ('Pitchfork', 'PlainStaff'), 'Groundskeeper': ('WoodArrow', 'Longbow', 'BowString'),
          'Potboy': ('IronHammer', 'CaskMallet'), 'Housemaid': ('Broom', 'PlainStaff'), 'Footman': ('BoarSpear',), 'Sergeant': ('IronSword',),
          'Magister': ('CandleStaff', 'Book'), 'Chaplain': ('Book',), 'Hookwarden': ('MeatHook',), 'Bloatwarden': ('SpikedMaul',),
          'Hound': (), 'Terrier': (), 'Mastiff': ()}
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


def material(name, build, version=1):
    """Made once, and again only when its version here goes up. Delete it in the Content Browser to have it made again."""
    path = INTO + '/' + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        made = unreal.load_asset(path)
        if int(unreal.EditorAssetLibrary.get_metadata_tag(made, 'EidolonVersion') or 1) >= version:
            return
        unreal.MaterialEditingLibrary.delete_all_material_expressions(made)
    else:
        made = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, INTO, unreal.Material, unreal.MaterialFactoryNew())
    build(made)
    unreal.EditorAssetLibrary.set_metadata_tag(made, 'EidolonVersion', str(version))
    unreal.MaterialEditingLibrary.recompile_material(made)
    unreal.EditorAssetLibrary.save_loaded_asset(made)


def node(made, kind, **values):
    one = unreal.MaterialEditingLibrary.create_material_expression(made, getattr(unreal, 'MaterialExpression' + kind), -600, 0)
    for key, value in values.items():
        one.set_editor_property(key, value)
    return one


def wire(a, b, into='', out=''):
    connect = unreal.MaterialEditingLibrary.connect_material_expressions
    if not (connect(a, out, b, into) or (into == 'UVs' and connect(a, out, b, 'Coordinates'))):
        raise RuntimeError('Could not wire %s into %s of %s' % (a.get_name(), into or 'the input', b.get_name()))
    return b


def join(made, kind, a, b):
    """Multiply, Add or Subtract of two nodes, each given as a node or (node, output)."""
    one = node(made, kind)
    for what, into in ((a, 'A'), (b, 'B')):
        source, out = what if isinstance(what, tuple) else (what, '')
        wire(source, one, into, out)
    return one


def mix(made, a, b, alpha):
    one = node(made, 'LinearInterpolate')
    for what, into in ((a, 'A'), (b, 'B'), (alpha, 'Alpha')):
        source, out = what if isinstance(what, tuple) else (what, '')
        wire(source, one, into, out)
    return one


def value(made, number):
    return node(made, 'Constant', r=float(number))


def rgb(made, r, g, b):
    return node(made, 'Constant3Vector', constant=unreal.LinearColor(r, g, b, 1.0))


def output(source, where, out=''):
    if not unreal.MaterialEditingLibrary.connect_material_property(source, out, where):
        raise RuntimeError('Could not connect %s to %s' % (source.get_name(), where))


def skin(colour, normal, surface, tinted=False):
    lib, prop, kind = unreal.MaterialEditingLibrary, unreal.MaterialProperty, unreal.MaterialSamplerType

    def build(made):
        made.set_editor_property('used_with_skeletal_mesh', True)

        def sample(texture, y, sampler):
            node = lib.create_material_expression(made, unreal.MaterialExpressionTextureSample, -400, y)
            node.set_editor_property('texture', texture)
            node.set_editor_property('sampler_type', sampler)
            return node
        picture = sample(colour, -300, kind.SAMPLERTYPE_COLOR)
        shade = picture, 'RGB'
        if tinted:  # white leaves it as painted: the slimes are the Curdle in other colours
            tint = node(made, 'VectorParameter', parameter_name='Tint', default_value=unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
            shade = join(made, 'Multiply', shade, tint), ''
            output(shade[0], prop.MP_BASE_COLOR)
        else:
            lib.connect_material_property(picture, 'RGB', prop.MP_BASE_COLOR)
        lib.connect_material_property(sample(normal, 300, kind.SAMPLERTYPE_NORMAL), 'RGB', prop.MP_NORMAL)
        packed = sample(surface, 0, kind.SAMPLERTYPE_MASKS)
        lib.connect_material_property(packed, 'G', prop.MP_ROUGHNESS)
        lib.connect_material_property(packed, 'B', prop.MP_METALLIC)
        # Black until the game lights it for an instant on a hit.
        flash = node(made, 'VectorParameter', parameter_name='Flash', default_value=unreal.LinearColor(0.0, 0.0, 0.0, 0.0))
        # A little light round the edges lifts them off a dark room.
        rim = join(made, 'Multiply', node(made, 'Fresnel', exponent=4.0, base_reflect_fraction=0.0), value(made, .3))
        output(join(made, 'Add', flash, join(made, 'Multiply', shade, rim)), prop.MP_EMISSIVE_COLOR)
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
    # A skeleton saved before the forearms had roll bones is made again, rather than imported over.
    made = [INTO + '/' + name + '_Skeleton', INTO + '/' + name]
    if unreal.EditorAssetLibrary.does_asset_exist(made[0]) and unreal.EditorAssetLibrary.get_metadata_tag(unreal.load_asset(made[0]), 'EidolonRig') != '2':
        for one in reversed(made):
            if unreal.EditorAssetLibrary.does_asset_exist(one):
                unreal.EditorAssetLibrary.delete_asset(one)
    # Unreal puts the skeleton in a file of its own, and saving the mesh does not save it.
    skeleton = bring(name + '.fbx', fbx(True)).get_editor_property('skeleton')
    if not skeleton:
        raise RuntimeError('Unreal imported the ' + name + ' without a skeleton')
    unreal.EditorAssetLibrary.set_metadata_tag(skeleton, 'EidolonRig', '2')
    unreal.EditorAssetLibrary.save_loaded_asset(skeleton, False)
    for thing in carried:
        bring(thing + '.fbx', fbx(False))
    material('M_' + name, skin(*looks), 3)
    for thing in painted:
        material('M_' + thing, skin(*pictures(thing)), 3)
    material('M_Iron', plain((.23, .235, .245), 1.0, .48))
    material('M_Leather', plain((.055, .033, .021), 0.0, .8))
    material('M_Wood', plain((.16, .085, .042), 0.0, .7))
    material('M_Bone', plain((.52, .46, .33), 0.0, .6))

    folder = os.path.join(os.path.dirname(ART), 'Content', 'Eidolon', name)
    wanted = [name, name + '_Skeleton', name + 'Colour', name + 'Normal', name + 'Surface', 'M_' + name, 'M_Iron', 'M_Leather', 'M_Wood', 'M_Bone'] + list(carried)
    wanted += [part for one in painted for part in (one + 'Colour', one + 'Normal', one + 'Surface', 'M_' + one)]
    lost = [one for one in wanted if not os.path.exists(os.path.join(folder, one + '.uasset'))]
    if lost:
        raise RuntimeError('These were imported but not saved: ' + ', '.join(lost))


def heap(name):
    """A creature with no bones: one mesh with the three pictures of a character."""
    hero(name)
    looks = pictures(name)
    bring(name + '.fbx', fbx(False))
    material('M_' + name, skin(*looks, tinted=True), 4)
    folder = os.path.join(os.path.dirname(ART), 'Content', 'Eidolon', name)
    lost = [one for one in (name, name + 'Colour', name + 'Normal', name + 'Surface', 'M_' + name) if not os.path.exists(os.path.join(folder, one + '.uasset'))]
    if lost:
        raise RuntimeError('These were imported but not saved: ' + ', '.join(lost))


def across_floor(made, size):
    """Where a point is across the floor, repeating every size centimetres."""
    flat = wire(node(made, 'WorldPosition'), node(made, 'ComponentMask', r=True, g=True, b=False, a=False))
    return join(made, 'Multiply', flat, value(made, 1.0 / size))


def puddles(made):
    """1 where water lies: patches of noise, on level ground only."""
    noise = node(made, 'TextureSample', texture=unreal.load_asset(INTO + '/RockColour'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    wire(across_floor(made, 900.0), noise, 'UVs')
    patches = wire(join(made, 'Multiply', join(made, 'Subtract', (noise, 'R'), value(made, .52)), value(made, 14.0)), node(made, 'Clamp'))
    up = wire(node(made, 'VertexNormalWS'), node(made, 'ComponentMask', r=False, g=False, b=True, a=False))
    level = wire(join(made, 'Multiply', join(made, 'Subtract', up, value(made, .8)), value(made, 6.0)), node(made, 'Clamp'))
    return join(made, 'Multiply', patches, level)


def weathered(made, base, rough, mossy):
    """Patches, runs of damp and, out of doors, moss, all far larger than the stones they lie on, so that no wall looks like the next."""
    where, mask = node(made, 'WorldPosition'), lambda source, **which: wire(source, node(made, 'ComponentMask', **dict(dict(r=False, g=False, b=False, a=False), **which)))
    x, y, z = mask(where, r=True), mask(where, g=True), mask(where, b=True)
    times = lambda a, b: join(made, 'Multiply', a, value(made, b) if isinstance(b, float) else b)
    plus = lambda a, b: join(made, 'Add', a, value(made, b) if isinstance(b, float) else b)
    clamp = lambda a: wire(a[0] if isinstance(a, tuple) else a, node(made, 'Clamp'))

    def laid(u, v):
        one = node(made, 'TextureSample', texture=unreal.load_asset(INTO + '/Weather'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        pair = node(made, 'AppendVector')
        wire(u, pair, 'A')
        wire(v, pair, 'B')
        return wire(pair, one, 'UVs')
    patch = laid(times(plus(x, times(z, .37)), 1 / 1300.0), times(plus(y, times(z, .61)), 1 / 1300.0))
    runs = laid(times(plus(x, y), 1 / 900.0), times(z, 1 / 1500.0))
    up = mask(node(made, 'VertexNormalWS'), b=True)
    upright = clamp(plus(times(wire(up, node(made, 'Abs')), -2.0), 1.3))
    damp = times((runs, 'G'), upright)
    base = times(base, mix(made, rgb(made, .5, .47, .43), rgb(made, 1.38, 1.4, 1.44), (patch, 'R')))
    base = times(base, plus(times(damp, -.62), 1.0))
    rough = times(rough, plus(times(damp, -.4), 1.0))
    if mossy:
        outside = times(clamp(times(plus(x, 1000.0), -.003)), clamp(times(plus(z, 3000.0), .01)))
        grows = clamp(times(plus(plus((patch, 'R'), times((patch, 'B'), .35)), -.7), 6.0))
        moss = times(times(grows, clamp(plus(times(up, .7), .5))), outside)
        base = mix(made, base, mix(made, rgb(made, .022, .034, .01), rgb(made, .07, .095, .026), (patch, 'B')), times(moss, .85))
        rough = mix(made, rough, value(made, .95), moss)
    return (base, ''), (rough, '')


def window_height(made):
    """1 where the pale windows are: high on the side walls of the great hall and the throne room, above every torch."""
    where = node(made, 'WorldPosition')

    def part(r=False, g=False, b=False):
        return wire(where, node(made, 'ComponentMask', r=r, g=g, b=b, a=False))

    def over(source, limit):
        return wire(join(made, 'Multiply', join(made, 'Subtract', source, value(made, limit)), value(made, 1.0)), node(made, 'Clamp'))

    def under(source, limit):
        return wire(join(made, 'Subtract', value(made, limit), source), node(made, 'Clamp'))

    across = wire(part(g=True), node(made, 'Abs'))
    inside = join(made, 'Multiply', over(across, 1350.0), under(across, 1850.0))
    along = join(made, 'Multiply', over(part(r=True), 3500.0), under(part(r=True), 12500.0))
    return join(made, 'Multiply', join(made, 'Multiply', inside, along), over(part(b=True), 2000.0))


def clouds(made):
    """A heavy evening sky: broken grey cloud over a pale horizon, warm where the sun is going down behind the castle."""
    prop = unreal.MaterialProperty
    made.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)  # so that it throws no shadow and stops no ray of daylight
    made.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    made.set_editor_property('two_sided', True)
    way = join(made, 'Multiply', node(made, 'CameraVectorWS'), value(made, -1.0))

    def part(r=False, g=False, b=False):
        return wire(way, node(made, 'ComponentMask', r=r, g=g, b=b, a=False))

    up = wire(part(b=True), node(made, 'Clamp'))
    flat = join(made, 'Divide', part(r=True, g=True), join(made, 'Add', up, value(made, .22)))
    layers = []
    for size, speed in ((.22, .0015), (.61, .004)):
        noise = node(made, 'TextureSample', texture=unreal.load_asset('/Game/Eidolon/Castle/RockColour'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        drift = join(made, 'Multiply', node(made, 'Time'), value(made, speed))
        wire(join(made, 'Add', join(made, 'Multiply', flat, value(made, size)), drift), noise, 'UVs')
        layers.append((noise, 'R'))
    thick = join(made, 'Add', join(made, 'Multiply', layers[0], value(made, .67)), join(made, 'Multiply', layers[1], value(made, .33)))
    cover = wire(join(made, 'Multiply', join(made, 'Subtract', thick, value(made, .445)), value(made, 11.0)), node(made, 'Clamp'))
    clear = mix(made, rgb(made, .42, .39, .37), rgb(made, .11, .15, .22), wire(join(made, 'Multiply', up, value(made, 2.5)), node(made, 'Clamp')))
    heavy = mix(made, rgb(made, .3, .29, .29), rgb(made, .06, .07, .09), wire(join(made, 'Multiply', join(made, 'Subtract', thick, value(made, .5)), value(made, 8.0)), node(made, 'Clamp')))
    sky = mix(made, clear, heavy, cover)
    towards = wire(way, node(made, 'DotProduct'))
    wire(rgb(made, .91, -.4, .1), towards, 'B')
    glow = node(made, 'Power', const_exponent=7.0)
    wire(wire(towards, node(made, 'Clamp')), glow)  # a node's first input needs no name
    output(join(made, 'Add', sky, join(made, 'Multiply', glow, rgb(made, .75, .42, .2))), prop.MP_EMISSIVE_COLOR)
    output(value(made, 1.0), prop.MP_OPACITY)


def water(made):
    """Glossy, coloured as the mesh is painted, with two sets of ripples crossing."""
    prop = unreal.MaterialProperty
    ripples = []
    for tiling, speed_x, speed_y in ((3.0, .012, .02), (5.0, -.018, .007)):
        where = node(made, 'TextureCoordinate', u_tiling=tiling, v_tiling=tiling)
        flow = wire(where, node(made, 'Panner', speed_x=speed_x, speed_y=speed_y))
        ripple = node(made, 'TextureSample', texture=unreal.load_asset(INTO + '/RockNormal'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        wire(flow, ripple, 'UVs')
        ripples.append((ripple, 'RGB'))
    output(mix(made, rgb(made, 0, 0, 1), join(made, 'Add', *ripples), value(made, .18)), prop.MP_NORMAL)
    paint = node(made, 'VertexColor')  # its root was stored
    output(join(made, 'Multiply', paint, paint), prop.MP_BASE_COLOR)
    output(value(made, .04), prop.MP_ROUGHNESS)


def sway(made):
    """A breeze: leaves and flowers rock a few centimetres, neighbours nearly together.
    Unreal 4.27 does not let a script reach the output that moves them, so there they stand still."""
    moves = getattr(unreal.MaterialProperty, 'MP_WORLD_POSITION_OFFSET', None)
    if moves is None:
        return
    where = node(made, 'WorldPosition')
    along = join(made, 'Add', wire(where, node(made, 'ComponentMask', r=True, g=False, b=False, a=False)), wire(where, node(made, 'ComponentMask', r=False, g=True, b=False, a=False)))
    phase = join(made, 'Add', join(made, 'Multiply', along, value(made, 1.0 / 700.0)), join(made, 'Multiply', node(made, 'Time'), value(made, .28)))
    wave = wire(phase, node(made, 'Sine'))
    output(join(made, 'Multiply', wave, rgb(made, 6.0, 3.5, 0.8)), moves)


def castle_look(slot, colour=None, normal=None, surface=None, wind=False):
    """Stone, wood and cloth tinted by the colour painted on the mesh. Its root was stored, so it is squared here."""
    lib, prop, kind = unreal.MaterialEditingLibrary, unreal.MaterialProperty, unreal.MaterialSamplerType

    def build(made):
        def place(what, x, y):
            return lib.create_material_expression(made, what, x, y)

        def number(value, x, y):
            one = place(unreal.MaterialExpressionConstant, x, y)
            one.set_editor_property('r', value)
            return one

        def times(a, b, x, y):
            one = place(unreal.MaterialExpressionMultiply, x, y)
            lib.connect_material_expressions(a[0], a[1], one, 'A')
            lib.connect_material_expressions(b[0], b[1], one, 'B')
            return one, ''

        if slot in ('Roof', 'Leaf'):
            made.set_editor_property('two_sided', True)
        if slot == 'Leaf':
            made.set_editor_property('used_with_instanced_static_meshes', True)
        if slot in ('Timber', 'Stuff', 'Rock'):
            made.set_editor_property('used_with_instanced_static_meshes', True)
        if wind:
            made.set_editor_property('used_with_instanced_static_meshes', True)
            sway(made)
        if slot == 'Water':
            water(made)
            return
        paint = place(unreal.MaterialExpressionVertexColor, -900, -300), ''
        paint = times(paint, paint, -700, -300)
        if slot == 'Glow':
            made.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
            glow = times(paint, (number(5.0, -700, -100), ''), -450, -300)
            # The high windows of the great hall and the throne room show cold daylight, not lamplight.
            high = window_height(made)
            lib.connect_material_property(mix(made, glow, rgb(made, 1.6, 2.3, 3.4), high), '', prop.MP_EMISSIVE_COLOR)
            return

        flow = None
        if slot == 'Muck':  # creeps down the drain
            flow = node(made, 'Panner', speed_x=0.004, speed_y=0.025)
            wire(node(made, 'TextureCoordinate'), flow)

        def sample(texture, y, sampler):
            one = place(unreal.MaterialExpressionTextureSample, -900, y)
            one.set_editor_property('texture', texture)
            one.set_editor_property('sampler_type', sampler)
            if flow:
                wire(flow, one, 'UVs')
            return one
        # The textures under painted things are grey, half as bright as white.
        strength = 3.4 if slot in ('Ground', 'Leaf') else 2.2 if slot in PAINTED else 1.0
        base = times(times((sample(colour, 0, kind.SAMPLERTYPE_COLOR), 'RGB'), paint, -450, -200), (number(strength, -450, 0), ''), -250, -200)
        bumps = sample(normal, 300, kind.SAMPLERTYPE_NORMAL), 'RGB'
        packed = sample(surface, 600, kind.SAMPLERTYPE_MASKS)
        rough = packed, 'G'
        if slot == 'Slab':  # worn smooth, so torches shine off it
            rough = join(made, 'Multiply', rough, value(made, .6)), ''
        if slot in WEATHERED:
            base, rough = weathered(made, base, rough, slot in ('Wall', 'Rock', 'Cobble', 'Roof'))
        if slot == 'Filth':  # standing water on the undercroft's floors
            wet = puddles(made)
            base = mix(made, base, join(made, 'Multiply', base, value(made, .45)), wet), ''
            rough = mix(made, rough, value(made, .04), wet), ''
            bumps = mix(made, bumps, rgb(made, 0, 0, 1), wet), ''
        if slot == 'Muck':
            output(join(made, 'Multiply', base, value(made, .35)), prop.MP_EMISSIVE_COLOR)
        lib.connect_material_property(base[0], base[1], prop.MP_BASE_COLOR)
        lib.connect_material_property(bumps[0], bumps[1], prop.MP_NORMAL)
        lib.connect_material_property(packed, 'R', prop.MP_AMBIENT_OCCLUSION)
        lib.connect_material_property(rough[0], rough[1], prop.MP_ROUGHNESS)
        lib.connect_material_property(packed, 'B', prop.MP_METALLIC)
    return build


WEATHERED = ('Wall', 'Dark', 'Slab', 'Cobble', 'Grime', 'Filth', 'Roof', 'Rock')
PAINTED = ('Stuff', 'Gold', 'Iron', 'Timber', 'Leaf', 'Rock', 'Marble', 'Cloth', 'Ground')


# What the armory and the gear people wear are made of: whose pictures, how bright those are on the whole, how wide one picture is in centimetres, how rough, how metallic.
STUFFS = {'Stone': ('Wall', .22, 380.0, 1.0, 0.0), 'Flag': ('Slab', .14, 420.0, .7, 0.0), 'Wood': ('Timber', .44, 130.0, .9, 0.0), 'Metal': ('Iron', .48, 90.0, .8, .95), 'Cloth': ('Cloth', .48, 60.0, 1.0, 0.0)}


def coloured(stuff, worn):
    """Any colour of one of those. Things that stay put take the picture from where they stand, and things that are worn from their own corners."""
    def build(made):
        prop, kind = unreal.MaterialProperty, unreal.MaterialSamplerType
        paint = node(made, 'VectorParameter', parameter_name='Color', default_value=unreal.LinearColor(.5, .5, .5, 1.0))
        if stuff == 'Glow':
            made.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
            output(join(made, 'Multiply', paint, value(made, 1.6 if worn else 6.0)), prop.MP_EMISSIVE_COLOR)
            return
        name, bright, wide, rough, metal = STUFFS[stuff]
        if worn:
            where = wire(node(made, 'TextureCoordinate'), node(made, 'Multiply', const_b=100.0 / wide), 'A')  # they come in metres
        else:
            point, facing = node(made, 'WorldPosition'), wire(node(made, 'VertexNormalWS'), node(made, 'Abs'))
            part = lambda source, r, g, b: wire(source, node(made, 'ComponentMask', r=r, g=g, b=b, a=False))
            flat = join(made, 'Multiply', part(point, True, True, False), part(facing, False, False, True))
            side = join(made, 'Multiply', part(point, False, True, True), part(facing, True, False, False))
            front = join(made, 'Multiply', part(point, True, False, True), part(facing, False, True, False))
            where = join(made, 'Multiply', join(made, 'Add', flat, join(made, 'Add', side, front)), node(made, 'Constant2Vector', r=1.0 / wide, g=-1.0 / wide))

        def sample(end, sampler):
            one = node(made, 'TextureSample', texture=unreal.load_asset('/Game/Eidolon/Castle/' + name + end), sampler_type=sampler)
            return wire(where, one, 'UVs')
        grey = node(made, 'Desaturation')
        wire(sample('Colour', kind.SAMPLERTYPE_COLOR), grey, '', 'RGB')
        output(join(made, 'Multiply', join(made, 'Multiply', grey, paint), value(made, 1.0 / bright)), prop.MP_BASE_COLOR)
        output(sample('Normal', kind.SAMPLERTYPE_NORMAL), prop.MP_NORMAL, 'RGB')
        packed = sample('Surface', kind.SAMPLERTYPE_MASKS)
        output(join(made, 'Multiply', (packed, 'G'), value(made, rough)), prop.MP_ROUGHNESS)
        output(packed, prop.MP_AMBIENT_OCCLUSION, 'R')
        output(value(made, metal), prop.MP_METALLIC)
    return build


def thin(mesh):
    """Plainer copies of a plant or a cluster of furniture, shown as it gets further off. Walls have little to spare and would come apart."""
    plant = mesh.get_name().startswith('Plant')
    if not plant and 'Props' not in mesh.get_name():
        return
    try:
        if unreal.EditorStaticMeshLibrary.get_number_verts(mesh, 0) < 1800:  # flowers have nothing to lose
            return
        steps = ((1.0, 1.0), (.5, .22), (.22, .09)) if plant else ((1.0, 1.0), (.5, .55), (.25, .25))
        options = unreal.EditorScriptingMeshReductionOptions()
        options.set_editor_property('auto_compute_lod_screen_size', False)
        options.set_editor_property('reduction_settings', [unreal.EditorScriptingMeshReductionSettings(percent_triangles=share, screen_size=size) for share, size in steps])
        unreal.EditorStaticMeshLibrary.set_lods(mesh, options)
        unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    except Exception as problem:  # it only costs speed
        unreal.log_warning('No plainer copies of %s: %s' % (mesh.get_name(), problem))


def castle():
    """The castle: its textures, a material for each, and the pieces it is built from. Made by Art/Tools/castle.py."""
    hero('Castle')
    packing = unreal.TextureCompressionSettings
    files = sorted(os.listdir(os.path.join(ART, 'Castle')))
    wanted = []
    weather = bring('Weather.jpg')
    weather.set_editor_property('srgb', False)
    weather.set_editor_property('compression_settings', packing.TC_MASKS)
    unreal.EditorAssetLibrary.save_loaded_asset(weather)
    wanted.append('Weather')
    looks = {}  # all the pictures first, since some materials borrow another's
    for slot in [one[:-len('Colour.jpg')] for one in files if one.endswith('Colour.jpg')]:
        colour, normal, surface = bring(slot + 'Colour.jpg'), bring(slot + 'Normal.jpg'), bring(slot + 'Surface.jpg')
        for texture, how in ((normal, packing.TC_NORMALMAP), (surface, packing.TC_MASKS)):
            texture.set_editor_property('srgb', False)
            texture.set_editor_property('compression_settings', how)
            unreal.EditorAssetLibrary.save_loaded_asset(texture)
        looks[slot] = colour, normal, surface
    for slot, (colour, normal, surface) in looks.items():
        material('M_' + slot, castle_look(slot, colour, normal, surface), 3 if slot in WEATHERED else 2 if slot == 'Muck' else 1)
        if slot in ('Leaf', 'Stuff'):  # the same again for plants, which move
            material('M_' + slot + 'Wind', castle_look(slot, colour, normal, surface, True))
            wanted.append('M_' + slot + 'Wind')
        wanted += [slot + 'Colour', slot + 'Normal', slot + 'Surface', 'M_' + slot]
    for stuff in list(STUFFS) + ['Glow']:
        for what, worn in (('M_Paint', False), ('M_Gear', True)):
            material(what + stuff, coloured(stuff, worn))
            wanted.append(what + stuff)
    for slot in ('Glow', 'Water'):
        material('M_' + slot, castle_look(slot), 3)
        wanted.append('M_' + slot)
    for piece in [one for one in files if one.endswith('.fbx')]:
        thin(bring(piece, fbx(False, True)))
        wanted.append(piece[:-4])
    folder = os.path.join(os.path.dirname(ART), 'Content', 'Eidolon', 'Castle')
    lost = [one for one in wanted if not os.path.exists(os.path.join(folder, one + '.uasset'))]
    if lost:
        raise RuntimeError('These were imported but not saved: ' + ', '.join(lost))


def sheet():
    """The pictures every spell and flame is cut from. Kept whole and sharp: nothing tells Unreal how large they are shown."""
    made = bring('Spells.png')
    made.set_editor_property('srgb', False)
    made.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_GRAYSCALE)
    made.set_editor_property('never_stream', True)
    unreal.EditorAssetLibrary.save_loaded_asset(made)
    return made


def cutting(picture, glows):
    """One picture off the sheet. Each corner carries its colour and how solid it is, how bright, and how far from a wall it starts to fade."""
    def build(made):
        prop = unreal.MaterialProperty
        made.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE if glows else unreal.BlendMode.BLEND_TRANSLUCENT)
        made.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
        made.set_editor_property('two_sided', True)
        shape = node(made, 'TextureSample', texture=picture, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)
        wire(node(made, 'TextureCoordinate', coordinate_index=0), shape, 'UVs')
        paint = node(made, 'VertexColor')
        more = node(made, 'TextureCoordinate', coordinate_index=1)
        heat = wire(more, node(made, 'ComponentMask', r=True, g=False, b=False, a=False))
        soft = wire(more, node(made, 'ComponentMask', r=False, g=True, b=False, a=False))
        colour = paint
        if glows:  # white-hot where it is thickest
            core = wire((shape), node(made, 'Power', const_exponent=4.0), 'Base', 'R')
            pale = join(made, 'Add', join(made, 'Multiply', paint, value(made, .35)), value(made, .65))
            colour = mix(made, paint, pale, core)
        output(join(made, 'Multiply', colour, heat), prop.MP_EMISSIVE_COLOR)
        near = node(made, 'DepthFade', fade_distance_default=25.0)
        wire(join(made, 'Multiply', (shape, 'R'), (paint, 'A')), near)
        try:
            wire(soft, near, 'FadeDistance')
        except RuntimeError:
            unreal.log_warning('Every picture will fade into walls over the same distance')
        output(near, prop.MP_OPACITY)
    return build


def stain(made):
    """Blood soaked into the floor, with a ragged edge."""
    prop = unreal.MaterialProperty
    made.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    made.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    where = node(made, 'TextureCoordinate')
    spot = node(made, 'SphereMask', attenuation_radius=0.5, hardness_percent=20.0)
    wire(where, spot, 'A')
    wire(node(made, 'Constant2Vector', r=0.5, g=0.5), spot, 'B')
    noise = node(made, 'TextureSample', texture=unreal.load_asset('/Game/Eidolon/Castle/RockColour'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    wire(where, noise, 'UVs')
    ragged = join(made, 'Multiply', join(made, 'Subtract', (noise, 'R'), value(made, .45)), value(made, 8.0))
    cover = wire(join(made, 'Multiply', spot, join(made, 'Add', ragged, spot)), node(made, 'Clamp'))
    output(rgb(made, .09, .004, .003), prop.MP_BASE_COLOR)
    output(value(made, .18), prop.MP_ROUGHNESS)
    output(join(made, 'Multiply', cover, value(made, .85)), prop.MP_OPACITY)


def outline(made):
    """A red line round whatever the game marks, which is the enemy you have picked."""
    made.set_editor_property('material_domain', unreal.MaterialDomain.MD_POST_PROCESS)
    made.set_editor_property('blendable_location', unreal.BlendableLocation.BL_AFTER_TONEMAPPING)

    def scene(what, at=None):
        one = node(made, 'SceneTexture', scene_texture_id=what)
        if at:
            wire(at, one, 'UVs')
        return one

    screen = node(made, 'ScreenPosition')
    marked = unreal.SceneTextureId.PPI_CUSTOM_STENCIL
    middle = scene(marked)
    around = None
    for x, y in ((2.5, 0.0), (-2.5, 0.0), (0.0, 2.5), (0.0, -2.5)):
        step = join(made, 'Multiply', (middle, 'InvSize'), node(made, 'Constant2Vector', r=x, g=y))
        here = wire(scene(marked, join(made, 'Add', screen, step)), node(made, 'ComponentMask', r=True, g=False, b=False, a=False), out='Color')
        around = join(made, 'Add', around, here) if around else here
    inside = wire((middle), node(made, 'ComponentMask', r=True, g=False, b=False, a=False), out='Color')
    edge = join(made, 'Multiply', wire(around, node(made, 'Clamp')), wire(wire(inside, node(made, 'Clamp')), node(made, 'OneMinus')))
    picture = scene(unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    colour = wire(picture, node(made, 'ComponentMask', r=True, g=True, b=True, a=False), out='Color')
    output(mix(made, colour, rgb(made, 1.0, .12, .05), edge), unreal.MaterialProperty.MP_EMISSIVE_COLOR)


def effects():
    """The materials for everything in the air, for blood on the floor and for the line round the target."""
    hero('Fx')
    picture = sheet()
    looks = {
        'M_SpellLight': cutting(picture, True),
        'M_SpellSmoke': cutting(picture, False),
        'M_Stain': stain,
        'M_Clouds': clouds,
        'M_Outline': outline,
    }
    for name, build in looks.items():
        material(name, build)
    folder = os.path.join(os.path.dirname(ART), 'Content', 'Eidolon', 'Fx')
    lost = [one for one in ['Spells'] + list(looks) if not os.path.exists(os.path.join(folder, one + '.uasset'))]
    if lost:
        raise RuntimeError('These were made but not saved: ' + ', '.join(lost))


def run():
    for name, carried in HEROES.items():
        dress(name, carried)
    heap('Curdle')
    castle()
    effects()


try:
    run()
    text = 'ok ' + os.environ.get('EIDOLON_ART', '')
except Exception:
    text = 'failed\n' + traceback.format_exc()
    unreal.log_error(text)
os.makedirs(os.path.dirname(RESULT), exist_ok=True)
with open(RESULT, 'w') as handle:
    handle.write(text)
