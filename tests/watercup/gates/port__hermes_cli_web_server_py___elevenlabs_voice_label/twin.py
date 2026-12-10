'''twin for hermes_cli/web_server.py:_elevenlabs_voice_label.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_elevenlabs_voice_label"
    C_FN = "ws39_elevenlabs_voice_label_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_routers.audio as _au
        return _au._elevenlabs_voice_label(fx.get("voice") or {})

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
