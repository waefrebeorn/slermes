"""twin for hermes_cli/model_switch.py:_models_config_is_allowlist (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_switch.py"
    PY_FN = "_models_config_is_allowlist"
    C_FN = "model_switch_config_is_allowlist"

    def call(self, inp, inputs, idx=0):
        import json as _j
        value = _j.loads(inp)
        return self._py(value)

    def _py(self, value):
        import importlib, json as _j
        mod = importlib.import_module(self.PY_MODULE[:-3].replace("/", "."))
        fn = getattr(mod, self.PY_FN)
        return fn(value)

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
