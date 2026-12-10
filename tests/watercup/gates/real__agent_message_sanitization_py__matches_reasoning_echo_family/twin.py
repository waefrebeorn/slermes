'''twin for batch97:matches_reasoning_echo_family.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/message_sanitization.py'
    PY_FN = 'matches_reasoning_echo_family'
    C_FN = 'ms97_matches_family_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import utils as _utils
        _oh = _utils.base_url_host_matches
        _utils.base_url_host_matches = lambda url, host: host in (fx.get('matching_hosts') or [])
        try:
            return str(self._mod.matches_reasoning_echo_family(
                fx.get('family') or '', fx.get('provider'), fx.get('model'), fx.get('base_url')))
        finally:
            _utils.base_url_host_matches = _oh

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
