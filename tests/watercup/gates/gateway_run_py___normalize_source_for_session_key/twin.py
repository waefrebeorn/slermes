'''twin for batch384:_normalize_source_for_session_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/run.py'
    PY_FN = '_normalize_source_for_session_key'
    C_FN = 'cc384_normalize_source_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, json as _j
        class _Self(mod.GatewayRunner):
            def _recover_telegram_topic_thread_id(self, source):
                if fx.get('recover_raises'):
                    raise RuntimeError('x')
                return fx.get('recovered')
        _self = _Self.__new__(_Self)
        _src = _types.SimpleNamespace(**dict(fx.get('source') or {}))
        _orig_replace = getattr(mod.dataclasses, 'replace', None)
        if _orig_replace is not None:
            mod.dataclasses.replace = lambda obj, **kw: _types.SimpleNamespace(**{**vars(obj), **kw})
        try:
            _r = _self._normalize_source_for_session_key(_src)
            return _j.dumps(vars(_r), sort_keys=True)
        finally:
            if _orig_replace is not None:
                mod.dataclasses.replace = _orig_replace

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
