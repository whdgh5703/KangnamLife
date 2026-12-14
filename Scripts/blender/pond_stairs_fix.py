# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""연못(K58) 고가데크 계단 보정 — export_campus.py 에서 exec 로 불림 (단독 실행도 가능: 결과만 출력)
문제: 계단 4곳의 맨 윗단이 고가데크 바닥보다 ~1m 낮게 끝나고(분리), 데크 난간이 계단 들어오는 곳을 그대로 막음.
보정: 1) 계단 단 높이를 데크 높이까지 늘림(디딤판 위치는 그대로, 단 높이 12.5→~17cm)
      2) 계단 위·아래 끝에서 난간을 계단 폭만큼 Boolean 으로 잘라냄
"""
import bpy, bmesh
from mathutils import Vector
from mathutils.bvhtree import BVHTree


def _components(bm):
    bm.verts.ensure_lookup_table()
    seen = set(); out = []
    for v in bm.verts:
        if v.index in seen:
            continue
        st = [v]; comp = []; seen.add(v.index)
        while st:
            x = st.pop(); comp.append(x)
            for e in x.link_edges:
                y = e.other_vert(x)
                if y.index not in seen:
                    seen.add(y.index); st.append(y)
        out.append(comp)
    return out


def fix_pond_stairs():
    st = bpy.data.objects.get("K58_고가데크_계단")
    rails = [o for o in (bpy.data.objects.get("K58_고가데크_난간"), bpy.data.objects.get("K58_데크_난간_볼라드")) if o]
    if not st:
        print("POND stairs: none"); return
    M = st.matrix_world; Mi = M.inverted()
    bm = bmesh.new(); bm.from_mesh(st.data)
    comps = _components(bm)
    info = []
    for c in comps:
        w = [M @ v.co for v in c]
        mn = Vector([min(p[i] for p in w) for i in range(3)]); mx = Vector([max(p[i] for p in w) for i in range(3)])
        info.append((c, mn, mx))
    ZB = min(i[1].z for i in info)
    steps = [i for i in info if i[1].z < ZB + 0.03 and max(i[2].x - i[1].x, i[2].y - i[1].y) < 1.6]
    slabs = [i for i in info if max(i[2].x - i[1].x, i[2].y - i[1].y) > 5.0]
    # 데크 바닥 BVH
    verts = []; polys = []
    sidx = {v.index for i in slabs for v in i[0]}
    remap = {}
    for f in bm.faces:
        if all(v.index in sidx for v in f.verts):
            ids = []
            for v in f.verts:
                if v.index not in remap:
                    remap[v.index] = len(verts); verts.append(M @ v.co)
                ids.append(remap[v.index])
            polys.append(ids)
    bvh = BVHTree.FromPolygons(verts, polys)
    # 계단 단을 묶음(run)으로
    n = len(steps); g = list(range(n))
    def f(i):
        while g[i] != i:
            g[i] = g[g[i]]; i = g[i]
        return i
    for i in range(n):
        for j in range(i + 1, n):
            a, b = steps[i], steps[j]
            if all(a[1][k] - 0.35 <= b[2][k] and b[1][k] - 0.35 <= a[2][k] for k in range(2)):
                g[f(i)] = f(j)
    runs = {}
    for i in range(n):
        runs.setdefault(f(i), []).append(steps[i])
    cutters = []
    for run in runs.values():
        run.sort(key=lambda s: s[2].z)
        lo, hi = run[0], run[-1]
        cl = (lo[1] + lo[2]) / 2; ch = (hi[1] + hi[2]) / 2
        d = Vector((ch.x - cl.x, ch.y - cl.y, 0))
        if d.length < 0.3:
            continue
        d.normalize()
        top = hi[2].z
        deck = None
        for t in [k * 0.1 for k in range(0, 25)]:
            p = Vector((ch.x + d.x * t, ch.y + d.y * t, top + 3.0))
            hit = bvh.ray_cast(p, Vector((0, 0, -1)), 6.0)
            if hit[0] is not None and hit[0].z > top - 0.3:
                deck = hit[0].z; break
        if deck is None:
            print("POND stair run no deck", [round(v, 2) for v in ch]); continue
        gap = deck - top
        if gap > 0.06:
            k = (deck - ZB) / (top - ZB)
            for s in run:
                for v in s[0]:
                    w = M @ v.co
                    w.z = ZB + (w.z - ZB) * k
                    v.co = Mi @ w
        # 난간 절단 상자: 계단 폭(진행 방향에 수직) + 여유
        side = Vector((-d.y, d.x, 0))
        wpts = [M @ v.co for s in run for v in s[0]]
        ws = [p.dot(side) for p in wpts]
        half = (max(ws) - min(ws)) / 2 + 0.12
        mid = (max(ws) + min(ws)) / 2
        def box(center_along, depth, z0, z1, ref):
            base = ref + d * center_along
            base = base - side * base.dot(side) + side * mid
            return [(base + d * (sa * depth / 2) + side * (sb * half), z0, z1) for sa, sb in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        cutters.append(box(0.3, 0.9, deck - 0.4, deck + 2.5, Vector((ch.x, ch.y, 0))))      # 위: 데크 가장자리 난간
        cutters.append(box(-0.9, 2.2, ZB - 0.5, ZB + 2.0, Vector((cl.x, cl.y, 0))))          # 아래: 산책로 난간
        print("POND stair run", [round(v, 2) for v in ch], "top", round(top, 2), "deck", round(deck, 2), "gap", round(gap, 2), "steps", len(run))
    bm.to_mesh(st.data); bm.free(); st.data.update()
    if not cutters or not rails:
        return
    cb = bmesh.new()
    for q in cutters:
        vb = [cb.verts.new((p.x, p.y, z0)) for p, z0, z1 in q]
        vt = [cb.verts.new((p.x, p.y, z1)) for p, z0, z1 in q]
        cb.faces.new(list(reversed(vb))); cb.faces.new(vt)
        for i in range(4):
            j = (i + 1) % 4; cb.faces.new((vb[i], vb[j], vt[j], vt[i]))
    bmesh.ops.recalc_face_normals(cb, faces=cb.faces)
    cm = bpy.data.meshes.new("POND_STAIR_CUTTER"); cb.to_mesh(cm); cb.free()
    cut = bpy.data.objects.new("POND_STAIR_CUTTER", cm)
    bpy.context.scene.collection.objects.link(cut); cut.hide_set(True); cut.hide_render = True
    for r in rails:
        md = r.modifiers.new("STAIR_CUT", "BOOLEAN"); md.operation = 'DIFFERENCE'; md.solver = 'EXACT'; md.object = cut
    print("POND rail cut at stairs", len(cutters), "boxes")


if __name__ == "__main__":
    fix_pond_stairs()
    dg = bpy.context.evaluated_depsgraph_get(); dg.update()
    for nm in ("K58_고가데크_난간", "K58_데크_난간_볼라드"):
        o = bpy.data.objects[nm]
        print("RAILV", nm, len(o.data.vertices), "->", len(o.evaluated_get(dg).data.vertices))
# [AI] 끝
