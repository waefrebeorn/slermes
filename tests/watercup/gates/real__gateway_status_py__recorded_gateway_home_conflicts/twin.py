'''twin for batch429:recorded_gateway_home_conflicts.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = 'recorded_gateway_home_conflicts'
    C_FN = 'cc429_home_conflicts_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_same_hermes_home', None)
        if _o1 is not None:
            def _same(a, b):
                if fx.get('raises'):
                    raise RuntimeError('x')
                return bool(fx.get('same'))
            mod._same_hermes_home = _same
        _o2 = getattr(mod, '_get_process_hermes_home', None)
        if _o2 is not None:
            mod._get_process_hermes_home = lambda: 'C:/base_home'
        _rec = {'hermes_home': fx.get('recorded')} if fx.get('is_dict') else None
        try:
            return str(mod.recorded_gateway_home_conflicts(_rec))
        finally:
            if _o1 is not None:
                mod._same_hermes_home = _o1
            if _o2 is not None:
                mod._get_process_hermes_home = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
