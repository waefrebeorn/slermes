'''twin for batch408:wake_surface_enabled.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'speech/wake_word/listener.py'
    PY_FN = 'wake_surface_enabled'
    C_FN = 'cc408_surface_enabled_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, '_DEFAULTS', None)
        if _o1 is not None:
            _saved_defaults = dict(mod._DEFAULTS)
            mod._DEFAULTS = dict(fx.get('defaults') or {})
        import copy as _copy
        _o2 = getattr(mod, 'load_wake_word_config', None)
        if _o2 is not None:
            mod.load_wake_word_config = lambda: _copy.deepcopy(fx.get('loaded'))
        try:
            return str(mod.wake_surface_enabled(fx.get('surface') or '', _copy.deepcopy(fx.get('cfg'))))
        finally:
            if _o1 is not None:
                mod._DEFAULTS = _saved_defaults
            if _o2 is not None:
                mod.load_wake_word_config = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
