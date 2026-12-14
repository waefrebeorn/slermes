'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_shutdown.py'
    PY_FN='_wait_for_oneshot_background_completions'
    C_FN='cc785_wait_for_oneshot_background_completions_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        mod._wait_for_oneshot_background_completions(_types.SimpleNamespace(_quiet_notify_linger_done=True))
        return 'done'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
