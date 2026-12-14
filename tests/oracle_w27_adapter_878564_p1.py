#!/usr/bin/env python3
import os as _qos, sys as _qsys
_qsys.path.insert(0, _qos.path.dirname(_qos.path.abspath(__file__)))
from quarry_paths import quarry_stub as _quarry_stub
#!/usr/bin/env python3
"""Differential oracle for plugins/platforms/photon/adapter.py (gate w27_adapter_878564_p1).

The live adapter module is imported by file path with its heavy import chain
stubbed *at the seam*: `gateway.platforms.helpers` is the REAL helper module
(loaded by path, so `strip_markdown` and the mention compiler are live), while
platform config/base/event/_shared, `hermes_constants` and the photon
`auth`/`sidecar_paths` siblings are minimal stand-ins that only expose what the
module body touches at import time.

Gate 1 compares the TEXT decisions only: markdown stripping (both link modes),
`format_message`, `_sidecar_payload_text`, `_url_only_candidate`,
`_richlink_candidate` and `_format_richlink_content`.

Seams fed from the fixture:
  * `markdown_env` → the PHOTON_MARKDOWN env value `_get_scoped_secret` answers
    (null/absent → the module default "true").
"""
import importlib.util
import json
import sys
import types
from enum import Enum
from pathlib import Path
import quarry_paths as _qp_pre
_qp_pre.ensure_packages()
import importlib as _il_pre
# Pre-import the real modules these stubs must mirror, BEFORE the oracle replaces their parents:
# a quarry_stub created after `plugins` is stubbed cannot import the real file, and the copy silently
# comes back empty (F30, third variant).
for _m_pre in ("plugins.platforms.photon.sidecar_paths",):
    try:
        _il_pre.import_module(_m_pre)
    except Exception:
        pass


sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

REPO = Path(__file__).resolve().parent.parent
QUARRY = REPO.parent / "hermes-agent"
GATE = "w27_adapter_878564_p1"

ENV: dict = {}


def _install_stubs() -> None:
    for pkg in ("plugins", "plugins.platforms", "plugins.platforms.photon",
                "gateway", "gateway.platforms", "gateway.outbound"):
        m = _quarry_stub(pkg)
        m.__path__ = []
        sys.modules[pkg] = m

    utils = _quarry_stub("utils")  # real attrs (publish_new_file) then the seams below

    utils.atomic_json_write = lambda *a, **k: None
    sys.modules["utils"] = utils

    class MessageType(Enum):
        TEXT = "text"
        LOCATION = "location"
        PHOTO = "photo"
        VIDEO = "video"
        AUDIO = "audio"
        VOICE = "voice"
        DOCUMENT = "document"
        STICKER = "sticker"
        COMMAND = "command"

    ev = _quarry_stub("gateway.platforms.event")
    ev.MessageType = MessageType

    class MessageEvent:  # noqa: D401 - stand-in
        def __init__(self, **kw):
            self.__dict__.update(kw)

    ev.MessageEvent = MessageEvent
    sys.modules["gateway.platforms.event"] = ev

    class SendResult:
        def __init__(self, success=False, message_id=None, error=None,
                     raw_response=None, retryable=False):
            self.success = success
            self.message_id = message_id
            self.error = error
            self.raw_response = raw_response
            self.retryable = retryable

    base = _quarry_stub("gateway.platforms.base")

    class BasePlatformAdapter:
        def __init__(self, config=None, platform=None):
            self.config = config
            self.platform = platform

        @staticmethod
        def _is_retryable_error(error):
            return bool(ENV.get("BASE_RETRYABLE"))

        @staticmethod
        def validate_media_delivery_path(p):
            return str(p) if p else None

    base.BasePlatformAdapter = BasePlatformAdapter
    base.SendResult = SendResult
    sys.modules["gateway.platforms.base"] = base

    shared = _quarry_stub("gateway.platforms._shared")
    shared.coerce_port = lambda v, d: d
    shared.extra_or_secret = lambda extra, k, e, d="", **kw: ENV.get(e, d)
    shared.get_scoped_secret = lambda k, d=None, **kw: ENV.get(k, d)
    shared.seed_extra_from_env = lambda *a, **k: {}
    shared.send_error = lambda msg, **k: {"error": str(msg)}
    sys.modules["gateway.platforms._shared"] = shared

    st = _quarry_stub("gateway.platforms.send_targets")
    st.regex_stripped_parser = lambda r: (
        lambda ref: (ref.strip(), None) if r.fullmatch(ref) else None)
    sys.modules["gateway.platforms.send_targets"] = st

    cfg = _quarry_stub("gateway.config")

    class Platform:
        def __init__(self, n):
            self.value = n

    class PlatformConfig:
        pass

    cfg.Platform = Platform
    cfg.PlatformConfig = PlatformConfig
    sys.modules["gateway.config"] = cfg

    hc = _quarry_stub("hermes_constants")
    hc.find_node_executable = lambda n: None
    hc.with_hermes_node_path = lambda: {}
    sys.modules["hermes_constants"] = hc

    auth = _quarry_stub("plugins.platforms.photon.auth")
    auth.load_project_credentials = lambda: (None, None)
    sys.modules["plugins.platforms.photon.auth"] = auth

    sp = _quarry_stub("plugins.platforms.photon.sidecar_paths")
    sp._NPM_ERROR_LOG_MAX_CHARS = 4000
    sp._lock_newer_than_install = lambda *a, **k: False
    sp._npm_error_log = lambda *a, **k: None
    sp._sidecar_dir = lambda *a, **k: None
    sp.dir_writable = lambda *a, **k: False
    sys.modules["plugins.platforms.photon.sidecar_paths"] = sp

    gst = _quarry_stub("gateway.status")
    gst._pid_exists = lambda p: False
    sys.modules["gateway.status"] = gst

    rss = _quarry_stub("gateway.rich_sent_store")
    rss.record_async = lambda *a, **k: None
    rss.lookup = lambda *a, **k: None
    sys.modules["gateway.rich_sent_store"] = rss

    pm = _quarry_stub("pm")
    pm.lazy_installs_allowed = lambda: False
    sys.modules["pm"] = pm


def _load(name: str, path: Path):
    spec = importlib.util.spec_from_file_location(name, str(path))
    mod = importlib.util.module_from_spec(spec)
    sys.modules[name] = mod
    spec.loader.exec_module(mod)
    return mod


_install_stubs()
helpers = _load("gateway.platforms.helpers", QUARRY / "gateway" / "platforms" / "helpers.py")
live = _load("plugins.platforms.photon.adapter",
             QUARRY / "plugins" / "platforms" / "photon" / "adapter.py")

WANTED = {"strip_markdown", "format_message", "sidecar_payload_text",
          "url_only_candidate", "richlink_candidate", "format_richlink_content"}

ADAPTER = live.PhotonAdapter


def _bare():
    return ADAPTER.__new__(ADAPTER)


def _md_env(req):
    ENV.pop("PHOTON_MARKDOWN", None)
    if req.get("markdown_env") is not None:
        ENV["PHOTON_MARKDOWN"] = req["markdown_env"]


def expected(r):
    f = r.get("func")
    _md_env(r)
    if f == "strip_markdown":
        text = r.get("text")
        return live.strip_markdown(text if text is not None else "",
                                   keep_link_targets=bool(r.get("keep_link_targets")))
    if f == "format_message":
        return _bare().format_message(r.get("content") or "")
    if f == "sidecar_payload_text":
        return live._sidecar_payload_text(r.get("text") or "", bool(r.get("send_markdown")))
    if f == "url_only_candidate":
        return live._url_only_candidate(r.get("text") or "")
    if f == "richlink_candidate":
        return live._richlink_candidate(r.get("text") or "")
    if f == "format_richlink_content":
        return live._format_richlink_content(r.get("content") or {})
    raise AssertionError("unknown func %r" % (f,))


def main():
    cases = mism = 0
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            r = json.loads(line)
        except ValueError:
            continue
        if not isinstance(r, dict) or r.get("func") not in WANTED:
            continue
        cases += 1
        try:
            py = expected(r)
        except Exception as exc:  # noqa: BLE001
            mism += 1
            print("MISMATCH %s case=%r live-error=%r"
                  % (r.get("func"), r.get("case"), exc), file=sys.stderr)
            continue
        got = r.get("out")
        if py != got:
            mism += 1
            print("MISMATCH %s case=%r py=%r c=%r"
                  % (r.get("func"), r.get("case"), py, got), file=sys.stderr)
    if cases == 0:
        print("VACUOUS %s: 0 cases reached the oracle (empty fixture, or the harness "
              "produced no parseable lines)" % GATE, file=sys.stderr)
        sys.exit(2)
    if cases < 10:
        print("VACUOUS %s: only %d cases ran (< 10); a gate needs real coverage"
              % (GATE, cases), file=sys.stderr)
        sys.exit(2)
    print("ORACLE %s: %d cases, %d mismatches" % (GATE, cases, mism))
    sys.exit(1 if mism else 0)


if __name__ == "__main__":
    main()
