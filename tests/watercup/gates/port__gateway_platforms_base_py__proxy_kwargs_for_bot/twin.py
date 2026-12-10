'''twin for batch232:proxy_kwargs_for_bot.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'proxy_kwargs_for_bot'
    C_FN = 'cc232_proxy_kwargs_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _o1 = getattr(mod, '_aiohttp_socks_connector', None)
        if _o1 is not None:
            mod._aiohttp_socks_connector = lambda url: fx.get('connector')
        try:
            return _j.dumps(mod.proxy_kwargs_for_bot(fx.get('proxy_url')), sort_keys=True)
        finally:
            if _o1 is not None:
                mod._aiohttp_socks_connector = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
