"""Gets a translation model of Firefox Translations and packs it into one .gmtr file for GMTranslate. Needs only Python 3.8.

    python tools/get_model.py list                      all directions that exist, with their sizes
    python tools/get_model.py en-es es-en               downloads, checks and packs both
    python tools/get_model.py en-es --out datafiles/translate
    python tools/get_model.py en-es --kind tiny         a certain size: tiny, base or base-memory (see the list)
    python tools/get_model.py en-es --from-folder X     packs files that are already there (model.*.bin(.gz), *vocab.*.spm(.gz))

The models are Mozilla's (https://github.com/mozilla/translations), under the Mozilla Public License 2.0."""
import argparse, gzip, hashlib, json, pathlib, struct, sys, urllib.request, zlib

LIST = 'https://storage.googleapis.com/moz-fx-translations-data--303e-prod-translations-data/db/models.json'
LICENSE = 'MPL-2.0'
SOURCE = 'https://github.com/mozilla/translations'
PARTS = {'model': 1, 'vocab': 2, 'srcVocab': 2, 'trgVocab': 3}


def get(url):
    with urllib.request.urlopen(urllib.request.Request(url, headers={'User-Agent': 'get_model.py'}), timeout=120) as r:
        return r.read()


def pack(path, code, name, date, parts):
    """parts: {1: model, 2: source vocabulary, 3: target vocabulary (only when it is another one)}"""
    a, b = (x.replace('_', '-') for x in code.lower().split('-', 1))  # zh_hant-en: zh-hant, en
    text = '\n'.join(f'{k}={v}' for k, v in (('from', a), ('to', b), ('name', name), ('license', LICENSE), ('source', SOURCE), ('date', date))).encode()
    out = bytearray(b'GMTR' + struct.pack('<III', 1, len(text), len(parts)) + text)
    for kind, raw in sorted(parts.items()):
        z = zlib.compressobj(9, zlib.DEFLATED, -15)
        data = z.compress(raw) + z.flush()
        way = 1
        if len(data) >= len(raw):
            data, way = raw, 0
        out += struct.pack('<IIIII', kind, way, len(raw), len(data), zlib.crc32(raw)) + data
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(out)
    print(f'{path}: {len(out) / 1e6:.1f} MB ({sum(map(len, parts.values())) / 1e6:.1f} MB in memory), {a} -> {b}, {name}')


def choices(models, pair, kind):
    all_ = [m for m in models.get(pair, []) if str(m.get('releaseStatus', '')).startswith('Release')]
    if kind:
        all_ = [m for m in all_ if m['architecture'] == kind]
    order = {'Release': 0, 'Release Desktop': 1, 'Release Android': 2}
    return sorted(all_, key=lambda m: order.get(m['releaseStatus'], 3))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('pairs', nargs='+', metavar='from-to')
    p.add_argument('--out', default='.')
    p.add_argument('--kind')
    p.add_argument('--from-folder')
    p.add_argument('--list-file', help='models.json, if you have it already')
    a = p.parse_args()
    out = pathlib.Path(a.out)
    if a.from_folder:
        parts = {}
        for f in sorted(pathlib.Path(a.from_folder).iterdir()):
            kind = 1 if f.name.startswith('model.') else 3 if f.name.startswith('trgvocab.') else 2 if 'vocab.' in f.name else 0
            if kind and kind not in parts:
                parts[kind] = gzip.decompress(f.read_bytes()) if f.suffix == '.gz' else f.read_bytes()
        if 1 not in parts or 2 not in parts:
            sys.exit('that folder has no model.*.bin and *vocab.*.spm')
        return pack(out / f'{a.pairs[0].replace("_", "-")}.gmtr', a.pairs[0], a.kind or 'local', '', parts)
    data = json.loads(pathlib.Path(a.list_file).read_text(encoding='utf-8') if a.list_file else get(LIST))
    models = data['models']
    if a.pairs == ['list']:
        for pair in sorted(models):
            c = choices(models, pair, a.kind)
            if c:
                print(f'{pair:12}' + ', '.join(f'{m["architecture"]} {m["files"]["model"].get("uncompressedSize", 0) / 1e6:.0f} MB' for m in c))
        return
    for pair in a.pairs:
        c = choices(models, pair, a.kind)
        if not c:
            sys.exit(f'there is no released model for {pair}' + (f' of the kind {a.kind}' if a.kind else '') + ': see  get_model.py list')
        m, parts = c[0], {}
        for key, kind in PARTS.items():
            if key not in m['files']:
                continue
            f = m['files'][key]
            raw = gzip.decompress(get(data['baseUrl'].rstrip('/') + '/' + f['path']))
            want = f.get('uncompressedHash')
            if want and hashlib.sha256(raw).hexdigest() != want:
                sys.exit(f'{f["path"]} is not what the list says (its checksum differs)')
            parts[kind] = raw
        pack(out / f'{pair.replace("_", "-")}.gmtr', pair, m['architecture'], data.get('generated', '')[:10], parts)


main()
