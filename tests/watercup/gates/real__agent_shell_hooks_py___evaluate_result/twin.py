'''twin for batch211:_evaluate_result.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = '_evaluate_result'
    C_FN = 'cc211_evaluate_result_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, json as _j
        _o1 = mod._BLOCKING_EVENTS
        _o2 = mod._parse_response
        _o3 = mod._DEFAULT_BLOCK_MESSAGE
        _o4 = mod.BLOCK_EXIT_CODE
        _o5 = mod._STDERR_MESSAGE_LIMIT
        mod._BLOCKING_EVENTS = set(fx.get('blocking_events') or [])
        mod._parse_response = lambda event, stdout: _copy.deepcopy(fx.get('parse_result'))
        mod._DEFAULT_BLOCK_MESSAGE = fx.get('default_msg') or ''
        mod.BLOCK_EXIT_CODE = int(fx.get('block_exit_code') or 2)
        mod._STDERR_MESSAGE_LIMIT = int(fx.get('stderr_limit') or 500)
        _spec = _types.SimpleNamespace(event=fx.get('event'), command=fx.get('command'),
                                       fail_closed=bool(fx.get('fail_closed')),
                                       timeout=_copy.deepcopy(fx.get('timeout')))
        try:
            _r = mod._evaluate_result(_spec, _copy.deepcopy(fx.get('r') or {}))
            return 'None' if _r is None else _j.dumps(_r, sort_keys=True)
        finally:
            mod._BLOCKING_EVENTS = _o1
            mod._parse_response = _o2
            mod._DEFAULT_BLOCK_MESSAGE = _o3
            mod.BLOCK_EXIT_CODE = _o4
            mod._STDERR_MESSAGE_LIMIT = _o5

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
