# Reads a PyTorch .pth state dict without executing pickle code: only tensor records are allowed.
import sys, zipfile, pickle, struct, collections, json
src, outdir = sys.argv[1], sys.argv[2]
z = zipfile.ZipFile(src)
root = z.namelist()[0].split('/')[0]
class Storage:
    def __init__(self, kind, key, n): self.kind, self.key, self.n = kind, key, n
class StorageType:
    def __init__(self, name): self.name = name
def rebuild_tensor_v2(storage, offset, size, stride, requires_grad=False, hooks=None, meta=None):
    return {'storage': storage.key, 'kind': storage.kind, 'offset': offset, 'size': list(size), 'stride': list(stride)}
class Safe(pickle.Unpickler):
    def find_class(self, mod, name):
        if mod == 'collections' and name == 'OrderedDict': return collections.OrderedDict
        if mod == 'torch._utils' and name == '_rebuild_tensor_v2': return rebuild_tensor_v2
        if mod == 'torch' and name in ('FloatStorage', 'HalfStorage'): return StorageType(name)
        raise pickle.UnpicklingError('refused %s.%s' % (mod, name))
    def persistent_load(self, pid):
        tag, st, key, loc, n = pid
        assert tag == 'storage'
        return Storage(st.name, key, n)
obj = Safe(z.open(root + '/data.pkl')).load()
def walk(o, pre=''):
    if isinstance(o, dict) and 'storage' in o and 'size' in o:
        yield pre, o
    elif isinstance(o, dict):
        for k, v in o.items(): yield from walk(v, (pre + '.' if pre else '') + str(k))
tensors = list(walk(obj))
manifest = []
blob = bytearray()
for name, t in tensors:
    assert t['kind'] == 'FloatStorage', t['kind']
    data = z.read('%s/data/%s' % (root, t['storage']))
    n = 1
    for s in t['size']: n *= s
    # contiguous check
    exp, acc = [], 1
    for s in reversed(t['size']): exp.insert(0, acc); acc *= s
    assert t['stride'] == exp or n == 1, (name, t)
    raw = data[t['offset']*4:(t['offset']+n)*4]
    manifest.append({'name': name, 'size': t['size'], 'offset': len(blob)//4, 'count': n})
    blob += raw
open(outdir + '/weights.f32', 'wb').write(blob)
json.dump(manifest, open(outdir + '/manifest.json', 'w'), indent=0)
for m in manifest: print(m['name'], m['size'])
print('floats', len(blob)//4)
