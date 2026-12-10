'''twin for batch72:_encode_notify_delivery_metadata.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db_notify.py'
    PY_FN = '_encode_notify_delivery_metadata'
    C_FN = 'kb72_encode_metadata_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        return self._mod._encode_notify_delivery_metadata(_copy.deepcopy(fx.get('metadata')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
