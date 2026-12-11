'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='_arm_exit_watchdog_on_shutdown_signal'
    C_FN='cc777_arm_exit_watchdog_on_shutdown_signal_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._arm_exit_watchdog_on_shutdown_signal.__globals__
        _old=_g.get('_signal_watchdog_armed')
        _g['_signal_watchdog_armed']=True
        try:
            mod._arm_exit_watchdog_on_shutdown_signal()
            return 'done'
        finally: _g['_signal_watchdog_armed']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
