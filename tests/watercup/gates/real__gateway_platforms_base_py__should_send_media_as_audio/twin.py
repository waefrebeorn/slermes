'''twin for batch242:should_send_media_as_audio.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'should_send_media_as_audio'
    C_FN = 'cc242_as_audio_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        return str(mod.should_send_media_as_audio(fx.get('platform_value'), fx.get('ext') or '', is_voice=bool(fx.get('is_voice'))))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
