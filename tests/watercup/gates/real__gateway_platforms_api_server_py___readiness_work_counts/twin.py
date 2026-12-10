'''twin for batch256:_readiness_work_counts.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_readiness_work_counts'
    C_FN = 'cc256_readiness_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types
        _Sub = type('Sub', (mod.APIServerAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        _obj._active_structured_run_count = lambda: int(fx.get('runs') or 0)
        _saved = {}
        def _install(name, **attrs):
            _saved[name] = _sys.modules.get(name)
            _m = _types.ModuleType(name)
            for _k, _v in attrs.items():
                setattr(_m, _k, _v)
            _sys.modules[name] = _m
            return _m
        class _Q:
            def qsize(self):
                if fx.get('proc_raises'):
                    raise RuntimeError('boom')
                return int(fx.get('qsize') or 0)
        _install('terminal_backends.process_registry', process_registry=_types.SimpleNamespace(completion_queue=_Q()))
        def _active_count():
            if fx.get('deleg_raises'):
                raise RuntimeError('boom')
            return int(fx.get('delegations') or 0)
        _install('agent.subagents.background', active_count=_active_count)
        try:
            _r = _obj._readiness_work_counts()
            return f"{_r[0]},{_r[1]},{_r[2]}"
        finally:
            for _n, _old in _saved.items():
                if _old is None:
                    _sys.modules.pop(_n, None)
                else:
                    _sys.modules[_n] = _old

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
