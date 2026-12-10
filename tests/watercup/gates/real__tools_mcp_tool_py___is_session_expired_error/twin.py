'''twin for batch90:_is_session_expired_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/mcp/errors.py'
    PY_FN = '_is_session_expired_error'
    C_FN = 'me90_is_session_expired_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        class _Node(Exception):
            def __init__(self, msg, code=None, has_error=False):
                super().__init__(msg)
                self._msg = msg
                self.error = _NS(code=code) if has_error else None
            def __str__(self):
                return self._msg
        class _FxTransport(_Node):
            pass
        _nodes = []
        for _n in (fx.get('nodes') or []):
            if _n.get('interrupted'):
                _nodes.append(InterruptedError('interrupted'))
            elif _n.get('transport'):
                _nodes.append(_FxTransport(_n.get('msg') or '', _n.get('code'), bool(_n.get('has_error'))))
            else:
                _nodes.append(_Node(_n.get('msg') or '', _n.get('code'), bool(_n.get('has_error'))))
        _o1 = mod._iter_exception_nodes
        _o2 = mod._optional_types
        mod._iter_exception_nodes = lambda exc: list(_nodes)
        mod._optional_types = lambda *a, **k: ((_FxTransport,) if fx.get('transport_on') else ())
        try:
            return str(mod._is_session_expired_error(RuntimeError('root')))
        finally:
            mod._iter_exception_nodes = _o1
            mod._optional_types = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
