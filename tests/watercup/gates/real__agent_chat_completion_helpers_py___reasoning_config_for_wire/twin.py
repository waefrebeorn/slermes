'''twin for batch138:_reasoning_config_for_wire.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_reasoning_config_for_wire'
    C_FN = 'cc138_reasoning_wire_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import types as _types
        import agent.reasoning_params as _rp
        import agent.auxiliary_reasoning_floor as _arf
        _o1 = mod._consume_ephemeral_reasoning_off
        _o2 = mod.clamp_config_to_levels
        _o3 = _rp.unset_reasoning_default
        _o4 = getattr(_arf, 'REASONING_FLOOR_EFFORT', None)
        mod._consume_ephemeral_reasoning_off = lambda agent: bool(fx.get('ephemeral_off'))
        mod.clamp_config_to_levels = lambda cfg, levels=None: _copy.deepcopy(fx.get('clamped'))
        _rp.unset_reasoning_default = lambda agent: _copy.deepcopy(fx.get('unset_default'))
        _arf.REASONING_FLOOR_EFFORT = fx.get('floor_effort') or ''
        try:
            _agent = _types.SimpleNamespace(
                reasoning_config=_copy.deepcopy(fx.get('reasoning_config')),
                _ephemeral_reasoning_off=bool(fx.get('ephemeral_off')),
                _reasoning_effort_rejected=bool(fx.get('effort_rejected')),
                _reasoning_disable_rejected=bool(fx.get('disable_rejected')),
                _reasoning_floor_required=bool(fx.get('floor_required')),
                _reasoning_effort_levels=None)
            _r = mod._reasoning_config_for_wire(_agent)
            def _rend(v):
                return _j.dumps(v, sort_keys=True) if v is not None else 'None'
            return f"{_rend(_r)}|{_rend(getattr(_agent, '_wire_reasoning_config', None))}"
        finally:
            mod._consume_ephemeral_reasoning_off = _o1
            mod.clamp_config_to_levels = _o2
            _rp.unset_reasoning_default = _o3
            _arf.REASONING_FLOOR_EFFORT = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
