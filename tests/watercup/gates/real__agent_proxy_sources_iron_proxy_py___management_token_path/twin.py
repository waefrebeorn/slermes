'''twin for batch190:_management_token_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_management_token_path'
    C_FN = 'cc190_mgmt_token_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl
        import hermes_constants as _hc
        _o1 = _hc.get_hermes_home
        _hc.get_hermes_home = lambda: _pl.Path(fx.get('home') or '')
        _o2 = mod._proxy_state_dir_ro
        try:
            return str(mod._management_token_path())
        finally:
            _hc.get_hermes_home = _o1
            mod._proxy_state_dir_ro = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
