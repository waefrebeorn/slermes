'''twin for batch287:_handle_fast_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_fast_command'
    C_FN = 'cc287_fast_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        def _t(k, **kw):
            if kw:
                return k + '|' + ','.join(f"{a}={b}" for a, b in kw.items())
            return k
        _o = {}
        for _nm, _fn in [('_command_arg', None), ('_t', _t), ('_dim_line', lambda s: f"DIM({s})"), ('_accent_line', lambda s: f"ACC({s})")]:
            _o[_nm] = getattr(mod, _nm, None)
            if _o[_nm] is not None or _nm == '_t':
                setattr(mod, _nm, _fn if _fn is not None else (lambda cmd, lower=False: ((cmd or '').strip().split()[1] if len((cmd or '').strip().split()) > 1 else '').lower() if lower else ((cmd or '').strip().split()[1] if len((cmd or '').strip().split()) > 1 else '')))
        _calls = []
        def _cp(*a):
            _calls.append(['cp'] + list(a))
        _o['_cp'] = getattr(mod, '_cp', None)
        if _o['_cp'] is not None:
            mod._cp = _cp
        import types as _types, json as _j
        def _probe(modname, fnname, default, *args):
            if fnname.endswith('anthropic_fast_model'):
                return fx.get('anthropic')
            if fnname.endswith('ultrafast_offered_for'):
                return bool(fx.get('ultrafast_offered'))
            return default
        _o['_probe'] = getattr(mod, '_probe', None)
        if _o['_probe'] is not None:
            mod._probe = _probe
        _o['_retire_agent'] = getattr(mod, '_retire_agent', None)
        if _o['_retire_agent'] is not None:
            mod._retire_agent = lambda s: _calls.append(['retire_agent'])
        _o['_save'] = getattr(mod, '_save', None)
        def _save(key, val):
            _calls.append(['save', key, val])
            return bool(fx.get('saved'))
        if _o['_save'] is not None:
            mod._save = _save
        def _split(raw):
            toks = (raw or '').split()
            g = '--global' in toks
            rest = [t for t in toks if t != '--global']
            return (rest[0] if rest else ''), g
        _o['_split_scope_flags'] = getattr(mod, '_split_scope_flags', None)
        if _o['_split_scope_flags'] is not None:
            mod._split_scope_flags = _split
        class _Self:
            def __init__(self):
                self.agent = _types.SimpleNamespace(model=fx.get('model'))
                self.model = fx.get('model')
                self.service_tier = None
            def _fast_command_available(self):
                return bool(fx.get('available'))
        _self = _Self()
        try:
            getattr(mod.CLICommandsMixin, '_handle_fast_command')(_self, fx.get('cmd') or '')
            _tier = _self.service_tier if _self.service_tier is not None else 'None'
            return f"{_tier}|{_j.dumps(_calls)}"
        finally:
            for _nm in ('_command_arg', '_t', '_dim_line', '_accent_line', '_cp'):
                if _o.get(_nm) is not None:
                    setattr(mod, _nm, _o[_nm])
            for _nm in ('_probe', '_retire_agent', '_save', '_split_scope_flags'):
                if _o.get(_nm) is not None:
                    setattr(mod, _nm, _o[_nm])

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
