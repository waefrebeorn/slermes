'''twin for batch111:_parse_model_info.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_parse_model_info'
    C_FN = 'cc111_parse_model_info_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import dataclasses as _dc
        import json as _j
        _info = mod._parse_model_info(fx.get('model_id') or '', _copy.deepcopy(fx.get('raw') or {}), fx.get('provider_id') or '')
        return _j.dumps(_dc.asdict(_info), sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
