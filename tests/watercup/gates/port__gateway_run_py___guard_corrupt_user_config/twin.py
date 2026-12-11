'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='_guard_corrupt_user_config'
    C_FN='cc995_guard_corrupt_user_config_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import hermes_cli.config as _cfg
        _old=_cfg.require_parseable_user_config
        _cfg.require_parseable_user_config=lambda: None
        try:
            _r=mod._guard_corrupt_user_config()
            return str(_r)
        finally:
            _cfg.require_parseable_user_config=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
