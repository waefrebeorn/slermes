'''twin for batch179:pop_relay_scope.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = 'pop_relay_scope'
    C_FN = 'cc179_pop_scope_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _cap = {}
        if fx.get('sig_raises'):
            _pop = 42
        else:
            _params = list(fx.get('pop_params') or [])
            if fx.get('has_varkw'):
                _params.append('**kw')
            _ns = {'_cap': _cap, '_result': fx.get('pop_result')}
            exec(f"def _pop(handle, {','.join(_params)}):\n    _cap.update(handle=handle, kwargs={{k: v for k, v in locals().items() if k not in ('handle',)}})\n    return _result", _ns)
            _pop = _ns['_pop']
        _relay = _types.SimpleNamespace(scope=_types.SimpleNamespace(pop=_pop))
        _r = mod.pop_relay_scope(_relay, fx.get('handle'), output=_copy.deepcopy(fx.get('output')),
                                 metadata=_copy.deepcopy(fx.get('metadata')), timestamp=_copy.deepcopy(fx.get('timestamp')))
        _kw = {k: v for k, v in (_cap.get('kwargs') or {}).items() if k != 'kw'}
        if 'kw' in _cap.get('kwargs', {}):
            _kw.update(_cap['kwargs']['kw'])
        return f"{_j.dumps(_kw, sort_keys=True)}|{_j.dumps(_r, sort_keys=True)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
