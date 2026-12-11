'''twin for batch402:_merge_disk_cooldown_state.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = '_merge_disk_cooldown_state'
    C_FN = 'cc402_merge_cooldown_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, types as _types, time as _time
        import agent.credential_pool as _cp
        import agent.credential_pool_model_cooldowns as _mc
        import agent.credential_pool_selection as _sel
        _ts_by_value = {}
        def _mk_ts(val, ts):
            _ts_by_value[val] = ts
        _o = {}
        def _save(obj, name):
            _o[(id(obj), name)] = getattr(obj, name, None)
        def _restore(obj, name):
            _v = _o.get((id(obj), name))
            if _v is not None:
                setattr(obj, name, _v)
        _save(_cp, '_parse_absolute_timestamp'); _save(_cp, '_exhausted_until'); _save(_cp, 'PooledCredential'); _save(_cp, 'STATUS_DEAD'); _save(_cp, 'STATUS_EXHAUSTED')
        _save(_mc, 'merge_row_model_cooldowns'); _save(_sel, 'with_disk_status')
        _cp.STATUS_DEAD = fx.get('dead') or 'dead'
        _cp.STATUS_EXHAUSTED = fx.get('exhausted') or 'exhausted'
        _cp.PooledCredential = _types.SimpleNamespace(from_dict=staticmethod(lambda pid, d: _types.SimpleNamespace()))
        _ts_seq = iter([float(fx.get('cleared_ts') or 0), float(fx.get('mem_cleared_ts') or 0), float(fx.get('mem_ts') or 0), float(fx.get('disk_ts') or 0)])
        def _parse_ts(v):
            return next(_ts_seq, 0.0)
        _cp._parse_absolute_timestamp = _parse_ts
        _cp._exhausted_until = lambda cred: fx.get('until')
        if fx.get('raises'):
            _mc.merge_row_model_cooldowns = lambda *a, **kw: (_ for _ in ()).throw(RuntimeError('x'))
        else:
            _mc.merge_row_model_cooldowns = lambda entry, disk, base_fp=None: (_copy.deepcopy(fx.get('merged')), bool(fx.get('reauthed')))
        _sel.with_disk_status = lambda merged, disk: _copy.deepcopy(fx.get('with_disk'))
        _o_time = _time.time
        _time.time = lambda: float(fx.get('now') or 0)
        try:
            _r = mod._merge_disk_cooldown_state(_copy.deepcopy(fx.get('entry') or {}), _copy.deepcopy(fx.get('disk_entry')), 'prov')
            return _j.dumps(_r, sort_keys=True)
        finally:
            _time.time = _o_time
            for _obj, _name in [(_cp, '_parse_absolute_timestamp'), (_cp, '_exhausted_until'), (_cp, 'PooledCredential'), (_cp, 'STATUS_DEAD'), (_cp, 'STATUS_EXHAUSTED'), (_mc, 'merge_row_model_cooldowns'), (_sel, 'with_disk_status')]:
                _restore(_obj, _name)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
