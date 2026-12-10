'''twin for batch72:_decode_notify_delivery_metadata.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db_notify.py'
    PY_FN = '_decode_notify_delivery_metadata'
    C_FN = 'kb72_decode_metadata_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        return self._mod._decode_notify_delivery_metadata(_copy.deepcopy(fx.get('raw')))

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result, sort_keys=True))


_t = _Twin()
trace = _t.trace
run = _t.run
