'''twin for batch247:_resolve_deferred_platform_cli_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_resolve_deferred_platform_cli_command'
    C_FN = 'cc247_deferred_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import logging as _logging, json as _j
        import gateway.platform_registry as _pr
        _reg = getattr(_pr, 'platform_registry', None)
        _o1 = getattr(_reg, 'get', None) if _reg is not None else None
        def _get(name):
            if fx.get('get_raises'):
                raise RuntimeError('boom')
            return None
        if _reg is not None:
            _reg.get = _get
        _logs = []
        class _L:
            def debug(self, fmt, *a):
                _logs.append([fmt, *[str(x) for x in a]])
            def __getattr__(self, name):
                return lambda *a, **k: None
        _o2 = _logging.getLogger
        _logging.getLogger = lambda name=None: _L()
        try:
            mod._resolve_deferred_platform_cli_command(fx.get('command_name'))
            return _j.dumps(_logs, sort_keys=True)
        finally:
            if _reg is not None and _o1 is not None:
                _reg.get = _o1
            _logging.getLogger = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
