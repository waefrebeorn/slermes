'''twin for batch91:_classify_mcp_failure.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/mcp/errors.py'
    PY_FN = '_classify_mcp_failure'
    C_FN = 'mc91_classify_failure_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        class _FxNamed(Exception):
            pass
        _kind = 'auth' if fx.get('is_auth') else ('named' if fx.get('named') else ('fnf' if fx.get('fnf') else None))
        if _kind == 'auth':
            _root = RuntimeError('x')
        elif _kind == 'named':
            _root = _FxNamed('x')
        elif _kind == 'fnf':
            _root = FileNotFoundError(2, 'nope')
        elif fx.get('is_oserror'):
            _root = OSError(fx.get('errno_num') or 0, 'io')
        else:
            _root = RuntimeError('x')
            _root.response = _NS(status_code=fx.get('status_code')) if fx.get('status_code') is not None else None
        _saves = []
        def _patch(obj, name, val):
            _saves.append((obj, name, getattr(obj, name, None)))
            setattr(obj, name, val)
        _patch(mod, '_unwrap_exception_group', lambda e: _root)
        _patch(mod, '_is_auth_error', lambda e: bool(fx.get('is_auth')))
        for _nm in ('NonMcpEndpointError', 'McpCredentialsRejectedError', 'InvalidMcpUrlError', 'NodeAbiMismatchError'):
            if hasattr(mod, _nm):
                _patch(mod, _nm, _FxNamed)
        try:
            return mod._classify_mcp_failure(RuntimeError('wrap'))
        finally:
            for _o, _n, _v in reversed(_saves):
                setattr(_o, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
