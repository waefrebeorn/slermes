'''twin for hermes_cli/pets.py:_has_active_pet.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/pets.py"
    PY_FN = "_has_active_pet"
    C_FN = "pets_has_active_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.pets")
        import hermes_cli.config as _cfgmod
        orig = getattr(_cfgmod, "load_config", None)
        if orig is not None:
            _cfgmod.load_config = lambda *a, **k: (fx.get("cfg") or {})
        try:
            return "true" if mod._has_active_pet() else "false"
        finally:
            if orig is not None:
                _cfgmod.load_config = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
