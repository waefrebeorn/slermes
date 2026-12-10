'''twin for batch272:_update_complete_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_maint.py'
    PY_FN = '_update_complete_message'
    C_FN = 'cc272_complete_message_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_checkout_version', None)
        if _o1 is not None:
            mod._checkout_version = lambda: fx.get('checkout_version')
        try:
            return mod._update_complete_message(fx.get('pre_version'))
        finally:
            if _o1 is not None:
                mod._checkout_version = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
