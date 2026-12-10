'''twin for batch179:get_runtime.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = 'get_runtime'
    C_FN = 'cc179_get_runtime_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod.HOST_REGISTRY
        _kind = fx.get('host_kind')
        if _kind == 'runtime':
            _host = object.__new__(mod.RelayRuntime)
        elif _kind == 'none':
            _host = None
        else:
            _host = object()
        import types as _types
        mod.HOST_REGISTRY = _types.SimpleNamespace(for_profile=lambda pk=None, create=True: _host)
        try:
            _r = mod.get_runtime(create=bool(fx.get('create')), profile_key=fx.get('profile_key'))
            return 'runtime' if _r is not None else 'None'
        finally:
            mod.HOST_REGISTRY = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
