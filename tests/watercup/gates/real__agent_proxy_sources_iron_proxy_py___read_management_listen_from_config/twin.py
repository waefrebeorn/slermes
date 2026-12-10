'''twin for batch189:_read_management_listen_from_config.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_read_management_listen_from_config'
    C_FN = 'cc189_config_listen_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, json as _j, tempfile, pathlib as _pl
        _o1 = mod._yaml
        if fx.get('yaml_none'):
            mod._yaml = lambda: None
        else:
            _fake = _types.SimpleNamespace(safe_load=lambda text: _copy.deepcopy(fx.get('data') or {}), YAMLError=ValueError)
            mod._yaml = lambda: _fake
        _tmp = _pl.Path(tempfile.mkdtemp())
        _cfg = _tmp / 'proxy.yaml'
        _cfg.write_text('{}', encoding='utf-8')
        try:
            _r = mod._read_management_listen_from_config(config_path=_cfg)
            return 'None' if _r is None else f"{_r[0]}:{_r[1]}"
        finally:
            mod._yaml = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
