"""twin for tools/skills_hub_models.py::_validate_skill_name -- LIVE, no monkeypatch.

The old twin replaced _normalize_bundle_path with a fake that returned fx["normalized"] (or raised
fx["exc"]) -- the fixture supplied the answer. Now it calls the real function and renders
"exc:ValueError:<message>" on rejection, like the C harness.
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/skills_hub_models.py"
    PY_FN = "_validate_skill_name"
    C_FN = "hub_normalize_skill_name"

    def call(self, inp, inputs, idx=0):
        try:
            return self._fn("" if inp is None else str(inp))
        except ValueError as e:
            return "exc:ValueError:%s" % (e,)

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
