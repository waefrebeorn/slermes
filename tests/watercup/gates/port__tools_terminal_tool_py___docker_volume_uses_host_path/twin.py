'''twin for tools/terminal_tool.py:_docker_volume_uses_host_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/terminal_tool.py'
    PY_FN = '_docker_volume_uses_host_path'
    C_FN = 'tt48_docker_volume_uses_host_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        r = mod._docker_volume_uses_host_path(fx.get("volume_spec"))
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
