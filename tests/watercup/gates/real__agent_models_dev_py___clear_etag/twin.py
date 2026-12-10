'''twin for batch203:_clear_etag.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_clear_etag'
    C_FN = 'cc203_clear_etag_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile
        import hermes_constants as _hc
        _root = _pl.Path(tempfile.mkdtemp())
        (_root / 'models_dev_cache.etag').write_text('x', encoding='utf-8')
        _o1 = _hc.get_hermes_home
        _hc.get_hermes_home = lambda: _root
        try:
            mod._clear_etag()
            return str((_root / 'models_dev_cache.etag').exists())
        finally:
            _hc.get_hermes_home = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
