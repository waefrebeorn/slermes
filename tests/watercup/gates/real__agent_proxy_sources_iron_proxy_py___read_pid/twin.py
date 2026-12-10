'''twin for batch190:_read_pid.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_read_pid'
    C_FN = 'cc190_read_pid_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile
        _root = _pl.Path(tempfile.mkdtemp())
        _state = _root / 'proxy'
        _state.mkdir(parents=True, exist_ok=True)
        if not fx.get('missing'):
            (_state / 'iron-proxy.pid').write_text(fx.get('pid_text') or '', encoding='utf-8')
        _o1 = mod._proxy_state_dir_ro
        mod._proxy_state_dir_ro = lambda: _state
        try:
            _r = mod._read_pid()
            return 'None' if _r is None else str(_r)
        finally:
            mod._proxy_state_dir_ro = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
