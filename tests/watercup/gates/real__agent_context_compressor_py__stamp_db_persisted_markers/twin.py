'''twin for batch358:stamp_db_persisted_markers.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'stamp_db_persisted_markers'
    C_FN = 'cc358_stamp_markers_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = getattr(mod, '_DB_PERSISTED_MARKER', None)
        if _o1 is not None:
            mod._DB_PERSISTED_MARKER = fx.get('marker') or '_db_persisted'
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        try:
            mod.stamp_db_persisted_markers(_msgs)
            return _j.dumps(_msgs, sort_keys=True)
        finally:
            if _o1 is not None:
                mod._DB_PERSISTED_MARKER = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
