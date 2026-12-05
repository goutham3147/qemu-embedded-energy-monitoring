import json
from pathlib import Path
HERE = Path(__file__).resolve().parent
result_file = HERE / 'golden_reproduced.json'
if not result_file.exists():
    result_file = HERE / 'golden.json'
g = json.loads(result_file.read_text())
def has(k,i,*subs):
    r=g[k][i]; return all(s in r for s in subs)
checks=[
 ('1496 W and 1500 W are NORMAL (trip needs P > 1500 W)', has('T1_boundary',0,'NORMAL') and has('T1_boundary',1,'NORMAL','Overload time: 0 ms')),
 ('1501 W starts the timer (2000 ms, PENDING, relay ON)', has('T1_boundary',2,'PENDING','Overload time: 2000 ms','Relay: ON')),
 ('Third 2000 ms overload sample trips and latches (relay OFF)', has('T2_trip',4,'OVERLOAD TRIPPED','Relay: OFF','LATCHED')),
 ('1450 W after trip does not restore the relay', has('T2_trip',5,'Relay: OFF','LATCHED')),
 ('RESET at latest 1450 W is rejected', has('T2_trip',6,'REJECTED')),
 ('RESET at latest 1300 W is accepted and relay ON', has('T2_trip',8,'ACCEPTED') and has('T2_trip',9,'Relay: ON','Overload time: 0 ms')),
 ('RESET accepted at exactly 1400 W, rejected at 1404 W, accepted at 1398 W', has('T3_reset_1400',2,'ACCEPTED') and has('T3_reset_1400',5,'REJECTED') and has('T3_reset_1400',7,'ACCEPTED')),
 ('A sample at or below 1500 W clears the overload timer', has('T4_timer_clear',2,'Overload time: 0 ms') and has('T4_timer_clear',3,'Overload time: 2000 ms')),
 ('Trip occurs exactly when the accumulated time reaches 6000 ms (5999 + 1)', has('T5_delay_edge',0,'PENDING','5999') and has('T5_delay_edge',1,'TRIPPED')),
 ('RESET without a latch is not required', has('T6_reset_idle',0,'NOT REQUIRED')),
 ('Inputs outside 1..60000 ms / above 1000 V / above 1000 A / malformed are rejected', all('Invalid' in g['T7_validation'][i] for i in (0,1,2,3,4,5,7,9,11,12,13))),
 ('Inputs at the limits (60000 ms, 1000 V, 1000 A) are accepted', all(g['T7_validation'][i].startswith('Voltage') for i in (6,8,10))),
 ('A 48-character line is discarded as too long, 47 characters is only invalid', 'too long' in g['T7_validation'][16] and 'Invalid' in g['T7_validation'][15]),
 ('Energy is added only while the relay is ON (none on the trip record or after the latch)', has('T8_energy',1,'0.050000') and has('T8_energy',3,'TRIPPED') and g['T8_energy'][3].endswith(g['T8_energy'][2].split('Energy: ')[1]) and g['T8_energy'][4].endswith(g['T8_energy'][2].split('Energy: ')[1])),
 ('After a manual reset a new overload needs the full delay again', has('T9_after_reset',3,'Overload time: 2000 ms') and has('T9_after_reset',5,'TRIPPED')),
 ('CRLF line endings are handled', all(g['T10_crlf'][i] for i in range(4)) and has('T10_crlf',0,'NORMAL')),
]
ok=True
for n,c in checks:
    print(('PASS' if c else 'FAIL'),n); ok&=bool(c)
print('ALL SPEC CHECKS PASS' if ok else 'SOME FAIL')
