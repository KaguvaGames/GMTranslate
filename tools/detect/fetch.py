"""Fetches the sentences for tools/detect/train.py from Tatoeba (CC-BY 2.0 France), about 100 MB.

    python -X utf8 tools/detect/fetch.py <folder>"""
import bz2, os, sys, urllib.request
from concurrent.futures import ThreadPoolExecutor

CODES = dict(ar='ara', az='aze', be='bel', bg='bul', ca='cat', cs='ces', da='dan', de='deu', en='eng', es='spa', et='est', fa='pes', fi='fin',
             fr='fra', hr='hrv', hu='hun', id='ind', it='ita', lt='lit', lv='lvs', ms='zsm', nb='nob', nl='nld', nn='nno', pl='pol', pt='por',
             ro='ron', ru='rus', sk='slk', sl='slv', sq='sqi', sr='srp', sv='swe', tr='tur', ug='uig', uk='ukr', vi='vie', hi='hin', mr='mar',
             ga='gle', gl='glg', eu='eus', tl='tgl', cy='cym', af='afr', sw='swh', ur='urd')
CODES['is'] = 'isl'
FIRST = 8_000_000  # bytes of each packed file: more than enough


def fetch(code):
    path = os.path.join(sys.argv[1], code + '.txt')
    if os.path.exists(path):
        return
    url = f'https://downloads.tatoeba.org/exports/per_language/{CODES[code]}/{CODES[code]}_sentences.tsv.bz2'
    r = urllib.request.urlopen(url, timeout=60)
    text = bz2.BZ2Decompressor().decompress(r.read(FIRST)).decode('utf-8', 'ignore')
    lines = [x.split('\t')[2] for x in text.split('\n') if x.count('\t') >= 2]
    with open(path, 'w', encoding='utf-8') as f:
        f.write('\n'.join(lines))
    print(code, len(lines))


os.makedirs(sys.argv[1], exist_ok=True)
with ThreadPoolExecutor(4) as pool:
    list(pool.map(fetch, CODES))
