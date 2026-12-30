from pathlib import Path
p=Path('sdk/runner/cyc/hw_apu.c')
s=p.read_text()
hook='static void audio_emit(double level)\n{'
assert s.count(hook)==1
s=s.replace(hook,'#include "mix.h"\n'+hook+'\n    hds_ramp();')
expr='audio.pulse_mix[out[0] + out[1]] + audio.tnd_mix[3 * out[2] + 2 * out[3] + out[4]]'
assert s.count(expr)==2
s=s.replace(expr,'hds_mix(out)')
start=s.index('double reference = audio.pulse_mix[expected')
end=s.index(';',start)
p.write_text(s[:start]+'double reference = hds_mix(expected)'+s[end:])
