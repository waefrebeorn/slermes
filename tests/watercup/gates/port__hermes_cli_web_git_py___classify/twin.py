'''twin for hermes_cli/web_git.py:_classify.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_git.py"
    PY_FN = "_classify"
    C_FN = "wg38_classify_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.web_git")
        _orig = getattr(mod, "_entry_staged", None)
        if _orig is not None:
            mod._entry_staged = lambda tag, xy: bool(fx.get("staged"))
        try:
            return _json.dumps(mod._classify(fx.get("tag") or "", fx.get("xy") or "", fx.get("path") or ""))
        finally:
            if _orig is not None:
                mod._entry_staged = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
