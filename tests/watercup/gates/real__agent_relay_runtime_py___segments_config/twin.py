'''twin for batch122:_load_segments_config.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = '_load_segments_config'
    C_FN = 'cc122_load_segments_config_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import hermes_cli.config_effective as _ce
        _o1 = _ce.load_user_config_effective
        def _load():
            if fx.get('load_raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('config'))
        _ce.load_user_config_effective = _load
        try:
            mod._reset_segments_config_for_tests()
            _r = mod._load_segments_config()
            return _j.dumps(_r, sort_keys=True)
        finally:
            _ce.load_user_config_effective = _o1
            mod._reset_segments_config_for_tests()

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
