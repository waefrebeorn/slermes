'''twin for batch203:_load_etag.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_load_etag'
    C_FN = 'cc203_load_etag_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile
        import hermes_constants as _hc
        _root = _pl.Path(tempfile.mkdtemp())
        (_root / 'models_dev_cache.etag').write_text(fx.get('etag_text') or '', encoding='utf-8')
        if not fx.get('exists'):
            (_root / 'models_dev_cache.etag').unlink()
        _o1 = _hc.get_hermes_home
        _hc.get_hermes_home = lambda: _root
        try:
            return mod._load_etag()
        finally:
            _hc.get_hermes_home = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
