'''twin for batch69:_clear_shared_nous_state.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_nous.py'
    PY_FN = '_clear_shared_nous_state'
    C_FN = 'auth69_clear_shared_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.auth_nous as _nm
        import contextlib as _ctx
        _traced = []
        _olock = _nm._nous_shared_store_lock
        _opath = _nm._nous_shared_store_path
        _otrace = _nm._oauth_trace
        class _RaisingCM:
            def __enter__(self):
                raise RuntimeError('lockfail')
            def __exit__(self, *a):
                return False
        _nm._nous_shared_store_lock = (lambda: _RaisingCM()) if fx.get('lock_raises') else (lambda: _ctx.nullcontext())
        def _unlink(missing_ok=False):
            if fx.get('unlink_raises'):
                raise OSError('unlinkfail')
        from types import SimpleNamespace as _NS
        _nm._nous_shared_store_path = lambda: _NS(unlink=_unlink)
        _nm._oauth_trace = lambda name, **k: _traced.append((name, k.get('reason')))
        try:
            _nm._clear_shared_nous_state(fx.get('reason') or '')
            return f"cleared:{_traced[0][1]}" if _traced else "none"
        finally:
            _nm._nous_shared_store_lock = _olock
            _nm._nous_shared_store_path = _opath
            _nm._oauth_trace = _otrace

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
