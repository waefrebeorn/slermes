'''twin for hermes_cli/goals.py:_session_waiting.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "_session_waiting"
    C_FN = "gl_session_waiting_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import importlib as _il
        prmod = _il.import_module("tools.process_registry")
        orig = getattr(prmod.process_registry, "is_session_waiting", None)
        def _is(_sid):
            if fx.get("raises"):
                raise RuntimeError("registry boom")
            return bool(fx.get("waiting"))
        if orig is not None:
            prmod.process_registry.is_session_waiting = _is
        try:
            mod = _sys.modules.get("hermes_cli.goals")
            return "true" if mod._session_waiting(fx.get("session_id") or "") else "false"
        finally:
            if orig is not None:
                prmod.process_registry.is_session_waiting = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
