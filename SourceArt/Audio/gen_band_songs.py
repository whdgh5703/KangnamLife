# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""밴드 동아리 리듬게임 곡 2개 합성 + 채보(노트 시각·줄) 생성
- Song_BandEasy.wav    : 첫 합주 (C장조, 92 BPM, I–V–vi–IV) — 멜로디 4분음표 위주
- Song_BandRegular.wav : 정기 공연 (G장조, 126 BPM, vi–IV–I–V) — 8분음표·당김음이 섞인 빠른 곡
채보는 멜로디 음에서 자동으로 뽑음: 음 높이 → 4줄(D F J K), 시각 = 실제 음이 울리는 순간
→ Source/KNUDigitalTwin/Private/UI/KNUBandCharts.inl
python SourceArt/Audio/gen_band_songs.py
"""
import os
import wave

import numpy as np

SR = 44100
HERE = os.path.dirname(os.path.abspath(__file__))
INL = os.path.join(HERE, "..", "..", "Source", "KNUDigitalTwin", "Private", "UI", "KNUBandCharts.inl")
rng = np.random.default_rng(7)


def midi_hz(m):
    return 440.0 * 2 ** ((m - 69) / 12.0)


def env_adsr(n, a, d, s, r, sr=SR):
    a, d, r = int(a * sr), int(d * sr), int(r * sr)
    e = np.full(n, s, np.float32)
    a = min(a, n)
    e[:a] = np.linspace(0, 1, a, endpoint=False)
    d2 = min(d, max(0, n - a))
    e[a:a + d2] = np.linspace(1, s, d2, endpoint=False)
    if r > 0 and n > r:
        e[n - r:] *= np.linspace(1, 0, r)
    return e


def osc(kind, f, n, phase=0.0):
    t = np.arange(n) / SR
    ph = (f * t + phase) % 1.0
    if kind == "sin":
        return np.sin(2 * np.pi * ph)
    if kind == "saw":
        return 2 * ph - 1
    if kind == "sq":
        return np.where(ph < 0.5, 1.0, -1.0)
    if kind == "tri":
        return 4 * np.abs(ph - 0.5) - 1
    raise ValueError(kind)


def lowpass(x, cutoff):
    # 1차 저역통과 (여러 번 걸어 기울기 ↑)
    a = np.exp(-2 * np.pi * cutoff / SR)
    y = np.zeros_like(x)
    acc = 0.0
    # 벡터화: scipy 없이 누적 필터 — 블록 처리
    for i in range(len(x)):
        acc = (1 - a) * x[i] + a * acc
        y[i] = acc
    return y


def lp_fast(x, cutoff, passes=2):
    """이동평균 근사 저역통과 (빠름)"""
    k = max(1, int(SR / cutoff / 2))
    ker = np.ones(k) / k
    for _ in range(passes):
        x = np.convolve(x, ker, mode="same")
    return x


class Mix:
    def __init__(self, seconds):
        self.n = int(seconds * SR)
        self.L = np.zeros(self.n, np.float32)
        self.R = np.zeros(self.n, np.float32)

    def add(self, sig, t, gain=1.0, pan=0.0):
        i = int(t * SR)
        if i >= self.n:
            return
        sig = sig[: self.n - i] * gain
        self.L[i:i + len(sig)] += sig * (1 - pan) * 0.5 * 2 ** 0.5 / 1.414
        self.R[i:i + len(sig)] += sig * (1 + pan) * 0.5 * 2 ** 0.5 / 1.414


# ----------------------------------------------------------------------------- 악기
def kick():
    n = int(0.35 * SR)
    t = np.arange(n) / SR
    f = 50 + 110 * np.exp(-t * 28)
    ph = np.cumsum(f) / SR
    s = np.sin(2 * np.pi * ph) * np.exp(-t * 9)
    s[:60] += rng.uniform(-1, 1, 60) * np.linspace(0.6, 0, 60)
    return s.astype(np.float32)


def snare():
    n = int(0.25 * SR)
    t = np.arange(n) / SR
    noise = lp_fast(rng.uniform(-1, 1, n), 7000, 1) * np.exp(-t * 18)
    tone = np.sin(2 * np.pi * 190 * t) * np.exp(-t * 30)
    return (noise * 0.8 + tone * 0.5).astype(np.float32)


def hat(open_=False):
    n = int((0.25 if open_ else 0.06) * SR)
    t = np.arange(n) / SR
    x = rng.uniform(-1, 1, n)
    x = x - lp_fast(x, 6000, 1)    # 고역만
    return (x * np.exp(-t * (14 if open_ else 70))).astype(np.float32)


def crash():
    n = int(1.4 * SR)
    t = np.arange(n) / SR
    x = rng.uniform(-1, 1, n)
    x = x - lp_fast(x, 4000, 1)
    return (x * np.exp(-t * 3.2)).astype(np.float32)


def bass(m, dur):
    n = int(dur * SR)
    f = midi_hz(m)
    s = osc("saw", f, n) * 0.6 + osc("sq", f * 0.5, n) * 0.4
    s = lp_fast(s, 900, 2)
    return (s * env_adsr(n, 0.005, 0.12, 0.7, 0.04)).astype(np.float32)


def guitar_chord(notes, dur, strum=0.012):
    """디스토션 약간 걸린 일렉 기타 파워코드 느낌"""
    n = int(dur * SR)
    out = np.zeros(n, np.float32)
    for k, m in enumerate(notes):
        off = int(k * strum * SR)
        if off >= n:
            break
        f = midi_hz(m)
        nn = n - off
        s = osc("saw", f * 1.003, nn) + osc("saw", f * 0.997, nn, 0.3)
        s = lp_fast(s, 2600, 2)
        s = np.tanh(s * 2.2) * 0.5
        out[off:] += s * env_adsr(nn, 0.004, 0.25, 0.55, 0.05)
    return out


def epiano(notes, dur):
    n = int(dur * SR)
    t = np.arange(n) / SR
    out = np.zeros(n, np.float32)
    for m in notes:
        f = midi_hz(m)
        s = np.sin(2 * np.pi * f * t) + 0.35 * np.sin(2 * np.pi * 2 * f * t) * np.exp(-t * 6) + 0.12 * np.sin(2 * np.pi * 3 * f * t) * np.exp(-t * 9)
        out += (s * np.exp(-t * 2.2) * env_adsr(n, 0.003, 0.0, 1.0, 0.06)).astype(np.float32)
    return out / max(1, len(notes))


def lead(m, dur, kind="sq"):
    n = int(dur * SR)
    t = np.arange(n) / SR
    f = midi_hz(m) * (1 + 0.004 * np.sin(2 * np.pi * 5.5 * t) * np.clip(t * 3 - 0.4, 0, 1))
    ph = np.cumsum(f) / SR
    if kind == "sq":
        s = np.where(ph % 1 < 0.5, 1.0, -1.0) * 0.55 + np.sin(2 * np.pi * ph) * 0.45
    else:
        s = 2 * (ph % 1) - 1
    s = lp_fast(s, 3200, 2)
    return (s * env_adsr(n, 0.008, 0.08, 0.75, 0.05)).astype(np.float32)


# ----------------------------------------------------------------------------- 곡 구성
CHORD = {  # 근음 midi, 3화음
    "C": (48, [60, 64, 67]), "G": (43, [55, 59, 62]), "Am": (45, [57, 60, 64]), "F": (41, [53, 57, 60]),
    "Em": (40, [52, 55, 59]), "D": (38, [50, 54, 57]), "Bm": (47, [59, 62, 66]),
}


def render(name, bpm, prog, melody, density, lead_kind, pattern):
    """prog: 마디별 코드 이름, melody: (박 위치, midi, 길이) — 박 위치는 곡 시작(카운트인 뒤) 기준"""
    beat = 60.0 / bpm
    count_in = 4 * beat
    bars = len(prog)
    total = count_in + bars * 4 * beat + 2.5
    mx = Mix(total)
    K, S, H, HO, CR = kick(), snare(), hat(), hat(True), crash()
    # 카운트인: 스틱 4번
    for b in range(4):
        mx.add(H * 1.4, b * beat, 0.5)
    mx.add(CR, count_in, 0.35, 0.2)
    for bar, ch in enumerate(prog):
        t0 = count_in + bar * 4 * beat
        root, tri = CHORD[ch]
        # 드럼
        for e in range(8):
            t = t0 + e * beat / 2
            mx.add(H if (e % 2 == 0 or density > 1) else H * 0.6, t, 0.22, 0.3)
            if pattern == "rock":
                if e in (0, 4) or (e == 5 and bar % 2 == 1):
                    mx.add(K, t, 0.95)
                if e in (2, 6):
                    mx.add(S, t, 0.55, -0.05)
            else:  # "drive": 빠른 8비트
                if e in (0, 3, 4) or (e == 7 and bar % 2 == 1):
                    mx.add(K, t, 0.95)
                if e in (2, 6):
                    mx.add(S, t, 0.6, -0.05)
        if bar % 4 == 3:   # 4마디마다 필인
            for k in range(4):
                mx.add(S, t0 + 3 * beat + k * beat / 4, 0.35 + 0.1 * k, -0.1)
        if bar % 4 == 0 and bar > 0:
            mx.add(CR, t0, 0.3, 0.2)
        # 베이스: 8분음표 근음 (마지막 박은 5도로 경과)
        for e in range(8):
            m = root if e < 7 else root + 7
            mx.add(bass(m, beat / 2 * 0.92), t0 + e * beat / 2, 0.55)
        # 기타 파워코드 (근음+5도+옥타브), 피아노 3화음 패드
        pc = [root + 12, root + 19, root + 24]
        if density > 1:
            for e in range(8):
                mx.add(guitar_chord(pc, beat / 2 * 0.95, 0.004), t0 + e * beat / 2, 0.16, -0.45)
        else:
            for e in (0, 2, 3, 5, 6):
                mx.add(guitar_chord(pc, beat / 2 * (1.9 if e in (0, 3) else 0.95)), t0 + e * beat / 2, 0.15, -0.45)
        mx.add(epiano(tri, 4 * beat), t0, 0.32, 0.45)
    # 멜로디
    for (pos, m, ln) in melody:
        mx.add(lead(m, ln * beat * 0.95, lead_kind), count_in + pos * beat, 0.34, 0.0)
    # 간단한 잔향 (지연 피드백)
    for ch in (mx.L, mx.R):
        d = int(0.11 * SR)
        for k in range(1, 4):
            ch[d * k:] += ch[:-d * k] * (0.18 / k)
    peak = max(np.abs(mx.L).max(), np.abs(mx.R).max())
    L, R = mx.L / peak * 0.89, mx.R / peak * 0.89
    # 끝 페이드
    fo = int(1.5 * SR)
    L[-fo:] *= np.linspace(1, 0, fo)
    R[-fo:] *= np.linspace(1, 0, fo)
    data = np.empty(len(L) * 2, np.int16)
    data[0::2] = (L * 32767).astype(np.int16)
    data[1::2] = (R * 32767).astype(np.int16)
    with wave.open(os.path.join(HERE, name + ".wav"), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(data.tobytes())
    print(name, f"{total:.1f}s", "notes", len(melody))
    return count_in, beat, total


def chart(melody, count_in, beat, min_gap):
    """멜로디 음 → (시각, 줄). 같은 높이가 이어지면 같은 줄, 높이 순위를 4줄로"""
    ms = sorted({m for _, m, _ in melody})
    lo, hi = ms[0], ms[-1]
    out = []
    last_t = -9
    prev_m, prev_lane = None, 1
    for pos, m, ln in melody:
        t = count_in + pos * beat
        if t - last_t < min_gap:
            continue
        if prev_m is None:
            lane = min(3, int((m - lo) / max(1, hi - lo + 1) * 4))
        elif m > prev_m:
            lane = min(3, prev_lane + (2 if m - prev_m >= 5 else 1))
        elif m < prev_m:
            lane = max(0, prev_lane - (2 if prev_m - m >= 5 else 1))
        else:
            lane = prev_lane
        # 끝 줄에 갇히지 않게: 같은 줄 3번 연속이면 옆 줄로
        if len(out) >= 2 and out[-1][1] == lane and out[-2][1] == lane:
            lane = lane - 1 if lane > 0 else lane + 1
        out.append((round(t, 3), lane))
        last_t, prev_m, prev_lane = t, m, lane
    return out


def mel(bars):
    """마디별 [(박, 음, 길이)] → 곡 전체 (박 위치 누적)"""
    out = []
    for i, notes in enumerate(bars):
        for b, m, ln in notes:
            out.append((i * 4 + b, m, ln))
    return out


# 첫 합주: C장조 92BPM, 8마디 × 2 (반복 때 살짝 변주)
C4, D4, E4, F4, G4, A4, B4, C5, D5, E5, F5, G5 = 60, 62, 64, 65, 67, 69, 71, 72, 74, 76, 77, 79
easy_bars = [
    [(0, E4, 1), (1, G4, 1), (2, C5, 1.5), (3.5, B4, 0.5)],
    [(0, D5, 2), (2, B4, 1), (3, G4, 1)],
    [(0, A4, 1), (1, C5, 1), (2, E5, 1.5), (3.5, D5, 0.5)],
    [(0, C5, 1), (1, A4, 1), (2, F4, 2)],
    [(0, E4, 1), (1, G4, 1), (2, C5, 1), (3, E5, 1)],
    [(0, D5, 1.5), (1.5, C5, 0.5), (2, B4, 1), (3, D5, 1)],
    [(0, C5, 1), (1, E5, 1), (2, A4, 1), (3, C5, 1)],
    [(0, F5, 1), (1, E5, 1), (2, D5, 1), (3, G4, 1)],
    [(0, G5, 1.5), (1.5, E5, 0.5), (2, C5, 2)],
    [(0, B4, 1), (1, D5, 1), (2, G5, 2)],
    [(0, E5, 1), (1, C5, 1), (2, A4, 1), (3, C5, 1)],
    [(0, A4, 1), (1, C5, 1), (2, F5, 1), (3, E5, 1)],
    [(0, E5, 1), (1, D5, 1), (2, C5, 1), (3, E5, 1)],
    [(0, D5, 1), (1, B4, 1), (2, G4, 1), (3, B4, 1)],
    [(0, C5, 1), (1, A4, 1), (2, E5, 1), (3, C5, 1)],
    [(0, F4, 1), (1, A4, 1), (2, C5, 2)],
]
easy_prog = ["C", "G", "Am", "F"] * 4

# 정기 공연: G장조 126BPM, Em–C–G–D, 8분음표·당김음
G3, A3, B3, D4b, Fs4, Fs5 = 55, 57, 59, 62, 66, 78
reg_bars = [
    [(0, B4, 0.5), (0.5, B4, 0.5), (1, D5, 0.5), (1.5, E5, 1), (2.5, D5, 0.5), (3, B4, 1)],
    [(0, C5, 0.5), (0.5, E5, 0.5), (1, G5, 1), (2, E5, 0.5), (2.5, C5, 0.5), (3, E5, 1)],
    [(0, D5, 0.5), (0.5, B4, 0.5), (1, G4, 0.5), (1.5, B4, 1), (2.5, D5, 0.5), (3, G5, 1)],
    [(0, Fs5, 1), (1, E5, 0.5), (1.5, D5, 0.5), (2, A4, 1), (3, Fs4, 0.5), (3.5, A4, 0.5)],
    [(0, E5, 0.5), (0.5, G5, 0.5), (1, E5, 0.5), (1.5, B4, 1), (2.5, E5, 0.5), (3, G5, 0.5), (3.5, E5, 0.5)],
    [(0, E5, 1), (1, C5, 0.5), (1.5, E5, 0.5), (2, G5, 1), (3, E5, 1)],
    [(0, D5, 0.5), (0.5, G5, 0.5), (1, D5, 0.5), (1.5, B4, 0.5), (2, G4, 1), (3, B4, 0.5), (3.5, D5, 0.5)],
    [(0, A4, 0.5), (0.5, D5, 0.5), (1, Fs5, 1.5), (2.5, E5, 0.5), (3, D5, 1)],
    [(0, G5, 1), (1, Fs5, 0.5), (1.5, E5, 1), (2.5, B4, 0.5), (3, E5, 1)],
    [(0, E5, 0.5), (0.5, E5, 0.5), (1, G5, 0.5), (1.5, E5, 0.5), (2, C5, 1), (3, E5, 0.5), (3.5, G5, 0.5)],
    [(0, D5, 1), (1, B4, 0.5), (1.5, D5, 0.5), (2, G5, 1.5), (3.5, D5, 0.5)],
    [(0, Fs5, 0.5), (0.5, E5, 0.5), (1, D5, 0.5), (1.5, A4, 0.5), (2, D5, 1), (3, Fs5, 1)],
    [(0, B4, 0.5), (0.5, E5, 0.5), (1, G5, 1), (2, B4, 0.5), (2.5, E5, 0.5), (3, G5, 1)],
    [(0, G5, 0.5), (0.5, E5, 0.5), (1, C5, 1), (2, E5, 0.5), (2.5, G5, 0.5), (3, C5, 1)],
    [(0, D5, 0.5), (0.5, G5, 0.5), (1, B4, 0.5), (1.5, D5, 0.5), (2, G5, 1), (3, D5, 1)],
    [(0, A4, 0.5), (0.5, D5, 0.5), (1, Fs5, 0.5), (1.5, A4, 0.5), (2, G5, 2)],
]
reg_prog = ["Em", "C", "G", "D"] * 4

if __name__ == "__main__":
    em = mel(easy_bars)
    rm = mel(reg_bars)
    ci, bt, tot = render("Song_BandEasy", 92, easy_prog, em, 1, "sq", "rock")
    ce = chart(em, ci, bt, 0.42)
    ci2, bt2, tot2 = render("Song_BandRegular", 126, reg_prog, rm, 2, "saw", "drive")
    cr = chart(rm, ci2, bt2, 0.2)
    with open(INL, "w", encoding="utf-8") as f:
        f.write("// 자동 생성: SourceArt/Audio/gen_band_songs.py — 직접 고치지 말 것\n")
        f.write("// 밴드 리듬게임 채보 (곡 시작부터 초, 줄 0~3 = D F J K)\n#pragma once\n")
        for nm, c, total, bpm in (("Easy", ce, tot, 92), ("Regular", cr, tot2, 126)):
            f.write(f"static const float KNUBand{nm}Length = {total:.2f}f;\nstatic const float KNUBand{nm}Bpm = {bpm}.f;\n")
            f.write(f"static const KNUChartNote KNUBand{nm}[] = {{\n")
            for i in range(0, len(c), 8):
                f.write("\t" + " ".join(f"{{{t:.3f}f, {ln}}}," for t, ln in c[i:i + 8]) + "\n")
            f.write("};\n")
    print("chart easy", len(ce), "regular", len(cr))
# [AI] 끝
