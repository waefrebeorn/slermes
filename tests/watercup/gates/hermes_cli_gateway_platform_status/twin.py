"""twin for hermes_cli/gateway.py:_platform_status (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_setup_wizard.py"
    PY_FN = "_platform_status"
    C_FN = "cgw_platform_status"

    def call(self, inp, inputs, idx=0):
        # _platform_status(platform: dict): the shared walker
        # handed it raw strings (AttributeError on every input).
        # Fixtures: {"token_var": name, "env": value?} for the
        # token arm (env materialized here, unsetenv when
        # absent), {"catalog": {"badge": b, "blocked": bool}}
        # for the _catalog_platform arm (real _catalog_status
        # runs). The _registry_entry arm needs live objects
        # and is unmeasured.
        import json as _json
        import os as _os
        import types as _types
        fx = _json.loads(inp)
        platform = {}
        cat = fx.get("catalog")
        if cat is not None:
            platform["_catalog_platform"] = _types.SimpleNamespace(
                badge=cat.get("badge") or "", blocked=bool(cat.get("blocked")))
        tok = fx.get("token_var") or ""
        if tok:
            platform["token_var"] = tok
            if "env" in fx:
                _os.environ[tok] = fx.get("env") or ""
            else:
                _os.environ.pop(tok, None)
        return self._fn(platform)

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
