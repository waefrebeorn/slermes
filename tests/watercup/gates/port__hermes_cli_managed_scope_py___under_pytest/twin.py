'''twin for hermes_cli/managed_scope.py:_under_pytest.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/managed_scope.py"
    PY_FN = "_under_pytest"
    C_FN = "ms32_under_pytest_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        mod = _sys.modules.get("hermes_cli.managed_scope")
        _orig = _os.environ.get("PYTEST_CURRENT_TEST")
        if fx.get("present"):
            _os.environ["PYTEST_CURRENT_TEST"] = "x"
        else:
            _os.environ.pop("PYTEST_CURRENT_TEST", None)
        try:
            return "true" if mod._under_pytest() else "false"
        finally:
            if _orig is None:
                _os.environ.pop("PYTEST_CURRENT_TEST", None)
            else:
                _os.environ["PYTEST_CURRENT_TEST"] = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
