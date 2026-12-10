'''twin for batch194:_detect_docker_bridge_ip.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_detect_docker_bridge_ip'
    C_FN = 'cc194_bridge_ip_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = mod._run
        def _run(argv, timeout=None, text=False, **kw):
            if fx.get('run_raises'):
                raise OSError('no ip')
            return _types.SimpleNamespace(returncode=int(fx.get('returncode') or 0), stdout=fx.get('stdout') or '', stderr='')
        mod._run = _run
        try:
            _r = mod._detect_docker_bridge_ip()
            return 'None' if _r is None else str(_r)
        finally:
            mod._run = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
