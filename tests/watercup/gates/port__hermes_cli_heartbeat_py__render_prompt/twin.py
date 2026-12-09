'''twin for hermes_cli/heartbeat.py:HeartbeatState.render_prompt.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/heartbeat.py"
    PY_FN = "HeartbeatState.render_prompt"
    C_FN = "hb28_render_prompt_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.heartbeat")
        _st = mod.HeartbeatState.from_json(_json.dumps(fx.get("state"))) if isinstance(fx.get("state"), dict) else None
        return _st.render_prompt()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
