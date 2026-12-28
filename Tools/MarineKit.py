"""Shared Blender geometry and mesh export for sea missions."""
from pathlib import Path
from math import sin, cos, pi, tau
from mathutils import Vector as V, Matrix
import bpy, random, struct

out = Path(__file__).resolve().parents[1] / 'Content'
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version = 0
rng = random.Random(428)
def begin(name):
    global file
    file = (out/(name+'.mesh')).open('wb')

def finish(name):
    file.close()
    bpy.ops.wm.save_as_mainfile(filepath=str(out/(name+'.blend')),compress=True)

vertices, faces, colors = [], [], []
gold, brass, iron = 'ffc36806', 'd7833706', '25344636'
teal, jade, shine = '17657200', '29f5e737', 'ffda8437'
wood, brown, dark, sand = 'a8573204', '73402c04', '39233704', 'd9884a04'
silk, red, trim = 'ffda9800', 'bf353d00', '8e233100'

def face(p, color):
    k = len(vertices)
    vertices.extend((x,z,y) for x,y,z in p)
    faces.append(tuple(range(k,k+len(p))))
    colors.append(bytes.fromhex(color))

def solid(p, levels, color, n=10, rot=None, phi=0):
    last = []
    for y,rx,rz in levels:
        row = [V((rx*cos(phi+tau*j/n),y,rz*sin(phi+tau*j/n))) for j in range(n)]
        row = [V(p)+(rot@q if rot else q) for q in row]
        if not last:
            face(row[::-1],color)
        else:
            for i in range(n):
                face([last[i-1],last[i],row[i],row[i-1]],color)
        last = row
    face(row,color)

def box(p, size, c, rot=None):
    x,y,z=size
    solid(p,[(-y/2,x*.707107,z*.707107),(y/2,x*.707107,z*.707107)],c,4,rot,pi/4)

def beam(a,b,r,c,n=8):
    d=V(b)-V(a)
    h=d.length*.5
    rot=V((0,1,0)).rotation_difference(d).to_matrix()
    solid((V(a)+V(b))*.5,[(-h,r,r),(h,r,r)],c,n,rot)

def drum(p,h,r,c,n=12):
    solid(p,[(-h/2,r,r),(h/2,r,r)],c,n)

def cut(name,x,y):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(vertices,[],faces)
    mesh.update()
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    obj.location=(x,y,0)
    attr=mesh.color_attributes.new(name='Dye',type='BYTE_COLOR',domain='CORNER')
    ids=mesh.attributes.new('Surface','INT','FACE')
    for f,c in zip(mesh.polygons,colors):
        ids.data[f.index].value=c[3]
        for l in f.loop_indices:
            attr.data[l].color_srgb=(*[v/255 for v in c[:3]],1.)
    mesh.calc_loop_triangles()
    file.write(struct.pack('<32sI',name.encode(),len(mesh.loop_triangles)*3))
    for tri in mesh.loop_triangles:
        n=tri.normal
        for k in tri.vertices:
            p=mesh.vertices[k].co
            file.write(struct.pack('<6f4s',p.x,p.z,p.y,n.x,n.z,n.y,colors[tri.polygon_index]))
    print(name,len(mesh.loop_triangles),'triangles')
    vertices.clear()
    faces.clear()
    colors.clear()

