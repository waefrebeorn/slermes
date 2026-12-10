'''twin for batch185:build_memory_guidance.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/prompt_builder.py'
    PY_FN = 'build_memory_guidance'
    C_FN = 'cc185_memory_guidance_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        return mod.build_memory_guidance(bool(fx.get('memory_enabled')), bool(fx.get('profile_enabled')),
                                         skill_manage_available=bool(fx.get('skill_manage_available')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
