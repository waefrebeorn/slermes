'''twin for batch313:_pid_record_belongs_to_current_profile.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = '_pid_record_belongs_to_current_profile'
    C_FN = 'cc313_pid_record_belongs_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, '_same_hermes_home', None)
        if _o1 is not None:
            mod._same_hermes_home = lambda a, b: bool(fx.get('same_home'))
        _o2 = getattr(mod, '_get_process_hermes_home', None)
        if _o2 is not None:
            import pathlib as _pl
            mod._get_process_hermes_home = lambda: _pl.Path('C:/h')
        try:
            return str(mod._pid_record_belongs_to_current_profile(_copy.deepcopy(fx.get('record'))))
        finally:
            if _o1 is not None:
                mod._same_hermes_home = _o1
            if _o2 is not None:
                mod._get_process_hermes_home = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
