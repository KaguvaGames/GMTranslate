"""Trains the small language detector and writes source/.../src/core/tl_detect_data.inc.

    python -X utf8 tools/detect/train.py <folder with <language>.txt, one sentence per line>

The sentences are Tatoeba's (https://tatoeba.org, CC-BY 2.0 France), fetched by tools/detect/fetch.py. Only numpy is needed. Languages with
letters of their own (Greek, Korean, Thai...) are told apart by their letters in tl_detect.cpp and are not trained here.

What it learns: a sum of small vectors, one for each group of 1 to 4 letters and each word (hashed into BUCKETS places), then one layer.
Half of the examples are cut to a few words, because chat is short. A tenth of the sentences is kept apart for the measurement."""
import pathlib, random, sys, time
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / 'source/GMTranslate_gml/extensions/GMTranslate/source/src/core/tl_detect_data.inc'
LANGUAGES = ('af az ca cs cy da de en es et eu fi fr ga gl hr hu id is it lt lv ms nl no pl pt ro sk sl sq sr sv sw tl tr vi '
             'be bg ru uk ar fa ug ur hi mr').split()
FILES = {'no': ['no', 'nb', 'nn']}
BUCKETS, DIM, EACH, EPOCHS, BATCH = 16384, 16, 20000, 6, 1024
random.seed(1)
rng = np.random.default_rng(1)


def words(s):
    w, out = '', []
    for c in s + ' ':
        if c.isalpha() or ('\u0900' <= c <= '\u0963') or '\u064b' <= c <= '\u0652':
            w += c.lower() if len(c.lower()) == 1 else c
        elif w:
            out.append(w)
            w = ''
    return out


def place(text, kind):
    h = 2166136261 ^ kind
    for c in text:
        h = ((h ^ ord(c)) * 16777619) & 0xFFFFFFFF
    h ^= h >> 15
    return h % BUCKETS


cache = {}


def features(word):
    f = cache.get(word)
    if f is None:
        p = ' ' + word + ' '
        f = [place(p[i:i + n], n) for n in range(1, 5) for i in range(len(p) - n + 1) if p[i:i + n] != ' ']
        if len(word) > 2:
            f.append(place(word, 5))
        f = cache[word] = np.array(f, dtype=np.int32)
    return f


def load(folder):
    train, test = [], []
    for k, l in enumerate(LANGUAGES):
        lines = []
        for f in FILES.get(l, [l]):
            p = folder / (f + '.txt')
            if p.exists():
                lines += p.read_text(encoding='utf-8').split('\n')
        lines = [w for w in (words(s) for s in lines if s) if w]
        random.shuffle(lines)
        n = min(len(lines) // 10, 400)
        test += [(k, w) for w in lines[:n]]
        lines = lines[n:]
        few = len(lines)
        for i in range(EACH):  # a language with few sentences is seen more often
            train.append((k, lines[i % few]))
        print(l, few, end='  ')
    print()
    return train, test


def cut(w):
    if len(w) > 1 and random.random() < 0.6:
        n = random.randint(1, min(5, len(w)))
        i = random.randint(0, len(w) - n)
        return w[i:i + n]
    return w[:40]


def forward(E, W, B, lists):
    n = np.array([len(x) for x in lists])
    idx = np.concatenate(lists)
    at = np.concatenate(([0], np.cumsum(n)[:-1]))
    H = np.add.reduceat(E[idx], at, axis=0) / n[:, None]
    return idx, n, H, H @ W + B


def main():
    folder = pathlib.Path(sys.argv[1])
    train, test = load(folder)
    L = len(LANGUAGES)
    E = (rng.random((BUCKETS, DIM), dtype=np.float32) - 0.5) * 0.2
    W, B = np.zeros((DIM, L), np.float32), np.zeros(L, np.float32)
    GE, GW, GB = np.full((BUCKETS, DIM), 1e-3, np.float32), np.full((DIM, L), 1e-3, np.float32), np.full(L, 1e-3, np.float32)
    steps = EPOCHS * (len(train) // BATCH)
    done, t = 0, time.time()
    for epoch in range(EPOCHS):
        random.shuffle(train)
        total = 0
        for i in range(0, len(train) - BATCH + 1, BATCH):
            rows = [(k, np.concatenate([features(x) for x in cut(w)])) for k, w in train[i:i + BATCH]]
            y = np.array([k for k, _ in rows])
            idx, n, H, S = forward(E, W, B, [f for _, f in rows])
            P = np.exp(S - S.max(1, keepdims=True))
            P /= P.sum(1, keepdims=True)
            total -= np.log(P[np.arange(BATCH), y] + 1e-9).mean()
            P[np.arange(BATCH), y] -= 1
            lr = 0.25 * (1 - done / steps) + 0.005
            gH = (P @ W.T / n[:, None]).astype(np.float32)
            gW, gB = H.T @ P, P.sum(0)
            GW += gW ** 2; GB += gB ** 2
            W -= lr * gW / np.sqrt(GW); B -= lr * gB / np.sqrt(GB)
            g = np.zeros_like(E)
            np.add.at(g, idx, np.repeat(gH, n, axis=0))
            GE += g ** 2
            E -= lr * g / np.sqrt(GE)
            done += 1
        print(f'epoch {epoch + 1}: loss {total / (len(train) // BATCH):.3f}, {time.time() - t:.0f} s', flush=True)

    # to whole numbers of 8 bits; what is nearly nothing becomes nothing, which packs better
    es, ws = 127 / np.abs(E).max(), 127 / np.abs(W).max()
    es = min(es, 127 / np.percentile(np.abs(E), 99.95))
    Q, V = np.clip(np.round(E * es), -127, 127).astype(np.int8), np.round(W * ws).astype(np.int8)

    print('letters   right   (sentences kept apart)')
    wrong = {}
    for lo, hi in ((1, 6), (6, 12), (12, 20), (20, 40), (40, 400)):
        part = []
        for k, w in test:
            for m in range(1, len(w) + 1):  # the first words that reach this length
                if lo <= len(' '.join(w[:m])) < hi and (m == len(w) or len(' '.join(w[:m + 1])) >= hi or hi == 400 and m == len(w)):
                    part.append((k, w[:m]))
                    break
        y = np.array([k for k, _ in part])
        S = forward(Q / es, V / ws, B, [np.concatenate([features(x) for x in w]) for _, w in part])[3]
        g = S.argmax(1)
        print(f'{lo:3}-{hi - 1:<3}   {100 * (g == y).mean():.1f}%   {len(part)}')
        if lo == 20:
            for l in range(L):
                m = y == l
                if m.sum() > 20:
                    acc = (g[m] == l).mean()
                    if acc < 0.95:
                        other = np.bincount(g[m & (g != l)], minlength=L).argmax()
                        print(f'     {LANGUAGES[l]}: {100 * acc:.0f}%, mostly taken for {LANGUAGES[other]}')
    text = ['// Made by tools/detect/train.py from Tatoeba\'s sentences (https://tatoeba.org, CC-BY 2.0 France). Do not edit',
            f'constexpr int kBuckets = {BUCKETS}, kSize = {DIM}, kLanguages = {L};',
            'constexpr const char* kCodes[kLanguages] = {' + ', '.join(f'"{l}"' for l in LANGUAGES) + '};',
            f'constexpr float kScale = {1 / (es * ws):.9g}f;',
            'constexpr float kBias[kLanguages] = {' + ', '.join(f'{b:.4f}f' for b in B) + '};',
            'constexpr signed char kLast[kSize][kLanguages] = {' + ',\n'.join('{' + ','.join(map(str, r)) + '}' for r in V) + '};',
            'constexpr signed char kGroups[kBuckets][kSize] = {' + ',\n'.join('{' + ','.join(map(str, r)) + '}' for r in Q) + '};\n']
    OUT.write_text('\n'.join(text), encoding='utf-8', newline='\n')
    import zlib
    print(OUT.name, len(Q.tobytes()) // 1024, 'KB, packed', len(zlib.compress(Q.tobytes(), 9)) // 1024, 'KB')


main()
