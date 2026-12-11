'''twin for batch408:_active_profile_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'speech/wake_word/listener.py'
    PY_FN = '_active_profile_name'
    C_FN = 'cc408_active_profile_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.profiles as _prof
        _o1 = getattr(_prof, 'get_active_profile_name', None)
        if _o1 is not None:
            def _gap():
                if fx.get('raises'):
                    raise RuntimeError('x')
                return fx.get('current')
            _prof.get_active_profile_name = _gap
        try:
            return mod._active_profile_name()
        finally:
            if _o1 is not None:
                _prof.get_active_profile_name = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
