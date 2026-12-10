'''twin for batch87:_event_field.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/codex_runtime.py'
    PY_FN = '_event_field'
    C_FN = 'ax87_event_field_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        _name = fx.get('name') or 'text'
        if fx.get('kind') == 'dict':
            _ev = {_name: fx.get('value')} if fx.get('has_attr') else {}
        else:
            _ev = _NS(**{_name: fx.get('value')}) if fx.get('has_attr') else _NS()
        _r = mod._event_field(_ev, _name, fx.get('default'))
        return _r if isinstance(_r, str) else str(_r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
