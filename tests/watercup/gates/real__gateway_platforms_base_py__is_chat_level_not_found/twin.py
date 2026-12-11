'''twin for batch417:is_chat_level_not_found.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'is_chat_level_not_found'
    C_FN = 'cc417_chat_not_found_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_error_blob', None)
        _o2 = getattr(mod, '_SUBCHAT_NOT_FOUND_SUBSTRINGS', None)
        _o3 = getattr(mod, '_CHAT_LEVEL_NOT_FOUND_SUBSTRINGS', None)
        if _o1 is not None:
            mod._error_blob = lambda exc, text: fx.get('blob') or ''
        if _o2 is not None:
            mod._SUBCHAT_NOT_FOUND_SUBSTRINGS = tuple(fx.get('subchat') or [])
        if _o3 is not None:
            mod._CHAT_LEVEL_NOT_FOUND_SUBSTRINGS = tuple(fx.get('chatlevel') or [])
        try:
            return str(mod.is_chat_level_not_found())
        finally:
            if _o1 is not None:
                mod._error_blob = _o1
            if _o2 is not None:
                mod._SUBCHAT_NOT_FOUND_SUBSTRINGS = _o2
            if _o3 is not None:
                mod._CHAT_LEVEL_NOT_FOUND_SUBSTRINGS = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
