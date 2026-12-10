'''twin for batch196:write_mappings.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = 'write_mappings'
    C_FN = 'cc196_write_mappings_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, json as _j, pathlib as _pl, tempfile
        _root = _pl.Path(tempfile.mkdtemp())
        _o1 = mod._proxy_state_dir
        _o2 = mod.atomic_json_write
        _cap = {}
        mod._proxy_state_dir = lambda: _root
        mod.atomic_json_write = lambda path, payload, mode=None: _cap.update(payload=_copy.deepcopy(payload))
        try:
            _maps = [mod.TokenMapping(**_copy.deepcopy(m)) for m in (fx.get('mappings') or [])]
            _p = mod.write_mappings(_maps)
            return f"{_j.dumps(_cap.get('payload'), sort_keys=True)}|{_p.name}"
        finally:
            mod._proxy_state_dir = _o1
            mod.atomic_json_write = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
