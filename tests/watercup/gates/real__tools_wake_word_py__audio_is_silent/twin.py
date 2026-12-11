'''twin for batch388:audio_is_silent.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'speech/wake_word/listener.py'
    PY_FN = 'audio_is_silent'
    C_FN = 'cc388_audio_silent_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = getattr(mod, '_current_detector', None)
        if _o1 is not None:
            mod._current_detector = lambda: (_types.SimpleNamespace(audio_silent=bool(fx.get('silent'))) if fx.get('has_detector') else None)
        try:
            return str(mod.audio_is_silent())
        finally:
            if _o1 is not None:
                mod._current_detector = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
