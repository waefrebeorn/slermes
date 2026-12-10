'''twin for hermes_cli/model_selection_guards.py:combined_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_selection_guards.py"
    PY_FN = "combined_message"
    C_FN = "msg33_combined_message_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        mod = _sys.modules.get("hermes_cli.model_selection_guards")
        return mod.combined_message([_types.SimpleNamespace(message=m) for m in (fx.get("messages") or [])])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
