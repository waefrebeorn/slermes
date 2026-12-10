'''twin for hermes_cli/update_cmd.py:_branch_head_suffix.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd_git.py"
    PY_FN = "_branch_head_suffix"
    C_FN = "uc37_branch_head_suffix_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = None
        for _m in list(_sys.modules.values()):
            if _m is not None and getattr(_m, "__file__", "") and _m.__file__.replace(chr(92), "/").endswith("hermes_cli/update_cmd_git.py"):
                mod = _m
                break
        if mod is None:
            mod = _sys.modules.get("hermes_cli.update_cmd_git")
        _orig = getattr(mod, "_branch_head_label", None)
        if _orig is not None:
            mod._branch_head_label = lambda *a, **k: fx.get("label")
        try:
            return mod._branch_head_suffix()
        finally:
            if _orig is not None:
                mod._branch_head_label = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
