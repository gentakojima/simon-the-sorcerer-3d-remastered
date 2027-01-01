"""Solve shared UVs and export the geometry beneath the firing range."""
import argparse
from pathlib import Path
import struct
import numpy as np
import acre_floor
import model_images

PROJECTION = [[.000224161754,-.000089328691],
              [-.000088299540,-.000226774431]]
# L3, L4, L7, L8, L11. Unwrap the adjacent patches into the Acre Gap tile.
# The same integer offset must apply at both ends of a shared edge.
NEIGHBORS = {0x06b5cd90: (-1,-3), 0x06beaee0: (-1,-3), 0x0826e4b0: (-2,3),
             0x08270c60: (2,-5), 0x082714a0: (0,1)}


def mesh(data, key):
    start = acre_floor.shape(data,key)
    pos = start+103+data[start]
    n = struct.unpack_from("<H",data,pos-6)[0]
    tex = pos+24*n+28
    count = struct.unpack_from("<H",data,tex-8)[0]
    def triples(offset, number, dtype):
        return np.frombuffer(data,dtype,number*3,offset).reshape(-1,3)
    return (triples(pos,n,"<f4").astype(float), triples(tex,n,"<f4")[:,:2],
            triples(tex+12*n+8+16*count,count,"<u2"))


def bake(data):
    acre_floor.check(data)
    # These shapes have the same local axes. Match split vertices across seams.
    points, order, faces = [], [], []
    def vertex(p):
        for i,q in enumerate(points):
            if (p-q)@(p-q) < .04**2:
                return i
        points.append(p)
        return len(points)-1
    for key,_ in acre_floor.MEADOW:
        xyz,_,tri = mesh(data,key)
        indices = np.array([vertex(p) for p in xyz])
        order.extend(indices)
        faces.extend(indices[tri])
    xyz, tri = np.array(points), np.array(faces)
    # The original Acre Gap mapping is affine with a slight rotation.
    base = xyz[:,:2] @ PROJECTION - [5.123825248,6.104652462]
    fixed = {}
    for key,shift in NEIGHBORS.items():
        pts,uv,_ = mesh(data,key)
        for p,q in zip(pts,uv):
            for i in np.flatnonzero(np.sum((xyz-p)**2,axis=1)<.04**2):
                fixed[i] = q+shift-base[i]
    # At the two outer ends of L11 let it win over L7 and L8. At the
    # L4/L8 corner neither image agrees and pinning it folds or stretches
    # a narrow triangle. Let it move with the interior.
    del fixed[order[64]]
    # Preserve the projection under the booth, the entrance and the range.
    anchors = tri[[206,174,100,169,170,171,172,187,204,205,207]]
    for i in anchors.ravel():
        fixed[i] = (0.,0.)
    # Minimize area-weighted texture gradient changes over the triangles.
    # Shared vertices have exactly one unknown, even across separate meshes.
    edge = base[tri[:,1:]]-base[tri[:,0],None]
    area = np.abs(np.linalg.det(edge))
    shape = np.eye(len(base))[tri]
    D = np.linalg.inv(edge) @ (shape[:,1:]-shape[:,0,None])
    D = D.reshape(-1,len(base))
    delta = np.zeros_like(base)
    delta[list(fixed)] = list(fixed.values())
    free = np.delete(np.arange(len(base)),list(fixed))
    # Reweight high distortion smoothly to avoid concentrating all the
    # error in a single corner while the neighboring faces barely change.
    centers = base[tri].mean(axis=1)
    for i,radius in ((206,.35),(100,.65)):
        area[np.linalg.norm(centers-centers[i],axis=1)<radius] *= 5
    for _ in range(20):
        error = np.sum((D@delta).reshape(-1,4)**2,axis=1)
        K = (D.T*np.repeat(area*(1+5*error),2)) @ D
        delta[free] -= .5*np.linalg.solve(K[free][:,free],K[free]@delta)
    uv = (base+delta).astype("<f4")
    out = uv[np.array(order)]
    jac = (D @ uv).reshape(-1,2,2)
    stretch = np.linalg.svd(jac,compute_uv=False)
    if np.min(np.linalg.det(jac))<=0 or stretch.min()<.50 or stretch.max()>2.10:
        raise ValueError("Invalid meadow mapping")
    return out


def border_uv(data, meadow):
    """Match the short L4/L8 seam and let one interior L8 vertex relax."""
    a = meadow[64].astype(float)
    rows = []
    for key, corner, indices in ((0x06beaee0, 0, (1, 4, 6)),
                                 (0x08270c60, 17, (16, 18, 19, 10))):
        xyz, uv, faces = mesh(data, key)
        xy = xyz[:,:2] @ PROJECTION
        # First four columns multiply B, C, D and E. Last two are the
        # fixed part of the displacement from the Acre Gap projection.
        field = np.zeros((len(xy), 6))
        field[:, 4:] = uv + NEIGHBORS[key]
        field[corner, 4:] = a
        field[list(indices)] = np.eye(6)[:len(indices)]
        field[:, 4:] -= xy
        f = faces[np.isin(faces, indices).any(axis=1)]
        edges = xy[f[:, 1:]] - xy[f[:, 0], None]
        rows.extend(np.linalg.solve(edges, field[f[:, 1:]] - field[f[:, 0], None]))
    grad = np.array(rows).reshape(-1, 6)
    d, bias = grad[:, :4], grad[:, 4:]
    def fit(w):
        return np.linalg.solve((d.T*w) @ d, -(d.T*w) @ bias)
    p = fit(1.)
    for _ in range(120):
        error = np.sum((d @ p + bias).reshape(-1, 4)**2, axis=1)
        p += .05 * (fit(np.repeat((.1+error)**4, 2)) - p)
    # Match the order in RIM. Translate each copy by whole tile turns
    # to meet the unchanged vertices of its own mesh.
    l4,l8,l7 = acre_floor.RIM
    corner = np.vstack((a,p))
    fifth = sum(n for _,n in acre_floor.MEADOW[:2])
    return np.vstack((corner[:4]-NEIGHBORS[l4[0]],
                      np.vstack((corner,meadow[53]))-NEIGHBORS[l8[0]],
                      meadow[fifth+8]-NEIGHBORS[l7[0]]))


def export(data,folder):
    uv = bake(data)
    points = np.vstack((uv,border_uv(data,uv)))
    (folder/"Meadow.uv").write_bytes(points.astype("<f4").tobytes())
    # Collect the small wear map only from the user's installed model.
    tile = next(im for im in model_images.images(data) if im.address == 0x06b42d80)
    with (folder/"terrain").open("wb") as stream:
        stream.write(data[tile.start+12:tile.end])
        def pixel(x,y):
            u,v = acre_floor.lawn_uv(x,y)
            return 1024*u,2048*v
        outline = list(acre_floor.lawn_points(data))
        for i in (0,1,2,4,5,3):
            stream.write(struct.pack("<2f",*pixel(*outline[i])))
        # Transform GROUNDGNOMECON to the coordinate space of the elevated
        # lawn. Positions come from the parent NiNode's rotation and origin.
        xyz,_,faces = mesh(data,acre_floor.MEADOW[1][0])
        offset = acre_floor.MEADOW[0][1]
        for index in faces.ravel():
            x,y,_ = xyz[index]
            world = (.930417538*x-.366501302*y-29552.5625,
                     .366501302*x+.930417538*y+641.06933594)
            stream.write(struct.pack("<4f",*pixel(*world),*uv[offset+index]))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path)
    parser.add_argument("output",type=Path)
    args = parser.parse_args()
    export(args.source.read_bytes(),args.output)
