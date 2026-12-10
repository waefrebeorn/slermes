'''twin for batch232:_mask_json_string_media.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_mask_json_string_media'
    C_FN = 'cc232_mask_media_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cls = None
        for _v in vars(mod).values():
            if isinstance(_v, type) and '_mask_json_string_media' in vars(_v):
                _cls = _v
                break
        return _cls._mask_json_string_media(fx.get('content') or '')

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
