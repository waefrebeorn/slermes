'''twin for batch193:_default_http_listen.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_default_http_listen'
    C_FN = 'cc193_default_http_listen_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import platform as _plat, json as _j
        _o1 = _plat.system
        _o2 = mod._detect_docker_bridge_ip
        _plat.system = lambda: fx.get('system') or ''
        mod._detect_docker_bridge_ip = lambda: fx.get('bridge')
        try:
            return _j.dumps(mod._default_http_listen(int(fx.get('tunnel_port') or 0)), sort_keys=True)
        finally:
            _plat.system = _o1
            mod._detect_docker_bridge_ip = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
