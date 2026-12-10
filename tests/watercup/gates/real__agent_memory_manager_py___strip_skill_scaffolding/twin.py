'''twin for batch128:_strip_skill_scaffolding.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/memory_manager.py'
    PY_FN = '_strip_skill_scaffolding'
    C_FN = 'cc128_strip_skill_scaffolding_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, '_strip_skill_scaffolding'):
                _cls = _c
                break
        obj = object.__new__(_cls)
        import session_rules.turns as _turns
        _os = _turns._AUTO_LOAD_SCAFFOLDS
        _turns._AUTO_LOAD_SCAFFOLDS = {fx.get('registered_prefix')} if fx.get('registered_prefix') else set()
        try:
            _r = obj._strip_skill_scaffolding(fx.get('content'))
            return _r if isinstance(_r, str) else str(_r)
        finally:
            _turns._AUTO_LOAD_SCAFFOLDS = _os

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
