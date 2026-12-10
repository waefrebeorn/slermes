'''twin for batch216:_spawn.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = '_spawn'
    C_FN = 'cc216_spawn_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, json as _j, subprocess as _sp, time as _time
        import tools.context as _ctx
        import agent.secret_scope as _sec
        import terminal_backends.local as _tbl
        _o1 = mod.split_command_line
        _o2 = _ctx.host_feature_refusal
        _o3 = _sp.Popen
        _o4 = _time.monotonic
        _o5 = _sec.is_multiplex_active
        _o6 = _tbl.build_subprocess_env
        _o7 = mod._POPEN_ERRORS
        _o8 = getattr(mod, '_NOT_DIRECTLY_EXECUTABLE', '')
        def _split(cmd):
            if fx.get('split_raises'):
                raise ValueError(fx.get('split_error') or 'bad quoting')
            return _copy.deepcopy(fx.get('argv'))
        mod.split_command_line = _split
        _ctx.host_feature_refusal = lambda feat, label: _copy.deepcopy(fx.get('refusal'))
        _sec.is_multiplex_active = lambda: False
        _tbl.build_subprocess_env = lambda scrub_secrets=False: {}
        mod._POPEN_ERRORS = []
        try:
            mod._NOT_DIRECTLY_EXECUTABLE = fx.get('not_exec_msg') or ''
        except Exception:
            pass
        _times = iter([float(fx.get('now1') or 0), float(fx.get('now2') or 0)])
        _time.monotonic = lambda: next(_times, float(fx.get('now2') or 0))
        class _Proc:
            returncode = fx.get('returncode')
            def communicate(self, input=None, timeout=None):
                _oc = fx.get('comm_outcome') or 'ok'
                if _oc == 'timeout':
                    raise _sp.TimeoutExpired(cmd='hook', timeout=timeout)
                if _oc == 'error':
                    raise RuntimeError(fx.get('comm_error_str') or 'boom')
                return fx.get('stdout') or '', fx.get('stderr') or ''
        def _popen(argv, **kw):
            if fx.get('popen_raises'):
                _e = OSError(fx.get('popen_error_str') or 'spawn failed')
                if fx.get('winerror') is not None:
                    _e.winerror = fx['winerror']
                raise _e
            return _Proc()
        _sp.Popen = _popen
        _o9 = getattr(mod, 'kill_process_tree', None)
        if _o9 is not None:
            mod.kill_process_tree = lambda proc: None
        _spec = _types.SimpleNamespace(command=fx.get('command') or '', timeout=_copy.deepcopy(fx.get('timeout_s') if 'timeout_s' in fx else 30))
        try:
            _r = mod._spawn(_spec, fx.get('stdin_json') or '')
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod.split_command_line = _o1
            _ctx.host_feature_refusal = _o2
            _sp.Popen = _o3
            _time.monotonic = _o4
            _sec.is_multiplex_active = _o5
            _tbl.build_subprocess_env = _o6
            mod._POPEN_ERRORS = _o7
            if _o9 is not None:
                mod.kill_process_tree = _o9

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
