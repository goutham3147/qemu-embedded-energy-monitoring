import sys
import json
import subprocess
import os
import concurrent.futures as cf
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
FW = ROOT / "firmware"
W = str(HERE) + os.sep

sys.path.insert(0, str(HERE))
import suite

src = (FW / "main.c").read_text()

# (id, description, old, new, nth occurrence (0-based))
M=[
('M01','Overload test power > 1500 changed to >=','if (power > OVERLOAD_LIMIT)\n                        {','if (power >= OVERLOAD_LIMIT)\n                        {',0),
('M02','Status text test power > 1500 changed to >=','else if (power > OVERLOAD_LIMIT)\n                    {\n                        uart_send_string("Relay: ON | Status: OVERLOAD PENDING");','else if (power >= OVERLOAD_LIMIT)\n                    {\n                        uart_send_string("Relay: ON | Status: OVERLOAD PENDING");',0),
('M03','Overload limit 1500 W changed to 1600 W','#define OVERLOAD_LIMIT 1500U','#define OVERLOAD_LIMIT 1600U',0),
('M04','Overload delay 6000 ms changed to 5000 ms','#define OVERLOAD_DELAY_MS 6000U','#define OVERLOAD_DELAY_MS 5000U',0),
('M05','Reset limit 1400 W changed to 1450 W','#define RESET_LIMIT 1400U','#define RESET_LIMIT 1450U',0),
('M06','Reset condition <= 1400 W changed to < 1400 W','latest_power <= RESET_LIMIT','latest_power < RESET_LIMIT',0),
('M07','Timer not cleared when power returns to normal','else\n                        {\n                            overload_elapsed_ms = 0;\n                            relay_on = 1;\n                        }','else\n                        {\n                            relay_on = 1;\n                        }',0),
('M08','Delay comparison elapsed >= remaining changed to >','if (elapsed_ms >=\n                                    OVERLOAD_DELAY_MS - overload_elapsed_ms)','if (elapsed_ms >\n                                    OVERLOAD_DELAY_MS - overload_elapsed_ms)',0),
('M09','Trip comparison timer >= delay changed to >','if (overload_elapsed_ms >= OVERLOAD_DELAY_MS)\n                            {\n                                protection_latched = 1;','if (overload_elapsed_ms > OVERLOAD_DELAY_MS)\n                            {\n                                protection_latched = 1;',0),
('M10','Trip does not set the latch flag','protection_latched = 1;\n                                relay_on = 0;','relay_on = 0;',0),
('M11','Energy accumulated regardless of relay state','if (relay_on)\n                    {\n                        energy_wms','if (1)\n                    {\n                        energy_wms',0),
('M12','Manual reset does not clear the overload timer','protection_latched = 0;\n                    relay_on = 1;\n                    overload_elapsed_ms = 0;','protection_latched = 0;\n                    relay_on = 1;',0),
('M13','Manual reset does not switch the relay back ON','protection_latched = 0;\n                    relay_on = 1;\n                    overload_elapsed_ms = 0;','protection_latched = 0;\n                    overload_elapsed_ms = 0;',0),
('M14','Maximum interval 60000 ms changed to 600000 ms','elapsed_ms <= 60000U','elapsed_ms <= 600000U',0),
('M15','Maximum voltage 1000 V changed to 1001 V','voltage <= 1000U','voltage <= 1001U',0),
('M16','Maximum current 1000 A changed to 999 A','current <= 1000U','current <= 999U',0),
('M17','Minimum interval > 0 changed to >= 0','elapsed_ms > 0U','elapsed_ms >= 0U',0),
('M18','Reset accepted without checking the latch','if (protection_latched &&\n                    have_valid_sample &&\n                    latest_power <= RESET_LIMIT)','if (have_valid_sample &&\n                    latest_power <= RESET_LIMIT)',0),
('M19','Reset does not require a valid sample','if (protection_latched &&\n                    have_valid_sample &&\n                    latest_power <= RESET_LIMIT)','if (protection_latched &&\n                    latest_power <= RESET_LIMIT)',0),
('M20','Input buffer size 48 changed to 64','#define BUFFER_SIZE 48','#define BUFFER_SIZE 64',0),
('M21','Latch not checked: overload logic runs while latched','if (!protection_latched)\n                    {\n                        if (power > OVERLOAD_LIMIT)','if (1)\n                    {\n                        if (power > OVERLOAD_LIMIT)',0),
('M22','Energy rounding offset 1800 removed','(energy + 1800ULL) / 3600ULL','(energy) / 3600ULL',0),
]
def build(mid,old,new,nth):
    idx=-1;pos=0
    for _ in range(nth+1):
        idx=src.find(old,pos);
        if idx<0: raise RuntimeError(mid+' pattern not found')
        pos=idx+1
    assert src.count(old)>=1
    if nth==0 and src.count(old)!=1: raise RuntimeError(f'{mid} not unique ({src.count(old)})')
    m=src[:idx]+new+src[idx+len(old):]
    d=W+'mutants_work/'+mid; os.makedirs(d,exist_ok=True)
    open(d+'/main.c','w').write(m)
    r=subprocess.run(['arm-none-eabi-gcc','-mcpu=cortex-m3','-mthumb','-O2','-g','-ffreestanding','-fno-builtin','-nostdlib','-T',str(FW/'linker.ld'),str(FW/'startup.s'),d+'/main.c','-Wl,--build-id=none','-lgcc','-o',d+'/energy.elf'],capture_output=True,text=True)
    return d+'/energy.elf', r.returncode==0, r.stderr[-300:]
def job(args):
    k,(mid,desc,old,new,nth)=args
    elf,ok,err=build(mid,old,new,nth)
    if not ok: return mid,desc,'BUILD_FAIL',err,None
    res=suite.run_suite(elf,7000+k*40)
    golden_path = HERE / 'golden_reproduced.json'
    if not golden_path.exists():
        golden_path = HERE / 'golden.json'
    g = json.loads(golden_path.read_text())
    diff=[t for t in g if res[t]!=g[t]]
    return mid,desc,('KILLED' if diff else 'SURVIVED'),diff,None
if __name__=='__main__':
    with cf.ThreadPoolExecutor(6) as ex:
        out=list(ex.map(job,list(enumerate(M))))
    json.dump(out,open(W+'mutation_results_reproduced.json','w'),indent=1)
    for o in out: print(o[0],o[2],o[1],'|',o[3] if o[2]!='BUILD_FAIL' else o[3])
    k=sum(1 for o in out if o[2]=='KILLED'); print('killed',k,'of',len(out))
