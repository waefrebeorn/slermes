'''twin for batch101:_effective_protect_first_n.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor_window.py'
    PY_FN = '_effective_protect_first_n'
    C_FN = 'cc101_effective_protect_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, '_effective_protect_first_n'):
                _cls = _c
                break
        obj = object.__new__(_cls)
        obj.pin_task_turn = bool(fx.get('pin_task_turn'))
        obj.compression_count = fx.get('compression_count')
        obj._previous_summary = fx.get('previous_summary')
        obj.protect_first_n = fx.get('protect_first_n')
        obj._restart_handoff_probe_bounds = lambda msgs=None: (fx.get('probe_start') or 0, fx.get('probe_end') or 0)
        obj._is_context_summary_message = lambda m: bool(m.get('_is_summary')) if isinstance(m, dict) else False
        return str(obj._effective_protect_first_n(_copy.deepcopy(fx.get('messages') or [])))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
