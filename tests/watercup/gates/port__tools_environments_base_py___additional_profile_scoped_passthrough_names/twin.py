'''twin for tools/environments/base.py:_additional_profile_scoped_passthrough_names.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/environments/base.py"
    PY_FN = "_additional_profile_scoped_passthrough_names"
    C_FN = "be42_additional_profile_scoped_passthrough_names_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import tools.environments.base as _base
        import types as _types
        _obj = _types.SimpleNamespace()
        return ",".join(_base.BaseEnvironment._additional_profile_scoped_passthrough_names(_obj))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
