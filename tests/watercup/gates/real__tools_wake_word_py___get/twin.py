'''twin for batch408:_get.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'speech/wake_word/listener.py'
    PY_FN = '_get'
    C_FN = 'cc408_get_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, '_DEFAULTS', None)
        if _o1 is not None:
            _saved_defaults = dict(mod._DEFAULTS)
            mod._DEFAULTS = dict(fx.get('defaults') or {})
        try:
            import json as _j
            _r = mod._get(_copy.deepcopy(fx.get('cfg') or {}), fx.get('key') or '')
            return _j.dumps(_r, sort_keys=True)
        finally:
            if _o1 is not None:
                mod._DEFAULTS = _saved_defaults

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
