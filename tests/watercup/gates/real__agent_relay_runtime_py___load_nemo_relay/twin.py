'''twin for batch179:_load_nemo_relay.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = '_load_nemo_relay'
    C_FN = 'cc179_load_nemo_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import importlib as _il
        import types as _types
        _o1 = _il.import_module
        def _fake(name):
            if fx.get('raises'):
                raise ModuleNotFoundError('nemo_relay')
            _m = _types.ModuleType('nemo_relay')
            _m.__name__ = fx.get('marker') or 'nemo_relay'
            return _m
        _il.import_module = _fake
        try:
            _r = mod._load_nemo_relay()
            return str(_r.__name__)
        finally:
            _il.import_module = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
