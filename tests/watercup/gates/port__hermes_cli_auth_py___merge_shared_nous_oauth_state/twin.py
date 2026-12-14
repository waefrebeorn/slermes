'''twin for batch69:_merge_shared_nous_oauth_state.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_nous.py'
    PY_FN = '_merge_shared_nous_oauth_state'
    C_FN = 'auth69_merge_shared_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.auth as _authmod
        import hermes_cli.auth_nous as _nm
        import copy as _copy
        import json as _fj
        _owrite = _nm._write_shared_nous_state
        _otrace = _nm._oauth_trace
        _oread = _authmod._read_shared_nous_state
        _written = []
        _authmod._read_shared_nous_state = lambda: _copy.deepcopy(fx.get('shared'))
        _nm._write_shared_nous_state = lambda st, renewal=False: _written.append(_copy.deepcopy(st))
        _nm._oauth_trace = lambda *a, **k: None
        try:
            _state = _copy.deepcopy(fx.get('state') or {})
            _r = _nm._merge_shared_nous_oauth_state(_state)
            return f"{_r}|{_fj.dumps(_state, sort_keys=True)}|written={_fj.dumps(_written[0], sort_keys=True) if _written else 'null'}"
        finally:
            _nm._write_shared_nous_state = _owrite
            _nm._oauth_trace = _otrace
            _authmod._read_shared_nous_state = _oread

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
