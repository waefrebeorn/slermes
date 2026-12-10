'''twin for hermes_cli/voice.py:voice_record_key_from_config.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/voice.py"
    PY_FN = "voice_record_key_from_config"
    C_FN = "vc38_record_key_from_config_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.voice")
        _r = mod.voice_record_key_from_config(fx.get("cfg"))
        return "null" if _r is None else str(_r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
