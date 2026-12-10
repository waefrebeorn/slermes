'''twin for batch145:_apply_active_turn_redirect.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_apply_active_turn_redirect'
    C_FN = 'cc145_apply_redirect_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _agent = _types.SimpleNamespace(_current_streamed_assistant_text=fx.get('streamed'),
                                        _strip_think_blocks=lambda s: fx.get('stripped') or '')
        _o1 = mod.is_runaway_repetition
        _o2 = mod._INTERRUPT_SCAFFOLD_MARKER
        _o3 = mod.REPETITION_LOOP_INTERRUPTED
        _o4 = mod.hidden_interrupt_placeholder_row
        _o5 = mod.append_message
        mod.is_runaway_repetition = lambda s: bool(fx.get('runaway'))
        mod._INTERRUPT_SCAFFOLD_MARKER = fx.get('marker') or ''
        mod.REPETITION_LOOP_INTERRUPTED = fx.get('repetition') or ''
        mod.hidden_interrupt_placeholder_row = lambda: _copy.deepcopy(fx.get('placeholder'))
        mod.append_message = lambda msgs, m: msgs.append(m)
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        try:
            mod._apply_active_turn_redirect(_agent, _msgs, fx.get('text') or '')
            return _j.dumps(_msgs, sort_keys=True)
        finally:
            mod.is_runaway_repetition = _o1
            mod._INTERRUPT_SCAFFOLD_MARKER = _o2
            mod.REPETITION_LOOP_INTERRUPTED = _o3
            mod.hidden_interrupt_placeholder_row = _o4
            mod.append_message = _o5

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
