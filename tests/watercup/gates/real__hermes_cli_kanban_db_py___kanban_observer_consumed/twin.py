'''twin for batch418:_kanban_observer_consumed.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = '_kanban_observer_consumed'
    C_FN = 'cc418_observer_consumed_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.lifecycle as _lc
        _o1 = getattr(_lc, 'has_hook', None)
        if _o1 is not None:
            def _hh(event):
                if fx.get('raises'):
                    raise RuntimeError('x')
                return bool(fx.get('result'))
            _lc.has_hook = _hh
        try:
            return str(mod._kanban_observer_consumed('evt'))
        finally:
            if _o1 is not None:
                _lc.has_hook = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
