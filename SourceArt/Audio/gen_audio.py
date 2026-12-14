# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""
KANGNAM LIFE 사운드 합성기 (외부 음원 없이 numpy 로 직접 생성)
python gen_audio.py  →  같은 폴더에 WAV(44.1kHz/16bit) 생성
 - BGM 2종(타이틀/캠퍼스): 끊김 없는 루프(원형 리버브)
 - 환경음 2종(실외 바람·새소리 / 실내 공조음)
 - UI·게임 효과음
"""
import os
import wave
import numpy as np

SR = 44100
OUT = os.path.dirname(os.path.abspath(__file__))
rng = np.random.default_rng(7)


# ------------------------------------------------------------------ 기본 도구
def t_axis(dur):
    return np.arange(int(dur * SR)) / SR


def midi(n):
    return 440.0 * 2 ** ((n - 69) / 12)


def env(n, a=0.01, d=0.1, s=0.7, r=0.2, hold=None):
    """ADSR (초 단위) → 길이 n 샘플"""
    a_n, d_n, r_n = int(a * SR), int(d * SR), int(r * SR)
    h_n = max(0, n - a_n - d_n - r_n) if hold is None else int(hold * SR)
    e = np.concatenate([np.linspace(0, 1, max(a_n, 1)), np.linspace(1, s, max(d_n, 1)), np.full(h_n, s), np.linspace(s, 0, max(r_n, 1))])
    if len(e) < n:
        e = np.pad(e, (0, n - len(e)))
    return e[:n]


def lowpass(x, cutoff):
    """FFT 기반 부드러운 로우패스"""
    X = np.fft.rfft(x, axis=0)
    f = np.fft.rfftfreq(x.shape[0], 1 / SR)
    g = 1 / np.sqrt(1 + (f / cutoff) ** 4)
    return np.fft.irfft(X * (g[:, None] if x.ndim == 2 else g), n=x.shape[0], axis=0)


def highpass(x, cutoff):
    X = np.fft.rfft(x, axis=0)
    f = np.fft.rfftfreq(x.shape[0], 1 / SR)
    g = 1 / np.sqrt(1 + (cutoff / np.maximum(f, 1e-3)) ** 4)
    return np.fft.irfft(X * (g[:, None] if x.ndim == 2 else g), n=x.shape[0], axis=0)


def reverb(x, decay=1.8, mix=0.25, circular=False, predelay=0.02):
    """지수 감쇠 노이즈 임펄스 응답으로 컨볼루션 (스테레오)"""
    n_ir = int(decay * SR)
    t = np.arange(n_ir) / SR
    ir = np.zeros((n_ir, 2))
    for c in range(2):
        ir[:, c] = rng.standard_normal(n_ir) * np.exp(-6.9 * t / decay)
    ir[: int(predelay * SR)] = 0
    ir = lowpass(ir, 6000)
    ir /= np.sqrt((ir ** 2).sum(axis=0, keepdims=True))
    if x.ndim == 1:
        x = np.stack([x, x], axis=1)
    if circular:
        n = x.shape[0]
        L = n
        wet = np.fft.irfft(np.fft.rfft(x, n=L, axis=0) * np.fft.rfft(np.pad(ir, ((0, max(0, L - n_ir)), (0, 0)))[:L], n=L, axis=0), n=L, axis=0)
    else:
        L = x.shape[0] + n_ir
        wet = np.fft.irfft(np.fft.rfft(x, n=L, axis=0) * np.fft.rfft(ir, n=L, axis=0), n=L, axis=0)
        x = np.pad(x, ((0, n_ir), (0, 0)))
    return x * (1 - mix) + wet * mix * 0.5


def pan(x, p):
    """p: -1(왼쪽) ~ 1(오른쪽)"""
    l, r = np.cos((p + 1) * np.pi / 4), np.sin((p + 1) * np.pi / 4)
    return np.stack([x * l, x * r], axis=1)


def norm(x, peak=0.89):
    m = np.max(np.abs(x)) or 1
    return x / m * peak


def save(name, x, peak=0.89):
    x = norm(x, peak)
    if x.ndim == 1:
        x = np.stack([x, x], axis=1)
    data = (np.clip(x, -1, 1) * 32767).astype("<i2")
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(data.tobytes())
    print("wrote", name, f"{len(x) / SR:.2f}s")


# ------------------------------------------------------------------ 악기
def epiano(freq, dur, vel=0.6):
    t = t_axis(dur)
    tone = (np.sin(2 * np.pi * freq * t) + 0.35 * np.sin(2 * np.pi * 2 * freq * t) * np.exp(-t * 3)
            + 0.12 * np.sin(2 * np.pi * 3.01 * freq * t) * np.exp(-t * 6))
    trem = 1 + 0.06 * np.sin(2 * np.pi * 4.5 * t)
    return tone * trem * env(len(t), 0.005, 0.6, 0.35, 0.35) * vel


def pluck(freq, dur, vel=0.5, bright=6):
    t = t_axis(dur)
    x = np.zeros_like(t)
    for k in range(1, 9):
        x += np.sin(2 * np.pi * freq * k * t) / k * np.exp(-t * (bright + k * 1.6))
    return x * env(len(t), 0.002, 0.05, 1.0, 0.05) * vel


def bell(freq, dur, vel=0.5):
    t = t_axis(dur)
    ratios = [(1, 1.0, 1.6), (2.76, 0.45, 2.6), (5.4, 0.25, 4.0), (8.93, 0.12, 6.0)]
    x = sum(a * np.sin(2 * np.pi * freq * r * t) * np.exp(-t * d) for r, a, d in ratios)
    return x * env(len(t), 0.002, 0.02, 1.0, 0.05) * vel


def pad(freqs, dur, vel=0.3, cutoff=1800):
    t = t_axis(dur)
    x = np.zeros((len(t), 2))
    for f in freqs:
        for det, p in ((-0.11, -0.6), (0.0, 0.0), (0.13, 0.6)):
            ph = rng.uniform(0, 1)
            saw = 2 * ((f * (1 + det / 100) * t + ph) % 1) - 1
            x += pan(saw, p)
    x = lowpass(x, cutoff)
    e = env(len(t), dur * 0.3, 0.2, 0.9, dur * 0.35)
    return x * e[:, None] * vel / len(freqs)


def bass(freq, dur, vel=0.6):
    t = t_axis(dur)
    x = np.sin(2 * np.pi * freq * t) + 0.25 * np.sin(2 * np.pi * 2 * freq * t)
    return x * env(len(t), 0.01, 0.15, 0.7, 0.12) * vel


def kick(vel=0.9):
    t = t_axis(0.35)
    f = 110 * np.exp(-t * 18) + 42
    return np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t * 9) * vel


def snare(vel=0.35):
    t = t_axis(0.25)
    n = highpass(rng.standard_normal(len(t)), 1500) * np.exp(-t * 18)
    b = np.sin(2 * np.pi * 190 * t) * np.exp(-t * 25)
    return (n * 0.7 + b * 0.5) * vel


def hat(vel=0.12):
    t = t_axis(0.06)
    return highpass(rng.standard_normal(len(t)), 7000) * np.exp(-t * 70) * vel


def mix_at(buf, x, start, p=0.0):
    i = int(start * SR)
    if x.ndim == 1:
        x = pan(x, p)
    n = min(len(x), len(buf) - i)
    if n <= 0:
        return
    buf[i:i + n] += x[:n]
    # 루프 끝을 넘으면 앞쪽으로 감기 (끊김 없는 루프)
    if len(x) > n:
        rest = x[n:]
        buf[: len(rest)] += rest[: len(buf)]


# ------------------------------------------------------------------ BGM
def bgm_campus():
    bpm = 92
    beat = 60 / bpm
    bars = 16
    L = bars * 4 * beat
    buf = np.zeros((int(L * SR), 2))
    # Cmaj9 – Am9 – Fmaj9 – G6/9  (밝고 편안한 캠퍼스 산책 느낌)
    prog = [[48, 52, 55, 59, 62], [45, 48, 52, 55, 59], [41, 45, 48, 52, 55], [43, 47, 50, 52, 57]]
    roots = [36, 33, 29, 31]
    melody = [[76, 74, 72, 71], [72, 71, 69, 67], [69, 72, 74, 76], [74, 71, 74, 79]]
    for bar in range(bars):
        c = bar % 4
        t0 = bar * 4 * beat
        for i, n in enumerate(prog[c]):
            mix_at(buf, epiano(midi(n), 4 * beat, 0.16), t0 + i * 0.012, -0.3 + 0.15 * i)
        # 베이스
        for k, off in enumerate([0, 1.5, 2, 3.5]):
            mix_at(buf, bass(midi(roots[c] + (12 if k == 2 else 0)), beat * 0.9, 0.42), t0 + off * beat)
        # 드럼 (4마디 이후부터)
        if bar >= 2:
            for b in range(4):
                mix_at(buf, kick(0.55 if b in (0, 2) else 0.0), t0 + b * beat)
                if b in (1, 3):
                    mix_at(buf, snare(0.22), t0 + b * beat, 0.1)
                for h in range(2):
                    mix_at(buf, hat(0.06 + 0.03 * h), t0 + (b + h * 0.5 + (0.04 if h else 0)) * beat, 0.35)
        # 멜로디 (8분음표 아르페지오 + 프레이즈)
        if bar >= 4:
            phrase = melody[c]
            for k in range(8):
                n = phrase[k % 4] if k % 2 == 0 else prog[c][(k // 2 + 2) % 5] + 12
                v = 0.22 if k % 2 == 0 else 0.12
                mix_at(buf, pluck(midi(n), beat * 1.2, v), t0 + k * beat / 2, 0.35 if k % 2 else -0.2)
    buf = reverb(buf, 2.2, 0.28, circular=True)
    buf = lowpass(buf, 9000)
    save("BGM_Campus", buf, 0.8)


def bgm_title():
    bpm = 68
    beat = 60 / bpm
    bars = 8
    L = bars * 4 * beat
    buf = np.zeros((int(L * SR), 2))
    chords = [[57, 60, 64, 71], [53, 57, 60, 67], [48, 55, 60, 64], [55, 59, 62, 69]]
    for bar in range(bars):
        c = bar % 4
        t0 = bar * 4 * beat
        mix_at(buf, pad([midi(n) for n in chords[c]], 4 * beat + 0.8, 0.5, 1600), t0)
        mix_at(buf, bass(midi(chords[c][0] - 12), 4 * beat, 0.25), t0)
        arp = chords[c] + [chords[c][1] + 12, chords[c][2] + 12]
        for k in range(8):
            n = arp[[0, 2, 1, 3, 4, 3, 5, 2][k]] + 12
            mix_at(buf, bell(midi(n), beat * 2.5, 0.10 if k % 2 else 0.15), t0 + k * beat / 2, -0.5 + k / 8)
    buf = reverb(buf, 3.5, 0.4, circular=True)
    save("BGM_Title", buf, 0.78)


# ------------------------------------------------------------------ 환경음
def amb_outdoor():
    L = 40.0
    n = int(L * SR)
    t = t_axis(L)
    wind = np.stack([lowpass(rng.standard_normal(n), 500), lowpass(rng.standard_normal(n), 520)], axis=1)
    swell = (0.55 + 0.45 * np.sin(2 * np.pi * t / 13.333) * np.sin(2 * np.pi * t / 8.0 + 1))[:, None]
    buf = wind * swell * 0.5
    leaves = highpass(rng.standard_normal((n, 2)), 3000) * 0.04 * (0.5 + 0.5 * np.sin(2 * np.pi * t / 10)[:, None])
    buf += leaves
    # 새소리 (짧은 FM 처프)
    for _ in range(26):
        st = rng.uniform(0, L)
        f0 = rng.uniform(2600, 4200)
        p = rng.uniform(-0.8, 0.8)
        for k in range(int(rng.integers(2, 5))):
            d = rng.uniform(0.06, 0.14)
            tt = t_axis(d)
            sweep = f0 * (1 + 0.35 * np.sin(np.pi * tt / d)) * (1 + rng.uniform(-0.1, 0.1))
            chirp = np.sin(2 * np.pi * np.cumsum(sweep) / SR) * np.sin(np.pi * tt / d) ** 2 * 0.12
            mix_at(buf, chirp, st + k * (d + 0.05), p)
    buf = reverb(buf, 1.2, 0.2, circular=True)
    save("Amb_Outdoor", buf, 0.5)


def amb_indoor():
    L = 20.0
    n = int(L * SR)
    t = t_axis(L)
    brown = np.cumsum(rng.standard_normal((n, 2)), axis=0)
    brown -= lowpass(brown, 8)
    brown = lowpass(brown, 300)
    hum = (np.sin(2 * np.pi * 120 * t) * 0.02 + np.sin(2 * np.pi * 240 * t) * 0.008)[:, None]
    air = lowpass(highpass(rng.standard_normal((n, 2)), 400), 2200) * 0.05
    buf = brown / (np.max(np.abs(brown)) or 1) * 0.6 + hum + air
    save("Amb_Indoor", buf, 0.35)


# ------------------------------------------------------------------ 효과음
def sfx():
    # UI 호버: 짧고 높은 틱
    t = t_axis(0.05)
    save("SFX_UI_Hover", np.sin(2 * np.pi * 2400 * t) * np.exp(-t * 90), 0.35)
    # UI 클릭: 2음 클릭
    t = t_axis(0.09)
    x = np.sin(2 * np.pi * 1300 * t) * np.exp(-t * 60) + 0.6 * np.sin(2 * np.pi * 1950 * t) * np.exp(-t * 80)
    save("SFX_UI_Click", x, 0.55)
    # 화면 열기/닫기: 부드러운 스윕
    for name, f0, f1 in (("SFX_UI_Open", 420, 980), ("SFX_UI_Close", 900, 380)):
        t = t_axis(0.28)
        f = f0 + (f1 - f0) * (t / t[-1]) ** 0.7
        x = np.sin(2 * np.pi * np.cumsum(f) / SR) * env(len(t), 0.02, 0.05, 0.8, 0.18) * 0.5
        x += lowpass(rng.standard_normal(len(t)), 3000) * env(len(t), 0.05, 0.05, 0.5, 0.15) * 0.15
        save(name, reverb(x, 0.6, 0.25), 0.5)
    # 대화 넘기기 블립
    t = t_axis(0.08)
    save("SFX_Dialogue", np.sin(2 * np.pi * 880 * t) * env(len(t), 0.003, 0.03, 0.4, 0.04) + 0.3 * np.sin(2 * np.pi * 1760 * t) * np.exp(-t * 60), 0.4)
    # 아이템 획득: 벨 아르페지오
    buf = np.zeros((int(1.6 * SR), 2))
    for i, n in enumerate([72, 76, 79, 84]):
        mix_at(buf, bell(midi(n), 1.2, 0.5), i * 0.09, -0.3 + 0.2 * i)
    save("SFX_ItemGet", reverb(buf, 1.4, 0.3), 0.8)
    # 미션 완료: 화음 팡파르
    buf = np.zeros((int(2.4 * SR), 2))
    for i, n in enumerate([60, 64, 67]):
        mix_at(buf, pluck(midi(n), 0.4, 0.4, 4), i * 0.08, -0.4 + 0.4 * i)
    for n in [72, 76, 79, 84]:
        mix_at(buf, epiano(midi(n), 1.6, 0.3), 0.3, 0.0)
        mix_at(buf, bell(midi(n + 12), 1.4, 0.12), 0.3, 0.3)
    save("SFX_MissionComplete", reverb(buf, 1.8, 0.3), 0.85)
    # 퀴즈 정답/오답
    buf = np.zeros((int(0.8 * SR), 2))
    mix_at(buf, bell(midi(79), 0.6, 0.5), 0.0)
    mix_at(buf, bell(midi(84), 0.7, 0.5), 0.11)
    save("SFX_Correct", reverb(buf, 0.8, 0.2), 0.75)
    t = t_axis(0.42)
    f = np.where(t < 0.18, 220, 165)
    sq = np.sign(np.sin(2 * np.pi * np.cumsum(f) / SR))
    save("SFX_Wrong", lowpass(sq * env(len(t), 0.005, 0.05, 0.6, 0.12), 1400) * 0.4, 0.55)
    # 문 열림: 바람 스윕 + 둔탁한 소리
    t = t_axis(0.9)
    sw = lowpass(rng.standard_normal(len(t)), 1800) * env(len(t), 0.25, 0.1, 0.6, 0.45)
    th = np.sin(2 * np.pi * 70 * t) * np.exp(-t * 14) * (t > 0.05)
    clk = highpass(rng.standard_normal(len(t)), 2500) * np.exp(-np.maximum(t - 0.05, 0) * 120) * (t > 0.05) * 0.3
    save("SFX_Door", reverb(sw * 0.6 + th * 0.8 + clk, 0.9, 0.3), 0.7)
    # 발소리 4종
    for k in range(4):
        t = t_axis(0.16)
        base = lowpass(rng.standard_normal(len(t)), 900 + 250 * k) * np.exp(-t * 38)
        thud = np.sin(2 * np.pi * (85 + 12 * k) * t) * np.exp(-t * 40)
        grit = highpass(rng.standard_normal(len(t)), 3500) * np.exp(-t * 90) * 0.15
        save(f"SFX_Footstep_{k + 1}", base * 0.8 + thud * 0.6 + grit, 0.5)
    # 달구지 벨
    buf = np.zeros((int(1.8 * SR), 2))
    mix_at(buf, bell(midi(88), 1.3, 0.45), 0.0, -0.2)
    mix_at(buf, bell(midi(88), 1.3, 0.4), 0.28, 0.2)
    save("SFX_CartBell", reverb(buf, 1.0, 0.25), 0.7)
    # 화면 전환 스웰
    t = t_axis(1.6)
    x = lowpass(rng.standard_normal((len(t), 2)), 1200) * env(len(t), 0.9, 0.1, 0.8, 0.6)[:, None] * 0.5
    x += pan(np.sin(2 * np.pi * midi(60) * t) * env(len(t), 1.0, 0.1, 0.6, 0.5) * 0.15, 0)
    save("SFX_Transition", reverb(x, 1.5, 0.35), 0.55)


if __name__ == "__main__":
    sfx()
    amb_indoor()
    amb_outdoor()
    bgm_title()
    bgm_campus()
# [AI] 끝
