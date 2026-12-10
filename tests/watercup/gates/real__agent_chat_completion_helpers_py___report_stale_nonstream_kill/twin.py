'''twin for batch137:_report_stale_nonstream_kill.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_report_stale_nonstream_kill'
    C_FN = 'cc137_report_kill_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = mod.logger
        _o2 = mod.estimate_request_context_tokens
        _captured = {}
        def _warn(fmt, *args):
            _captured['line'] = fmt % args if args else fmt
        _fake_log = _types.SimpleNamespace(warning=_warn, debug=lambda *a, **k: None)
        mod.logger = _fake_log
        mod.estimate_request_context_tokens = lambda kw: fx.get('est_tokens') or 0
        _status = []
        def _buffer(msg):
            if fx.get('buffer_raises'):
                raise RuntimeError('boom')
            _status.append(msg)
        _agent = _types.SimpleNamespace(_buffer_diagnostic_status=_buffer)
        _kw = {}
        if fx.get('model') is not None:
            _kw['model'] = fx.get('model')
        try:
            mod._report_stale_nonstream_kill(_agent, _kw, fx.get('elapsed') or 0.0, fx.get('stale_timeout') or 0.0,
                                             inline=bool(fx.get('inline')), hint=fx.get('hint'))
            return f"{_captured.get('line') or ''}|{_status[0] if _status else ''}"
        finally:
            mod.logger = _o1
            mod.estimate_request_context_tokens = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
