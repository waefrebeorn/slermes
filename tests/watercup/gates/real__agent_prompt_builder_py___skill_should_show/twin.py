'''twin for batch183:_skill_should_show.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/prompt_builder.py'
    PY_FN = '_skill_should_show'
    C_FN = 'cc183_skill_should_show_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _tools = set(fx['tools']) if fx.get('tools') is not None else None
        _toolsets = set(fx['toolsets']) if fx.get('toolsets') is not None else None
        return str(mod._skill_should_show(_copy.deepcopy(fx.get('conditions') or {}), _tools, _toolsets,
                                          session_platform=fx.get('platform')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
