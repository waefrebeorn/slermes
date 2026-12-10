'''twin for batch204:_save_disk_cache.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_save_disk_cache'
    C_FN = 'cc204_save_disk_cache_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile, json as _j, copy as _copy
        import hermes_constants as _hc
        _root = _pl.Path(tempfile.mkdtemp())
        _o1 = _hc.get_hermes_home
        _o2 = mod._save_etag
        _saved = []
        mod._save_etag = lambda etag: _saved.append(etag)
        _hc.get_hermes_home = lambda: _root
        try:
            mod._save_disk_cache(_copy.deepcopy(fx.get('data')), fx.get('etag') or '')
            _f = _root / 'models_dev_cache.json'
            _data = _j.loads(_f.read_text(encoding='utf-8')) if _f.exists() else None
            return f"{_j.dumps(_data, sort_keys=True)}|{bool(_saved)}"
        finally:
            _hc.get_hermes_home = _o1
            mod._save_etag = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
