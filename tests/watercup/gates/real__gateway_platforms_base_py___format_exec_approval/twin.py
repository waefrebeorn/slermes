'''twin for batch396:_format_exec_approval.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_format_exec_approval'
    C_FN = 'cc396_format_exec_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, 'render_exec_approval', None)
        _o2 = getattr(mod, 'ea_default_reason_text', None)
        if _o1 is not None:
            mod.render_exec_approval = lambda *a, **kw: ((fx.get('rendered') or [''])[0], None)
        if _o2 is not None:
            mod.ea_default_reason_text = lambda: ''
        _Sub = type('_Sub', (mod.BasePlatformAdapter,), {'connect': lambda self: None, 'disconnect': lambda self: None, 'get_chat_info': lambda self, cid: {}, 'send': lambda self, *a, **kw: None})
        _self = _Sub.__new__(_Sub)
        try:
            return _self._format_exec_approval(fx.get('command') or '')
        finally:
            if _o1 is not None:
                mod.render_exec_approval = _o1
            if _o2 is not None:
                mod.ea_default_reason_text = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
