'''twin for cli.py:_prepend_note_to_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_prepend_note_to_message"
    C_FN = "cli_prepend_note_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("cli")
        return _json.dumps(mod._prepend_note_to_message(fx.get("message"), fx.get("note") or ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
