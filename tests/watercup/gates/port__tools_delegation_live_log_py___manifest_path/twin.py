'''twin for tools/delegation_live_log.py:_manifest_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/live_log.py"
    PY_FN = "_manifest_path"
    C_FN = "dll41_manifest_path_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from pathlib import Path as _P
        mod = _sys.modules.get("agent.subagents.live_log")
        _orig = getattr(mod, "live_transcript_root", None)
        if _orig is not None:
            mod.live_transcript_root = lambda home = None: _P(fx.get("root") or "")
        try:
            return str(mod._manifest_path(fx.get("delegation_id") or ""))
        finally:
            if _orig is not None:
                mod.live_transcript_root = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
