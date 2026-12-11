'''twin for batch389:_profile_author.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban.py'
    PY_FN = '_profile_author'
    C_FN = 'cc389_profile_author_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.profiles as _prof
        _o1 = getattr(_prof, 'current_profile_name', None)
        if _o1 is not None:
            _prof.current_profile_name = lambda default=None: fx.get('current')
        try:
            return mod._profile_author()
        finally:
            if _o1 is not None:
                _prof.current_profile_name = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
