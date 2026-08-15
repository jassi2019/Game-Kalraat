"""
KAALRAAT — Purana Gaon FBX Batch Exporter
==========================================
Run AFTER pg_modular_kit_gen.py has been executed.
Exports each mesh object (and its collision children) as individual FBX files.

Usage:
  1. Run pg_modular_kit_gen.py first
  2. Run this script
  3. FBX files appear in Assets/Blender/PuranaGaon/Export/
"""

import bpy
import os

# Export directory (relative to .blend file location)
EXPORT_DIR = os.path.join(os.path.dirname(bpy.data.filepath), "Export") if bpy.data.filepath else None

# Fallback: use a fixed path if .blend not saved yet
if not EXPORT_DIR or not os.path.exists(os.path.dirname(EXPORT_DIR)):
    EXPORT_DIR = os.path.expanduser("~/Documents/gaming/Game-Kalraat/Assets/Blender/PuranaGaon/Export")

os.makedirs(EXPORT_DIR, exist_ok=True)


def export_object_as_fbx(obj):
    """Export a single object (with children) as FBX."""
    # Deselect all
    bpy.ops.object.select_all(action='DESELECT')

    # Select the object and its children (collision meshes)
    obj.select_set(True)
    for child in obj.children:
        child.select_set(True)

    bpy.context.view_layer.objects.active = obj

    filepath = os.path.join(EXPORT_DIR, f"{obj.name}.fbx")

    bpy.ops.export_scene.fbx(
        filepath=filepath,
        use_selection=True,
        apply_scale_options='FBX_SCALE_ALL',
        axis_forward='-Y',
        axis_up='Z',
        use_mesh_modifiers=True,
        mesh_smooth_type='FACE',
        add_leaf_bones=False,
        bake_anim=False,
        use_custom_props=False,
    )

    print(f"  Exported: {obj.name}.fbx")
    return filepath


def main():
    print("=" * 60)
    print("KAALRAAT — FBX Batch Export")
    print(f"Export directory: {EXPORT_DIR}")
    print("=" * 60)

    exported = []

    for obj in bpy.data.objects:
        # Only export top-level mesh objects (not collision children)
        if obj.type != 'MESH':
            continue
        if obj.parent is not None:
            continue
        # Skip collision-only objects at top level
        if obj.name.startswith(("UBX_", "UCX_", "USP_", "UCP_")):
            continue

        path = export_object_as_fbx(obj)
        exported.append(path)

    print(f"\nExported {len(exported)} FBX files to: {EXPORT_DIR}")
    print("=" * 60)


if __name__ == "__main__":
    main()
