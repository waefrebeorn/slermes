'''twin for batch175:_namespace.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_namespace'
    C_FN = 'cc175_namespace_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        from types import SimpleNamespace as _SN
        def _render(v):
            if isinstance(v, _SN):
                return 'NS(' + ','.join(f"{k}={_render(vv)}" for k, vv in sorted(vars(v).items())) + ')'
            if isinstance(v, list):
                return '[' + ','.join(_render(x) for x in v) + ']'
            return str(v)
        return _render(mod._namespace(_copy.deepcopy(fx.get('value'))))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
