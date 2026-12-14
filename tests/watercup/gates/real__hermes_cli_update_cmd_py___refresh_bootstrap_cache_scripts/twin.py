'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_windows.py'
    PY_FN='_refresh_bootstrap_cache_scripts'
    C_FN='cc802_refresh_bootstrap_cache_scripts_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, pathlib as _pl
        _oldm=mod._m; mod._m=lambda: _types.SimpleNamespace(get_hermes_home=lambda: _pl.Path('C:/nonexistent-hermes-home-b802'))
        try:
            mod._refresh_bootstrap_cache_scripts()
            return 'done'
        finally: mod._m=_oldm

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
