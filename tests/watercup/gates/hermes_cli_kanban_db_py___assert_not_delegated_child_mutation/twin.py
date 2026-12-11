'''twin for batch427:_assert_not_delegated_child_mutation.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = '_assert_not_delegated_child_mutation'
    C_FN = 'cc427_assert_not_delegated_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o_home = getattr(mod, 'kanban_home', None)
        if _o_home is not None:
            mod.kanban_home = lambda: fx.get('home') or ''
        _dc = __import__('agent.delegation_context', fromlist=['kanban_path_is_fenced'])
        _o1 = getattr(_dc, 'kanban_path_is_fenced', None)
        _dc.kanban_path_is_fenced = lambda p: bool(fx.get('fenced'))
        try:
            mod._assert_not_delegated_child_mutation(fx.get('path'))
            return 'None'
        except PermissionError as _e:
            return f"RAISED:{_e}"
        finally:
            if _o_home is not None:
                mod.kanban_home = _o_home
            if _o1 is not None:
                _dc.kanban_path_is_fenced = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
