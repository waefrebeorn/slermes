'''twin for batch184:_build_snapshot_entry.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/prompt_builder.py'
    PY_FN = '_build_snapshot_entry'
    C_FN = 'cc184_snapshot_entry_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        from pathlib import Path as _Path
        _o1 = mod.extract_skill_conditions
        _o2 = mod._requires_apps_list
        mod.extract_skill_conditions = lambda fm: _copy.deepcopy(fx.get('conditions'))
        mod._requires_apps_list = lambda fm: _copy.deepcopy(fx.get('requires_apps'))
        _root = _Path('C:/skills')
        try:
            _e = mod._build_snapshot_entry(_root / fx['rel_path'], _root,
                                           _copy.deepcopy(fx.get('frontmatter') or {}),
                                           fx.get('description') or '')
            return _j.dumps(_e, sort_keys=True)
        finally:
            mod.extract_skill_conditions = _o1
            mod._requires_apps_list = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
