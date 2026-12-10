'''twin for hermes_cli/provider_catalog.py:tab_for_auth_type.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/provider_catalog.py"
    PY_FN = "tab_for_auth_type"
    C_FN = "pc36_tab_for_auth_type_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.provider_catalog")
        _orig = getattr(mod, "_ACCOUNTS_AUTH_TYPES", None)
        if _orig is not None:
            mod._ACCOUNTS_AUTH_TYPES = frozenset(fx.get("accounts_auth_types") or [])
        try:
            return mod.tab_for_auth_type(fx.get("auth_type") or "")
        finally:
            if _orig is not None:
                mod._ACCOUNTS_AUTH_TYPES = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
