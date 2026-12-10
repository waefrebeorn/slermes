'''twin for batch194:iron_proxy_version.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = 'iron_proxy_version'
    C_FN = 'cc194_proxy_version_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, pathlib as _pl
        _o1 = mod._VERSION_CACHE
        _o2 = mod._run
        mod._VERSION_CACHE = _copy.deepcopy(fx.get('cache') or {})
        def _run(argv, timeout=None, text=False, **kw):
            if fx.get('run_raises'):
                raise OSError('gone')
            return _types.SimpleNamespace(stdout=fx.get('stdout') or '', stderr=fx.get('stderr') or '')
        mod._run = _run
        try:
            return mod.iron_proxy_version(_pl.Path(fx.get('binary') or ''))
        finally:
            mod._VERSION_CACHE = _o1
            mod._run = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
