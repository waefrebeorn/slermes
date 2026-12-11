'''twin for batch388:wake_phrase.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'speech/wake_word/listener.py'
    PY_FN = 'wake_phrase'
    C_FN = 'cc388_wake_phrase_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, 'load_wake_word_config', None)
        _o2 = getattr(mod, '_get', None)
        if _o1 is not None:
            mod.load_wake_word_config = lambda: _copy.deepcopy(fx.get('loaded'))
        if _o2 is not None:
            mod._get = lambda cfg, key: (cfg or {}).get(key)
        try:
            return mod.wake_phrase(_copy.deepcopy(fx.get('cfg')))
        finally:
            if _o1 is not None:
                mod.load_wake_word_config = _o1
            if _o2 is not None:
                mod._get = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
