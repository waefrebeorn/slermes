'''twin for batch176:_jsonable.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_jsonable'
    C_FN = 'cc176_jsonable_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _kind = fx.get('kind')
        if _kind == 'model':
            class _M:
                def model_dump(self, mode='json', warnings=True):
                    if fx.get('dump_raises_typeerror'):
                        raise TypeError('sig')
                    if fx.get('dump_raises'):
                        raise RuntimeError('boom')
                    return _copy.deepcopy(fx.get('model_dump'))
            _v = _M()
        elif _kind == 'vars':
            import types as _types
            _v = _types.SimpleNamespace(**_copy.deepcopy(fx.get('vars_map') or {}))
        else:
            _v = _copy.deepcopy(fx.get('value'))
        _r = mod._jsonable(_v)
        return _r if isinstance(_r, str) else _j.dumps(_r, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
