'''twin for batch328:_is_summary_access_or_quota_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_is_summary_access_or_quota_error'
    C_FN = 'cc328_access_quota_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, copy as _copy
        class _Unscoped(Exception):
            pass
        _fake = _types.ModuleType('agent.secret_scope')
        _fake.UnscopedSecretError = _Unscoped
        _saved = _sys.modules.get('agent.secret_scope')
        _sys.modules['agent.secret_scope'] = _fake
        _exc = _Unscoped(fx.get('exc_text') or '') if fx.get('unscoped') else RuntimeError(fx.get('exc_text') or '')
        _verdict = _types.SimpleNamespace(reason=fx.get('reason'))
        _o = {}
        _o['mm'] = getattr(mod, '_SUMMARY_MISSING_CREDENTIAL_MARKERS', None)
        _o['qm'] = getattr(mod, '_SUMMARY_PERMANENT_QUOTA_MARKERS', None)
        _o['classify'] = getattr(mod, 'classify_api_error', None)
        _o['status'] = getattr(mod, '_exc_status_code', None)
        if _o['mm'] is not None:
            mod._SUMMARY_MISSING_CREDENTIAL_MARKERS = tuple(fx.get('missing_markers') or [])
        if _o['qm'] is not None:
            mod._SUMMARY_PERMANENT_QUOTA_MARKERS = tuple(fx.get('quota_markers') or [])
        if _o['classify'] is not None:
            mod.classify_api_error = lambda e: _verdict
        if _o['status'] is not None:
            mod._exc_status_code = lambda e: fx.get('status')
        try:
            return str(mod._is_summary_access_or_quota_error(_exc, _verdict))
        finally:
            if _saved is None:
                _sys.modules.pop('agent.secret_scope', None)
            else:
                _sys.modules['agent.secret_scope'] = _saved
            if _o.get('mm') is not None:
                mod._SUMMARY_MISSING_CREDENTIAL_MARKERS = _o['mm']
            if _o.get('qm') is not None:
                mod._SUMMARY_PERMANENT_QUOTA_MARKERS = _o['qm']
            if _o.get('classify') is not None:
                mod.classify_api_error = _o['classify']
            if _o.get('status') is not None:
                mod._exc_status_code = _o['status']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
