'''twin for batch230:from_dict.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = 'from_dict'
    C_FN = 'cc230_from_dict_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, types as _types, dataclasses as _dc
        _o1 = getattr(mod, '_parse_absolute_timestamp', None)
        if _o1 is not None:
            mod._parse_absolute_timestamp = lambda ts: fx.get('parsed_ts')
        _o2 = getattr(mod, 'uuid', None)
        class _FakeUUID:
            class _U:
                hex = ''
            @staticmethod
            def uuid4():
                _u = _FakeUUID._U()
                _u.hex = (fx.get('uuid6') or '') + '0000000000'
                return _u
        if _o2 is not None:
            mod.uuid = _FakeUUID
        _cls = None
        for _v in vars(mod).values():
            if isinstance(_v, type) and _dc.is_dataclass(_v) and 'from_dict' in vars(_v):
                _cls = _v
                break
        try:
            _obj = _cls.from_dict(fx.get('provider') or '', _copy.deepcopy(fx.get('payload') or {}))
            return _j.dumps({f.name: getattr(_obj, f.name) for f in _dc.fields(_obj)}, sort_keys=True, default=str)
        finally:
            if _o1 is not None:
                mod._parse_absolute_timestamp = _o1
            if _o2 is not None:
                mod.uuid = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
