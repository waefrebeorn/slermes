'''twin for batch219:_extract_absorbed_into_declarations.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = '_extract_absorbed_into_declarations'
    C_FN = 'cc219_extract_declarations_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._skill_manage_args
        _idx = [0]
        def _args(tc, raw_fallback=False):
            _i = _idx[0]
            _idx[0] += 1
            _lst = fx.get('args_list') or []
            return _copy.deepcopy(_lst[_i]) if _i < len(_lst) else None
        mod._skill_manage_args = _args
        try:
            _r = mod._extract_absorbed_into_declarations([{}] * len(fx.get('args_list') or []))
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod._skill_manage_args = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
