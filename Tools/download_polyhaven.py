"""Download the Poly Haven (CC0) assets KAALRAAT uses. Re-runnable: skips files already present.
    python Tools/download_polyhaven.py Assets/ThirdParty/PolyHaven
Models -> glTF (1k textures). Textures -> diff / nor_gl / arm JPGs at 2k (1k for terrain)."""
import sys, os, json, time, urllib.request
OUT = sys.argv[1]; UA = {'User-Agent': 'asset-downloader/1.0'}
MODELS = [  # trees
 'island_tree_01', 'island_tree_02', 'island_tree_03', 'jacaranda_tree', 'tree_small_02', 'dead_tree_trunk_02', 'tree_stump_01',
 # rocks
 'boulder_01', 'rock_moss_set_01', 'rock_moss_set_02', 'rock_07', 'rock_09', 'rock_face_01',
 # undergrowth
 'fern_02', 'shrub_01', 'shrub_02', 'shrub_03', 'shrub_04', 'grass_medium_01', 'grass_medium_02', 'weed_plant_02',
 'nettle_plant', 'dry_branches_medium_01', 'root_cluster_01',
 # props
 'Barrel_01', 'wooden_ladder', 'old_tyre', 'modular_wooden_pier', 'stone_fire_pit', 'modular_electricity_poles', 'ammo_box']
TEX_BUILD = ['clay_plaster', 'worn_mossy_plasterwall', 'plastered_wall_04', 'yellow_plaster', 'blue_plaster_weathered', 'rough_plaster_broken',
             'clay_roof_tiles_02', 'thatch_roof_angled', 'rusty_corrugated_iron', 'weathered_brown_planks', 'old_planks_02',
             'bamboo_wall_02', 'broken_brick_wall', 'clay_floor_001', 'mossy_stone_wall', 'large_sandstone_blocks']
TEX_GROUND = ['forest_ground_04', 'leaves_forest_ground', 'brown_mud_leaves_01', 'brown_mud_03', 'grass_path_2', 'sparse_grass',
              'stony_dirt_path', 'rock_face_03', 'river_small_rocks', 'dry_mud_field_001']

def get(url, dst, tries=6):
    if os.path.exists(dst) and os.path.getsize(dst) > 0: return 0
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    for i in range(tries):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=120) as r: data = r.read()
            open(dst + '.part', 'wb').write(data); os.replace(dst + '.part', dst); return len(data)
        except Exception as e:
            time.sleep(4 + 4 * i); err = e
    print('  FAILED', url, err); return -1

def api(asset):
    for i in range(6):
        try:
            with urllib.request.urlopen(urllib.request.Request(f'https://api.polyhaven.com/files/{asset}', headers=UA), timeout=60) as r: return json.load(r)
        except Exception as e: time.sleep(4 + 4 * i)
    return None

total = 0; failed = []
for m in MODELS:
    f = api(m)
    if not f or 'gltf' not in f: failed.append(m); print('no api', m); continue
    g = f['gltf'].get('1k') or f['gltf'][sorted(f['gltf'])[0]]; g = g['gltf']; d = f'{OUT}/Models/{m}'
    n = get(g['url'], f'{d}/{m}.gltf'); ok = n >= 0
    for rel, inc in g.get('include', {}).items():
        k = get(inc['url'], f'{d}/{rel}'); ok = ok and k >= 0; n += max(k, 0)
    total += max(n, 0); print(('OK  ' if ok else 'BAD ') + m, round(n / 1e6, 1), 'MB', flush=True)
    if not ok: failed.append(m)
for res, names in (('2k', TEX_BUILD), ('1k', TEX_GROUND)):
    for t in names:
        f = api(t)
        if not f: failed.append(t); print('no api', t); continue
        ok = True; n = 0
        for key, short in (('Diffuse', 'diff'), ('nor_gl', 'nor_gl'), ('arm', 'arm')):
            if key not in f: continue
            u = f[key][res]['jpg']['url']; k = get(u, f'{OUT}/Textures/{t}/{t}_{short}_{res}.jpg'); ok = ok and k >= 0; n += max(k, 0)
        total += n; print(('OK  ' if ok else 'BAD ') + t, round(n / 1e6, 1), 'MB', flush=True)
        if not ok: failed.append(t)
print('TOTAL new MB', round(total / 1e6, 1), 'FAILED', failed)
