'''twin for batch228:_warn_env_ingestion_once.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = '_warn_env_ingestion_once'
    C_FN = 'cc228_warn_once_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j, types as _types
        _o1 = mod._ENV_INGESTION_WARNED
        _o2 = mod.logger
        _warns = []
        class _L:
            def warning(self, fmt, *args):
                _warns.append([fmt, *args])
            def __getattr__(self, name):
                return lambda *a, **k: None
        mod._ENV_INGESTION_WARNED = set(fx.get('warned') or [])
        mod.logger = _L()
        try:
            mod._warn_env_ingestion_once(fx.get('provider') or '', fx.get('env_var') or '')
            return f"{_j.dumps(sorted(mod._ENV_INGESTION_WARNED))}|{_j.dumps(_warns, sort_keys=True)}"
        finally:
            mod._ENV_INGESTION_WARNED = _o1
            mod.logger = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
