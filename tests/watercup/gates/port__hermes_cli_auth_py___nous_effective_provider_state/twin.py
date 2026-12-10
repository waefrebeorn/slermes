'''twin for batch68:_nous_effective_provider_state.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = '_nous_effective_provider_state'
    C_FN = 'auth68_effective_state_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import hermes_cli.auth_nous as _nm
        import copy as _copy
        return _nm._nous_effective_provider_state(_copy.deepcopy(fx.get('state') or {}))

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result, sort_keys=True))


_t = _Twin()
trace = _t.trace
run = _t.run
