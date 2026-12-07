#!/usr/bin/env python3
"""Check the Android HTTP mode's saved-setting and JNI wiring."""
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
settings = (ROOT / "src/ajustes.c").read_text(encoding="utf-8")
settings_header = (ROOT / "src/ajustes.h").read_text(encoding="utf-8")
settings_screen = (ROOT / "src/ajustes_ux_tela.inc").read_text(encoding="utf-8")
defaults = (ROOT / "src/ajustes_ux_padrao.inc").read_text(encoding="utf-8")
android_bridge = (ROOT / "src/video_android.c").read_text(encoding="utf-8")

enum = re.search(r"typedef enum \{(.*?)\n\} OpcaoId;", settings, re.S)
assert enum, "OpcaoId enum missing"
enum_body = re.sub(r"//[^\n]*", "", enum.group(1))
assert re.search(r"AJ_BADGE_CHANNELS\s*,\s*AJ_HTTP_TRANSPORT\s*,\s*AJ_N", enum_body), \
    "HTTP transport must be append-only"
assert settings.count('"httpTransportLocal"') == 1, "setting key must be unique"
assert re.search(r"case AJ_HTTP_TRANSPORT\s*:", settings), "transport option must be device-local"
assert "ESC(\"Transporte HTTP\", V_HTTP_TRANSPORT, 2)" in settings
assert re.search(
    r'ROT\("HTTP downloads"\).*?OPC\(AJ_HTTP_PARALLEL\).*?'
    r'OPC\(AJ_HTTP_COUNT\).*?OPC\(AJ_HTTP_CHUNK\).*?OPC\(AJ_HTTP_TRANSPORT\)',
    settings_screen,
    re.S,
), "transport selector must live under Android HTTP settings"
assert "void ajustes_http_config(int out[4]);" in settings_header
assert re.search(r"void ajustes_http_config\(int out\[4\]\).*?out\[3\]\s*=\s*valor\[AJ_HTTP_TRANSPORT\]",
                 settings, re.S), "C config snapshot must include the saved mode"
assert 'GetStaticMethodID(env, gCls, "httpConfig", "(IIII)V")' in android_bridge
assert "httpTransportLocal" in settings
assert defaults.rstrip().endswith("0, /* HTTP transport: Legacy until explicitly selected */")

print("PASS: transport setting is append-only, device-local, default-Legacy, and JNI-wired.")
