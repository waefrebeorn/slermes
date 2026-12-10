'''twin for batch87:_managed_local_netloc.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_managed_local.py'
    PY_FN = '_managed_local_netloc'
    C_FN = 'ax87_managed_netloc_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        import hermes_cli.local_runtime.supervisor as _sup
        _ocache = mod._managed_local_cache
        _omon = mod.time.monotonic
        _osup = _sup.state_path
        def _read_text(encoding=None):
            if fx.get('file_raises'):
                raise OSError('nofile')
            return fx.get('file_text') or ''
        mod._managed_local_cache = (float(fx.get('cache_ts') or 0.0), fx.get('cache_val') or '')
        mod.time.monotonic = lambda: float(fx.get('now') or 0.0)
        _sup.state_path = lambda: _NS(read_text=_read_text)
        try:
            return mod._managed_local_netloc()
        finally:
            mod._managed_local_cache = _ocache
            mod.time.monotonic = _omon
            _sup.state_path = _osup

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
