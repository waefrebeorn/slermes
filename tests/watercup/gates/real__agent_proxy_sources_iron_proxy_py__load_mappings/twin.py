'''twin for batch195:load_mappings.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = 'load_mappings'
    C_FN = 'cc195_load_mappings_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile, json as _j
        from dataclasses import asdict as _asdict
        _root = _pl.Path(tempfile.mkdtemp())
        if fx.get('exists'):
            if fx.get('json_error'):
                (_root / 'mappings.json').write_text('{broken', encoding='utf-8')
            else:
                (_root / 'mappings.json').write_text(_j.dumps(fx.get('payload')), encoding='utf-8')
        _o1 = mod._proxy_state_dir
        mod._proxy_state_dir = lambda: _root
        try:
            _r = mod.load_mappings()
            return _j.dumps([_asdict(m) for m in _r], sort_keys=True)
        finally:
            mod._proxy_state_dir = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
