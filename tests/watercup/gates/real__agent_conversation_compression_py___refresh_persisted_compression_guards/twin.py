'''twin for batch158:_refresh_persisted_compression_guards.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_refresh_persisted_compression_guards'
    C_FN = 'cc158_refresh_guards_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _calls = []
        def _mk(name, raise_key):
            def _m(self, **kw):
                _calls.append(name)
                if fx.get(raise_key):
                    raise RuntimeError('boom')
            return _m
        _ns = {}
        if fx.get('has_cooldown'):
            _ns['get_active_compression_failure_cooldown'] = _mk('get_active_compression_failure_cooldown', 'raises_cooldown')
        if fx.get('has_streak'):
            _ns['_load_fallback_compression_streak'] = _mk('_load_fallback_compression_streak', 'raises_streak')
        if fx.get('has_ineffective'):
            _ns['_load_ineffective_compression_count'] = _mk('_load_ineffective_compression_count', 'raises_ineffective')
        _comp = type('_C', (), _ns)()
        mod._refresh_persisted_compression_guards(_comp, include_cooldown=bool(fx.get('include_cooldown')))
        _ok = sum(1 for c in _calls if not fx.get('raises_cooldown' if c == 'get_active_compression_failure_cooldown' else ('raises_streak' if 'streak' in c else 'raises_ineffective')))
        return f"{','.join(_calls)}|{_ok}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
