'''twin for batch117:_aggregator_reasoning_config.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/moa_loop.py'
    PY_FN = '_aggregator_reasoning_config'
    C_FN = 'cc117_aggregator_reasoning_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import hermes_constants as _hc
        import hermes_cli.config as _cfg
        _o1 = mod._slot_reasoning_config
        _o2 = _hc.resolve_reasoning_config
        _o3 = _cfg.load_config
        mod._slot_reasoning_config = lambda slot: _copy.deepcopy(fx.get('slot_cfg'))
        def _resolve(cfg, model):
            if fx.get('resolve_raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('resolved'))
        _hc.resolve_reasoning_config = _resolve
        _cfg.load_config = lambda: {}
        try:
            _r = mod._aggregator_reasoning_config({'model': 'm'})
            return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'
        finally:
            mod._slot_reasoning_config = _o1
            _hc.resolve_reasoning_config = _o2
            _cfg.load_config = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
