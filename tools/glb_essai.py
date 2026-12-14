#!/usr/bin/env python3
"""Écrit un petit .glb « comme Blender » pour les essais de l'import (admin → Modèles 3D → Décors / Meubles → Importer un .glb).

    python3 tools/glb_essai.py <sortie.glb> [texture.png]

Un cube de 1 m posé sur le sol, dans un nœud tourné, déplacé et agrandi (TRS), avec normales, TEXCOORD_0, indices sur 16 bits,
un matériau baseColorFactor + baseColorTexture dont l'image est DANS le .glb (bufferView), comme l'export « glTF Binary » de
Blender. Le scénario (étape 71, tools/test_pc.sh base) vérifie que le jeu le lit, texture comprise.
"""
import json
import os
import struct
import sys

RACINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')


def cube():
    P, N, U, I = [], [], [], []
    faces = [((1, 0, 0), (0, 0, -1), (0, 1, 0)), ((-1, 0, 0), (0, 0, 1), (0, 1, 0)), ((0, 1, 0), (1, 0, 0), (0, 0, -1)),
             ((0, -1, 0), (1, 0, 0), (0, 0, 1)), ((0, 0, 1), (1, 0, 0), (0, 1, 0)), ((0, 0, -1), (-1, 0, 0), (0, 1, 0))]
    for n, u, v in faces:
        b = len(P)
        for a, c in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            P.append([0.5 * (n[k] + a * u[k] + c * v[k]) + (0.5 if k == 1 else 0) for k in range(3)])
            N.append(list(n)); U.append([(a + 1) / 2, 1 - (c + 1) / 2])
        I += [b, b + 1, b + 2, b, b + 2, b + 3]
    return P, N, U, I


def ecrire(sortie, png):
    P, N, U, I = cube()
    morceaux, vues, acc = [], [], []

    def ajouter(data, cible=None):
        while sum(len(m) for m in morceaux) % 4:
            morceaux.append(b'\0')
        o = sum(len(m) for m in morceaux); morceaux.append(data)
        v = {'buffer': 0, 'byteOffset': o, 'byteLength': len(data)}
        if cible:
            v['target'] = cible
        vues.append(v); return len(vues) - 1

    def flottants(l, k, typ, mm=False):
        d = b''.join(struct.pack('<%df' % k, *e) for e in l)
        a = {'bufferView': ajouter(d, 34962), 'componentType': 5126, 'count': len(l), 'type': typ}
        if mm:
            a['min'] = [min(e[i] for e in l) for i in range(k)]; a['max'] = [max(e[i] for e in l) for i in range(k)]
        acc.append(a); return len(acc) - 1
    ip = flottants(P, 3, 'VEC3', True); inn = flottants(N, 3, 'VEC3'); iu = flottants(U, 2, 'VEC2')
    acc.append({'bufferView': ajouter(struct.pack('<%dH' % len(I), *I), 34963), 'componentType': 5123, 'count': len(I), 'type': 'SCALAR'})
    ii = len(acc) - 1
    img = ajouter(png)
    doc = {'asset': {'version': '2.0', 'generator': 'tools/glb_essai.py (comme Khronos glTF Blender I/O)'},
           'scene': 0, 'scenes': [{'nodes': [0]}],
           'nodes': [{'name': 'Racine', 'children': [1]},
                     {'name': 'Cube', 'mesh': 0, 'translation': [0.2, 0, 0], 'rotation': [0, 0.38268343, 0, 0.92387953], 'scale': [0.8, 1.2, 0.8]}],
           'meshes': [{'name': 'Cube', 'primitives': [{'attributes': {'POSITION': ip, 'NORMAL': inn, 'TEXCOORD_0': iu}, 'indices': ii, 'material': 0}]}],
           'materials': [{'name': 'Bois', 'pbrMetallicRoughness': {'baseColorFactor': [1, 0.9, 0.8, 1], 'baseColorTexture': {'index': 0},
                                                                    'metallicFactor': 0, 'roughnessFactor': 0.8}}],
           'textures': [{'sampler': 0, 'source': 0}], 'samplers': [{'magFilter': 9728, 'minFilter': 9728}],
           'images': [{'name': 'bois', 'mimeType': 'image/png', 'bufferView': img}],
           'accessors': acc, 'bufferViews': vues}
    binaire = b''.join(morceaux)
    while len(binaire) % 4:
        binaire += b'\0'
    doc['buffers'] = [{'byteLength': len(binaire)}]
    j = json.dumps(doc, separators=(',', ':')).encode()
    while len(j) % 4:
        j += b' '
    tout = struct.pack('<III', 0x46546C67, 2, 12 + 8 + len(j) + 8 + len(binaire)) + struct.pack('<II', len(j), 0x4E4F534A) + j \
        + struct.pack('<II', len(binaire), 0x004E4942) + binaire
    with open(sortie, 'wb') as f:
        f.write(tout)
    return len(tout)


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    png = open(sys.argv[2] if len(sys.argv) > 2 else os.path.join(RACINE, 'contenu', 'textures', 'bois.png'), 'rb').read()
    print('%s : %d octets' % (sys.argv[1], ecrire(sys.argv[1], png)))
