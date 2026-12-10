'''twin for hermes_cli/nous_billing.py:_absolutize_portal_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/nous_billing.py"
    PY_FN = "_absolutize_portal_url"
    C_FN = "nb34_absolutize_portal_url_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.nous_billing")
        _orig = getattr(mod, "resolve_portal_base_url", None)
        if _orig is not None:
            mod.resolve_portal_base_url = lambda: fx.get("base") or ""
        try:
            r = mod._absolutize_portal_url(fx.get("portal_url"))
            return "null" if r is None else r
        finally:
            if _orig is not None:
                mod.resolve_portal_base_url = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
