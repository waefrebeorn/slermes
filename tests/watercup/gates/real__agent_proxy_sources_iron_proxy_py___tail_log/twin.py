'''twin for batch191:_tail_log.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_tail_log'
    C_FN = 'cc191_tail_log_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile
        _root = _pl.Path(tempfile.mkdtemp())
        _p = _root / 'proxy.log'
        if fx.get('exists'):
            _p.write_text(fx.get('log_text') or '', encoding='utf-8')
        return mod._tail_log(_p, lines=int(fx.get('lines') or 20))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
