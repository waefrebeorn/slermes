'''twin for batch192:_port_listening.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_port_listening'
    C_FN = 'cc192_port_listening_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import socket as _sock, contextlib as _cl
        _o1 = _sock.create_connection
        def _conn(addr, timeout=None):
            if fx.get('connect_ok'):
                return _cl.nullcontext()
            raise OSError('refused')
        _sock.create_connection = _conn
        try:
            return str(mod._port_listening('127.0.0.1', 8080))
        finally:
            _sock.create_connection = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
