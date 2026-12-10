'''twin for hermes_cli/kanban_db.py:redact_review_value.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "redact_review_value"
    C_FN = "kb31_redact_review_value_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import agent.redact as _red
        mod = _sys.modules.get("hermes_cli.kanban_db")
        _orig = getattr(_red, "redact_sensitive_text", None)
        if _orig is not None:
            _red.redact_sensitive_text = lambda text, force=True: fx.get("redacted") or ""
        try:
            return _json.dumps(mod.redact_review_value(fx.get("value")))
        finally:
            if _orig is not None:
                _red.redact_sensitive_text = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
