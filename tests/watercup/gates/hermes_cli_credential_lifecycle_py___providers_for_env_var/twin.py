'''twin for hermes_cli/credential_lifecycle.py:_providers_for_env_var.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/credential_lifecycle.py"
    PY_FN = "_providers_for_env_var"
    C_FN = "cl_providers_for_env_var_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.credential_lifecycle")
        import types as _types
        import importlib as _il
        prow = _il.import_module("hermes_cli.auth_plugin_providers")
        orig = getattr(prow, "canonical_registry_rows", None)
        if fx.get("raises"):
            def _boom():
                raise RuntimeError("registry boom")
            prow.canonical_registry_rows = _boom
        elif orig is not None:
            def _rows():
                for row in fx.get("rows") or []:
                    yield (row[0], _types.SimpleNamespace(api_key_env_vars=row[1]))
            prow.canonical_registry_rows = _rows
        try:
            return ",".join(mod._providers_for_env_var(fx.get("env_var") or ""))
        finally:
            if orig is not None:
                prow.canonical_registry_rows = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
