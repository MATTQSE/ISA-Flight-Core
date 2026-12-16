"""Bake the shared exhaust finish and export local-space FBX pieces with Blender in background mode.
Pass an output directory after --. X points right, Y forward, Z up. Dimensions fit the game meshes.
"""
import math
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector

TAU = math.tau
# Axial length, collar radius, unrotated rim radius, sector count, liner bore.
SHAPES = {"F14B": (.795, .566, .467, 18, .474),
          "F15E": (.820, .508, .393, 15, .404),
          "F16C": (.701, .555, .411, 12, .434)}
DARK, STEEL, BRIGHT, BRONZE, CARBON, TITANIUM, LINER, SHADOW, HOT, GOLD, COLD, BLACK = range(12)
GRAPHITE, PORCELAIN, GLAZE, JOINT = range(12, 16)


def finish():
    # Padded cells, shared by the HDRP and Enfusion texture packs. Local V goes from root to rim.
    width, height = 1024, 1024
    rng = np.random.default_rng(829)
    y, x = np.mgrid[0:height, 0:width]
    index = (4*y//height)*4 + (4*x//width)
    u = np.clip(((4*x/width)%1-.04)/.92, 0, 1)
    v = np.clip(((4*y/height)%1-.04)/.92, 0, 1)
    swatches = [(55,54,55, .51,.78), (142,143,143,.39,.75), (193,189,179,.29,.87), (124,105,88,.49,.72),
                (96,94,91,.46,.71), (158,145,131,.41,.79), (191,179,156,.71,.20), (69,65,61,.72,.4),
                (146,127,107,.65,.37), (164,133,80,.52,.65), (92,99,108,.44,.73), (29,27,27,.79,.31)]
    table = np.array(swatches + [(77,79,83,.42,.43), (180,171,149,.68,.15),
                                 (159,152,138,.66,.19), (40,38,37,.62,.58)])[index]
    grain = rng.normal(size=u.shape)
    streaks = rng.normal(size=width)[x]
    bruise = np.sin(19*u+6*v)*np.sin(11*v+u*6)
    seam = np.minimum(u,1-u)
    oxide = np.sin(13*v+.38*bruise+streaks*.065)
    aged = np.isin(index,[BRONZE, CARBON, TITANIUM, LINER, HOT, COLD])
    weather = aged*(.5+.5*oxide)*np.exp(-((v-.68)/.32)**2)
    shade = 1+.026*grain+.031*streaks+aged*(.042*bruise-.26*np.exp(-seam*32)-.22*v**5)
    # Lines of perforations are recessed in the ceramic lining.
    hole = np.sqrt(((u*19)%1-.5)**2+((v*24)%1-.5)**2)
    pits = (index==LINER) & (hole<.215) & (seam>.055) & (v<.94) & (v>.04)
    shade -= .42*pits
    rgb = table[:,:,:3]*shade[:,:,None]+weather[:,:,None]*[-20,-11,11]
    rough = np.clip(table[:,:,3]+.033*grain+.08*weather, .18,.92)
    metal = table[:,:,4]
    ao = 1-.31*pits-.15*aged*np.exp(-seam*48)
    dy,dx = np.gradient(.32*aged*np.exp(-seam*90)+.44*pits+.026*streaks+.012*grain)
    # The four spare cells are reserved for the F16. Its feathers have a fine graphite
    # weave, dull contact streaks at each side and a burnt edge above the pale inner tiles.
    graphite = index==GRAPHITE
    cloth = np.sin(246*u+413*v)*np.sin(321*u-375*v)
    wear = np.exp(-seam*28)*(.73+.16*streaks+.08*grain)
    trace = .45*np.sin(21*u+2*v)+.25*np.sin(13*u-6*v)+.24*bruise
    stain = (.32+.06*grain+.07*streaks+.1*trace)*np.exp(-((v-.87)/.10)**2)
    graphite_tone = 1+.046*cloth+.075*trace+.023*grain+.023*streaks+.50*wear-.44*stain
    graphite_tone -= .23*np.exp(-v*18)+.25*np.exp(-(1-v)*46)
    patina = np.array([77,79,83])*graphite_tone[:,:,None]+stain[:,:,None]*[21,9,-8]
    rgb[graphite] = patina[graphite]
    rough[graphite] = np.clip(.415+.023*grain+.025*trace-.105*wear+.07*stain,.27,.66)[graphite]
    inner = (index==PORCELAIN)|(index==GLAZE)
    smoke = (.36+.11*trace+.034*streaks+.06*grain)*np.exp(-v*2.6)
    scorch = (.35+.09*streaks+.055*grain+.035*bruise)*(v**6)
    glaze = 1-smoke-scorch+.047*trace+.024*grain+.021*streaks-.36*np.exp(-seam*27)
    lines = .043*(1+np.cos(12*math.pi*u))*(index==GLAZE)
    rgb[inner] = ((glaze-lines)[:,:,None]*table[:,:,:3]+np.minimum(smoke,scorch)[:,:,None]*[25,0,-12])[inner]
    ao[inner] = (1-.32*np.exp(-seam*24)-.16*smoke)[inner]
    dx[graphite] = (.010*cloth+.006*grain)[graphite]
    dy[graphite] = (.009*cloth)[graphite]
    one = np.ones_like(metal)
    for name, channels in (("BCR",[*np.moveaxis(rgb/255,2,0),rough]),("NMO",[.5-dx,.5+dy,metal,ao]),
                           ("Normal",[.5-dx,.5-dy,one,one]),("Mask",[metal,ao,one,1-rough])):
        tex = bpy.data.images.new(name, width, height, alpha=True, is_data=True)
        tex.alpha_mode = 'CHANNEL_PACKED'
        tex.pixels.foreach_set(np.clip(np.stack(channels,axis=-1),0,1).astype('f').ravel())
        tex.filepath_raw = str(OUT/("Exhaust_"+name+".png"))
        tex.file_format = 'PNG'
        tex.save()
        bpy.data.images.remove(tex)


def face(points, tile, uv=None):
    if uv is None:
        uv = [(0,0),(1,0),(1,1),(0,1)]
    faces.append(tuple(range(len(verts),len(verts)+len(points))))
    verts.extend(points)
    coords.extend([((tile%4+.04+.92*u)/4,(tile//4+.04+.92*v)/4) for u,v in uv[:len(points)]])


def circle(a, d, r):
    return (math.sin(a)*r, -d, math.cos(a)*r)


def band(path, count=60, start=0, end=TAU):
    # Each profile point sets the finish for the face following it.
    for i in range(count):
        a = start+(end-start)*i/count
        b = start+(end-start)*(i+1)/count
        for (d,r,t),(e,s,_) in zip(path,path[1:]):
            face([circle(a,d,r),circle(a,e,s),circle(b,e,s),circle(b,d,r)],t,[(0,0),(0,1),(1,1),(1,0)])


def pin(p, q, radius, tile, n=6):
    p,q = Vector(p),Vector(q)
    axis = (q-p).normalized()
    u = axis.orthogonal().normalized()*radius
    v = axis.cross(u)
    rim = [u*math.cos(i*TAU/n)+v*math.sin(i*TAU/n) for i in range(n)]
    for i,a in enumerate(rim):
        b = rim[(i+1)%n]
        face([p+a,p+b,q+b,q+a],tile)
        face([q+a,q+b,q],tile)
        face([p+b,p+a,p],tile)


def liner(key):
    length, radius, tip, n, bore = SHAPES[key]
    if key == "F16C":
        viper_liner(bore)
        return
    r = radius+.014
    # Stepped collar overlaps the cut on the airframe. The lip turns back into the bore.
    band([(-.103,r-.014,DARK),(-.058,r,STEEL),(-.044,r+.002,COLD),(-.014,r+.002,BRIGHT),
          (-.006,r+.001,DARK),(.002,r-.004,STEEL),(.015,r-.004,DARK),(.022,r-.014,SHADOW),
          (.031,bore+.068,DARK),(.035,bore+.062,CARBON),(.029,bore+.051,BLACK),
          (.028,bore+.042,BRONZE),(.033,bore+.039,SHADOW),(.040,bore+.013,COLD),
          (.035,bore+.007,DARK),(.024,bore+.003,STEEL),(.022,bore,LINER),(-.014,bore,DARK)],n*4)
    for i in range(n*2):
        a = TAU*(i+.5)/(n*2)
        pin(circle(a,-.027,r),circle(a,-.027,r+.006),.007,STEEL)
        pin(circle(a,.031,bore+.025),circle(a,.041,bore+.025),.006,CARBON,5)
    # Staggered rows of slightly flared tiles and narrow lips.
    rows = 8
    for j in range(rows):
        d = -.012-.134*j
        for i in range(2*n):
            a = (i+.5*(j%2))*TAU/(2*n)
            band([(d,bore,STEEL if j<4 else DARK),(d-.012,bore-.009,LINER if j<2 else HOT if j<5 else SHADOW),
                  (d-.132,bore-.003,DARK),(d-.134,bore,BLACK)],1,a,a+TAU/(2*n))
        band([(d-.026,bore-.011,DARK),(d-.033,bore-.011,STEEL),(d-.036,bore-.008,DARK)],n*2)
    depth = -.84
    for i in range(3):
        t = bore*(.37+i*.226)
        band([(depth-.021,t+.017,DARK),(depth+.004,t+.008,BRONZE),(depth+.006,t-.006,STEEL),
              (depth-.019,t-.014,BLACK)],n*3)
    for i in range(10 if key=='F15E' else 12):
        a = TAU*i/(10 if key=='F15E' else 12)
        pin(circle(a,depth-.014,.103),circle(a+.037,depth-.014,bore),.008,STEEL,5)
        pin(circle(a,depth+.002,bore*.810),circle(a,depth+.014,bore*.810),.010,CARBON)
    for i in range(n*3):
        a = TAU*i/(3*n)
        face([circle(a,-1.07,.086),circle(a+.062,-1.112,.086),circle(a+.191,-1.109,bore),circle(a+.117,-1.066,bore)],COLD)
        face([circle(a,-1.07,.086),circle(a+.117,-1.066,bore),circle(a+.105,-1.075,bore),circle(a-.009,-1.08,.086)],CARBON)
    band([(-1.13,bore,BLACK),(-1.132,.003,BLACK)],n*3)
    band([(-1.12,.122,DARK),(-.99,.114,STEEL),(-.98,.112,BRONZE),(-.877,.078,COLD),(-.835,.051,STEEL),
          (-.828,.043,DARK),(-.80,.005,BLACK)],n*2)
    pin((0,.824,0),(0,.797,0),.007,STEEL)


def viper_liner(bore):
    # The original body already contains the rear stage, supports and rings.
    # Fit the sleeve underneath the fuselage lip and leave that assembly visible.
    band([(-.108,.534,JOINT),(-.036,.550,CARBON),(-.015,.554,DARK),
          (-.009,.557,STEEL),(.001,.558,CARBON),(.014,.557,JOINT),(.020,.551,BLACK),
          (.025,.530,JOINT),(.028,.493,BLACK),(.038,.421,CARBON),(.042,.393,SHADOW),
          (.030,.388,HOT),(-.035,.395,JOINT),(-.088,bore,DARK)],96)
    for row in range(8):
        d = -.085-.11*row
        for i in range(36):
            angle = TAU*(i+.5*(row%2))/36
            shade = PORCELAIN if row<2 else HOT if row<4 else SHADOW if row<6 else JOINT
            band([(d,bore,DARK),(d-.011,bore-.006,shade),(d-.099,bore-.001,JOINT),
                  (d-.11,bore,BLACK)],1,angle,angle+TAU/36)
        band([(d-.020,bore-.007,SHADOW),(d-.025,bore-.007,CARBON),(d-.027,bore-.004,JOINT)],48)


def viper_petal(seal):
    # The cover and the sliding seal have different origins in the two existing FBX rings.
    # Keep the exterior broad up to the shoulders and fold the narrow tip over the inner lining.
    origin, shift = (.352,.064) if seal else (.555,0)
    # axial station, outer crown, panel half width, inner wall
    rows = [(-.057,.524,.139,.391),(-.023,.544,.143,.391),(.000,.554,.145,.392),
            (.026,.554,.146,.399),(.122,.544,.149,.418),(.249,.526,.151,.442),
            (.369,.503,.152,.458),(.470,.480,.151,.456),(.550,.458,.138,.437),
            (.581,.451,.128,.427),(.589,.449,.116,.424),(.594,.447,.093,.422),
            (.600,.445,.087,.421),(.609,.442,.085,.419),(.670,.422,.081,.405),
            (.693,.414,.079,.400),(.701,.411,.077,.398)]
    def point(i, u, inside=False, lift=0):
        d,r,w,inner = rows[i]
        x = u*(.080 if seal else w)
        # A shallow tuck lets the next feather overlap the low side without a raised rail.
        tuck = .015*max(0,(-u-.56)/.44)**1.45 if not seal else 0
        tip = max(0,(d-.565)/.136)
        if inside:
            x = u*(.074 if seal else .081)
            r = inner - (.004 if seal else 0)
        elif seal:
            r -= .022-.010*tip
        else:
            r -= tuck*(1-.73*tip)
        z = math.sqrt(r*r-x*x)-origin+lift
        return (x, -d-shift, z)
    def surface(us, inside, tile):
        for i in range(len(rows)-1):
            v = max(0,rows[i][0]/.701)
            t = max(.003*(i+1),rows[i+1][0]/.701)
            for a,b in zip(us,us[1:]):
                p = [point(i,a,inside),point(i+1,a,inside),point(i+1,b,inside),point(i,b,inside)]
                uv = [((a+1)/2,v),((a+1)/2,t),((b+1)/2,t),((b+1)/2,v)]
                mat = tile if inside or i>=2 else JOINT
                face(p[::-1] if inside else p,mat,uv[::-1] if inside else uv)
    outside = [-1,-.93,-.77,-.56,-.30,0,.30,.56,.77,.93,1] if not seal else [-1,-.50,0,.50,1]
    surface(outside,False,JOINT if seal else GRAPHITE)
    surface([-1,-.90,-.5,0,.5,.9,1],True,GLAZE if seal else PORCELAIN)
    # The ceramic lining carries a thin raised centre rib and two folded edges.
    for a,b in ((-.97,-.90),(.90,.97)) if seal else ((-.035,.035),):
        for i in range(3,len(rows)-1):
            face([point(i,b,True,-.0016),point(i+1,b,True,-.0016),
                  point(i+1,a,True,-.0016),point(i,a,True,-.0016)],HOT if seal else GLAZE)
    for u in (-1,1):
        for i in range(len(rows)-1):
            a,b = point(i,u),point(i+1,u)
            edge = [a,(a[0],a[1],a[2]-.005),(b[0],b[1],b[2]-.005),b]
            face(edge if u<0 else edge[::-1],DARK)
            if i>=9:
                bridge = [edge[1],point(i,u,True),point(i+1,u,True),edge[2]]
                face(bridge if u<0 else bridge[::-1],JOINT)
    for a,b in zip(outside,outside[1:]):
        face([point(-1,a),point(-1,a,True),point(-1,b,True),point(-1,b)],DARK if seal else CARBON)


def petal(key, seal=False):
    if key == 'F16C':
        viper_petal(seal)
        return
    length, root, rim, count, bore = SHAPES[key]
    pitch = TAU/count
    eagle = key=='F15E'
    def point(u,t,h=0):
        r = root+(rim-root)*t
        if eagle:
            r -= .044*min(t*2.8,(1-t)*1.56)
        else:
            r += .019*math.sin(t*math.pi)
        a = pitch*u
        return Vector((math.sin(a)*r, -length*t, math.cos(a)*r-root+h))
    def strip(a,b,profile,tile,inside=False):
        for (t,h),(s,k) in zip(profile,profile[1:]):
            points = [point(a,t,h),point(a,s,k),point(b,s,k),point(b,t,h)]
            uv = [(0,t),(0,s),(1,s),(1,t)]
            face(points[::-1] if inside else points,tile,uv[::-1] if inside else uv)
    def join(a,b,t,h,k,tile):
        face([point(a,t,h),point(a,t,k),point(b,t,k),point(b,t,h)],tile)
    def stud(u,t,h):
        pin(point(u,t,h),point(u,t,h+.005),.0065,STEEL)
    steps = [0,.075,.21,.36,.62,.82,.97,1]
    # A recessed sliding strip spans adjacent petals, including at maximum opening.
    a,b = .36,.76
    strip(a,b,[(t,-.043) for t in steps],DARK)
    strip(a,b,[(t,-.048) for t in steps],HOT,True)
    join(a,b,1,-.043,-.048,STEEL)
    strip(.478,.522,[(t,-.039) for t in steps],COLD)
    outside = STEEL if eagle else CARBON
    for a,b in [(-.432,-.39),(-.39,0),(0,.39),(.39,.432)]:
        edge = abs(a)>.38 and abs(b)>.38
        strip(a,b,[(t,-.004 if edge else 0) for t in steps],COLD if edge else outside)
        strip(a,b,[(t,-.034) for t in steps],LINER if not edge else HOT,True)
        join(a,b,1,-.004 if edge else 0,-.009,STEEL if not edge else DARK)
        join(a,b,1,-.009,-.028,CARBON if not edge else DARK)
        join(a,b,1,-.028,-.034,TITANIUM)
        join(a,b,0,-.034,-.004 if edge else 0,DARK)
        strip(a,b,[(.946,.001),(.977,.002),(1,.001)],BRONZE if not edge else STEEL)
    for side in [-1,1]:
        for u,h,k in [(.432,-.004,-.034),(.39,0,-.004)]:
            for t,s in zip(steps,steps[1:]):
                pts = [point(side*u,t,h),point(side*u,t,k),point(side*u,s,k),point(side*u,s,h)]
                face(pts if side<0 else pts[::-1],DARK)
        u = side*.331
        strip(u-.014,u+.014,[(t,.0017) for t in steps],DARK)
        strip(u-.013,u+.013,[(t,-.036) for t in steps],HOT,True)
        for t in [.05,.91]:
            stud(u,t,.002)
    if eagle:
        # Exposed bridge, side rails and paired lugs distinguish the Eagle's silhouette.
        for side in [-1,1]:
            u = .237*side
            pin(point(u,.06,.014),point(u*.47,.62,.043),.017,BRONZE)
            pin(point(u*.47,.62,.043),point(u,.916,.016),.011,BRIGHT)
            pin(point(u,.09,.012),point(u*.83,.24,.027),.022,DARK)
            pin(point(u,.25,.026),point(u*.58,.51,.039),.012,BRIGHT)
            for t in [.065,.911]:
                pin(point(u,t,-.004),point(u,t,.021),.023,STEEL)
        pin(point(-.235,.62,.043),point(.235,.62,.043),.022,COLD)
        pin(point(0,.62,0),point(0,.62,.039),.029,STEEL)
        pin(point(-.36,.06,.012),point(.36,.06,.012),.017,BRIGHT)
    else:
        for u in (-.28,.28):
            strip(u-.012,u+.012,[(t,.003) for t in steps[1:-1]],COLD)
        strip(-.378,.378,[(.008,.003),(.061,.004),(.075,.001)],BRONZE)
        for u in (-.165,.165):
            stud(u,.043,.005)


def geometry(key, part):
    verts.clear()
    faces.clear()
    coords.clear()
    if part=='Liner':
        liner(key)
    else:
        petal(key,part=='PetalSeal')
    return verts, faces, coords


def export(key, part):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    geometry(key, part)
    name = key+'_'+part
    label = name if key=='F15E' else 'Body'
    mesh = bpy.data.meshes.new(label)
    mesh.from_pydata(verts, [], faces)
    layer = mesh.uv_layers.new(name="Finish")
    layer.data.foreach_set("uv", np.asarray(coords,dtype='f').ravel())
    assert not mesh.validate()
    if key == 'F16C' and part == 'PetalFlap':
        # Blend reflections across the crown while retaining crisp shoulders and folded edges.
        groups = {}
        for poly in mesh.polygons:
            u,v = coords[poly.loop_start]
            if int(u*4)+4*int(v*4) == GRAPHITE:
                poly.use_smooth = True
                for i in poly.loop_indices:
                    groups.setdefault(verts[i], []).append((i,poly.index))
        normals = [Vector() for _ in mesh.loops]
        for corners in groups.values():
            normal = sum((mesh.polygons[face].normal for _,face in corners),Vector()).normalized()
            for i,_ in corners:
                normals[i] = normal
        mesh.normals_split_custom_set(normals)
    mesh.materials.append(bpy.data.materials.new("Eagle_Exhaust" if key=='F15E' else "ISA_FC_Exhaust"))
    model = bpy.data.objects.new(label,mesh)
    bpy.context.scene.collection.objects.link(model)
    bpy.context.view_layer.objects.active = model
    model.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(OUT/(name+'.fbx')),use_selection=True,object_types={'MESH'},
                             axis_forward='-Z',axis_up='Y',use_triangles=True,add_leaf_bones=False,bake_anim=False,path_mode='STRIP')
    print('CHECK',name,len(mesh.loop_triangles))


verts, faces, coords = [], [], []
if __name__ == "__main__":
    OUT = Path(sys.argv[sys.argv.index("--")+1])
    OUT.mkdir(exist_ok=True, parents=True)
    finish()
    for aircraft in SHAPES:
        export(aircraft,'Liner')
        export(aircraft,'PetalFlap')
    export('F16C','PetalSeal')
