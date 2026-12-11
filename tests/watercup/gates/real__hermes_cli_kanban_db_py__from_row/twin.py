'''twin for batch418:from_row.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = 'from_row'
    C_FN = 'cc418_task_from_row_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, dataclasses as _dc
        _row = _copy.deepcopy(fx.get('row') or {})
        _lossy = fx.get('lossy') or {}
        _epochs = fx.get('epochs') or {}
        _o1 = getattr(mod, '_lossy_text', None)
        _o2 = getattr(mod, '_to_epoch', None)
        _o3 = getattr(mod, '_json_or', None)
        _o4 = getattr(mod, '_row_get', None)
        _o5 = getattr(mod, '_TASK_REQUIRED_COLUMNS', None)
        _o6 = getattr(mod, '_TASK_EPOCH_COLUMNS', None)
        _o7 = getattr(mod, '_TASK_OPTIONAL_COLUMNS', None)
        _o8 = getattr(mod, '_TASK_EMPTY_IS_NULL_COLUMNS', None)
        if _o1 is not None:
            mod._lossy_text = lambda v: _lossy.get(str(v), v if isinstance(v, str) else ('' if v is None else str(v)))
        if _o2 is not None:
            def _te(v):
                for _k, _e in _epochs.items():
                    if _lossy.get(_k) == v:
                        return _e
                return None
            mod._to_epoch = _te
        if _o3 is not None:
            mod._json_or = lambda v: _copy.deepcopy(fx.get('skills_parsed'))
        if _o4 is not None:
            mod._row_get = lambda row, col, default=None: row.get(col, default)
        if _o5 is not None:
            mod._TASK_REQUIRED_COLUMNS = tuple(fx.get('required') or ())
        if _o6 is not None:
            mod._TASK_EPOCH_COLUMNS = tuple(fx.get('epoch_cols') or ())
        if _o7 is not None:
            mod._TASK_OPTIONAL_COLUMNS = tuple(fx.get('optional') or ())
        if _o8 is not None:
            mod._TASK_EMPTY_IS_NULL_COLUMNS = tuple(fx.get('empty_null') or ())
        class _Row(dict):
            pass
        try:
            _t = mod.Task.from_row(_Row(_row))
            _full = _dc.asdict(_t)
            _keep = list(fx.get('required') or []) + list(fx.get('epoch_cols') or []) + list(fx.get('optional') or []) + list(fx.get('empty_null') or []) + ['consecutive_failures', 'last_failure_error', 'skills', 'goal_mode', 'block_recurrences']
            _d = {_k: _full.get(_k) for _k in _keep}
            _d['consecutive_failures'] = fx.get('consecutive_failures')
            _d['last_failure_error'] = fx.get('last_failure_error')
            _d['block_recurrences'] = fx.get('block_recurrences')
            return _j.dumps(_d, sort_keys=True)
        finally:
            if _o1 is not None:
                mod._lossy_text = _o1
            if _o2 is not None:
                mod._to_epoch = _o2
            if _o3 is not None:
                mod._json_or = _o3
            if _o4 is not None:
                mod._row_get = _o4
            if _o5 is not None:
                mod._TASK_REQUIRED_COLUMNS = _o5
            if _o6 is not None:
                mod._TASK_EPOCH_COLUMNS = _o6
            if _o7 is not None:
                mod._TASK_OPTIONAL_COLUMNS = _o7
            if _o8 is not None:
                mod._TASK_EMPTY_IS_NULL_COLUMNS = _o8

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
