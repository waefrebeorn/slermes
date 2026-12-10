'''twin for batch195:_kill_and_wait.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_kill_and_wait'
    C_FN = 'cc195_kill_and_wait_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, json as _j, subprocess as _sp
        _calls = []
        _waits = [0]
        class _Proc:
            def terminate(self):
                _calls.append('terminate')
                if fx.get('term_raises'):
                    raise OSError('gone')
            def wait(self, timeout=None):
                _calls.append(f'wait:{timeout}')
                _waits[0] += 1
                _which = 'wait1' if _waits[0] == 1 else 'wait2'
                if fx.get(_which) == 'timeout':
                    raise _sp.TimeoutExpired(cmd='x', timeout=timeout)
                return 0
            def kill(self):
                _calls.append('kill')
                if fx.get('kill_raises'):
                    raise OSError('gone')
        mod._kill_and_wait(_Proc(), grace_seconds=int(fx.get('grace') or 2))
        return _j.dumps(_calls, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
