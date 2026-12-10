'''twin for batch191:_read_persisted_nonce.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_read_persisted_nonce'
    C_FN = 'cc191_read_nonce_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile
        _root = _pl.Path(tempfile.mkdtemp())
        _p = _root / 'iron-proxy.nonce'
        if not fx.get('missing'):
            _p.write_text(fx.get('nonce_text') or '', encoding='utf-8')
        _o1 = mod._persisted_nonce_path
        _o2 = mod._fd_owned_by_us
        mod._persisted_nonce_path = lambda: _p
        mod._fd_owned_by_us = lambda fd: bool(fx.get('owned'))
        try:
            _r = mod._read_persisted_nonce()
            return 'None' if _r is None else str(_r)
        finally:
            mod._persisted_nonce_path = _o1
            mod._fd_owned_by_us = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
