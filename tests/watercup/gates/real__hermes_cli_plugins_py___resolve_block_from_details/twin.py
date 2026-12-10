'''twin for batch371:_resolve_block_from_details.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = '_resolve_block_from_details'
    C_FN = 'cc371_resolve_block_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, sys as _sys
        _details = _types.SimpleNamespace(action=fx.get('action') or '', message=fx.get('message'), rule_key=fx.get('rule_key'))
        _gate = _types.ModuleType('approval.gate')
        def _request(tool_name, message, rule_key=None):
            if fx.get('gate_raises'):
                raise RuntimeError('gate boom')
            return {'approved': bool(fx.get('gate_approved')), 'message': fx.get('gate_message')}
        _gate.request_tool_approval = _request
        _ctx = _types.ModuleType('approval.context')
        _ctx.set_current_observability_context = lambda **kw: []
        _ctx.reset_current_observability_context = lambda toks: None
        _saved = {}
        for _name, _m in (('approval.gate', _gate), ('approval.context', _ctx)):
            _saved[_name] = _sys.modules.get(_name)
            _sys.modules[_name] = _m
        try:
            _r = mod._resolve_block_from_details(_details, fx.get('tool_name') or '')
            return _r if _r is not None else 'None'
        finally:
            for _name, _m in _saved.items():
                if _m is None:
                    _sys.modules.pop(_name, None)
                else:
                    _sys.modules[_name] = _m

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
