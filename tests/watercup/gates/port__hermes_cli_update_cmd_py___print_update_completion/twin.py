'''twin for batch274:_print_update_completion.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_maint.py'
    PY_FN = '_print_update_completion'
    C_FN = 'cc274_print_completion_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, builtins as _bi, json as _j
        import hermes_cli.update_cmd as _uc
        _o1 = getattr(_uc, '_branch_head_suffix', None)
        if _o1 is not None:
            _uc._branch_head_suffix = lambda: fx.get('suffix') or ''
        _had = 'HERMES_ACTION_ID' in _os.environ
        _old = _os.environ.get('HERMES_ACTION_ID')
        if fx.get('action_id') is None:
            _os.environ.pop('HERMES_ACTION_ID', None)
        else:
            _os.environ['HERMES_ACTION_ID'] = fx.get('action_id')
        _prints = []
        _op = _bi.print
        _bi.print = lambda *a, **k: _prints.append(' '.join(str(x) for x in a))
        try:
            mod._print_update_completion(fx.get('message') or '')
            return _j.dumps(_prints)
        finally:
            if _o1 is not None:
                _uc._branch_head_suffix = _o1
            if _had:
                _os.environ['HERMES_ACTION_ID'] = _old
            else:
                _os.environ.pop('HERMES_ACTION_ID', None)
            _bi.print = _op

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
