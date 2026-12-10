'''twin for batch159:_supported_compression_kwargs.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_supported_compression_kwargs'
    C_FN = 'cc159_supported_kwargs_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        if fx.get('sig_raises'):
            _fn = 42
        else:
            _params = list(fx.get('params') or [])
            if fx.get('has_varkw'):
                _params.append('**kw')
            _ns = {}
            exec(f"def _f({','.join(_params)}): pass", _ns)
            _fn = _ns['_f']
        _r = mod._supported_compression_kwargs(
            _fn, current_tokens=fx.get('current_tokens'), focus_topic=fx.get('focus_topic'),
            force=bool(fx.get('force')), memory_context=fx.get('memory_context') or '',
            bypass_cooldown=bool(fx.get('bypass_cooldown')))
        return _j.dumps(_r, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
