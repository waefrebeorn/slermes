'''twin for batch401:scoped_lock_owner_label.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = 'scoped_lock_owner_label'
    C_FN = 'cc401_owner_label_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, re as _re
        import hermes_constants as _hc
        _o1 = getattr(mod, '_profile_label_for_home', None)
        _o2 = getattr(_hc, 'PROFILE_ID_RE', None)
        if _o1 is not None:
            mod._profile_label_for_home = lambda home: fx.get('profile_label')
        if _o2 is not None:
            _hc.PROFILE_ID_RE = _re.compile(r'^[a-z0-9][a-z0-9_-]{0,63}$')
        try:
            _r = mod.scoped_lock_owner_label(_copy.deepcopy(fx.get('record')))
            return _r if _r is not None else 'None'
        finally:
            if _o1 is not None:
                mod._profile_label_for_home = _o1
            if _o2 is not None:
                _hc.PROFILE_ID_RE = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
