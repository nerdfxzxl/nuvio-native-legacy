#!/usr/bin/env python3
"""Compile the exact legacy preset migration and new slider value contract."""
from pathlib import Path
import subprocess, tempfile
root=Path(__file__).resolve().parents[1]
code=r'''
#include <assert.h>
#include "buffer_profile.h"
int main(void) {
  assert(NV_RAM_TARGET_STEP_MB == 5);
  assert(nv_ram_target_mb(0)==0);
  assert(nv_ram_target_mb(1)==64);
  assert(nv_ram_target_mb(2)==128);
  assert(nv_ram_target_mb(3)==256);
  assert(nv_ram_target_mb(32)==32);
  assert(nv_ram_target_mb(192)==192);
  assert(nv_ram_target_mb(512)==512);
  assert(nv_ram_target_mb(2048)==2048);
  assert(nv_ram_target_mb(999999)==2048);
  assert(nv_ram_target_mb(-1)==0);
  for(int v=0;v<=NV_RAM_TARGET_MAX_MB;v+=NV_RAM_TARGET_STEP_MB)
    assert(nv_ram_target_mb(v)==v);
  assert(nv_ram_target_step(64, 1)==65 && nv_ram_target_step(64, -1)==60);
  assert(nv_ram_target_step(2048, -1)==2045);
  for(int v=0;v<2045;v+=5) assert(nv_ram_target_step(v, 1)==v+5);
  for(int v=2045;v>=5;v-=5) assert(nv_ram_target_step(v, -1)==v-5);
  return 0;
}
'''
with tempfile.TemporaryDirectory() as td:
    exe=Path(td)/"ram-target"
    subprocess.run(["cc","-std=c11","-Wall","-Werror","-I",str(root/"src"),"-x","c","-","-lm","-o",str(exe)],input=code,text=True,check=True)
    subprocess.run([str(exe)],check=True)
s=(root/"src/ajustes.c").read_text()
assert s.count('NUM("RAM target", 0, NV_RAM_TARGET_MAX_MB, NV_RAM_TARGET_STEP_MB, " MB")')==2
assert "out[7]=nv_ram_target_mb(valor[low?AJ_BUF_LOW_RAM:AJ_BUFFER]);" in s
g=(root/"src/ajustes_ux_desenho.inc").read_text()
assert "uxEditor==1 && uxOp==op && !uxRestaurar && !uxAvisoRisco ? uxPendente" in g
assert "ajRamEstimate(uxOp==AJ_BUF_LOW_RAM" in (root/"src/ajustes_ux_ilha.inc").read_text()
s=(root/"src/streams.c").read_text()
assert s.index("cardPinVisible(k,t->cardWidth") < s.index("drawCardText(i,t->cardWidth")
print("RAM target migration, slider/profile plumbing and viewport tile pinning contracts PASS")

detail=(root/"src/detail.c").read_text()
assert "int action=actions[i],focused=" in detail
assert "txt_linha_corta(TXT_DET_BOTAO,label,255,255,255," in detail
assert "txt_desenhar_tom(line,row.x+60,row.y+(row.h-line.h)*.5f,ink,ink,ink,a)" in detail
print("Detail action snapshot and animated glyph tint contracts PASS")
