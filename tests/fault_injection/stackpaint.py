import sys,socket,subprocess,time,os,struct
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
TOP=0x20010000; PAT=0xA5A5A5A5
def measure(elf, lines, port=5561, mport=5562):
    dump=str(HERE / 'ram.bin')
    if os.path.exists(dump): os.remove(dump)
    p=subprocess.Popen(['qemu-system-arm','-M','lm3s6965evb','-kernel',elf,'-nographic',
        '-serial',f'tcp:127.0.0.1:{port},server,nowait','-qmp',f'tcp:127.0.0.1:{mport},server,nowait'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
    try:
        def conn(pt):
            for _ in range(100):
                try: return socket.create_connection(('127.0.0.1',pt))
                except OSError: time.sleep(0.05)
        s=conn(port); m=conn(mport); time.sleep(0.4)
        s.settimeout(0.4)
        try: s.recv(8192)
        except socket.timeout: pass
        for ln in lines:
            s.sendall((ln+'\n').encode()); time.sleep(0.15)
            s.settimeout(0.3)
            try: s.recv(8192)
            except socket.timeout: pass
        time.sleep(0.3)
        import json
        m.settimeout(2); m.recv(4096)
        m.sendall(b'{"execute":"qmp_capabilities"}\n'); time.sleep(0.2); m.recv(4096)
        m.sendall(json.dumps({"execute":"pmemsave","arguments":{"val":TOP-0x1000,"size":4096,"filename":dump}}).encode()+b'\n'); time.sleep(0.6); m.recv(4096)
        data=open(dump,'rb').read()
    finally:
        p.kill(); p.wait()
    words=struct.unpack('<%dI'%(len(data)//4),data)
    # lowest address whose word != pattern, scanning up from bottom of window
    base=TOP-len(data)
    for i,w in enumerate(words):
        if w!=PAT: return TOP-(base+4*i)
    return None
