#!/usr/bin/env python3
"""Dobby'nin 3B modellerini üretir: iskeletli, hareketli GLB dosyaları (oyun motorları için) ve bir OBJ.

Şekil ve renkler çizimdeki fonksiyonlardan alınır (dobby.c, "Daha gerçekçi" oranlar); çizime dokunulmaz.
Kurulum: pip install numpy scipy scikit-image xatlas fast-simplification pillow ; bir de gcc (OpenMP'li).
Kullanım:  python3 model3d.py [çıktı klasörü=../models] [--hizli]
--hizli küçük dokularla, seyrek ağlarla dener (sonucu kontrol etmek için).
"""
import argparse, ctypes, io, json, os, struct, subprocess, sys, tempfile, time
import numpy as np
from PIL import Image, ImageFile
from scipy import ndimage
from skimage import measure
import fast_simplification, xatlas

BURASI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, BURASI)
import anims

OLCEK = 0.40        # 1 çizim birimi kaç metre: ayakta sırtı ~28 cm, burnundan kalçasına ~44 cm
HS = 1.08           # baş ölçeği (cat.h, DETAYLI)
OR_GOZ, OR_KUYRUK = .90, .84
EX, EY, EZ = .0950, .0170, .0715
HJX, HJY = .030, -.066
PI = np.pi
T_DERI, T_GIYSI, T_EV, T_PENCERE, T_ODUL = range(5)
GIZLI = 1e-4         # gizli parçanın ölçeği (0 bazı motorlarda hata verir)
SKIN, WOOL, EYE, MOUTH, TOOTH = 0, 1, 2, 3, 4
PMANZARA = 18
KIYAFET = dict(kazak=0, cizgili=1, haki=2, orgu=4)     # 3: kıyafetsiz
KIYAFET_AD = dict(kazak='renkli kazak', cizgili='çizgili yelek', haki='haki yelek', orgu='annenin ördüğü')

t0 = time.time()
def bilgi(*a): print(f'[{time.time() - t0:6.1f}s]', *a, flush=True)

# ------------------------------------------------------------------ C kütüphanesi
def derle():
    so = os.path.join(tempfile.mkdtemp(prefix='model3d-'), 'model3d.so')
    subprocess.run(['gcc', '-O3', '-march=native', '-ffast-math', '-fopenmp', '-shared', '-fPIC', os.path.join(BURASI, 'model3d.c'), '-o', so, '-lm'], check=True, cwd=BURASI)
    return so

F32 = np.ctypeslib.ndpointer(np.float32, flags='C_CONTIGUOUS')
I32 = np.ctypeslib.ndpointer(np.int32, flags='C_CONTIGUOUS')

class Cizim:
    def __init__(self):
        L = self.L = ctypes.CDLL(derle())
        L.m3_poz.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_int, ctypes.c_int]
        L.m3_bag.argtypes = [ctypes.c_int]
        L.m3_iskelet.argtypes = [F32]
        L.m3_sahne.argtypes = [ctypes.c_int]
        L.m3_uzaklik.argtypes = [F32, ctypes.c_int, F32, ctypes.c_void_p, ctypes.c_int, ctypes.c_int]
        L.m3_normal.argtypes = [F32, ctypes.c_int, F32, ctypes.c_int, ctypes.c_int, ctypes.c_float]
        L.m3_golge.argtypes = [F32, F32, ctypes.c_int, F32]
        L.m3_renk.argtypes = [F32, ctypes.c_void_p, F32, ctypes.c_int, F32, ctypes.c_int]
        L.m3_renk_ayari.argtypes = [ctypes.c_float, ctypes.c_float]
        L.m3_kemik_uzaklik.argtypes = [F32, ctypes.c_int, F32]
        L.m3_kol_boyu.argtypes = [F32, ctypes.c_int, F32]
        L.m3_giysi_parca.argtypes = [ctypes.c_int]
        L.m3_baslat()

    def bag(self, kiyafet=3): self.L.m3_bag(kiyafet)
    def poz(self, an, fr, n, kiyafet=3): return self.L.m3_poz(an.encode(), fr, n, kiyafet)
    def sahne(self, tur): self.L.m3_sahne(tur)

    def iskelet(self):
        o = np.zeros(179, np.float32); self.L.m3_iskelet(o); o = o.astype(np.float64); k = 0
        def al(n, sekil=None):
            nonlocal k
            v = o[k:k + n].copy(); k += n
            return v.reshape(sekil) if sekil else v
        r = dict(J=al(18, (6, 3)), R=al(6), hc=al(3), hf=al(3), hu=al(3), hr=al(3), leg=al(48, (4, 4, 3)), pfr=al(36, (4, 3, 3)), T=al(39, (13, 3)), lat=al(3), up=al(3))
        for ad in ('eye', 'jaw', 'tongue', 'earback', 'eartw', 'earfold', 'gaze', 'gazey', 'pupil', 'breathe', 'treat', 'duz', 'byaw', 'lift'):
            r[ad] = float(al(1)[0])
        assert k == 179
        return r

    def uzaklik(self, P, tur, ince=0, malzeme=False):
        P = np.ascontiguousarray(P, np.float32); n = len(P); D = np.zeros(n, np.float32); M = np.zeros(n, np.int32) if malzeme else None
        self.L.m3_uzaklik(P, n, D, None if M is None else M.ctypes.data, tur, ince)
        return (D, M) if malzeme else D

    def normal(self, P, tur, ince=0, e=.0022):
        P = np.ascontiguousarray(P, np.float32); N = np.zeros_like(P)
        self.L.m3_normal(P, len(P), N, tur, ince, e)
        return N

    def golge(self, P, N):
        P = np.ascontiguousarray(P, np.float32); N = np.ascontiguousarray(N, np.float32); a = np.zeros(len(P), np.float32)
        self.L.m3_golge(P, N, len(P), a)
        return a

    def renk(self, P, M, N, tur):
        P = np.ascontiguousarray(P, np.float32); N = np.array(N, np.float32, order='C'); c = np.zeros_like(P)
        M = None if M is None else np.ascontiguousarray(M, np.int32)
        self.L.m3_renk(P, None if M is None else M.ctypes.data, N, len(P), c, tur)
        return c, N

    def giysi_parca(self, k): self.L.m3_giysi_parca(k)   # 0 bütün; kazakta 1 gövde, 2-3 kollar; yelekte 1: oyuksuz kumaş yüzeyi

    def kol_boyu(self, P):
        P = np.ascontiguousarray(P, np.float32); T = np.zeros((len(P), 2), np.float32)
        self.L.m3_kol_boyu(P, len(P), T)
        return T

    def kemik_uzaklik(self, P):
        P = np.ascontiguousarray(P, np.float32); D = np.zeros((len(P), 38), np.float32)
        self.L.m3_kemik_uzaklik(P, len(P), D)
        return D

# ------------------------------------------------------------------ yardımcılar
def nrm(v): return v / (np.linalg.norm(v, axis=-1, keepdims=True) + 1e-12)
def sat(x): return np.clip(x, 0, 1)
def ss(a, b, x):
    t = sat((x - a) / (b - a)); return t * t * (3 - 2 * t)

def cerceve(x, ipucu):
    x = nrm(x); z = ipucu - x * np.dot(x, ipucu)
    if np.linalg.norm(z) < 1e-6:
        z = np.cross(x, [0, 1, 0]) if abs(x[1]) < .9 else np.cross(x, [1, 0, 0])
    z = nrm(z); y = np.cross(z, x)
    return np.column_stack([x, y, z])

def yay(a, b):
    """a yönünü b yönüne en kısa yoldan döndüren matris."""
    a, b = nrm(a), nrm(b); v = np.cross(a, b); c = float(np.dot(a, b))
    if c < -0.9999:
        e = nrm(np.cross(a, [0, 0, 1]) if abs(a[2]) < .9 else np.cross(a, [0, 1, 0]))
        return 2 * np.outer(e, e) - np.eye(3)
    K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
    return np.eye(3) + K + K @ K / (1 + c)

def dordey(R):
    """3x3 dönme matrisinden (x, y, z, w) dördeyi."""
    t = np.trace(R)
    if t > 0:
        s = np.sqrt(t + 1) * 2; q = [(R[2, 1] - R[1, 2]) / s, (R[0, 2] - R[2, 0]) / s, (R[1, 0] - R[0, 1]) / s, s / 4]
    else:
        i = int(np.argmax(np.diag(R))); j, k = (i + 1) % 3, (i + 2) % 3
        s = np.sqrt(max(1 + R[i, i] - R[j, j] - R[k, k], 0)) * 2; q = [0, 0, 0, (R[k, j] - R[j, k]) / s]
        q[i] = s / 4; q[j] = (R[j, i] + R[i, j]) / s; q[k] = (R[k, i] + R[i, k]) / s
    return nrm(np.array(q))

def mix(a, b, t): return np.asarray(a) * (1 - t) + np.asarray(b) * t

# ------------------------------------------------------------------ iskelet
KEMIKLER = []      # (ad, ebeveyn)
def _k(ad, ust): KEMIKLER.append((ad, -1 if ust is None else [k[0] for k in KEMIKLER].index(ust)))
_k('root', None); _k('hips', 'root'); _k('spine', 'hips'); _k('chest', 'spine'); _k('neck1', 'chest'); _k('neck2', 'neck1'); _k('head', 'neck2')
_k('jaw', 'head'); _k('tongue', 'jaw'); _k('tongue_tip', 'tongue'); _k('ear_R', 'head'); _k('ear_L', 'head')
_k('eye_R', 'head'); _k('eye_L', 'head')
for _on, _adlar, _ust in (('on', ('upperarm', 'forearm', 'wrist', 'paw'), 'chest'), ('arka', ('thigh', 'shin', 'hock', 'hindpaw'), 'hips')):
    for _yan in 'RL':
        u = _ust
        for a in _adlar:
            _k(f'{a}_{_yan}', u); u = f'{a}_{_yan}'
_u = 'hips'
for i in range(12):
    _k(f'tail{i + 1:02d}', _u); _u = f'tail{i + 1:02d}'
KI = {ad: i for i, (ad, _) in enumerate(KEMIKLER)}
BACAK = [[f'upperarm_{y}', f'forearm_{y}', f'wrist_{y}', f'paw_{y}'] for y in 'RL'] + [[f'thigh_{y}', f'shin_{y}', f'hock_{y}', f'hindpaw_{y}'] for y in 'RL']

def bas_dunya(r, q):
    HR = np.column_stack([r['hf'], r['hu'], r['hr']])
    return r['hc'] + HS * (np.asarray(q, float) @ HR.T)

def kulak_eksenleri(r, s):
    bk = sat(r['earback'] + (r['eartw'] if s > 0 else 0))
    A = nrm(mix((-.14, .72, .70), (-.50, .38, .85), bk)); N = mix((.84, -.05, .40), (.45, -.45, .70), bk)
    kf = sat(r['earfold']); A = nrm(mix(A, (-.90, .34, .22), kf)); N = mix(N, (.25, .30, .92), kf); N = nrm(N - A * np.dot(N, A))
    ayna = np.array([1, 1, s]); return A * ayna, N * ayna, np.array([-.018, .078, s * .092])

def agiz_noktalari(r):
    an = r['jaw'] * .62; c, sn = np.cos(an), np.sin(an)
    cx, cy = .122 * c - .026 * sn, -.122 * sn - .026 * c
    C = np.array([HJX + cx, HJY + cy, 0]); t = r['tongue']
    a = np.array([HJX + .05, mix(HJY, C[1], .5), 0])
    b = np.array([mix(C[0] - .012, .212, t), mix(C[1] + .020, -.086 - .030 * t, t), 0])
    return an, C, a, b

def rz(a):
    c, s = np.cos(a), np.sin(a); return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])

def cerceveler(r, bag=None):
    """Her kemiğin dünyadaki yeri (o) ve yönü (R), çizim birimleriyle. bag: bağlama pozunun çerçeveleri (burkulmayı önlemek için)."""
    F = [None] * len(KEMIKLER)
    def koy(ad, R, o): F[KI[ad]] = (R, np.asarray(o, float))
    def uzanti(ad, a, b, lat):
        d = b - a
        if bag is None:
            koy(ad, cerceve(d, lat), a); return
        i = KI[ad]; u = KEMIKLER[i][1]
        D = F[u][0] @ bag[u][0].T; tahmin = D @ bag[i][0][:, 0]
        koy(ad, yay(tahmin, d) @ D @ bag[i][0], a)
    koy('root', np.eye(3), [0, 0, 0])
    J, lat = r['J'], r['lat']
    for i, ad in enumerate(('hips', 'spine', 'chest', 'neck1', 'neck2')):
        koy(ad, cerceve(J[i + 1] - J[i], lat), J[i])
    HR = np.column_stack([r['hf'], r['hu'], r['hr']])
    koy('head', HR, r['hc'])
    an, C, a, b = agiz_noktalari(r)
    koy('jaw', HR @ rz(-an * float(ss(0, .45, r['jaw']))), bas_dunya(r, [HJX, HJY, 0]))   # hafif aralıkta çizimde de dudaklar ayrılmaz
    koy('tongue', HR @ rz(-an * .5), bas_dunya(r, a))
    koy('tongue_tip', HR @ rz(-an * .5), bas_dunya(r, b))
    for s, yan in ((1, 'R'), (-1, 'L')):
        A, N, taban = kulak_eksenleri(r, s)
        koy(f'ear_{yan}', HR @ np.column_stack([A, N, np.cross(A, N)]), bas_dunya(r, taban))
        g = nrm(np.array([.93, .02 + r['gazey'], s * .33 + r['gaze']])); y = nrm(np.array([0, 1., 0]) - g * g[1])
        koy(f'eye_{yan}', HR @ np.column_stack([g, y, np.cross(g, y)]), bas_dunya(r, [EX, EY, s * EZ]))
    for i in range(4):
        L = r['leg'][i]; pf, pu, pl = r['pfr'][i]; tepe = L[3] + pu * .034 - pf * .004
        uzanti(BACAK[i][0], L[0], L[1], lat); uzanti(BACAK[i][1], L[1], L[2], lat); uzanti(BACAK[i][2], L[2], tepe, lat)
        koy(BACAK[i][3], np.column_stack([pf, pu, pl]), L[3])
    for k in range(12):
        uzanti(f'tail{k + 1:02d}', r['T'][k], r['T'][k + 1], lat)
    return F

# Çizimden (x ileri, y yukarı, z sağ) glTF'ye (+Z ileri, y yukarı, metre)
M_C = np.array([[0, 0, -1], [0, 1, 0], [1, 0, 0]], float)
def gltf_nokta(P): return (np.asarray(P) @ M_C.T) * OLCEK
def gltf_yon(N): return np.asarray(N) @ M_C.T

def dunya_matrisleri(F):
    W = np.tile(np.eye(4), (len(F), 1, 1))
    for i, (R, o) in enumerate(F):
        W[i, :3, :3] = M_C @ R; W[i, :3, 3] = gltf_nokta(o)
    return W

def yerel_trs(W):
    n = len(KEMIKLER); T = np.zeros((n, 3)); Q = np.zeros((n, 4))
    for i, (_, u) in enumerate(KEMIKLER):
        L = W[i] if u < 0 else np.linalg.inv(W[u]) @ W[i]
        T[i] = L[:3, 3]; Q[i] = dordey(L[:3, :3])
    return T, Q

# ------------------------------------------------------------------ ağ (mesh) çıkarma
def poligonlastir(C, tur, alt, ust, h, bant=1.6):
    """Uzaklık alanının sıfır yüzeyini çıkarır (yalnız yüzeye yakın küpler ince hesaplanır)."""
    K = 8; H = h * K; alt = np.asarray(alt, float)
    nc = (np.ceil((np.asarray(ust) - alt) / H)).astype(int) + 1
    eks = [alt[i] + H * np.arange(nc[i]) for i in range(3)]
    G = np.stack(np.meshgrid(*eks, indexing='ij'), -1).reshape(-1, 3)
    Dc = C.uzaklik(G, tur).reshape(nc)
    yakin = np.abs(Dc) < H * np.sqrt(3) * bant
    hucre = np.zeros(nc - 1, bool)
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                hucre |= yakin[dx:nc[0] - 1 + dx, dy:nc[1] - 1 + dy, dz:nc[2] - 1 + dz]
                hucre |= (Dc[dx:nc[0] - 1 + dx, dy:nc[1] - 1 + dy, dz:nc[2] - 1 + dz] < 0) != (Dc[:-1, :-1, :-1] < 0)
    hucre = ndimage.binary_dilation(hucre, iterations=1)
    nf = (nc - 1) * K + 1
    V = ndimage.zoom(Dc, nf / nc, order=1, prefilter=False).astype(np.float32)
    assert V.shape == tuple(nf), (V.shape, nf)
    maske = np.zeros(nf, bool)
    for i, j, k in np.argwhere(hucre):
        maske[i * K:(i + 1) * K + 1, j * K:(j + 1) * K + 1, k * K:(k + 1) * K + 1] = True
    idx = np.argwhere(maske)
    P = (alt + idx * h).astype(np.float32)
    bilgi(f'  ızgara {tuple(nf)}: {len(P) / 1e6:.1f} milyon nokta hesaplanıyor')
    V[maske] = C.uzaklik(P, tur)
    verts, faces, _, _ = measure.marching_cubes(V, level=0.0, spacing=(h, h, h))
    verts = verts + alt
    faces = faces[:, ::-1].copy() if yon_ters(C, tur, verts, faces) else faces
    return verts.astype(np.float64), faces.astype(np.int64)

def yuz_normalleri(V, F):
    return nrm(np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]))

def yon_ters(C, tur, V, F):
    sec = F[:: max(1, len(F) // 4000)]
    orta = V[sec].mean(1); n = yuz_normalleri(V, sec)
    return np.mean(np.sum(n * C.normal(orta, tur), 1) > 0) < .5

def parcalari_ayikla(V, F, en_az=40):
    """Kopuk küçük kırıntıları atar."""
    from scipy.sparse.csgraph import connected_components
    _, et = connected_components(komsuluk(len(V), F), directed=False)
    say = np.bincount(et[F[:, 0]], minlength=et.max() + 1)
    F = F[say[et[F[:, 0]]] >= en_az]
    kul = np.unique(F); yeni = -np.ones(len(V), int); yeni[kul] = np.arange(len(kul))
    return V[kul], yeni[F]

def komsuluk(n, F):
    from scipy import sparse
    i = np.concatenate([F[:, 0], F[:, 1], F[:, 2], F[:, 1], F[:, 2], F[:, 0]])
    j = np.concatenate([F[:, 1], F[:, 2], F[:, 0], F[:, 0], F[:, 1], F[:, 2]])
    A = sparse.csr_matrix((np.ones(len(i)), (i, j)), (n, n)); A.data[:] = 1
    d = np.asarray(A.sum(1)).ravel()
    return sparse.diags(1 / np.maximum(d, 1)) @ A

def taubin(V, F, tur_say, lam=.55, mu=-.58):
    A = komsuluk(len(V), F)
    for _ in range(tur_say):
        V = V + lam * (A @ V - V); V = V + mu * (A @ V - V)
    return V

def sadelestir(V, F, hedef):
    if len(F) <= hedef: return V, F
    v, f = fast_simplification.simplify(V.astype(np.float32), F.astype(np.int32), target_count=int(hedef), agg=4)
    return np.asarray(v, np.float64), np.asarray(f, np.int64)

def yuzeye_oturt(C, V, tur, kere=2, sinir=.004):
    for _ in range(kere):
        d = C.uzaklik(V, tur).astype(np.float64); g = C.normal(V, tur).astype(np.float64)
        V = V - g * np.clip(d, -sinir, sinir)[:, None]
    return V

def ag_temizle(V, F, yakin=.0006):
    """Üst üste köşeleri birleştirir, alanı olmayan üçgenleri atar."""
    from scipy.spatial import cKDTree
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    cift = cKDTree(V).query_pairs(yakin, output_type='ndarray')
    if len(cift):
        A = coo_matrix((np.ones(len(cift)), (cift[:, 0], cift[:, 1])), (len(V), len(V)))
        _, et = connected_components(A, directed=False)
        _, ilk = np.unique(et, return_index=True)
        F = ilk[et][F]
    a = np.linalg.norm(np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]), axis=1)
    F = F[(a > 4e-7) & (F[:, 0] != F[:, 1]) & (F[:, 1] != F[:, 2]) & (F[:, 0] != F[:, 2])]
    kul = np.unique(F); yeni = -np.ones(len(V), int); yeni[kul] = np.arange(len(kul))
    return V[kul], yeni[F]

def kenar_yumusat(V, F, tur=4):
    """Açık kenarları (kol oyuğunun ağzı) yumuşatır: dişli üçgen kenarı düzgün bir eğri olur."""
    E = np.sort(np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]), axis=1)
    E, say = np.unique(E, axis=0, return_counts=True)
    E = E[say == 1]; m = np.bincount(E.ravel(), minlength=len(V)) == 2
    V = V.copy()
    for _ in range(tur):
        T = np.zeros_like(V); np.add.at(T, E[:, 0], V[E[:, 1]]); np.add.at(T, E[:, 1], V[E[:, 0]])
        V[m] = .5 * V[m] + .25 * T[m]
    return V

def kose_normalleri(V, F):
    n = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]); N = np.zeros_like(V)
    for i in range(3): np.add.at(N, F[:, i], n)
    kotu = np.linalg.norm(N, axis=1) < 1e-8
    if kotu.any():   # yüzler birbirini götürmüş (ince levha): komşu en büyük yüzün normali alınır
        sira = np.argsort(np.linalg.norm(n, axis=1)); ys = np.zeros_like(V)
        for i in range(3): ys[F[sira, i]] = n[sira]
        N[kotu] = ys[kotu]
    return nrm(N)

# ------------------------------------------------------------------ doku
def uv_ac(V, F, coz, dolgu):
    atlas = xatlas.Atlas(); atlas.add_mesh(V.astype(np.float32), F.astype(np.uint32))
    co = xatlas.ChartOptions(); po = xatlas.PackOptions(); po.resolution = coz; po.padding = dolgu; po.bilinear = True
    atlas.generate(co, po)
    esle, G, uv = atlas[0]
    return np.asarray(esle, int), np.asarray(G, int).reshape(-1, 3), np.asarray(uv, np.float64)

def teget(V, N, UV, F):
    e1 = V[F[:, 1]] - V[F[:, 0]]; e2 = V[F[:, 2]] - V[F[:, 0]]
    d1 = UV[F[:, 1]] - UV[F[:, 0]]; d2 = UV[F[:, 2]] - UV[F[:, 0]]
    det = d1[:, 0] * d2[:, 1] - d2[:, 0] * d1[:, 1]; det = np.where(np.abs(det) < 1e-12, 1e-12, det)
    T = (e1 * d2[:, 1:2] - e2 * d1[:, 1:2]) / det[:, None]; B = (e2 * d1[:, 0:1] - e1 * d2[:, 0:1]) / det[:, None]
    TT = np.zeros_like(V); BB = np.zeros_like(V)
    for i in range(3):
        np.add.at(TT, F[:, i], T); np.add.at(BB, F[:, i], B)
    TT = TT - N * np.sum(N * TT, 1, keepdims=True)
    bos = np.linalg.norm(TT, axis=1) < 1e-9
    if bos.any():   # açılıma girmemiş köşe: normale dik herhangi bir yön
        e = np.where(np.abs(N[bos, 1:2]) < .9, [0, 1.0, 0], [1.0, 0, 0]); TT[bos] = np.cross(e, N[bos])
    TT = nrm(TT)
    w = np.where(np.sum(np.cross(N, TT) * -BB, 1) < 0, -1.0, 1.0)   # normal dokusunun +Y'si görüntüde yukarı (-v)
    return np.column_stack([TT, w])

def rasterle(UV, F, coz_x, coz_y=None):
    """Her doku pikseli için hangi üçgen ve ağırlıkları (piksel ortası)."""
    coz_y = coz_y or coz_x
    tri = -np.ones((coz_y, coz_x), np.int64); bary = np.zeros((coz_y, coz_x, 3), np.float32); en = np.full((coz_y, coz_x), -1e9, np.float32)
    P = UV * [coz_x, coz_y] - .5
    for t, f in enumerate(F):
        a, b, c = P[f]
        x0 = max(int(np.floor(min(a[0], b[0], c[0]))) - 1, 0); x1 = min(int(np.ceil(max(a[0], b[0], c[0]))) + 1, coz_x - 1)
        y0 = max(int(np.floor(min(a[1], b[1], c[1]))) - 1, 0); y1 = min(int(np.ceil(max(a[1], b[1], c[1]))) + 1, coz_y - 1)
        if x1 < x0 or y1 < y0: continue
        xx, yy = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1))
        d = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1])
        if abs(d) < 1e-12: continue
        w0 = ((b[1] - c[1]) * (xx - c[0]) + (c[0] - b[0]) * (yy - c[1])) / d
        w1 = ((c[1] - a[1]) * (xx - c[0]) + (a[0] - c[0]) * (yy - c[1])) / d
        w2 = 1 - w0 - w1
        m = np.minimum(np.minimum(w0, w1), w2)
        # piksel cinsinden kenara uzaklık: dışarıda en çok 1 piksel kabul (dikiş kalmasın), içerideki her zaman öncelikli
        boy = max(np.hypot(*(b - a)), np.hypot(*(c - b)), np.hypot(*(a - c)))
        yeter = -1.0 / max(abs(d) / boy, 1.0)
        sec = (m > yeter) & (m > en[y0:y1 + 1, x0:x1 + 1])
        if not sec.any(): continue
        ys, xs = np.nonzero(sec); gy, gx = ys + y0, xs + x0
        W = np.stack([w0[sec], w1[sec], w2[sec]], 1); W = np.clip(W, 0, None); W /= W.sum(1, keepdims=True)
        tri[gy, gx] = t; bary[gy, gx] = W; en[gy, gx] = np.minimum(m[sec], 0)
    return tri, bary

def doldur(resim, dolu):
    """Boş pikselleri en yakın dolu pikselle doldurur (dikişlerde koyu çizgi olmasın)."""
    if dolu.all(): return resim
    _, (iy, ix) = ndimage.distance_transform_edt(~dolu, return_indices=True)
    return resim[iy, ix]

def srgb(c): return np.clip(c, 0, 1) ** (1 / 2.2)

def yuzeye_cek(C, P, tur, kere, sinir, ince=0, e=.0022):
    for _ in range(kere):
        d = C.uzaklik(P, tur, ince).astype(np.float64); g = C.normal(P, tur, ince, e).astype(np.float64)
        P = P - g * np.clip(d, -sinir, sinir)[:, None]
    return P

SICAK = np.array([1.0, 1.0, .965], np.float32)  # ölçüldü: standart aydınlatmada deri tonu çizimle aynı kalsın

def renkle(C, P, M, tur):
    if tur != T_DERI:
        return C.renk(P, M, np.zeros((len(P), 3)), tur)[0]
    agiz = C.iskelet()['jaw']; c = np.zeros((len(P), 3), np.float32); deri = M == SKIN
    for sec, j in ((deri, 0.0), (~deri, agiz)):
        C.L.m3_renk_ayari(-1.0, j)
        if sec.any(): c[sec] = C.renk(P[sec], M[sec], np.zeros((int(sec.sum()), 3)), tur)[0]
    C.L.m3_renk_ayari(-1.0, agiz)
    c[deri] *= SICAK
    return c

def dokular(C, V, N, TG, UV, F, coz, tur, puruz, ince_e=.0013, ssaa=1):
    """Temel renk, normal ve ORM (kapanma, pürüz, metal=0) dokuları. puruz(M, P) → pürüzlülük."""
    # 1) normal + kapanma, doku boyunda
    tri, bary = rasterle(UV, F, coz)
    dolu = tri >= 0; t = tri[dolu]; b = bary[dolu].astype(np.float64)
    ic = lambda A: np.einsum('ij,ijk->ik', b, A[F[t]])
    P = ic(V); Nl = nrm(ic(N)); Tl = ic(TG[:, :3]); Tl = nrm(Tl - Nl * np.sum(Nl * Tl, 1, keepdims=True))
    w = TG[F[t, 0], 3]; Bl = np.cross(Nl, Tl) * w[:, None]
    bilgi(f'  doku {coz}×{coz}: {len(P) / 1e6:.2f} milyon piksel')
    Ps = yuzeye_cek(C, P, tur, 2, .006)
    _, M = C.uzaklik(Ps, tur, 0, True)
    Nh = C.normal(Ps, tur, 1, ince_e).astype(np.float64)
    _, Np = C.renk(Ps, M, Nh, tur)            # derinin pürtüğü normale eklenir
    Nh = np.where((np.sum(Np * Nl, 1) > .25)[:, None], Np, Nl)
    ts = nrm(np.column_stack([np.sum(Nh * Tl, 1), np.sum(Nh * Bl, 1), np.sum(Nh * Nl, 1)]))
    ao = C.golge(Ps, np.where((np.sum(Nh * Nl, 1) > .5)[:, None], Nh, Nl))
    normal = np.zeros((coz, coz, 3)); normal[..., 2] = 1; normal[dolu] = ts
    orm = np.zeros((coz, coz, 3)); orm[dolu, 0] = ao; orm[dolu, 1] = puruz(M, Ps)
    normal = doldur(normal, dolu); orm = doldur(orm, dolu)
    # 2) renk, istenirse iki kat çözünürlükte hesaplanıp küçültülür
    cz = coz * ssaa
    tri2, bary2 = rasterle(UV, F, cz) if ssaa > 1 else (tri, bary)
    dolu2 = tri2 >= 0; t2 = tri2[dolu2]; b2 = bary2[dolu2]
    deger = np.zeros((len(t2), 3), np.float32)
    adim = 1 << 20
    for i in range(0, len(t2), adim):
        P2 = np.einsum('ij,ijk->ik', b2[i:i + adim].astype(np.float64), V[F[t2[i:i + adim]]])
        q = yuzeye_cek(C, P2, tur, 1, .006)
        _, m = C.uzaklik(q, tur, 0, True)
        deger[i:i + adim] = renkle(C, q, m, tur)
    renk = np.zeros((cz, cz, 3), np.float32); renk[dolu2] = srgb(deger)
    if ssaa > 1:
        renk = renk.reshape(coz, ssaa, coz, ssaa, 3); d = dolu2.reshape(coz, ssaa, coz, ssaa)
        say = d.sum((1, 3)); renk = (renk * d[..., None]).sum((1, 3)) / np.maximum(say, 1)[..., None]
        dolu2 = say > 0
    renk = doldur(renk, dolu2)
    return renk, normal * .5 + .5, orm

def jpg(a, kalite=93):
    ImageFile.MAXBLOCK = max(ImageFile.MAXBLOCK, 3 * a.shape[0] * a.shape[1])   # gürültülü dokuda Pillow'un tamponu yetmeyebiliyor
    b = io.BytesIO(); Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).save(b, 'JPEG', quality=kalite, subsampling=0, optimize=True)
    return b.getvalue()

# ------------------------------------------------------------------ deri ağırlıkları
def govde_agirliklari(D, A):
    """Yalnız omurga kemikleriyle (kalçadan boyna) yumuşak ağırlık. D: kemik uzaklıkları, A: komşuluk."""
    govde = [KI[a] for a in ('hips', 'spine', 'chest', 'neck1', 'neck2')]
    sg = D[:, :5]; W = np.zeros((len(sg), len(KEMIKLER))); W[:, govde] = np.clip(1 - (sg - sg.min(1, keepdims=True)) / .10, 0, 1) ** 2
    W /= W.sum(1, keepdims=True)
    for _ in range(16): W = .5 * W + .5 * (A @ W)
    return W

def giysiye_uydur(C, deri):
    """Kumaşın altında kalan derinin ağırlıkları gövde kumaşınınkine yaklaştırılır: onunla oynar, dışına taşmaz.
    Kol derisi kola bağlı kalır (kol ağzından ya da oyuktan görünür). Deri kesilmez: giysi gizlenirse de bütündür."""
    V, J, W = deri[0], deri[5], deri[6]
    # doku dikişindeki eş köşeler birlikte işlenir; ağız yarığınınkiler (aynı yerde, ağırlığı farklı) ayrı kalır
    _, ilk, es = np.unique(np.column_stack([np.round(V, 6), J, np.round(W, 5)]), axis=0, return_index=True, return_inverse=True)
    es = es.ravel(); P = V[ilk]
    A = komsuluk(len(P), es[deri[4]])
    yogun = np.zeros((len(P), len(KEMIKLER)))
    np.add.at(yogun, (es[:, None], J), W); yogun /= np.bincount(es, minlength=len(P))[:, None]
    kol = np.array([a.split('_')[0] in ('upperarm', 'forearm') for a, _ in KEMIKLER])
    bas = np.array([a.split('_')[0] in ('head', 'jaw', 'tongue', 'ear', 'eye') for a, _ in KEMIKLER])   # yüz olduğu gibi kalır
    t = ss(0, -.015, C.uzaklik(P, T_GIYSI).astype(np.float64)) * (1 - ss(.25, .60, yogun[:, kol].sum(1))) * (1 - ss(.02, .20, yogun[:, bas].sum(1)))
    for _ in range(6): t = .5 * t + .5 * (A @ t)
    J4, W4 = dort_etki((1 - t)[:, None] * yogun + t[:, None] * govde_agirliklari(C.kemik_uzaklik(P).astype(np.float64), A))
    yeni = (t[es] > 1e-3)[:, None]   # kumaşın altında olmayan köşelere dokunulmaz
    return deri[:5] + (np.where(yeni, J4[es], J).astype(J.dtype), np.where(yeni, W4[es], W).astype(W.dtype)) + deri[7:]

def agirliklar(C, V, M, F, giysi=False, taraf=None):
    """Her köşe için kemik ağırlıkları (n × kemik). Bağlama pozu kurulu olmalı."""
    D = C.kemik_uzaklik(V).astype(np.float64); r = C.iskelet(); n = len(V)
    W = np.zeros((n, len(KEMIKLER)))
    grup = dict(hips=0, spine=1, chest=2, neck1=3, neck2=4, head=5)
    for i in range(4):
        for j, ad in enumerate(BACAK[i]): grup[ad] = 10 + 4 * i + j
    for k in range(12): grup[f'tail{k + 1:02d}'] = 26 + k
    sut = np.stack([D[:, c] for c in grup.values()], 1)
    dmin = sut.min(1, keepdims=True)
    k_ = .034
    w = np.clip(1 - (sut - dmin) / k_, 0, 1) ** 2
    for j, ad in enumerate(grup): W[:, KI[ad]] = w[:, j]
    W /= W.sum(1, keepdims=True)
    # yumuşat: eklemlerde keskin kırılma olmasın
    A = komsuluk(n, F)
    for _ in range(10): W = .5 * W + .5 * (A @ W)
    if giysi in (2, 3):   # kol ağzı ya da biye: omuzda bütünüyle üst kola, dirsekten sonrası ön kola
        t = C.kol_boyu(V)[:, giysi - 2].astype(np.float64)
        on = ss(.80, 1.20, t); W = np.zeros_like(W); yan = 'R' if giysi == 2 else 'L'
        W[:, KI[f'upperarm_{yan}']] = 1 - on; W[:, KI[f'forearm_{yan}']] = on
        return W
    if giysi == 1:   # gövde kumaşı yalnız omurgayla oynar: kollar çekiştirip deseni yaymasın, kumaş yırtılmasın
        W = govde_agirliklari(D, A)
    # baş koordinatı
    HR = np.column_stack([r['hf'], r['hu'], r['hr']]); q = (V - r['hc']) @ HR / HS
    if not giysi:
        # alt çene: dudak çizgisinin altı, menteşenin önü; yarıkta sınır keskin, dışında yumuşak
        f = q[:, 1] - dudak_cizgisi(q)
        keskin = np.where((q[:, 0] > AGIZ_X) & (np.abs(q[:, 2]) < AGIZ_Z), .0006, .008)
        if taraf is not None: f = np.where(taraf != 0, taraf * .02, f)
        wj = ss(keskin, -keskin, f) * ss(HJX - .005, HJX + .055, q[:, 0]) * (1 - .7 * ss(.014, AGIZ_Z + .004, np.abs(q[:, 2]))) * (1 - ss(.058, .085, np.abs(q[:, 2]))) * ss(.060, .030, np.minimum(D[:, 5], D[:, 6])) * (q[:, 1] > -.16)
        W *= (1 - wj)[:, None]; W[:, KI['jaw']] += wj
    # kulaklar: tabandan uca doğru kendi kemiğine geçer
    for s, yan_, sutun in ((1, 'R', 8), (-1, 'L', 9)):
        Av, Nv, taban = kulak_eksenleri(r, s)
        boy = (q - taban) @ Av / (.262 * 1.07)
        we = ss(.02, .28, boy) * ss(.020, .008, D[:, sutun])
        W *= (1 - we)[:, None]; W[:, KI[f'ear_{yan_}']] += we
    return W

def dort_etki(W):
    idx = np.argsort(-W, 1)[:, :4]; w = np.take_along_axis(W, idx, 1)
    w = np.where(w < .01, 0, w); w /= w.sum(1, keepdims=True)
    idx = np.where(w > 0, idx, 0)
    return idx.astype(np.uint8), w.astype(np.float32)

def dudak_cizgisi(q):
    """Çizimdeki üst dudağın alt kenarı (baş koordinatında, dobby.c'deki ağız çizgisi)."""
    az = np.abs(q[:, 2])
    return -.0660 - .0095 * np.sin(PI * sat(az / .062)) + .002 * ss(.045, .062, az)

AGIZ_X, AGIZ_Z = .108, .054   # yarığın geriye ve yana sınırı (baş koordinatı)

def agzi_ac(C, V, F):
    """Kapalı ağızlı ağı dudak çizgisinden yarar: alt parça çeneyle açılabilsin.
    Döner: V, F, taraf (köşe başına +1 üst dudak kenarı, -1 alt, 0 diğer), (ust, alt): dikişin z sıralı köşeleri."""
    r = C.iskelet(); HR = np.column_stack([r['hf'], r['hu'], r['hr']])
    bas = lambda P: (P - r['hc']) @ HR / HS
    bolge = lambda q: (q[:, 0] > AGIZ_X) & (np.abs(q[:, 2]) < AGIZ_Z) & (q[:, 1] > -.13) & (q[:, 1] < -.04)
    V = V.copy(); q = bas(V); f = q[:, 1] - dudak_cizgisi(q)
    # çizgiye çok yakın köşeler çizginin üstüne çekilir (ince kıymık üçgen oluşmasın)
    yapis = bolge(q) & (np.abs(f) < .0022)
    V[yapis] -= HS * f[yapis, None] * r['hu']
    V[yapis] = yuzeye_oturt(C, V[yapis], T_DERI)
    f[yapis] = 0
    kenarlar = np.unique(np.sort(np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]), 1), axis=0)
    i, j = kenarlar[:, 0], kenarlar[:, 1]
    kes = (f[i] * f[j] < 0) & bolge(bas((V[i] + V[j]) / 2))
    i, j = i[kes], j[kes]
    t = (f[i] / (f[i] - f[j]))[:, None]
    yeni = yuzeye_oturt(C, V[i] + t * (V[j] - V[i]), T_DERI)
    nv = len(V); V = np.vstack([V, yeni]); f = np.concatenate([f, np.zeros(len(yeni))])
    orta = {(a, b): nv + k for k, (a, b) in enumerate(zip(i.tolist(), j.tolist()))}
    al = lambda a, b: orta.get((a, b) if a < b else (b, a))
    F2 = []
    for a, b, c in F.tolist():
        m = [al(a, b), al(b, c), al(c, a)]; say = sum(x is not None for x in m)
        if say == 0: F2.append((a, b, c))
        elif say == 1:
            if m[0] is not None: a, b, c, p = c, a, b, m[0]
            elif m[1] is not None: p = m[1]
            else: a, b, c, p = b, c, a, m[2]
            F2 += [(a, b, p), (a, p, c)]
        else:
            assert say == 2
            if m[1] is None: p, o = m[0], m[2]
            elif m[2] is None: a, b, c, p, o = b, c, a, m[1], m[0]
            else: a, b, c, p, o = c, a, b, m[2], m[1]
            F2 += [(a, p, o), (p, b, c), (p, c, o)]
    F = np.array(F2)
    q = bas(V)
    dikis = (f == 0) & (q[:, 0] > AGIZ_X - .004) & (np.abs(q[:, 2]) < AGIZ_Z + .004) & (np.abs(q[:, 1] - dudak_cizgisi(q)) < .004)
    dikis &= np.isin(np.arange(len(V)), F)
    ic = dikis & (q[:, 0] > AGIZ_X + .004) & (np.abs(q[:, 2]) < AGIZ_Z - .004)   # uçlar (ağız köşeleri) birleşik kalır
    alt_yuz = (bas(V[F].mean(1))[:, 1] - dudak_cizgisi(bas(V[F].mean(1)))) < 0
    kopya = -np.ones(len(V), int); kopya[ic] = len(V) + np.arange(ic.sum())
    F = np.where(alt_yuz[:, None] & (kopya[F] >= 0), kopya[F], F)
    taraf = np.zeros(len(V) + ic.sum(), int); taraf[np.nonzero(ic)[0]] = 1; taraf[len(V):] = -1
    sira = np.nonzero(dikis)[0]; sira = sira[np.argsort(q[sira, 2])]
    alt = np.where(kopya[sira] >= 0, kopya[sira], sira)
    V = np.vstack([V, V[ic]])
    return V, F, taraf, (sira, alt)

def agiz_ici(C, V, dikis, J, Wt):
    """Yarığın arkasındaki ağız boşluğu: dudak kenarlarının halkasından boğaza inen bir kese.
    Üst yarısı damak (başa), alt yarısı taban (çeneye) bağlıdır. Döner: V, N, UV, F, J, W, doku."""
    r = C.iskelet(); HR = np.column_stack([r['hf'], r['hu'], r['hr']])
    bas = lambda P: (P - r['hc']) @ HR / HS
    ust, alt = dikis; n = len(ust)
    halka = np.concatenate([ust, alt[-2:0:-1]]); m = len(halka)          # üst: sağdan sola; alt: geri (köşeler bir kez)
    yon = np.concatenate([np.ones(n), -np.ones(n - 2)])
    yer = np.concatenate([np.linspace(0, 1, n), np.linspace(1, 0, n)[1:-1]])   # köşeden köşeye 0..1
    rim = bas(V[halka]); ns = 9
    genis = np.sin(PI * yer) ** .8
    bogaz = np.array([HJX + .062, HJY - .018, 0.0])
    cene = Wt * (J == KI['jaw']); cene = cene.sum(1)[halka]
    P, Jc, Wc, UV = [], [], [], []
    for k in range(ns):
        s = k / (ns - 1) * .94
        q = rim * (1 - s) + bogaz * s
        q[:, 1] += np.where(yon > 0, .012, -.028) * np.sin(PI * s) ** .7 * ss(0, .35, s) * genis   # dudağın hemen ardında ince kalsın
        q[:, 2] *= 1 - .35 * ss(0, .3, s) * (1 - genis)   # köşelerde yanak derisinin içinde kalsın
        P.append(bas_dunya(r, q))
        UV.append(np.column_stack([yer * .96 + .02, np.full(m, .02 + .96 * s)]))
        if k == 0:   # dudak kenarıyla birebir aynı ağırlık: açılınca ayrılmasın
            Jc.append(J[halka]); Wc.append(Wt[halka])
        else:
            w = cene * (1 - s) + .5 * s
            jj = np.zeros((m, 4), np.uint8); jj[:, 0] = KI['head']; jj[:, 1] = KI['jaw']
            ww = np.zeros((m, 4), np.float32); ww[:, 0] = 1 - w; ww[:, 1] = w
            Jc.append(jj); Wc.append(ww)
    F = []
    for k in range(ns - 1):
        for c in range(m):
            a, b, d, e = k * m + c, k * m + (c + 1) % m, (k + 1) * m + c, (k + 1) * m + (c + 1) % m
            F += [[a, d, b], [b, d, e]]
    # boğazın dibi
    P.append(bas_dunya(r, bogaz)[None]); UV.append(np.array([[.5, .99]]))
    jj = np.array([[KI['head'], KI['jaw'], 0, 0]], np.uint8); Jc.append(jj); Wc.append(np.array([[.5, .5, 0, 0]], np.float32))
    dip = ns * m
    F += [[(ns - 1) * m + c, dip, (ns - 1) * m + (c + 1) % m] for c in range(m)]
    P = np.vstack(P); F = np.array(F)
    N = kose_normalleri(P, F)
    merkez = bas_dunya(r, rim * .5 + bogaz * .5).mean(0)
    if np.sum(N * (merkez - P)) < 0: N = -N; F = F[:, ::-1]   # içeri baksın
    ton = np.array([[0x5c, 0x26, 0x2a], [0x4a, 0x1a, 0x1e], [0x24, 0x09, 0x0b], [0x08, 0x02, 0x03]], float) / 255
    v = np.linspace(0, 1, 64); doku = np.stack([np.interp(v, [0, .3, .6, 1], ton[:, c]) for c in range(3)], -1)[:, None].repeat(8, 1)
    return P, N, np.vstack(UV), F, np.vstack(Jc).astype(np.uint8), np.vstack(Wc).astype(np.float32), doku

# ------------------------------------------------------------------ parçalar
def cizim_cubugu(P, r, yan_say=3):
    """P noktalarından geçen, r kalınlığında ince boru."""
    n = len(P); V = []; N = []
    T = np.gradient(P, axis=0); T = nrm(T)
    ref = np.array([0, 1., 0])
    for i in range(n):
        a = nrm(np.cross(T[i], ref)); b = np.cross(T[i], a)
        for j in range(yan_say):
            f = 2 * PI * j / yan_say; d = a * np.cos(f) + b * np.sin(f)
            V.append(P[i] + d * r[i]); N.append(d)
    F = []
    for i in range(n - 1):
        for j in range(yan_say):
            a, b, c, d = i * yan_say + j, i * yan_say + (j + 1) % yan_say, (i + 1) * yan_say + j, (i + 1) * yan_say + (j + 1) % yan_say
            F += [[a, b, c], [b, d, c]]
    V, N, F = np.array(V), np.array(N), np.array(F)
    if np.mean(np.sum(yuz_normalleri(V, F) * N[F].mean(1), 1)) < 0: F = F[:, ::-1]
    return V, N, F

def biyiklar(r):
    """dobby.c'deki bıyıklar ve kaş telleri, ince boru olarak (başa bağlı)."""
    V, N, F = [], [], []
    say = 0
    for sd in (-1, 1):
        for k in range(6):
            br = k > 3
            if k in (3, 5): continue
            a0 = .080 if br else .172; y0 = .072 + .004 * (k - 4) if br else -.045 - .008 * k; z0 = .060 + .008 * (k - 4) if br else .048 - .003 * k
            t = np.linspace(0, 1, 14); L = (.055 if br else .125 - .008 * k) * .70
            q = np.column_stack([a0 + (.020 if br else -.030) * t, y0 + (.050 if br else .030 - .022 * k) * t - (.02 if br else .045) * t * t, sd * (z0 + L * t * (.35 if br else 1))])
            q[:, 1] += .007 * np.sin(t * 7.5 + k) * t
            P = bas_dunya(r, q)
            v, n, f = cizim_cubugu(P, (.0015 if br else .0019) * (1 - .75 * t))
            V.append(v); N.append(n); F.append(f + say); say += len(v)
    return np.vstack(V), np.vstack(N), np.vstack(F)

def disler(r, boy=1.0):
    """Dört sivri diş: üsttekiler başa, alttakiler çeneye bağlı (dobby.c'deki yerleri)."""
    _, C_, _, _ = agiz_noktalari(r)
    V, N, F, KEM = [], [], [], []; say = 0
    for z in (.0225, -.0225):
        for ust, a, b, ra in ((True, (.166, -.064, z), (.170, -.101, z * .95), .0066), (False, (C_[0] - .002, C_[1] + .018, z * .78), (C_[0] + .002, C_[1] + .044, z * .78), .0056)):
            t = np.linspace(0, 1, 7)[:, None]; q = np.array(a) * (1 - t * boy) + np.array(b) * t * boy
            yari = (ra * (1 - t[:, 0]) + .0004 * t[:, 0]) * (.3 + .7 * boy)
            v, n, f = cizim_cubugu(bas_dunya(r, q), yari * HS, 8)
            V.append(v); N.append(n); F.append(f + say); say += len(v); KEM += [KI['head' if ust else 'jaw']] * len(v)
    return np.vstack(V), np.vstack(N), np.vstack(F), np.array(KEM)

def dil(r):
    """Dil: ağzın tabanından uca uzanan yassı bir parça; ucu dil çıkınca ileri uzanır (tongue_tip kemiği)."""
    _, _, a, b = agiz_noktalari(r)
    d = b - a
    kalk = lambda y: np.array([0, y, 0])   # ortası kalkık: dil çıkınca alt dudağın üstünden aşar, ucu aşağı kıvrılır
    merkez = [a - .10 * d, a, a + .25 * d + kalk(.005), a + .5 * d + kalk(.013), a + .75 * d + kalk(.022), a + .9 * d + kalk(.022), b + kalk(.012), b + [.006, .002, 0], b + [.009, -.016, 0]]
    h = [0, 0, .25, .5, .75, .9, 1, 1, 1]; rd = [.004, .013, .0138, .0138, .0136, .0135, .013, .011, .003]
    yan_say = 12; V, N, J, W = [], [], [], []
    HR = np.column_stack([r['hf'], r['hu'], r['hr']])
    for i, m in enumerate(merkez):
        t = nrm(np.asarray(merkez[min(i + 1, len(merkez) - 1)]) - merkez[max(i - 1, 0)])
        yanal = np.array([0, 0, 1.0]); dik = nrm(np.cross(yanal, t))
        for j in range(yan_say):
            f = 2 * PI * j / yan_say
            q = m + dik * np.sin(f) * rd[i] * .72 + yanal * np.cos(f) * rd[i] / .72
            V.append(q); N.append(nrm(dik * np.sin(f) / .72 + yanal * np.cos(f) * .72))
            J.append([KI['tongue'], KI['tongue_tip'], 0, 0]); W.append([1 - h[i], h[i], 0, 0])
    F = []
    for i in range(len(merkez) - 1):
        for j in range(yan_say):
            a_, b_, c_, e_ = i * yan_say + j, i * yan_say + (j + 1) % yan_say, (i + 1) * yan_say + j, (i + 1) * yan_say + (j + 1) % yan_say
            F += [[a_, b_, c_], [b_, e_, c_]]
    for ucu, ic in ((0, -1), (len(merkez) - 1, 1)):   # uçları kapat
        V.append(np.asarray(merkez[ucu])); N.append(nrm(ic * d)); J.append([KI['tongue'], KI['tongue_tip'], 0, 0]); W.append([1 - h[ucu], h[ucu], 0, 0])
        o = len(V) - 1
        for j in range(yan_say): F.append([o, ucu * yan_say + j, ucu * yan_say + (j + 1) % yan_say])
    V = bas_dunya(r, np.array(V)); N = np.array(N) @ HR.T; F = np.array(F)
    ters = np.sum(yuz_normalleri(V, F) * N[F].mean(1), 1) < 0
    F[ters] = F[ters][:, ::-1]
    return V, N, F, np.array(J, np.uint8), np.array(W, np.float32)

def goz_yuvarlaklari(C, r, coz=256):
    """İki göz küresi (göz kemiğine bağlı). Doku: bakış yönü ortada olan kutupsal açılım."""
    R_g = .0482 * OR_GOZ
    V, N, UV, F, KEM = [], [], [], [], []; say = 0; doku = np.zeros((coz, 2 * coz, 3))
    for yi, (s, yan) in enumerate(((1, 'R'), (-1, 'L'))):
        g = nrm(np.array([.93, .02, s * .33])); y = nrm(np.array([0, 1., 0]) - g * g[1]); z = np.cross(g, y)
        na, nb = 28, 48
        th = np.linspace(0, PI * .78, na)[:, None]; ph = np.linspace(0, 2 * PI, nb + 1)[None, :]
        d = (np.cos(th) * g[0] + np.sin(th) * (np.cos(ph) * z[0] + np.sin(ph) * y[0]),
             np.cos(th) * g[1] + np.sin(th) * (np.cos(ph) * z[1] + np.sin(ph) * y[1]),
             np.cos(th) * g[2] + np.sin(th) * (np.cos(ph) * z[2] + np.sin(ph) * y[2]))
        d = np.stack(np.broadcast_arrays(*d), -1)
        q = np.array([EX, EY, s * EZ]) + d * R_g
        P = bas_dunya(r, q.reshape(-1, 3))
        n_ = nrm((d.reshape(-1, 3)) @ np.column_stack([r['hf'], r['hu'], r['hr']]).T)
        rad = (th / (PI * .78)) * .495 * np.ones((1, nb + 1))
        uv = np.stack([.5 + rad * np.cos(ph), .5 - rad * np.sin(ph)], -1).reshape(-1, 2)
        uv[:, 0] = (uv[:, 0] + yi) / 2
        f = []
        for i in range(na - 1):
            for j in range(nb):
                a, b, c, e = i * (nb + 1) + j, i * (nb + 1) + j + 1, (i + 1) * (nb + 1) + j, (i + 1) * (nb + 1) + j + 1
                if i > 0: f.append([a, c, b])
                f.append([b, c, e])
        f = np.array(f)
        if np.mean(np.sum(yuz_normalleri(P, f) * n_[f].mean(1), 1)) < 0: f = f[:, ::-1]
        V.append(P); N.append(n_); UV.append(uv); F.append(f + say); say += len(P); KEM += [KI[f'eye_{yan}']] * len(P)
        # doku
        yy, xx = np.mgrid[0:coz, 0:coz]; u = (xx + .5) / coz - .5; v = .5 - (yy + .5) / coz
        rr = np.hypot(u, v) / .495; tt = np.clip(rr, 0, 1) * PI * .78; pp = np.arctan2(v, u)
        dd = np.stack([np.cos(tt) * g[i] + np.sin(tt) * (np.cos(pp) * z[i] + np.sin(pp) * y[i]) for i in range(3)], -1)
        qq = np.array([EX, EY, s * EZ]) + dd * R_g
        Pp = bas_dunya(r, qq.reshape(-1, 3))
        c, _ = C.renk(Pp, np.full(len(Pp), EYE), np.zeros((len(Pp), 3)), T_DERI)
        doku[:, yi * coz:(yi + 1) * coz] = srgb(c).reshape(coz, coz, 3)
    return np.vstack(V), np.vstack(N), np.vstack(UV), np.vstack(F), np.array(KEM), doku

def goz_kapaklari(C, r, coz=192):
    """Üst ve alt göz kapakları. Açık gözde derinin altında gizli ince şeritler; 'goz_yari' ve 'goz_kapali'
    şekilleri, çizimdeki kapağın o açıklıktaki yüzeyine oturur (çevredeki sürmeyi de örter).
    Dönen: V, N, UV, F, doku, [(dV, dN) yarı, (dV, dN) kapalı]."""
    TILT = .115; HR = np.column_stack([r['hf'], r['hu'], r['hr']])

    def noktalar(s, ust, o, l, t):
        """Açıklık o için şeridin yönleri (baş koordinatında, göz merkezinden). l: yanal, t: 0 dış kenar → 1 kapak kenarı."""
        a = nrm(np.array([.850, .03, s * .526])); uy = nrm(np.array([0, 1., 0]) - a * a[1])
        lx = np.array([-.526, 0, s * .850]); lx = nrm(lx - a * np.dot(a, lx) - uy * np.dot(uy, lx))
        k = np.clip(l / (.047 * OR_GOZ), -1, 1); w2 = np.maximum(1 - k * k, 0)
        H = (.0262 + .0050 * k) * OR_GOZ * w2 ** .55 if ust else .0262 * OR_GOZ * w2
        yon = 1 if ust else -1
        if o >= .999:   # açık: kenarın hemen ardında, derinin altında
            dis = kenar = yon * (H + .002)
        else:           # çizimdeki aperture() ile aynı kenar
            kenar = H * o - .004 * (1 - o) * w2 if ust else -(H * min(1, 1.1 * o) + .004 * (1 - o) * w2 - .0006 * sat(1 - 3 * o))
            dis = yon * (H + .0045)
        u = dis + t * (kenar - dis)
        ny = u + TILT * l
        ileri = np.sqrt(np.maximum(.047 ** 2 - l ** 2 - ny ** 2, 1e-5))
        return nrm(ileri[..., None] * a + ny[..., None] * uy + l[..., None] * lx)

    def yaricap(s, yon_, o):
        """Göz merkezinden dışarıdan içeri bakıp derinin yüzeyini bulur."""
        E = np.array([EX, EY, s * EZ]); rr = np.linspace(.060, .042, 37)
        P = bas_dunya(r, E + yon_.reshape(-1, 1, 3) * rr[None, :, None])
        C.L.m3_renk_ayari(float(o), -1.0)
        d = C.uzaklik(P.reshape(-1, 3), T_DERI).reshape(len(P), len(rr)).astype(np.float64)
        C.L.m3_renk_ayari(1.0, -1.0)
        ic = d < 0; ilk = np.where(ic.any(1), ic.argmax(1), len(rr) - 1); ilk = np.maximum(ilk, 1)
        i = np.arange(len(P)); d0, d1 = d[i, ilk - 1], d[i, ilk]
        t = np.where(ic.any(1), np.clip(d0 / np.where(np.abs(d0 - d1) < 1e-9, 1e-9, d0 - d1), 0, 1), 1)
        return np.clip(rr[ilk - 1] + t * (rr[ilk] - rr[ilk - 1]), .0455, .0495).reshape(yon_.shape[:-1])

    nl, nf = 33, 12
    l = np.linspace(-.044, .044, nl)[:, None] * np.ones((1, nf)); t = np.ones((nl, 1)) * np.linspace(0, 1, nf)[None]
    durum = [[], [], []]; normaller = [[], [], []]; UV, F = [], []; say = 0
    doku = np.zeros((2 * coz, 2 * coz, 3))
    yy, xx = np.mgrid[0:coz, 0:coz]
    lp = (np.clip(((xx + .5) / coz - .01) / .98, 0, 1) * 2 - 1) * .044; tp = np.clip(((yy + .5) / coz - .01) / .98, 0, 1)
    for yi, s in enumerate((1, -1)):
        E = np.array([EX, EY, s * EZ])
        for yer, ust in enumerate((True, False)):
            for di, o in enumerate((1.0, .5, 0.0)):
                yon_ = noktalar(s, ust, o, l, t)
                if di == 0: R = np.full(l.shape, .0445)
                else: R = yaricap(s, yon_, o) + (.0009 if ust else .0006)
                durum[di].append(bas_dunya(r, E + yon_ * R[..., None]).reshape(-1, 3))
                normaller[di].append(yon_.reshape(-1, 3) @ HR.T)
            uv = np.stack(np.meshgrid(np.linspace(0, 1, nl), np.linspace(0, 1, nf), indexing='ij'), -1).reshape(-1, 2) * .98 + .01
            UV.append((uv + [yi, yer]) / 2)
            f = []
            for i in range(nl - 1):
                for j in range(nf - 1):
                    a_, b_, c_, e_ = i * nf + j, i * nf + j + 1, (i + 1) * nf + j, (i + 1) * nf + j + 1
                    f += [[a_, c_, b_], [b_, c_, e_]]
            f = np.array(f)
            if np.sum(yuz_normalleri(durum[2][-1], f) * normaller[2][-1][f].mean(1)) < 0: f = f[:, ::-1]
            F.append(f + say); say += nl * nf
            # doku: kapalı gözdeki derinin rengi (kirpik çizgisi kapak kenarında)
            yon_ = noktalar(s, ust, 0.0, lp, tp)
            P = bas_dunya(r, E + yon_ * yaricap(s, yon_, 0.0)[..., None]).reshape(-1, 3)
            C.L.m3_renk_ayari(0.0, -1.0)
            c, _ = C.renk(P, np.zeros(len(P), int), np.zeros((len(P), 3)), T_DERI)
            C.L.m3_renk_ayari(1.0, -1.0)
            doku[yer * coz:(yer + 1) * coz, yi * coz:(yi + 1) * coz] = srgb(c * SICAK).reshape(coz, coz, 3)
    V = [np.vstack(d) for d in durum]; N = [nrm(np.vstack(n)) for n in normaller]
    morf = [(V[1] - V[0], N[1] - N[0]), (V[2] - V[0], N[2] - N[0])]
    return V[0], N[0], np.vstack(UV), np.vstack(F), doku, morf

def odul_tupu(C, hizli):
    """Ödül tüpü: yalnız 'treat' hareketinde görünür. Başa bağlı sert parça (köşeler baş kemiğine göre, metre)."""
    C.poz('treat', 0, anims.liste(anims.CAT, True)['treat'][0])
    r = C.iskelet(); C.sahne(T_ODUL)
    b = bas_dunya(r, [.236, -.112, 0])
    V, F = poligonlastir(C, T_ODUL, b - .40, b + .40, .006 if hizli else .0032)
    V, F = parcalari_ayikla(V, F)
    V, F = sadelestir(V, F, 2500)
    V = yuzeye_oturt(C, V, T_ODUL)
    V, F = ag_temizle(V, F)
    N = C.normal(V, T_ODUL, 0, .0010).astype(np.float64)
    coz = 512
    esle, F2, UV = uv_ac(V, F, coz, 3)
    V2, N2 = V[esle], N[esle]
    tri, bary = rasterle(UV, F2, coz); dolu = tri >= 0
    P = np.einsum('ij,ijk->ik', bary[dolu].astype(np.float64), V2[F2[tri[dolu]]])
    doku = np.zeros((coz, coz, 3), np.float32); doku[dolu] = srgb(renkle(C, yuzeye_cek(C, P, T_ODUL, 2, .004), None, T_ODUL))
    bas = dunya_matrisleri(cerceveler(r, C.bag_F))[KI['head']]
    V_bas = (np.column_stack([gltf_nokta(V2), np.ones(len(V2))]) @ np.linalg.inv(bas).T)[:, :3]
    C.bag(3)
    return V_bas, gltf_yon(N2) @ bas[:3, :3], UV, F2, doldur(doku, dolu)

# ------------------------------------------------------------------ GLB yazımı
class GLB:
    def __init__(self):
        self.bin = bytearray(); self.j = dict(asset=dict(version='2.0', generator='Dobby model3d.py'), buffers=[{}], bufferViews=[], accessors=[], images=[], textures=[], samplers=[dict(magFilter=9729, minFilter=9987, wrapS=33071, wrapT=33071)], materials=[], meshes=[], nodes=[], scenes=[dict(nodes=[])], scene=0)
    def _gorunum(self, veri, hedef=None):
        while len(self.bin) % 4: self.bin.append(0)
        v = dict(buffer=0, byteOffset=len(self.bin), byteLength=len(veri))
        if hedef: v['target'] = hedef
        self.bin += veri; self.j['bufferViews'].append(v); return len(self.j['bufferViews']) - 1
    def erisimci(self, a, tip, hedef=None, sinirli=False, normalize=False):
        a = np.ascontiguousarray(a); bt = {np.float32: 5126, np.uint32: 5125, np.uint16: 5123, np.uint8: 5121}[a.dtype.type]
        acc = dict(bufferView=self._gorunum(a.tobytes(), hedef), componentType=bt, count=len(a), type=tip)
        if sinirli:
            b = a.reshape(len(a), -1); acc['min'] = [float(x) for x in b.min(0)]; acc['max'] = [float(x) for x in b.max(0)]
        if normalize: acc['normalized'] = True
        self.j['accessors'].append(acc); return len(self.j['accessors']) - 1
    def doku(self, veri, ad):
        self.j['images'].append(dict(mimeType='image/jpeg', name=ad, bufferView=self._gorunum(veri)))
        self.j['textures'].append(dict(sampler=0, source=len(self.j['images']) - 1)); return len(self.j['textures']) - 1
    def malzeme(self, ad, renk=None, renk_doku=None, normal=None, orm=None, puruz=1.0, metal=0.0, isik_doku=None):
        pbr = dict(metallicFactor=metal, roughnessFactor=puruz)
        if renk is not None: pbr['baseColorFactor'] = renk
        if renk_doku is not None: pbr['baseColorTexture'] = dict(index=renk_doku)
        m = dict(name=ad, pbrMetallicRoughness=pbr)
        if normal is not None: m['normalTexture'] = dict(index=normal)
        if orm is not None:
            m['occlusionTexture'] = dict(index=orm); pbr['metallicRoughnessTexture'] = dict(index=orm); pbr['roughnessFactor'] = 1.0; pbr['metallicFactor'] = 1.0
        if isik_doku is not None:
            m['emissiveTexture'] = dict(index=isik_doku); m['emissiveFactor'] = [1, 1, 1]; pbr['baseColorFactor'] = [0, 0, 0, 1]
        self.j['materials'].append(m); return len(self.j['materials']) - 1
    def parca(self, V, N, F, mal, UV=None, TG=None, J=None, W=None, morf=None):
        L = np.linalg.norm(N, axis=1, keepdims=True); N = np.where(L > 1e-6, N / np.maximum(L, 1e-30), [0, 1.0, 0])
        a = dict(POSITION=self.erisimci(V.astype(np.float32), 'VEC3', 34962, True), NORMAL=self.erisimci(N.astype(np.float32), 'VEC3', 34962))
        if UV is not None: a['TEXCOORD_0'] = self.erisimci(UV.astype(np.float32), 'VEC2', 34962)
        if TG is not None: a['TANGENT'] = self.erisimci(TG.astype(np.float32), 'VEC4', 34962)
        if J is not None:
            a['JOINTS_0'] = self.erisimci(np.where(W > 0, J, 0).astype(np.uint8), 'VEC4', 34962); a['WEIGHTS_0'] = self.erisimci(W, 'VEC4', 34962)
        idx = F.astype(np.uint32) if len(V) > 65535 else F.astype(np.uint16)
        p = dict(attributes=a, indices=self.erisimci(idx.reshape(-1), 'SCALAR', 34963), material=mal)
        if morf:
            p['targets'] = [dict(POSITION=self.erisimci(dv.astype(np.float32), 'VEC3', 34962, True), NORMAL=self.erisimci(dn.astype(np.float32), 'VEC3', 34962)) for dv, dn in morf]
        return p
    def dugum(self, sahneye=True, **kw):
        self.j['nodes'].append(kw); i = len(self.j['nodes']) - 1
        if sahneye: self.j['scenes'][0]['nodes'].append(i)
        return i
    def kaydet(self, yol):
        self.j['buffers'][0]['byteLength'] = len(self.bin)
        for k in ('images', 'textures', 'materials', 'meshes'):
            if not self.j[k]: del self.j[k]
        js = json.dumps(self.j, separators=(',', ':'), ensure_ascii=False).encode()
        js += b' ' * (-len(js) % 4); b = bytes(self.bin) + b'\0' * (-len(self.bin) % 4)
        with open(yol, 'wb') as f:
            f.write(struct.pack('<III', 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(b)))
            f.write(struct.pack('<II', len(js), 0x4E4F534A)); f.write(js)
            f.write(struct.pack('<II', len(b), 0x004E4942)); f.write(b)
        bilgi(f'{os.path.relpath(yol)}: {os.path.getsize(yol) / 1e6:.1f} MB')

# ------------------------------------------------------------------ hareketler
GECIS = {'turn', 'sitdown', 'liedown', 'doze', 'crouch', 'land', 'flop', 'hcene', 'hyan'}   # başı ve sonu da alınır
def hareket_listesi():
    liste = []
    for ad, (n, fps, dongu) in anims.liste(anims.CAT, True).items():
        liste.append((ad, n, fps, bool(dongu), 'kedi'))
    for sozluk, yer in ((anims.WINDOW, 'pencere'), (anims.SICAK, 'pencere'), (anims.HOUSE, 'ev')):
        for ad, (n, fps, dongu) in anims.liste(sozluk, True).items():
            if ad in ('window', 'house'): continue
            liste.append((ad, n, fps, bool(dongu), yer))
    return liste

def hareket_ornekleri(C, bag_F, ad, n, dongu):
    kareler = range(-1, n + 1) if ad in GECIS else range(n)
    T, Q, yuz, onceki = [], [], [], None
    for f in kareler:
        C.poz(ad, f, n)
        r = C.iskelet()
        t, q = yerel_trs(dunya_matrisleri(cerceveler(r, bag_F)))
        if onceki is not None:
            q = np.where(np.sum(q * onceki, 1, keepdims=True) < 0, -q, q)
        onceki = q; T.append(t); Q.append(q); yuz.append((r['eye'], r['jaw'], r['tongue']))
    if dongu:
        T.append(T[0]); q = np.where(np.sum(Q[0] * onceki, 1, keepdims=True) < 0, -Q[0], Q[0]); Q.append(q); yuz.append(yuz[0])
    return np.array(T), np.array(Q), np.array(yuz)

def animasyonlar(C, bag_F):
    sonuc = []
    for ad, n, fps, dongu, yer in hareket_listesi():
        T, Q, yuz = hareket_ornekleri(C, bag_F, ad, n, dongu)
        sonuc.append((ad, fps, dongu, yer, T.astype(np.float32), Q.astype(np.float32), yuz))
    return sonuc

SEKILLER = dict(GozKapaklari=('goz_yari', 'goz_kapali'), Disler=('disler_acik',))
def sekil_agirliklari(yuz):
    """(n, 3) [göz açıklığı, çene, dil] → her ağın şekil ağırlıkları (n, hedef sayısı)."""
    goz, cene, _ = np.asarray(yuz, float).reshape(-1, 3).T
    c = sat(1 - goz)
    return dict(GozKapaklari=np.column_stack([np.where(c <= .5, 2 * c, 2 - 2 * c), np.where(c <= .5, 0, 2 * c - 1)]),
                Disler=(sat(cene * 3) * ss(.1, .3, cene))[:, None])

# ------------------------------------------------------------------ kedi
def kedi_parcalari(C, kiyafet, deri, goz, kapak, biyik, dis, dil_, ici, odul):
    """deri, giysi: (V, N, TG, UV, F, J, W, renk, normal, orm). Çizim birimlerinde."""
    g = GLB()
    W_bag = dunya_matrisleri(C.bag_F)
    dugumler = []
    for i, (ad, u) in enumerate(KEMIKLER):
        dugumler.append(g.dugum(sahneye=False, name=ad))
    for i, (ad, u) in enumerate(KEMIKLER):
        cocuk = [dugumler[j] for j, (_, uu) in enumerate(KEMIKLER) if uu == i]
        if cocuk: g.j['nodes'][dugumler[i]]['children'] = cocuk
    T0, Q0, yuz0 = C.durus
    varsayilan = {ad: [float(x) for x in w[0]] for ad, w in sekil_agirliklari(yuz0).items()}
    sekil_dugum = {}
    for i, (ad, _) in enumerate(KEMIKLER):
        g.j['nodes'][dugumler[i]]['translation'] = [float(x) for x in T0[i]]; g.j['nodes'][dugumler[i]]['rotation'] = [float(x) for x in Q0[i]]
    ibm = np.array([np.linalg.inv(W_bag[i]).T.reshape(16) for i in range(len(KEMIKLER))], np.float32)
    g.j['skins'] = [dict(name='Dobby', joints=dugumler, skeleton=dugumler[0], inverseBindMatrices=g.erisimci(ibm, 'MAT4'))]
    govde_dugum = g.dugum(name='Dobby', children=[dugumler[0]])

    def ag(ad, V, N, F, mal, UV=None, TG=None, J=None, W=None, morf=None):
        p = g.parca(gltf_nokta(V), gltf_yon(N), F, mal, UV, TG, J, W, morf=None if morf is None else [(gltf_nokta(dv), gltf_yon(dn)) for dv, dn in morf])
        g.j['meshes'].append(dict(name=ad, primitives=[p])); d = g.dugum(name=ad, mesh=len(g.j['meshes']) - 1, skin=0)
        if morf is not None:
            g.j['meshes'][-1].update(weights=varsayilan[ad], extras=dict(targetNames=list(SEKILLER[ad]))); sekil_dugum[ad] = d
    def bagli(kem, n):
        J = np.zeros((n, 4), np.uint8); J[:, 0] = kem; W = np.zeros((n, 4), np.float32); W[:, 0] = 1
        return J, W

    def deri_parcasi(ad, bolumler):
        ilkel = []
        for i, (V, N, TG, UV, F, J, W, renk, normal, orm) in enumerate(bolumler):
            alt = ad if i == 0 else f'{ad}{i + 1}'
            mal = g.malzeme(alt, renk_doku=g.doku(renk, alt + '_renk'), normal=g.doku(normal, alt + '_normal'), orm=g.doku(orm, alt + '_orm'))
            if ad == 'Kiyafet': g.j['materials'][mal]['doubleSided'] = True   # kol oyuğundan kumaşın içi de görünür
            ilkel.append(g.parca(gltf_nokta(V), gltf_yon(N), F, mal, UV, np.column_stack([gltf_yon(TG[:, :3]), TG[:, 3]]), J, W))
        g.j['meshes'].append(dict(name=ad, primitives=ilkel)); g.dugum(name=ad, mesh=len(g.j['meshes']) - 1, skin=0)

    deri_parcasi('Govde', [deri])
    if kiyafet is not None: deri_parcasi('Kiyafet', kiyafet)
    V, N, UV, F, KEM, doku = goz
    ag('Gozler', V, N, F, g.malzeme('Gozler', renk_doku=g.doku(jpg(doku), 'Gozler'), puruz=.08), UV, None, *bagli(KEM, len(V)))
    V, N, UV, F, doku, morf = kapak
    mal = g.malzeme('GozKapaklari', renk_doku=g.doku(jpg(doku), 'GozKapaklari'), puruz=.58)
    g.j['materials'][mal]['doubleSided'] = True
    ag('GozKapaklari', V, N, F, mal, UV, None, *bagli(KI['head'], len(V)), morf)
    V, N, F, KEM, morf = dis
    ag('Disler', V, N, F, g.malzeme('Disler', renk=[.89, .84, .74, 1], puruz=.3), None, None, *bagli(KEM, len(V)), morf)
    V, N, F = biyik
    mal = g.malzeme('Biyiklar', renk=[.62, .57, .52, .55], puruz=.9); g.j['materials'][mal]['alphaMode'] = 'BLEND'
    ag('Biyiklar', V, N, F, mal, None, None, *bagli(KI['head'], len(V)))
    V, N, F, J, W = dil_
    ag('Dil', V, N, F, g.malzeme('Dil', renk=[.73, .27, .25, 1], puruz=.4), None, None, J, W)
    V, N, UV, F, J, W, doku = ici
    mal = g.malzeme('AgizIci', renk_doku=g.doku(jpg(doku, 95), 'AgizIci'), puruz=.62); g.j['materials'][mal]['doubleSided'] = True
    ag('AgizIci', V, N, F, mal, UV, None, J, W)
    V, N, UV, F, doku = odul     # iskelete deriyle değil, başın çocuğu olarak bağlı
    mal = g.malzeme('OdulTupu', renk_doku=g.doku(jpg(doku, 95), 'OdulTupu'), puruz=.35)
    g.j['meshes'].append(dict(name='OdulTupu', primitives=[g.parca(V, N, F, mal, UV)]))
    odul_dugum = g.dugum(sahneye=False, name='OdulTupu', mesh=len(g.j['meshes']) - 1, scale=[GIZLI] * 3)
    g.j['nodes'][dugumler[KI['head']]]['children'].append(odul_dugum)

    g.j['animations'] = []
    for ad, fps, dongu, yer, T, Q, yuz in C.hareketler:
        nk = len(T); zaman = g.erisimci((np.arange(nk) / fps).astype(np.float32), 'SCALAR', sinirli=True)
        kanal, ornek = [], []
        def ekle(dugum, yol, veri, tip):
            ornek.append(dict(input=zaman, output=g.erisimci(veri, tip), interpolation='LINEAR'))
            kanal.append(dict(sampler=len(ornek) - 1, target=dict(node=dugum, path=yol)))
        for i in range(1, len(KEMIKLER)):   # kök hiç oynamaz
            ekle(dugumler[i], 'translation', T[:, i], 'VEC3'); ekle(dugumler[i], 'rotation', Q[:, i], 'VEC4')
        for ag_adi, w in sekil_agirliklari(yuz).items():
            ekle(sekil_dugum[ag_adi], 'weights', w.astype(np.float32).reshape(-1), 'SCALAR')
        ekle(odul_dugum, 'scale', np.full((nk, 3), 1.0 if ad == 'treat' else GIZLI, np.float32), 'VEC3')
        g.j['animations'].append(dict(name=ad, samplers=ornek, channels=kanal, extras=dict(loop=dongu, fps=fps, scene=yer)))
    return g

def deri_hazirla(C, tur, V, F, coz, puruz_fn, giysi=False, ssaa=1, taraf=None):
    """UV açılımı, teğetler, ağırlıklar ve dokular. Bağlama pozu kurulu olmalı."""
    N = C.normal(V, tur).astype(np.float64)
    if tur == T_GIYSI:   # giysinin ağı yumuşatıldı: normaller ağdan
        M_n = kose_normalleri(V, F); N = np.where((np.linalg.norm(M_n, axis=1) > .5)[:, None], M_n, N)
    esle, F2, UV = uv_ac(V, F, coz, max(2, coz // 512))
    V2, N2 = V[esle], N[esle]
    TG = teget(V2, N2, UV, F2)
    _, M = C.uzaklik(V, tur, 0, True)
    W = agirliklar(C, V, M, F, giysi, taraf)
    J, Wt = dort_etki(W[esle])
    renk, normal, orm = dokular(C, V2, N2, TG, UV, F2, coz, tur, puruz_fn, ssaa=ssaa)
    sonuc = (V2, N2, TG, UV, F2, J, Wt, jpg(renk, 93), jpg(normal, 95), jpg(orm, 90))
    return sonuc if taraf is None else (sonuc, dort_etki(W))

def deri_puruz(C):
    def f(M, P):
        r = C.iskelet(); HR = np.column_stack([r['hf'], r['hu'], r['hr']]); q = (P - r['hc']) @ HR / HS
        burun = (((q[:, 0] - .2085) / .016) ** 2 + ((q[:, 1] + .020) / .016) ** 2 + (q[:, 2] / .024) ** 2) < 1
        p = np.where(M == MOUTH, .32, np.where(M == TOOTH, .25, .58))
        return np.where(burun & (M == SKIN), .34, p)
    return f

def kedi_uret(C, cikti, hizli):
    C.bag(3)
    bag_r = C.iskelet()
    C.bag_F = cerceveler(bag_r)
    C.poz('stand', 0, 16)
    r0 = C.iskelet()
    C.durus = (*yerel_trs(dunya_matrisleri(cerceveler(r0, C.bag_F))), [(r0['eye'], r0['jaw'], r0['tongue'])])
    bilgi('hareketler')
    C.hareketler = animasyonlar(C, C.bag_F)
    bilgi(f'{len(C.hareketler)} hareket')

    h = .0060 if hizli else .0030
    coz = 1024 if hizli else 2048
    bilgi('gövde ağı')
    C.bag(3)
    V, F = poligonlastir(C, T_DERI, (-1.14, -.03, -.36), (.86, 1.27, .36), h)
    V, F = parcalari_ayikla(V, F)
    bilgi(f'  {len(F)} üçgen → sadeleştiriliyor')
    V, F = sadelestir(V, F, 18000 if hizli else 40000)
    V = yuzeye_oturt(C, V, T_DERI)
    V, F = ag_temizle(V, F)
    bilgi(f'  {len(V)} köşe, {len(F)} üçgen')
    goz = goz_yuvarlaklari(C, bag_r)
    C.bag(3)
    kapak = goz_kapaklari(C, bag_r)
    biyik = biyiklar(bag_r)
    Dv, Dn, Df, Dk = disler(bag_r, .12)
    dis = (Dv, Dn, Df, Dk, [(disler(bag_r)[0] - Dv, np.zeros_like(Dn))])
    dil_ = dil(bag_r)
    odul = odul_tupu(C, hizli)
    puruz = deri_puruz(C)
    C.bag(3)
    V, F, taraf, dikis = agzi_ac(C, V, F)
    deri, (Jk, Wk) = deri_hazirla(C, T_DERI, V, F, coz, puruz, ssaa=1 if hizli else 2, taraf=taraf)
    ici = agiz_ici(C, V, dikis, Jk, Wk)

    g = kedi_parcalari(C, None, deri, goz, kapak, biyik, dis, dil_, ici, odul)
    g.kaydet(os.path.join(cikti, 'dobby.glb'))
    obj_yaz(os.path.join(cikti, 'obj'), C, deri, goz, biyik)

    for ad, k in KIYAFET.items():
        bilgi(f'kıyafet: {ad}')
        C.bag(k)
        giysi = []
        # kazak üç parça (gövde + iki kol ağzı); yelekler kol oyuklu tek parça, omurgaya bağlı
        for parca in ((1, 2, 3) if ad == 'kazak' else (0,)):
            C.giysi_parca(parca); kol = parca > 1
            Vg, Fg = poligonlastir(C, T_GIYSI, (-.62, -.03, -.34), (.56, 1.05, .34), .0070 if hizli else .0036)
            Vg, Fg = parcalari_ayikla(Vg, Fg, 200)
            Vg = taubin(Vg, Fg, 8 if hizli else 14)
            Vg, Fg = sadelestir(Vg, Fg, (9000 if hizli else 24000) // (8 if kol else 1))
            Vg, Fg = ag_temizle(Vg, Fg)
            if ad != 'kazak':   # yelek çizimde dolu bir hacim: kol oyuğunun iç duvarları atılır, yalnız dış kumaş kalır
                C.giysi_parca(1); Fg = Fg[C.uzaklik(Vg[Fg].mean(1), T_GIYSI) > -.006]; C.giysi_parca(0)
                Vg, Fg = ag_temizle(Vg, Fg)
            Vg, Fg = parcalari_ayikla(Vg, Fg, 100)
            if ad != 'kazak': Vg = kenar_yumusat(Vg, Fg)
            bilgi(f'  {len(Fg)} üçgen')
            coz_g = (1024 if hizli else 1536) // (2 if kol else 1)
            giysi.append(deri_hazirla(C, T_GIYSI, Vg, Fg, coz_g, lambda M, P: np.full(len(P), .92), giysi=parca or 1))
        C.giysi_parca(0)
        g = kedi_parcalari(C, giysi, giysiye_uydur(C, deri), goz, kapak, biyik, dis, dil_, ici, odul)
        g.kaydet(os.path.join(cikti, f'dobby_{ad}.glb'))

# ------------------------------------------------------------------ OBJ (duruş pozu)
def pozla(C, V, N, J, W, T, Q):
    """Ağı verilen yerel TRS ile iskelete göre döndürür (glTF birimlerinde)."""
    n = len(KEMIKLER); Wd = np.zeros((n, 4, 4))
    def q_m(q):
        x, y, z, w = q
        return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
    for i, (_, u) in enumerate(KEMIKLER):
        L = np.eye(4); L[:3, :3] = q_m(Q[i]); L[:3, 3] = T[i]
        Wd[i] = L if u < 0 else Wd[u] @ L
    inv = np.array([np.linalg.inv(m) for m in dunya_matrisleri(C.bag_F)])
    S = Wd @ inv
    Vh = np.column_stack([gltf_nokta(V), np.ones(len(V))])
    M = np.einsum('vk,vkij->vij', W, S[J])
    Vp = np.einsum('vij,vj->vi', M, Vh)[:, :3]
    Np = nrm(np.einsum('vij,vj->vi', M[:, :3, :3], gltf_yon(N)))
    return Vp, Np

def obj_yaz(klasor, C, deri, goz, biyik):
    os.makedirs(klasor, exist_ok=True)
    T0, Q0, yuz0 = C.durus
    V, N, TG, UV, F, J, W, renk, normal, orm = deri
    Gv, Gn, Guv, Gf, Gk, Gd = goz
    open(os.path.join(klasor, 'dobby_govde.jpg'), 'wb').write(renk)
    open(os.path.join(klasor, 'dobby_normal.jpg'), 'wb').write(normal)
    open(os.path.join(klasor, 'dobby_gozler.jpg'), 'wb').write(jpg(Gd))
    with open(os.path.join(klasor, 'dobby.mtl'), 'w') as m:
        m.write('newmtl govde\nKd 1 1 1\nKs .15 .15 .15\nNs 30\nmap_Kd dobby_govde.jpg\nnorm dobby_normal.jpg\n')
        m.write('newmtl gozler\nKd 1 1 1\nKs .6 .6 .6\nNs 300\nmap_Kd dobby_gozler.jpg\n')
        m.write('newmtl biyik\nKd .80 .76 .72\n')
    parcalar = []
    parcalar.append(('govde', 'govde', *pozla(C, V, N, J, W, T0, Q0), UV, F))
    Jg = np.zeros((len(Gv), 4), int); Jg[:, 0] = Gk; Wg = np.zeros((len(Gv), 4)); Wg[:, 0] = 1
    parcalar.append(('gozler', 'gozler', *pozla(C, Gv, Gn, Jg, Wg, T0, Q0), Guv, Gf))
    Bv, Bn, Bf = biyik
    Jb = np.zeros((len(Bv), 4), int); Jb[:, 0] = KI['head']; Wb = np.zeros((len(Bv), 4)); Wb[:, 0] = 1
    parcalar.append(('biyiklar', 'biyik', *pozla(C, Bv, Bn, Jb, Wb, T0, Q0), None, Bf))
    taban = min(p[2][:, 1].min() for p in parcalar)
    with open(os.path.join(klasor, 'dobby.obj'), 'w') as o:
        o.write('# Dobby, ayakta (metre, +Z ileri, +Y yukari). cizim/model3d.py uretir.\nmtllib dobby.mtl\n')
        v0 = vt0 = 0
        for ad, mal, V_, N_, UV_, F_ in parcalar:
            o.write(f'o {ad}\nusemtl {mal}\n')
            for v in V_: o.write(f'v {v[0]:.5f} {v[1] - taban:.5f} {v[2]:.5f}\n')
            for n in N_: o.write(f'vn {n[0]:.3f} {n[1]:.3f} {n[2]:.3f}\n')
            if UV_ is not None:
                for t in UV_: o.write(f'vt {t[0]:.5f} {1 - t[1]:.5f}\n')
                for f in F_:
                    a, b, c = f + 1
                    o.write(f'f {a + v0}/{a + vt0}/{a + v0} {b + v0}/{b + vt0}/{b + v0} {c + v0}/{c + vt0}/{c + v0}\n')
                vt0 += len(UV_)
            else:
                for f in F_:
                    a, b, c = f + 1 + v0
                    o.write(f'f {a}//{a} {b}//{b} {c}//{c}\n')
            v0 += len(V_)
    bilgi(f'{os.path.relpath(klasor)}/dobby.obj yazıldı')

# ------------------------------------------------------------------ ev ve pencere (sabit dekor)
def dekor_uret(C, cikti, hizli):
    for ad, tur, alt, ust, h, hedef in (('pencere', T_PENCERE, (-1.14, -.04, -.70), (1.08, 2.08, .38), .0042, 46000), ('ev', T_EV, (-1.34, -.02, -.66), (1.30, 1.68, .60), .0065, 40000)):
        bilgi(f'dekor: {ad}')
        C.sahne(tur)
        V, F = poligonlastir(C, tur, alt, ust, h * (2 if hizli else 1))
        V, F = parcalari_ayikla(V, F, 60)
        V = taubin(V, F, 2)
        V, F = sadelestir(V, F, hedef // (3 if hizli else 1))
        V, F = ag_temizle(V, F)
        bilgi(f'  {len(F)} üçgen')
        N = kose_normalleri(V, F)
        coz = 1024 if hizli else 2048
        esle, F2, UV = uv_ac(V, F, coz, max(2, coz // 512))
        V2, N2 = V[esle], N[esle]; TG = teget(V2, N2, UV, F2)
        puruz = (lambda M, P: np.where(M == 13, .55, np.where(M == 12, .45, np.where((M == 16) | (M == 20), .35, np.where(M == 19, .40, .92))))) if tur == T_PENCERE else (lambda M, P: np.full(len(P), .9))
        renk, normal, orm = dokular(C, V2, N2, TG, UV, F2, coz, tur, puruz, ince_e=.0022)
        g = GLB()
        _, M = C.uzaklik(V2[F2].mean(1), tur, 0, True)
        tg = np.column_stack([gltf_yon(TG[:, :3]), TG[:, 3]])
        rd, nd, od = g.doku(jpg(renk, 92), ad + '_renk'), g.doku(jpg(normal, 94), ad + '_normal'), g.doku(jpg(orm, 90), ad + '_orm')
        parcalar = []
        manzara = M == PMANZARA
        if (~manzara).any():
            mal = g.malzeme(ad, renk_doku=rd, normal=nd, orm=od)
            parcalar.append(g.parca(gltf_nokta(V2), gltf_yon(N2), F2[~manzara], mal, UV, tg))
        if manzara.any():
            mal = g.malzeme('manzara', isik_doku=rd, puruz=1.0)
            parcalar.append(g.parca(gltf_nokta(V2), gltf_yon(N2), F2[manzara], mal, UV, tg))
        g.j['meshes'].append(dict(name=ad, primitives=parcalar)); g.dugum(name=ad, mesh=0)
        g.kaydet(os.path.join(cikti, f'{ad}.glb'))
    C.sahne(T_DERI)

def main():
    a = argparse.ArgumentParser()
    a.add_argument('cikti', nargs='?', default=os.path.join(BURASI, '..', 'models'))
    a.add_argument('--hizli', action='store_true')
    a.add_argument('--yalniz', choices=['kedi', 'dekor'])
    arg = a.parse_args()
    os.makedirs(arg.cikti, exist_ok=True)
    C = Cizim()
    if arg.yalniz != 'dekor': kedi_uret(C, arg.cikti, arg.hizli)
    if arg.yalniz != 'kedi': dekor_uret(C, arg.cikti, arg.hizli)
    bilgi('bitti')

if __name__ == '__main__':
    main()
