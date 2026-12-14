# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""학생식당 음식 그림 생성 (PIL + numpy)
- T_Food_<메뉴>.png    : 키오스크 메뉴 사진 (512x384) — 나무 식탁 위 비스듬히 본 음식 + 반찬, 조명·그림자·피사계 심도
- T_FoodTop_<이름>.png : 위에서 본 그릇째 음식 (512x512, 배경 투명) — 3D 식판·배식대 위에 올리는 그림
python Scripts/gen_food_images.py  →  SourceArt/UI/ (phase A 에서 /Game/KNU/UI/Textures 로 임포트)
"""
import math
import os
import random

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = os.path.join(os.path.dirname(__file__), "..", "SourceArt", "UI")
N = 1024                       # 위에서 본 그림 작업 해상도 (512 로 줄여 저장)
LIGHT = np.array([-0.6, -0.75])  # 왼쪽 위에서 오는 빛


# ----------------------------------------------------------------------------- 기본 도구
def blur(a, r):
    if r <= 0:
        return a
    im = Image.fromarray(np.clip(a * 255, 0, 255).astype(np.uint8))
    return np.asarray(im.filter(ImageFilter.GaussianBlur(r)), dtype=np.float32) / 255.0


def noise(rng, scale, octaves=3, size=N):
    """0..1 값 노이즈 (여러 옥타브)"""
    out = np.zeros((size, size), np.float32)
    amp, tot = 1.0, 0.0
    for o in range(octaves):
        s = max(2, int(size / (scale / (2 ** o))))
        base = rng.random((s, s)).astype(np.float32)
        im = Image.fromarray((base * 255).astype(np.uint8)).resize((size, size), Image.BICUBIC)
        out += np.asarray(im, np.float32) / 255.0 * amp
        tot += amp
        amp *= 0.5
    out /= tot
    return (out - out.min()) / (out.max() - out.min() + 1e-6)


def mask_from(draw_fn, size=N, aa=1.2):
    im = Image.new("L", (size, size), 0)
    draw_fn(ImageDraw.Draw(im))
    if aa:
        im = im.filter(ImageFilter.GaussianBlur(aa))
    return np.asarray(im, np.float32) / 255.0


def ellipse(cx, cy, rx, ry, size=N, aa=1.2):
    return mask_from(lambda d: d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=255), size, aa)


def poly(pts, size=N, aa=1.2):
    return mask_from(lambda d: d.polygon(pts, fill=255), size, aa)


def shade(m, r=18, k=5.0):
    """마스크를 높이로 보고 빛 방향 경사로 음영 (볼록하게)"""
    h = blur(m, r)
    gy, gx = np.gradient(h)
    s = 1.0 + k * (gx * LIGHT[0] + gy * LIGHT[1]) * r
    return np.clip(s, 0.45, 1.6)


LV = np.array([-0.45, -0.55, 0.70]); LV = LV / np.linalg.norm(LV)
HV = (LV + np.array([0, 0, 1.0])); HV = HV / np.linalg.norm(HV)


def lit(height, strength=60.0, gloss=0.0, power=40.0, amb=0.42):
    """높이맵 → (확산광 배율, 반사광) : 법선 = (-dh/dx, -dh/dy, 1/strength)"""
    gy, gx = np.gradient(height)
    nx, ny, nz = -gx * strength, -gy * strength, np.ones_like(height)
    ln = np.sqrt(nx * nx + ny * ny + nz * nz)
    nx, ny, nz = nx / ln, ny / ln, nz / ln
    dif = amb + (1 - amb) * np.clip(nx * LV[0] + ny * LV[1] + nz * LV[2], 0, 1) / LV[2]
    sp = np.clip(nx * HV[0] + ny * HV[1] + nz * HV[2], 0, 1) ** power * gloss
    return np.clip(dif, 0.25, 1.35), sp


def blobpts(rng, x, y, rx, ry, rot=0.0, wob=0.18, n=28):
    k1, k2, k3 = rng.uniform(0, 6.28, 3)
    a1, a2, a3 = rng.uniform(0, wob, 3)
    pts = []
    for t in np.linspace(0, 2 * math.pi, n, endpoint=False):
        r = 1 + a1 * math.sin(2 * t + k1) + a2 * math.sin(3 * t + k2) + a3 * 0.6 * math.sin(5 * t + k3)
        px, py = rx * r * math.cos(t), ry * r * math.sin(t)
        pts.append((x + px * math.cos(rot) - py * math.sin(rot), y + px * math.sin(rot) + py * math.cos(rot)))
    return pts


def blob(rng, x, y, rx, ry, rot=0.0, wob=0.18, aa=1.5):
    return poly(blobpts(rng, x, y, rx, ry, rot, wob), aa=aa)


class Canvas:
    def __init__(self, size=N):
        self.rgb = np.zeros((size, size, 3), np.float32)
        self.a = np.zeros((size, size), np.float32)

    def paint(self, m, col, sh=None, alpha=1.0):
        col = np.asarray(col, np.float32) / 255.0
        if col.ndim == 1:
            col = np.broadcast_to(col, self.rgb.shape)
        if sh is not None:
            col = col * sh[..., None]
        m = np.clip(m * alpha, 0, 1)[..., None]
        self.rgb = self.rgb * (1 - m) + col * m
        self.a = np.maximum(self.a, m[..., 0])

    def lit(self, m, col, height, strength=60.0, gloss=0.0, power=40.0, amb=0.42, alpha=1.0, spec_col=(1, 1, 1)):
        dif, sp = lit(height, strength, gloss, power, amb)
        col = np.asarray(col, np.float32)
        if col.ndim == 1:
            col = np.broadcast_to(col / 255.0, self.rgb.shape)
        elif col.max() > 1.5:
            col = col / 255.0
        out = col * dif[..., None] + sp[..., None] * np.asarray(spec_col, np.float32)[None, None, :]
        mm = np.clip(m * alpha, 0, 1)[..., None]
        self.rgb = self.rgb * (1 - mm) + out * mm
        self.a = np.maximum(self.a, mm[..., 0])

    def ao(self, m, r=10, amt=0.35):
        """물체 주변 바닥에 드리우는 부드러운 그림자"""
        self.darken(np.clip(blur(m, r) - m, 0, 1) * 1.6, amt)

    def darken(self, m, amt):
        self.rgb *= (1 - np.clip(m, 0, 1) * amt)[..., None]

    def spec(self, m, amt=0.8):
        self.rgb = self.rgb + (1 - self.rgb) * (np.clip(m, 0, 1) * amt)[..., None]

    def image(self, out=512):
        rgba = np.dstack([np.clip(self.rgb, 0, 1), np.clip(self.a, 0, 1)])
        im = Image.fromarray((rgba * 255).astype(np.uint8), "RGBA")
        return im.resize((out, out), Image.LANCZOS)


def tint(base, var, nz, amt=1.0):
    """기본색 ± 노이즈 변화 (H×W×3)"""
    b = np.asarray(base, np.float32)
    v = np.asarray(var, np.float32)
    return b[None, None, :] + (nz[..., None] - 0.5) * 2 * v[None, None, :] * amt


def speckle(rng, m, n, rmin, rmax, size=N):
    """마스크 안에 작은 점들 (튀김옷 부스러기, 깨 등)"""
    ys, xs = np.nonzero(m > 0.6)
    im = Image.new("L", (size, size), 0)
    d = ImageDraw.Draw(im)
    if len(xs) == 0:
        return np.zeros((size, size), np.float32)
    for _ in range(n):
        i = rng.integers(len(xs))
        r = rng.uniform(rmin, rmax)
        d.ellipse([xs[i] - r, ys[i] - r * rng.uniform(0.6, 1.0), xs[i] + r, ys[i] + r], fill=255)
    return np.asarray(im.filter(ImageFilter.GaussianBlur(0.8)), np.float32) / 255.0


# ----------------------------------------------------------------------------- 그릇
def plate(c, cx, cy, r, col=(246, 245, 241)):
    m = ellipse(cx, cy, r, r)
    well = ellipse(cx, cy, r * 0.76, r * 0.76, aa=r * 0.07)
    h = blur(m, 4) * 0.5 + (1 - well) * 0.5 * m
    c.lit(m, col, blur(h, 6), strength=40, gloss=0.5, power=60)
    return ellipse(cx, cy, r * 0.78, r * 0.78)


def bowl(c, cx, cy, r, outer=(244, 243, 239), inner=(236, 234, 229), metal=False):
    m = ellipse(cx, cy, r, r)
    inn = ellipse(cx, cy, r * 0.88, r * 0.88, aa=2)
    if metal:
        ang = np.arctan2(np.arange(N)[:, None] - cy, np.arange(N)[None, :] - cx)
        band = (0.7 + 0.3 * np.cos(ang * 2 + 0.8))[..., None] * np.array([205, 208, 213], np.float32)[None, None, :]
        c.lit(m, band, blur(m, 6) * 0.6, strength=40, gloss=0.9, power=30)
        c.lit(inn, (178, 182, 188), 1 - blur(inn, r * 0.12), strength=30, gloss=0.6, power=20)
    else:
        c.lit(m, outer, blur(m, 6) * 0.6, strength=40, gloss=0.6, power=50)
        # 안쪽은 오목: 빛 반대편 벽이 밝음
        c.lit(inn, inner, 1 - blur(inn, r * 0.14), strength=26, gloss=0.25, power=30)
    return ellipse(cx, cy, r * 0.84, r * 0.84)


def ttukbaegi(c, cx, cy, r):
    """뚝배기 (검은 유약 돌냄비)"""
    m = ellipse(cx, cy, r, r)
    c.lit(m, (58, 46, 40), blur(m, 10) * 0.7, strength=40, gloss=0.55, power=25)
    inn = ellipse(cx, cy, r * 0.85, r * 0.85, aa=2)
    c.lit(inn, (34, 26, 23), 1 - blur(inn, 20), strength=30, gloss=0.3, power=20)
    return ellipse(cx, cy, r * 0.81, r * 0.81)


# ----------------------------------------------------------------------------- 음식 재료
def rice_mound(c, rng, cx, cy, rx, ry, inside=None):
    m = blob(rng, cx, cy, rx, ry, wob=0.06, aa=3)
    if inside is not None:
        m = m * inside
    ys, xs = np.nonzero(m > 0.5)
    im = Image.new("L", (N, N), 0)
    d = ImageDraw.Draw(im)
    for _ in range(int(len(xs) / 34)):
        i = rng.integers(len(xs))
        x, y = xs[i], ys[i]
        a = rng.uniform(0, math.pi)
        L, W = rng.uniform(6.5, 9), rng.uniform(3.0, 4.0)
        d.ellipse([x - L, y - W, x + L, y + W], fill=int(rng.uniform(150, 255)))
        if rng.random() < 0.5:
            im2 = im.rotate(0)
    grains = np.asarray(im.rotate(0).filter(ImageFilter.GaussianBlur(1.2)), np.float32) / 255.0
    # 낟알마다 방향이 달라 보이도록 회전한 두 겹을 섞음
    im3 = Image.new("L", (N, N), 0)
    d3 = ImageDraw.Draw(im3)
    for _ in range(int(len(xs) / 40)):
        i = rng.integers(len(xs))
        x, y = xs[i], ys[i]
        d3.ellipse([x - 3.5, y - 7.5, x + 3.5, y + 7.5], fill=int(rng.uniform(150, 255)))
    grains = np.maximum(grains, np.asarray(im3.filter(ImageFilter.GaussianBlur(1.2)), np.float32) / 255.0)
    h = blur(m, rx * 0.35) * 1.0 + grains * 0.035
    col = np.broadcast_to(np.array([242, 240, 233], np.float32), (N, N, 3)) * (0.93 + grains[..., None] * 0.09)
    c.ao(m, 10, 0.3)
    c.lit(m, col, h, strength=70, gloss=0.35, power=50, amb=0.55)
    return m


def scallion(c, rng, cx, cy, rx, ry, n=24, size=7, inside=None):
    for _ in range(n):
        a, rr = rng.uniform(0, 2 * math.pi), math.sqrt(rng.random())
        x, y = cx + rr * rx * math.cos(a), cy + rr * ry * math.sin(a)
        s = size * rng.uniform(0.8, 1.2)
        ring = np.clip(ellipse(x, y, s, s * 0.85, aa=0.8) - ellipse(x, y, s * 0.6, s * 0.48, aa=0.8), 0, 1)
        if inside is not None:
            ring = ring * inside
        c.lit(ring, (88, 166, 58) if rng.random() < 0.7 else (176, 214, 120), blur(ring, 1.5), strength=40, gloss=0.4, power=30)


def sesame(c, rng, m, n):
    s = speckle(rng, m, n, 1.8, 2.6)
    c.lit(s, (240, 228, 190), blur(s, 1), strength=30, gloss=0.3)


def chunks(c, rng, inside, n, rmin, rmax, col, var, nzscale=20, gloss=0.6, power=30, wob=0.22, aspect=(0.55, 0.9), bump=0.04, rect=False, ao=0.35, region=None):
    """덩어리 재료 (고기·감자·두부 등) — 각각 그림자·질감·윤기"""
    nz = noise(rng, nzscale, 3)
    ys, xs = np.nonzero((region if region is not None else inside) > 0.6)
    allm = np.zeros((N, N), np.float32)
    for _ in range(n):
        i = rng.integers(len(xs))
        x, y = xs[i], ys[i]
        r = rng.uniform(rmin, rmax)
        if rect:
            a = rng.uniform(0, math.pi / 2)
            pts = [(x + r * math.cos(a + k * math.pi / 2) - r * 0.0, y + r * math.sin(a + k * math.pi / 2)) for k in range(4)]
            m = poly(pts, aa=2.5)
        else:
            m = blob(rng, x, y, r, r * rng.uniform(*aspect), rot=rng.uniform(0, math.pi), wob=wob)
        m = m * inside
        c.ao(m, 6, ao)
        h = blur(m, r * 0.3) + nz * bump
        cc = tint(col, var, noise(rng, 30, 2) * 0.5 + nz * 0.5)
        c.lit(m, cc, h, strength=55, gloss=gloss, power=power)
        allm = np.maximum(allm, m)
    return allm


# ----------------------------------------------------------------------------- 메뉴 (위에서 본 그림)
def top_tonkatsu(rng):
    c = Canvas()
    cx, cy = N / 2, N / 2
    inner = plate(c, cx, cy, 480)
    # 양배추 채 (오른쪽 위 수북이)
    cab = blob(rng, cx + 170, cy - 190, 175, 140, wob=0.1, aa=8) * inner
    im = Image.new("L", (N, N), 0)
    d = ImageDraw.Draw(im)
    for _ in range(1400):
        x, y = rng.uniform(cx - 20, cx + 360), rng.uniform(cy - 340, cy - 40)
        a0 = rng.uniform(0, 360)
        d.arc([x - 34, y - 8, x + 34, y + 8], a0, a0 + rng.uniform(60, 170), fill=int(rng.uniform(120, 255)), width=3)
    sh = np.asarray(im.filter(ImageFilter.GaussianBlur(0.6)), np.float32) / 255.0 * cab
    green = np.broadcast_to(np.array([214, 236, 170], np.float32), (N, N, 3)) * (1 - sh[..., None] * 0.0) + sh[..., None] * np.array([30, 14, 60], np.float32)
    c.ao(cab, 12, 0.35)
    c.lit(cab, green, blur(cab, 30) * 0.8 + sh * 0.05, strength=50, gloss=0.3, power=20)
    dr = blob(rng, cx + 190, cy - 170, 52, 30, wob=0.15, aa=3)
    c.lit(dr, (236, 216, 176), blur(dr, 8), strength=50, gloss=0.8, power=40)
    # 밥 (왼쪽 아래)
    rice_mound(c, rng, cx - 200, cy + 200, 150, 125)
    # 돈가스: 큰 커틀릿을 비스듬히 7조각으로 썰어 살짝 벌림
    crumb = noise(rng, 9, 3)
    crumb2 = noise(rng, 3, 2)
    cut_all = np.zeros((N, N), np.float32)
    for i in range(7):
        t = (i - 3) / 3.0
        x0 = cx - 40 + t * 225
        y0 = cy + 20 + t * 30
        pts = []
        for k in range(16):
            u = -1 + 2 * k / 15
            pts.append((x0 + 40 + math.sin(u * 1.2) * 4, y0 + u * (215 - abs(t) * 70)))
        for k in range(16):
            u = 1 - 2 * k / 15
            pts.append((x0 - 40 + math.sin(u * 1.2) * 4, y0 + u * (215 - abs(t) * 70)))
        m = poly(pts, aa=2)
        c.ao(m, 9, 0.45)
        h = blur(m, 14) * 0.9 + crumb * 0.12 + crumb2 * 0.05
        col = tint((196, 126, 48), (34, 26, 14), crumb * 0.6 + crumb2 * 0.4)
        c.lit(m, col, h, strength=70, gloss=0.35, power=25)
        # 단면 (연한 고기색) — 조각 왼쪽 가장자리
        cut = poly([(x0 - 38, y0 - 205 + abs(t) * 70), (x0 - 24, y0 - 205 + abs(t) * 70), (x0 - 24, y0 + 205 - abs(t) * 70), (x0 - 38, y0 + 205 - abs(t) * 70)], aa=1.5) * m
        c.lit(cut, (240, 222, 196), blur(cut, 2) + crumb2 * 0.02, strength=40, gloss=0.2)
        cut_all = np.maximum(cut_all, m)
    # 돈가스 소스: 가운데로 굵게 부은 윤기 있는 소스
    im = Image.new("L", (N, N), 0)
    pts = [(cx - 250 + k * 25, cy - 60 + math.sin(k * 0.7) * 30 + k * 6) for k in range(21)]
    ImageDraw.Draw(im).line(pts, fill=255, width=70, joint="curve")
    sm = np.asarray(im.filter(ImageFilter.GaussianBlur(10)), np.float32) / 255.0 * cut_all
    sm = np.clip((sm - 0.25) * 2.2, 0, 1)
    c.lit(sm, (84, 38, 18), blur(sm, 6) * 0.6 + crumb * 0.03, strength=60, gloss=1.2, power=60, alpha=0.95)
    return c


def top_kimchi_jjigae(rng):
    c = Canvas()
    cx, cy = N / 2, N / 2
    inner = ttukbaegi(c, cx, cy, 480)
    nz = noise(rng, 70, 4)
    c.lit(inner, tint((190, 52, 24), (26, 12, 6), nz), blur(inner, 30) * 0.2 + nz * 0.02, strength=40, gloss=0.25, power=30)
    # 김치 (붉은 잎, 줄기는 밝게)
    for _ in range(18):
        x, y = rng.uniform(cx - 280, cx + 280), rng.uniform(cy - 280, cy + 280)
        rot = rng.uniform(0, math.pi)
        m = blob(rng, x, y, rng.uniform(50, 80), rng.uniform(24, 36), rot, wob=0.25) * inner
        c.ao(m, 5, 0.3)
        c.lit(m, (204, 64, 30), blur(m, 8) * 0.6, strength=50, gloss=0.7, power=35, alpha=0.95)
        stem = blob(rng, x, y, rng.uniform(40, 60), 9, rot, wob=0.1) * m
        c.lit(stem, (238, 170, 120), blur(stem, 3) * 0.5, strength=40, gloss=0.6, power=35, alpha=0.8)
    # 두부
    chunks(c, rng, inner, 6, 46, 58, (248, 242, 226), (6, 6, 6), rect=True, gloss=0.3, bump=0.01)
    # 돼지고기
    chunks(c, rng, inner, 8, 30, 46, (222, 182, 158), (16, 16, 12), gloss=0.5, aspect=(0.4, 0.6))
    scallion(c, rng, cx, cy, 300, 300, 34, 9, inner)
    # 고춧가루·기름 방울
    c.lit(speckle(rng, inner, 500, 1.2, 2.2), (140, 20, 10), np.zeros((N, N), np.float32), amb=1.0)
    oil = speckle(rng, inner, 160, 3, 9) * inner
    c.lit(oil, (236, 112, 36), blur(oil, 2) * 0.6, strength=40, gloss=1.0, power=60, alpha=0.7)
    return c


def top_jeyuk(rng):
    c = Canvas()
    cx, cy = N / 2, N / 2
    inner = bowl(c, cx, cy, 480)
    rice_mound(c, rng, cx, cy, 395, 395, inner)
    region = ellipse(cx + 10, cy + 10, 320, 300)
    # 양파·양배추
    im = Image.new("L", (N, N), 0)
    d = ImageDraw.Draw(im)
    for _ in range(30):
        x, y = rng.uniform(cx - 250, cx + 250), rng.uniform(cy - 240, cy + 240)
        a0 = rng.uniform(0, 360)
        d.arc([x - 44, y - 18, x + 44, y + 18], a0, a0 + 130, fill=255, width=11)
    on = np.asarray(im.filter(ImageFilter.GaussianBlur(1.5)), np.float32) / 255.0 * region
    c.lit(on, (232, 190, 140), blur(on, 3) * 0.5, strength=40, gloss=0.8, power=40)
    meat = chunks(c, rng, inner, 120, 34, 58, (150, 40, 20), (28, 10, 6), nzscale=14, gloss=1.0, power=45, wob=0.3, aspect=(0.45, 0.75), bump=0.06, region=region)
    c.lit(speckle(rng, meat, 400, 1.2, 2.2) * meat, (110, 16, 8), np.zeros((N, N), np.float32), amb=1.0, alpha=0.8)
    sesame(c, rng, region, 110)
    scallion(c, rng, cx, cy, 240, 240, 30, 8)
    return c


def top_bibimbap(rng):
    c = Canvas()
    cx, cy = N / 2, N / 2
    inner = ttukbaegi(c, cx, cy, 480)
    c.lit(inner, (230, 226, 216), blur(inner, 20) * 0.3, strength=30)
    cols = [((226, 110, 34), 6), ((60, 128, 50), 5), ((242, 232, 196), 9), ((108, 72, 50), 6), ((40, 92, 36), 4), ((196, 56, 36), 4), ((232, 208, 92), 8)]
    n = len(cols)
    for i, (base, w) in enumerate(cols):
        a0, a1 = i * 2 * math.pi / n, (i + 1) * 2 * math.pi / n
        im = Image.new("RGB", (N, N), 0)
        hm = Image.new("L", (N, N), 0)
        d, dh = ImageDraw.Draw(im), ImageDraw.Draw(hm)
        for _ in range(900):
            a = rng.uniform(a0 + 0.05, a1 - 0.05)
            r = rng.uniform(150, 350)
            x, y = cx + r * math.cos(a), cy + r * math.sin(a)
            ln = rng.uniform(16, 42)
            b = a + rng.uniform(-0.6, 0.6)
            v = rng.uniform(0.8, 1.15)
            col = tuple(int(max(0, min(255, base[k] * v))) for k in range(3))
            seg = [(x - math.cos(b) * ln, y - math.sin(b) * ln), (x + math.cos(b) * ln, y + math.sin(b) * ln)]
            d.line(seg, fill=col, width=w)
            dh.line(seg, fill=int(rng.uniform(140, 255)), width=w)
        st = np.asarray(im, np.float32) / 255.0
        hh = np.asarray(hm.filter(ImageFilter.GaussianBlur(1.5)), np.float32) / 255.0
        sm = blur((st.max(axis=2) > 0.02).astype(np.float32), 1.0) * inner
        c.ao(sm, 4, 0.25)
        c.lit(sm, st, blur(sm, 10) * 0.6 + hh * 0.06, strength=60, gloss=0.5, power=30)
    eg = blob(rng, cx, cy - 10, 125, 112, wob=0.12, aa=4)
    c.ao(eg, 8, 0.3)
    c.lit(eg, (252, 251, 246), blur(eg, 16) * 0.5 + noise(rng, 20, 2) * 0.02, strength=40, gloss=0.6, power=40)
    edge = np.clip(eg - blob(rng, cx, cy - 10, 110, 98, wob=0.1, aa=6), 0, 1)
    c.lit(edge, (226, 180, 110), blur(edge, 2) * 0.3, strength=30, alpha=0.7)
    yk = ellipse(cx + 8, cy - 16, 50, 46, aa=3)
    c.lit(yk, (246, 160, 20), blur(yk, 18) * 1.4, strength=60, gloss=1.2, power=80)
    gj = blob(rng, cx - 150, cy + 140, 48, 34, wob=0.2, aa=3)
    c.lit(gj, (164, 26, 18), blur(gj, 10), strength=60, gloss=1.0, power=60)
    sesame(c, rng, inner, 70)
    return c


def top_ramyeon(rng):
    c = Canvas()
    cx, cy = N / 2, N / 2
    inner = bowl(c, cx, cy, 480, outer=(226, 104, 34), inner=(232, 226, 214))
    nz = noise(rng, 60, 4)
    c.lit(inner, tint((206, 96, 30), (18, 10, 4), nz), nz * 0.02, strength=40, gloss=0.3, power=30)
    # 꼬불꼬불 면 (빽빽하게, 겹침 그늘)
    noodle = np.zeros((N, N), np.float32)
    for layer in range(3):
        im = Image.new("L", (N, N), 0)
        d = ImageDraw.Draw(im)
        for _ in range(55):
            x, y = rng.uniform(cx - 300, cx + 300), rng.uniform(cy - 300, cy + 300)
            a = rng.uniform(0, math.pi)
            ph = rng.uniform(0, 6.28)
            pts = [(x + math.cos(a) * t * 130 - math.sin(a) * math.sin(t * 13 + ph) * 16, y + math.sin(a) * t * 130 + math.cos(a) * math.sin(t * 13 + ph) * 16) for t in np.linspace(-1, 1, 48)]
            d.line(pts, fill=255, width=14, joint="curve")
        m = np.asarray(im.filter(ImageFilter.GaussianBlur(1.0)), np.float32) / 255.0 * ellipse(cx, cy, 340, 340, aa=40) * inner
        c.ao(m, 4, 0.3)
        c.lit(m, (244, 204, 118), blur(m, 2.5), strength=40, gloss=0.6, power=30)
    eg = blob(rng, cx + 150, cy - 120, 98, 86, wob=0.1, aa=4)
    c.ao(eg, 8, 0.3)
    c.lit(eg, (252, 250, 244), blur(eg, 16) * 0.6, strength=40, gloss=0.5)
    yk = ellipse(cx + 156, cy - 116, 46, 42, aa=3)
    c.lit(yk, (244, 158, 26), blur(yk, 14) * 1.3, strength=60, gloss=1.1, power=70)
    scallion(c, rng, cx - 70, cy + 60, 230, 210, 44, 9, inner)
    c.lit(speckle(rng, inner, 300, 1.2, 2.0), (150, 30, 10), np.zeros((N, N), np.float32), amb=1.0, alpha=0.7)
    return c


def top_curry(rng):
    c = Canvas()
    cx, cy = N / 2, N / 2
    inner = plate(c, cx, cy, 480)
    rice_mound(c, rng, cx - 140, cy, 220, 300, inner)
    nz = noise(rng, 40, 4)
    cur = poly([(cx - 30 + 35 * math.sin(t * 5), cy + 330 * math.sin(t)) for t in np.linspace(-math.pi / 2, math.pi / 2, 24)] +
               [(cx + 330, cy + 230), (cx + 345, cy - 230)], aa=8) * inner
    c.ao(cur, 6, 0.2)
    c.lit(cur, tint((184, 118, 28), (20, 14, 6), nz), blur(cur, 18) * 0.5 + nz * 0.04, strength=50, gloss=0.9, power=50)
    reg = cur * ellipse(cx + 170, cy, 170, 280)
    chunks(c, rng, cur, 7, 26, 36, (232, 110, 34), (10, 8, 4), rect=True, gloss=0.8, region=reg)
    chunks(c, rng, cur, 8, 28, 40, (236, 200, 126), (12, 10, 6), rect=True, gloss=0.6, region=reg)
    chunks(c, rng, cur, 7, 24, 34, (120, 74, 36), (14, 10, 6), gloss=0.9, region=reg)
    pk = blob(rng, cx + 240, cy + 310, 62, 30, 0.3, wob=0.05, aa=3) * inner
    c.lit(pk, (246, 214, 56), blur(pk, 8), strength=50, gloss=0.7)
    return c


def top_side_kimchi(rng):
    c = Canvas()
    inner = bowl(c, N / 2, N / 2, 470, outer=(246, 246, 242), inner=(236, 234, 228))
    reg = ellipse(N / 2, N / 2, 330, 330)
    for _ in range(30):
        x, y = rng.uniform(220, 804), rng.uniform(220, 804)
        if (x - N / 2) ** 2 + (y - N / 2) ** 2 > 320 ** 2:
            continue
        rot = rng.uniform(0, math.pi)
        m = blob(rng, x, y, rng.uniform(70, 110), rng.uniform(30, 44), rot, wob=0.25)
        c.ao(m, 6, 0.3)
        c.lit(m, (200, 56, 28), blur(m, 10) * 0.8, strength=50, gloss=0.8, power=40)
        stem = blob(rng, x, y, rng.uniform(55, 80), 12, rot, wob=0.1) * m
        c.lit(stem, (242, 196, 160), blur(stem, 4) * 0.6, strength=40, gloss=0.7, power=40, alpha=0.85)
    c.lit(speckle(rng, reg, 300, 1.2, 2.4), (150, 24, 12), np.zeros((N, N), np.float32), amb=1.0, alpha=0.8)
    return c


def top_side_namul(rng):
    c = Canvas()
    inner = bowl(c, N / 2, N / 2, 470)
    # 시금치 (진한 잎 덩어리)
    chunks(c, rng, inner, 26, 40, 66, (44, 92, 36), (12, 18, 8), gloss=0.7, wob=0.35, aspect=(0.35, 0.6), region=ellipse(N / 2 - 90, N / 2, 200, 300))
    # 콩나물 (휘어진 줄기 + 노란 머리)
    im = Image.new("L", (N, N), 0)
    d = ImageDraw.Draw(im)
    heads = Image.new("L", (N, N), 0)
    dh = ImageDraw.Draw(heads)
    for _ in range(140):
        x, y = rng.uniform(N / 2, N / 2 + 300), rng.uniform(N / 2 - 300, N / 2 + 300)
        if (x - N / 2) ** 2 + (y - N / 2) ** 2 > 330 ** 2:
            continue
        a = rng.uniform(0, 6.28)
        L = rng.uniform(60, 110)
        pts = [(x + math.cos(a) * t * L + math.sin(t * 3) * 8, y + math.sin(a) * t * L) for t in np.linspace(0, 1, 10)]
        d.line(pts, fill=255, width=8, joint="curve")
        dh.ellipse([x - 10, y - 8, x + 10, y + 8], fill=255)
    st = np.asarray(im.filter(ImageFilter.GaussianBlur(1.2)), np.float32) / 255.0
    hd = np.asarray(heads.filter(ImageFilter.GaussianBlur(1.2)), np.float32) / 255.0
    c.ao(st, 3, 0.25)
    c.lit(st, (240, 236, 210), blur(st, 2.5), strength=40, gloss=0.8, power=40)
    c.lit(hd, (240, 208, 84), blur(hd, 3), strength=40, gloss=0.6, power=40)
    sesame(c, rng, ellipse(N / 2, N / 2, 320, 320), 80)
    return c


def top_rice_bowl(rng):
    c = Canvas()
    inner = bowl(c, N / 2, N / 2, 470, metal=True)
    rice_mound(c, rng, N / 2, N / 2, 400, 400, inner)
    return c


def top_soup(rng):
    c = Canvas()
    inner = bowl(c, N / 2, N / 2, 470)
    nz = noise(rng, 60, 4)
    c.lit(inner, tint((190, 142, 86), (22, 16, 8), nz), nz * 0.03, strength=40, gloss=0.3, power=30)
    chunks(c, rng, inner, 9, 28, 36, (250, 246, 232), (4, 4, 4), rect=True, gloss=0.3, bump=0.01, region=ellipse(N / 2, N / 2, 280, 280))
    for _ in range(12):
        x, y = rng.uniform(270, 754), rng.uniform(270, 754)
        m = blob(rng, x, y, rng.uniform(34, 60), rng.uniform(14, 24), rng.uniform(0, 3.14), wob=0.35) * inner
        c.lit(m, (36, 60, 30), blur(m, 3) * 0.3, strength=30, gloss=0.8, power=40, alpha=0.85)
    scallion(c, rng, N / 2, N / 2, 260, 260, 24, 8, inner)
    return c


TOPS = {"Tonkatsu": top_tonkatsu, "KimchiJjigae": top_kimchi_jjigae, "Jeyuk": top_jeyuk, "Bibimbap": top_bibimbap,
        "Ramyeon": top_ramyeon, "Curry": top_curry, "Kimchi": top_side_kimchi, "Namul": top_side_namul,
        "Rice": top_rice_bowl, "Soup": top_soup}
MAINS = ["Tonkatsu", "KimchiJjigae", "Jeyuk", "Bibimbap", "Ramyeon", "Curry"]


# ----------------------------------------------------------------------------- 키오스크 사진
def wood_table(W, H, rng):
    y = np.arange(H)[:, None].astype(np.float32)
    x = np.arange(W)[None, :].astype(np.float32)
    nz = noise(rng, 80, 4, size=max(W, H))[:H, :W]
    grain = np.sin(x * 0.02 + nz * 9 + y * 0.004) * 0.5 + 0.5
    fine = noise(rng, 6, 2, size=max(W, H))[:H, :W]
    base = np.array([150, 102, 64], np.float32)
    dark = np.array([104, 66, 40], np.float32)
    col = base[None, None, :] * (1 - grain[..., None] * 0.35) + dark[None, None, :] * grain[..., None] * 0.35
    col *= (0.92 + fine[..., None] * 0.12)
    # 판자 이음매
    for k in range(1, 4):
        yy = int(H * k / 4 + rng.uniform(-10, 10))
        col[max(0, yy - 1):yy + 2] *= 0.6
    return col / 255.0


def place(bg, top, cx, cy, w, squash=0.62, shadow=True, dof=0.0):
    """위에서 본 그림을 비스듬히(세로 압축) 식탁 위에 올림"""
    H, W = bg.shape[:2]
    h = int(w * squash)
    im = top.resize((int(w), h), Image.LANCZOS)
    if dof > 0:
        im = im.filter(ImageFilter.GaussianBlur(dof))
    a = np.asarray(im, np.float32) / 255.0
    x0, y0 = int(cx - w / 2), int(cy - h / 2)
    if shadow:
        sh = Image.new("L", (W, H), 0)
        sh.paste(Image.fromarray((a[..., 3] * 255).astype(np.uint8)), (x0 + int(w * 0.03), y0 + int(h * 0.09)))
        sh = np.asarray(sh.filter(ImageFilter.GaussianBlur(w * 0.04)), np.float32) / 255.0
        bg *= (1 - sh * 0.5)[..., None]
    sx0, sy0 = max(0, -x0), max(0, -y0)
    ex, ey = min(int(w), W - x0), min(h, H - y0)
    reg = bg[y0 + sy0:y0 + ey, x0 + sx0:x0 + ex]
    src = a[sy0:ey, sx0:ex]
    reg[:] = reg * (1 - src[..., 3:4]) + src[..., :3] * src[..., 3:4]


def kiosk_photo(name, tops, rng):
    W, H = 1024, 768
    bg = wood_table(W, H, rng)
    # 뒤쪽 반찬 (흐리게) → 주메뉴 (선명하게, 크게)
    place(bg, tops["Kimchi"], 170, 170, 300, dof=3.5)
    place(bg, tops["Namul"], 860, 160, 300, dof=3.5)
    if name in ("KimchiJjigae", "Ramyeon"):
        place(bg, tops["Rice"], 170, 560, 330, dof=1.2)
    elif name != "Bibimbap":
        place(bg, tops["Soup"], 880, 590, 300, dof=1.2)
    place(bg, tops[name], 520, 430, 700)
    # 조명: 왼쪽 위 따뜻한 빛 + 비네팅
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    light = 1.08 - 0.25 * (((xx - W * 0.35) / W) ** 2 + ((yy - H * 0.3) / H) ** 2) * 2.2
    bg = bg * light[..., None] * np.array([1.04, 1.0, 0.94])[None, None, :]
    bg = np.clip(bg, 0, 1)
    # 채도 약간 ↑
    g = bg.mean(axis=2, keepdims=True)
    bg = np.clip(g + (bg - g) * 1.12, 0, 1)
    im = Image.fromarray((bg * 255).astype(np.uint8)).resize((512, 384), Image.LANCZOS)
    return im.filter(ImageFilter.UnsharpMask(1.2, 60, 2))


if __name__ == "__main__":
    tops = {}
    for i, (k, fn) in enumerate(TOPS.items()):
        c = fn(np.random.default_rng(200 + i))
        tops[k] = c.image(512)
        tops[k].save(os.path.join(OUT, f"T_FoodTop_{k}.png"))
        print("top", k)
    for i, k in enumerate(MAINS):
        kiosk_photo(k, tops, np.random.default_rng(300 + i)).save(os.path.join(OUT, f"T_Food_{k}.png"))
        print("photo", k)
# [AI] 끝
