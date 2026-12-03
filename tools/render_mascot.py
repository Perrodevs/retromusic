"""Render the original headphone-cat branding study with Blender in background mode."""
import bpy
import math
from mathutils import Vector
from pathlib import Path

root = Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene

def material(name, rgb):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*rgb, 1)
    return mat

fur = material("Blue smoke", (.30, .27, .48))
cream = material("Moonlight", (.88, .83, .74))
pink = material("Warm blush", (.81, .39, .52))
shell = material("Lilac headphones", (.46, .34, .76))
ink = material("Midnight", (.034, .038, .072))
gold = material("Brass", (.92, .58, .27))

def oval(name, center, scale, mat, detail=2):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=detail, radius=1, location=center)
    obj = bpy.context.object
    obj.name, obj.scale = name, scale
    obj.data.materials.append(mat)
    return obj

oval("Loaf", (0,.1,-.38), (.79,.71,.6), fur)
oval("Head", (0,-.22,.38), (.81,.63,.70), fur)
for side in [-1,1]:
    x = side * .47
    coords = [(x-.29,-.43,.76),(x+.29,-.43,.76),(x+side*.13,-.20,1.38),(x,.12,.75)]
    mesh = bpy.data.meshes.new("Faceted ear")
    mesh.from_pydata(coords, [], [(0,1,2),(1,3,2),(0,2,3),(0,3,1)])
    obj = bpy.data.objects.new("Ear", mesh)
    scene.collection.objects.link(obj)
    mesh.materials.append(fur)
    mesh.materials.append(pink)
    mesh.polygons[0].material_index = 1
    oval("Cheek", (side*.18,-.75,.22), (.26,.16,.19), cream)
    oval("Eye", (side*.31,-.752,.49), (.087,.06,.112), ink)
    oval("Catchlight", (side*.31+.025,-.8,.53), (.022,.02,.032), cream,1)
    oval("Earcup", (side*.79,-.06,.42), (.19,.32,.35), ink)
    oval("Lilac cap", (side*.91,-.06,.44), (.12,.26,.28), shell)
    oval("Pin", (side*1.015,-.09,.46), (.022,.083,.083), gold,1)
    oval("Paw", (side*.34,-.47,-.74), (.29,.31,.16), cream)
oval("Nose", (0,-.899,.30), (.091,.053,.061), pink,1)
band = bpy.data.curves.new("Padded headband","CURVE")
band.dimensions = "3D"
band.bevel_depth, band.bevel_resolution = .095, 1
path = band.splines.new("POLY")
path.points.add(18)
for i,p in enumerate(path.points):
    angle = math.pi*i/18
    p.co = (.85*math.cos(angle),.13,.42+.76*math.sin(angle),1)
obj = bpy.data.objects.new("Band",band)
scene.collection.objects.link(obj)
band.materials.append(shell)
bpy.ops.object.camera_add(location=(2.8,-6.8,2.3))
cam=bpy.context.object
cam.rotation_euler=(Vector((0,0,.19))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type, cam.data.ortho_scale = "ORTHO", 2.85
scene.camera=cam
scene.render.engine="BLENDER_WORKBENCH"
shade=scene.display.shading
shade.light,shade.color_type="STUDIO","MATERIAL"
shade.show_shadows,shade.show_cavity=True,True
scene.render.film_transparent=True
scene.render.resolution_x=scene.render.resolution_y=384
scene.render.resolution_percentage=100
scene.render.filepath=str(root/"assets/branding/mooncat.png")
bpy.ops.render.render(write_still=True)

