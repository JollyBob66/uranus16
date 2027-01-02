# the player (site/index.html): what is saved in it is still there the next time, also what 1.1 keeps beside the banks; and the picture at start. Run by run.sh.
import base64,http.server,threading,functools
from playwright.sync_api import sync_playwright
bad=[]; ck=lambda c,m:(print('ok  ' if c else 'FAIL',m),bad.append(m) if not c else None)
class H(http.server.SimpleHTTPRequestHandler):
    def log_message(s,*a): pass
srv=http.server.ThreadingHTTPServer(('127.0.0.1',8130),functools.partial(H,directory='site')); threading.Thread(target=srv.serve_forever,daemon=True).start()
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--autoplay-policy=no-user-gesture-required']); g=b.new_page(); g.set_default_timeout(8000); errs=[]
    g.on('pageerror',lambda e:errs.append(str(e))); g.on('console',lambda m:errs.append(m.text) if m.type=='error' and '404' not in m.text else None)
    def go(): g.goto('http://127.0.0.1:8130/index.html'); g.wait_for_function('document.querySelectorAll("#sound option").length>80'); g.wait_for_timeout(200)
    w=lambda ms=150:g.wait_for_timeout(ms)
    def press(n): e=g.locator('#btns button',has_text=n).first; e.dispatch_event('pointerdown',{'button':0}); w(80); e.dispatch_event('pointerup',{'button':0}); w(80)
    def turn(n,k): e=g.get_by_label(n,exact=True); e.focus(); [(g.keyboard.press('ArrowUp' if k>0 else 'ArrowDown'),w(40)) for _ in range(abs(k))]
    def kept():
        l=[g.evaluate('k=>localStorage.getItem("uranus16."+k)',k) for k in range(5)]; return [base64.b64decode(x) if x else b'' for x in l]
    def newest(l): s=[x for x in l[3:5] if len(x)==7944]; return max(s,key=lambda x:int.from_bytes(x[4:8],'little')) if s else None
    def wide(no,up): g.select_option('#sound',str(no-1)); w(); press('HOME'); [press('EDIT') for _ in range(2)]; turn('KNOB 4',up); press('SAVE'); press('SAVE'); w(300)     # PULSE WIDTH, PWM 2
    go(); ck(not any(kept()),'(inget sparat från början)')
    wide(3,2); a=kept(); s=newest(a); r=lambda s,no:s[8+31*(no-1):8+31*no]; ck(len(a[1])==7940 and s is not None,'SAVE i spelaren: ljudet och dess nya värden sparas i webbläsaren (%s)'%[len(x) for x in a])
    ck(s and any(r(s,3)[:2]) and r(s,3)[3]==2,'rätt värde på rätt plats: %s'%(s and list(r(s,3)[2:6])))
    go(); g.keyboard.down('a'); w(600); g.keyboard.up('a'); wide(4,1); c=kept(); t=newest(c)     # (with the sound on: the synth now runs in the audio thread)
    ck(t!=s and int.from_bytes(t[4:8],'little')==int.from_bytes(s[4:8],'little')+1 and r(t,3)==r(s,3) and r(t,4)[3]==1,'efter en omladdning, med ljudet på: det förra finns kvar och ett till sparas')
    # the picture at start: behind the button, a little while after it, and gone at a touch
    P=lambda:g.locator('#splash').is_visible(); go(); w(2500); ck(P() and g.evaluate('document.getElementById("splash").naturalWidth')==240 and g.locator('#power').is_visible(),'startbilden ligger kvar tills man startar')
    g.click('#power'); g.wait_for_selector('#power',state='hidden'); w(700); ck(P(),'och en stund till'); w(2000); ck(not P(),'sedan syns skärmen')
    go(); g.click('#power'); g.wait_for_selector('#power',state='hidden'); g.evaluate('document.activeElement.blur()'); g.keyboard.down('a'); w(50); ck(not P(),'en tangent: borta direkt'); g.keyboard.up('a')
    go(); turn('KNOB 1',1); ck(not P(),'en ratt före starten: borta också'); go(); g.select_option('#sound','4'); w(50); ck(not P(),'ett valt ljud likaså')
    g.click('#reset'); ck(not any(kept()),'rensa tar bort allt'); ck(not errs,'inga fel på sidan %s'%errs[:3])
    b.close()
print("KLART" if not bad else "FEL: %s"%bad)
