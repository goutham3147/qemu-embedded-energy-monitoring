import socket,subprocess,time,sys,os
def run(elf, lines, port=5555, extra=None, settle=0.3, per_line=3.0):
    """Start QEMU with elf, send lines, return list of responses (one per line) and qemu proc info."""
    p=subprocess.Popen(['qemu-system-arm','-M','lm3s6965evb','-kernel',elf,'-nographic','-monitor','none',
        '-serial',f'tcp:127.0.0.1:{port},server,nowait']+(extra or []),stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
    try:
        s=None
        for _ in range(100):
            try: s=socket.create_connection(('127.0.0.1',port)); break
            except OSError: time.sleep(0.05)
        if s is None: raise RuntimeError('no connect')
        s.settimeout(per_line)
        buf=b''
        def readline():
            nonlocal buf
            while b'\n' not in buf:
                try: c=s.recv(4096)
                except socket.timeout: return None
                if not c: return None
                buf+=c
            l,buf=buf.split(b'\n',1); return l.decode('latin1').strip()
        # banner: 6 lines (after leading blank)
        t0=time.time(); banner=[]
        while time.time()-t0<settle*3:
            s.settimeout(0.3)
            try:
                c=s.recv(4096)
                if not c: break
                buf+=c
            except socket.timeout: break
        buf=b''
        out=[]
        s.settimeout(per_line)
        for ln in lines:
            s.sendall((ln+'\n').encode())
            resp=[]
            r=readline()
            if r is None: out.append(None); continue
            # a trip prints two lines: OVERLOAD TRIPPED line then the status line
            resp.append(r)
            if r.startswith('OVERLOAD TRIPPED'):
                r2=readline(); resp.append(r2)
            out.append(' || '.join(x for x in resp if x))
        return out
    finally:
        p.kill(); p.wait()
