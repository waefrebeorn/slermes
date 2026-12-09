'''twin for hermes_cli/session_recap.py:_iter_assistant_tool_calls.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/session_recap.py"
    PY_FN = "_iter_assistant_tool_calls"
    C_FN = "sr_iter_tool_calls_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.session_recap")
        import json as _j2
        parts = []
        for _nm, _args in mod._iter_assistant_tool_calls(_json.loads(bytes.fromhex(fx["messages_hex"]).decode("utf-8")) if "messages_hex" in fx else (fx.get("messages") or [])):
            parts.append("%s:%s" % (_nm, _j2.dumps(dict(_args))))
        return ";".join(parts)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
