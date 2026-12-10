'''twin for batch118:_moa_privacy_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/moa_loop.py'
    PY_FN = '_moa_privacy_mode'
    C_FN = 'cc118_moa_privacy_mode_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        import hermes_cli.moa_config as _mc
        _o1 = _mc.coerce_privacy_filter
        _mc.coerce_privacy_filter = lambda v: fx.get('coerced') or ''
        try:
            return self._mod._moa_privacy_mode(_copy.deepcopy(fx.get('moa_raw')))
        finally:
            _mc.coerce_privacy_filter = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
