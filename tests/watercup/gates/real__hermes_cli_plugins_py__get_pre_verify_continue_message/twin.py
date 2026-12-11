'''twin for batch424:get_pre_verify_continue_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = 'get_pre_verify_continue_message'
    C_FN = 'cc424_pre_verify_message_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, 'invoke_hook', None)
        if _o1 is not None:
            mod.invoke_hook = lambda name, **kw: list(fx.get('results') or [])
        try:
            _r = mod.get_pre_verify_continue_message(session_id='s')
            return _r if _r is not None else 'None'
        finally:
            if _o1 is not None:
                mod.invoke_hook = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
