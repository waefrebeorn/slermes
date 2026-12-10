'''twin for batch189:merge_mappings.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = 'merge_mappings'
    C_FN = 'cc189_merge_mappings_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        from dataclasses import asdict as _asdict
        _mk = lambda rows: [mod.TokenMapping(**_copy.deepcopy(r)) for r in (rows or [])]
        _r = mod.merge_mappings(existing=_mk(fx.get('existing')), discovered=_mk(fx.get('discovered')),
                                rotate=bool(fx.get('rotate')))
        return _j.dumps([_asdict(m) for m in _r], sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
