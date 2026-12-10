'''twin for batch151:_codex_compaction_cooldown_remaining.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression_codex.py'
    PY_FN = '_codex_compaction_cooldown_remaining'
    C_FN = 'cc151_codex_cooldown_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        _kind = fx.get('getter')
        if _kind == 'value':
            def _get(refresh=False):
                if fx.get('raises'):
                    raise RuntimeError('boom')
                return _copy.deepcopy(fx.get('state'))
            _comp = _types.SimpleNamespace(get_active_compression_failure_cooldown=_get)
        elif _kind == 'noncallable':
            _comp = _types.SimpleNamespace(get_active_compression_failure_cooldown=42)
        elif _kind == 'raises':
            def _get2(refresh=False):
                raise RuntimeError('boom')
            _comp = _types.SimpleNamespace(get_active_compression_failure_cooldown=_get2)
        else:
            _comp = _types.SimpleNamespace()
        _agent = _types.SimpleNamespace(context_compressor=_comp)
        _r = mod._codex_compaction_cooldown_remaining(_agent)
        return str(_r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
