'''twin for batch410:_build_replay_entry.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/run.py'
    PY_FN = '_build_replay_entry'
    C_FN = 'cc410_build_replay_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = getattr(mod, 'replay_metadata_fields', None)
        _o2 = getattr(mod, 'copy_identity_fields', None)
        _o3 = getattr(mod, '_ASSISTANT_REPLAY_FIELDS', None)
        _o4 = getattr(mod, 'MERGED_DURABLE_ROWS', None)
        _o5 = getattr(mod, 'UNNAMED_DURABLE_ROWS', None)
        _o6 = getattr(mod, 'RETIRED_DURABLE_ROWS', None)
        if _o1 is not None:
            mod.replay_metadata_fields = lambda msg: _copy.deepcopy(fx.get('metadata') or {})
        if _o2 is not None:
            def _cif(src, entry):
                for _k, _v in _copy.deepcopy(fx.get('identity') or {}).items():
                    entry[_k] = _v
            mod.copy_identity_fields = _cif
        if _o3 is not None:
            mod._ASSISTANT_REPLAY_FIELDS = tuple(fx.get('fields') or ())
        if _o4 is not None:
            mod.MERGED_DURABLE_ROWS = (fx.get('stamp_keys') or ['merged_stamp'])[0]
        if _o5 is not None:
            mod.UNNAMED_DURABLE_ROWS = (fx.get('stamp_keys') or ['x', 'unnamed_stamp'])[1] if len(fx.get('stamp_keys') or []) > 1 else 'unnamed_stamp'
        if _o6 is not None:
            mod.RETIRED_DURABLE_ROWS = (fx.get('stamp_keys') or ['x', 'y', 'retired_stamp'])[2] if len(fx.get('stamp_keys') or []) > 2 else 'retired_stamp'
        try:
            _r = mod._build_replay_entry(fx.get('role') or '', _copy.deepcopy(fx.get('content')), _copy.deepcopy(fx.get('msg') or {}), bool(fx.get('preserve_timestamp')))
            return _j.dumps(_r, sort_keys=True)
        finally:
            if _o1 is not None:
                mod.replay_metadata_fields = _o1
            if _o2 is not None:
                mod.copy_identity_fields = _o2
            if _o3 is not None:
                mod._ASSISTANT_REPLAY_FIELDS = _o3
            if _o4 is not None:
                mod.MERGED_DURABLE_ROWS = _o4
            if _o5 is not None:
                mod.UNNAMED_DURABLE_ROWS = _o5
            if _o6 is not None:
                mod.RETIRED_DURABLE_ROWS = _o6

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
