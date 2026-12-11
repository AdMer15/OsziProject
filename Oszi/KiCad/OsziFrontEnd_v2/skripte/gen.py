import re, uuid, sys
LIB='/usr/share/kicad/symbols'
NUC='/home/claude/admer15/osziproject/Oszi/KiCad/OsziFrontEnd/LibaryOszi/NUCLEO-L432KC.kicad_sym'

def grab_text(path,name):
    s=open(path).read()
    i=s.find(f'(symbol "{name}"')
    assert i>=0,(path,name)
    d=0
    for j in range(i,len(s)):
        if s[j]=='(':d+=1
        elif s[j]==')':
            d-=1
            if d==0: return s[i:j+1]

def libsym(lib,name):
    path=NUC if lib=='LibaryOszi' else f'{LIB}/{lib}.kicad_sym'
    t=grab_text(path,name)
    m=re.match(r'\(symbol "[^"]+" \(extends "([^"]+)"\)',t)
    if m:
        base=grab_text(path,m.group(1))
        # take properties from derived, body from base
        props=re.findall(r'\(property "[^"]+".*?\n\s*\)\s*\)',t,re.S)
        body=base
        body=body.replace(f'"{m.group(1)}_', f'"{name}_')
        body=re.sub(r'^\(symbol "[^"]+"', f'(symbol "{name}"', body)
        # replace Value property
        body=re.sub(r'\(property "Value" "[^"]*"', f'(property "Value" "{name}"', body,1)
        t=body
    full=f'{lib}:{name}'
    t=re.sub(r'^\(symbol "[^"]+"', f'(symbol "{full}"', t)
    return t

def pins(symtext,unit):
    out=[]
    for sub in re.finditer(r'\(symbol "[^"]*_(\d+)_(\d+)"',symtext):
        u=int(sub.group(1))
        if u not in (0,unit): continue
        # extract subsymbol
        i=sub.start(); d=0
        for j in range(i,len(symtext)):
            if symtext[j]=='(':d+=1
            elif symtext[j]==')':
                d-=1
                if d==0: break
        st=symtext[i:j+1]
        for m in re.finditer(r'\(pin (\w+) (\w+) \(at ([-\d.]+) ([-\d.]+)(?: ([\d.]+))?\) \(length [\d.]+\)(?: hide)?\s*\(name "([^"]*)".*?\(number "([^"]*)"',st,re.S):
            out.append(dict(type=m.group(1),x=float(m.group(3)),y=float(m.group(4)),a=float(m.group(5) or 0),name=m.group(6),num=m.group(7)))
    return out

U=lambda: str(uuid.uuid4())
lib_cache={}
items=[]
parts=[]
PROJECT='OsziFrontEnd_v2'

def place(ref,lib,name,value,x,y,conn,unit=1,fp='',rot=0,show_val=True):
    key=f'{lib}:{name}'
    if key not in lib_cache: lib_cache[key]=libsym(lib,name)
    st=lib_cache[key]
    ps=pins(st,unit)
    found=set()
    for p in ps:
        px,py=p['x'],p['y']
        # rotation (schematic CCW visual); lib y up
        import math
        r=math.radians(rot)
        rx=px*math.cos(r)-py*math.sin(r); ry=px*math.sin(r)+py*math.cos(r)
        X=round(x+rx,2); Y=round(y-ry,2)
        ang=(p['a']+rot)%360
        net=conn.get(p['num'],conn.get(p['name']))
        found.add(p['num'])
        if net is None:
            raise SystemExit(f'{ref} pin {p["num"]}/{p["name"]} unassigned')
        if net=='NC':
            items.append(f'(no_connect (at {X} {Y}) (uuid {U()}))')
        else:
            la={0:180,180:0,90:270,270:90}[round(ang)]
            just='right' if la in (180,270) else 'left'
            items.append(f'(label "{net}" (at {X} {Y} {la}) (fields_autoplaced) (effects (font (size 1.27 1.27)) (justify {just} bottom)) (uuid {U()}))')
    allp=[q for u in range(0,10) for q in pins(st,u)]
    extra=set(conn)-{q['num'] for q in allp}-{q['name'] for q in allp}
    if extra: raise SystemExit(f'{ref}: unknown pins {extra}')
    pinl=' '.join(f'(pin "{p["num"]}" (uuid {U()}))' for p in ps)
    hidev='' if show_val else ' hide'
    parts.append(f'''(symbol (lib_id "{key}") (at {x} {y} {rot}) (unit {unit}) (in_bom yes) (on_board yes) (dnp no) (uuid {U()})
  (property "Reference" "{ref}" (at {x+3} {y-6} 0) (effects (font (size 1.27 1.27)) (justify left)))
  (property "Value" "{value}" (at {x+3} {y+6} 0) (effects (font (size 1.27 1.27)) (justify left){hidev}))
  (property "Footprint" "{fp}" (at {x} {y} 0) (effects (font (size 1.27 1.27)) hide))
  (property "Datasheet" "" (at {x} {y} 0) (effects (font (size 1.27 1.27)) hide))
  {pinl}
  (instances (project "{PROJECT}" (path "/{ROOT}" (reference "{ref}") (unit {unit}))))
)''')

def text(s,x,y,size=1.8):
    s=s.replace('"','\\"').replace(chr(10),'\\n')
    items.append(f'(text "{s}" (at {x} {y} 0) (effects (font (size {size} {size}) bold) (justify left bottom)) (uuid {U()}))')
def note(s,x,y):
    s=s.replace('"','\\"').replace(chr(10),'\\n')
    items.append(f'(text "{s}" (at {x} {y} 0) (effects (font (size 1.27 1.27)) (justify left top)) (uuid {U()}))')

ROOT=U()
FP_R='Resistor_SMD:R_0603_1608Metric'; FP_C='Capacitor_SMD:C_0603_1608Metric'
FP_C08='Capacitor_SMD:C_0805_2012Metric'
R=lambda ref,val,x,y,a,b,fp=FP_R: place(ref,'Device','R',val,x,y,{'1':a,'2':b},fp=fp)
C=lambda ref,val,x,y,a,b,fp=FP_C: place(ref,'Device','C',val,x,y,{'1':a,'2':b},fp=fp)
PF=lambda ref,x,y,net: place(ref,'power','PWR_FLAG','PWR_FLAG',x,y,{'1':net},show_val=False)

# ---------------- Versorgung ----------------
text('Versorgung: USB-C 5 V -> Nucleo +5V, Nucleo-LDO liefert 3,3 V fuer alles',20,22)
place('J1','Connector','USB_C_Receptacle_PowerOnly_6P','USB-C (nur Strom)',35,50,
      {'A9':'VBUS_IN','B9':'VBUS_IN','A12':'GND','B12':'GND','A5':'CC1','B5':'CC2','S1':'GND'},
      fp='L432KC:SAMESKY_UJC-H-G-SMT-2-P6-TR')
R('R1','5k1',70,45,'CC1','GND'); R('R2','5k1',80,45,'CC2','GND')
place('F1','Device','Polyfuse','500 mA',95,45,{'1':'VBUS_IN','2':'VBUS_F'},fp='Fuse:Fuse_1206_3216Metric')
place('D1','Device','D_Schottky','B5819W',110,45,{'1':'+5V','2':'VBUS_F'},fp='Diode_SMD:D_SOD-123')
C('C1','10u',125,45,'+5V','GND',FP_C08)
C('C2','10u',140,45,'+3V3','GND',FP_C08); C('C3','100n',150,45,'+3V3','GND')
place('FB1','Device','FerriteBead_Small','600R@100MHz',165,45,{'1':'+3V3','2':'+3V3A'},fp='Inductor_SMD:L_0603_1608Metric')
C('C4','10u',180,45,'+3V3A','GND',FP_C08); C('C5','100n',190,45,'+3V3A','GND')
PF('#FLG01',70,62,'GND'); PF('#FLG02',85,62,'+5V'); PF('#FLG03',100,62,'+3V3'); PF('#FLG04',115,62,'+3V3A')
note('D1 verhindert Rueckspeisung, wenn zusaetzlich das Nucleo-USB steckt.\nNucleo: SB9 entfernen (sonst haelt der unversorgte ST-LINK NRST fest).\nReihenfolge beim Debuggen: erst USB-C, dann Nucleo-USB.\nCC1/CC2 je 5,1k nach GND = 5 V von jedem USB-C-Netzteil.',20,70)

# ---------------- Nucleo ----------------
text('Nucleo-L432KC (unveraendert)',215,22)
nuc={'PA9':'ENC_B','PA10':'BTN_MODE','NRST_CN3':'NC','GND_CN3':'GND','PA12':'CH2_GB','PB0':'DISP_CS','PB7':'CH1_GB','PB6':'CH1_GA',
     'PB1':'DISP_DC','PC14':'NC','PC15':'NC','PA8':'ENC_A','PA11':'BTN_CH','PB5':'BTN_RUN','PB4':'DISP_RST',
     'VIN':'NC','GND_CN4':'GND','NRST_CN4':'NC','+5V':'+5V','PA2':'NC','PA7':'DISP_MOSI','PA6':'DISP_MISO','PA5':'DISP_SCK',
     'PA4':'ENC_SW','PA3':'CH2_GA','PA1':'CH2_ADC','PA0':'CH1_ADC','AREF':'NC','+3V3':'+3V3','PB3':'NC'}
place('U1','LibaryOszi','NUCLEO-L432KC','NUCLEO-L432KC',240,55,nuc,unit=1,fp='L432KC:MODULE_NUCLEO-L432KC')
place('U1','LibaryOszi','NUCLEO-L432KC','NUCLEO-L432KC',240,100,nuc,unit=2,fp='L432KC:MODULE_NUCLEO-L432KC')
note('PA2 = VCP_TX (UART ueber ST-LINK), PA15 = VCP_RX (nicht am Header)\nPB3 = LED LD3 auf dem Nucleo',255,122)

# ---------------- Display ----------------
text('Display MSP2807 (Pins wie bisher)',300,22)
place('J2','Connector','Conn_01x14_Socket','Display 2.8in ILI9341',310,60,
      {'1':'+3V3','2':'GND','3':'DISP_CS','4':'DISP_RST','5':'DISP_DC','6':'DISP_MOSI','7':'DISP_SCK','8':'+3V3','9':'DISP_MISO',
       '10':'NC','11':'NC','12':'NC','13':'NC','14':'NC'},fp='Connector_PinSocket_2.54mm:PinSocket_1x14_P2.54mm_Vertical')
place('J3','Connector','Conn_01x04_Socket','Display SD (nur Halt)',345,60,{'1':'NC','2':'NC','3':'NC','4':'NC'},fp='Connector_PinSocket_2.54mm:PinSocket_1x04_P2.54mm_Vertical')
R('R3','10k',370,50,'+3V3','DISP_RST')
C('C6','10u',380,50,'+3V3','GND',FP_C08); C('C7','100n',390,50,'+3V3','GND')

# ---------------- Mittenspannung ----------------
text('Mittenspannung 1,65 V (ratiometrisch zur ADC-Referenz)',20,100)
R('R4','10k',30,120,'+3V3A','VMID_DIV'); R('R5','10k',40,138,'VMID_DIV','GND')
C('C8','1u',52,138,'VMID_DIV','GND')
place('U3','Amplifier_Operational','MCP6022','MCP6022',75,125,{'3':'VMID_DIV','2':'VMID','1':'VMID'},unit=1,fp='Package_SO:SOIC-8_3.9x4.9mm_P1.27mm')
place('U3','Amplifier_Operational','MCP6022','MCP6022',105,125,{'5':'VMID_DIV','6':'U3B_OUT','7':'U3B_OUT'},unit=2,fp='Package_SO:SOIC-8_3.9x4.9mm_P1.27mm')
place('U3','Amplifier_Operational','MCP6022','MCP6022',130,125,{'8':'+3V3A','4':'GND'},unit=3,fp='Package_SO:SOIC-8_3.9x4.9mm_P1.27mm')
C('C9','100n',145,125,'+3V3A','GND')
note('U3B unbenutzt (als Folger beschaltet).',75,140)

# ---------------- Kanaele ----------------
def channel(n,y0,ga,gb):
    p=f'CH{n}'; b=100*n
    text(f'Kanal {n}: 1 MOhm Eingang, AC/DC, 10:1 Teiler, umschaltbare Verstaerkung x1 / x4 / x16',20,y0-12)
    place(f'J{3+n}','Connector','Conn_Coaxial',f'BNC {p}',30,y0+10,{'1':f'{p}_IN','2':'GND'},fp='L432KC:LINX_CONBNC001')
    C(f'C{b+1}','100n 400V',50,y0+10,f'{p}_IN',f'{p}_AC','Capacitor_SMD:C_1206_3216Metric')
    place(f'SW{n}','Switch','SW_SPDT','AC/DC',70,y0+10,{'2':f'{p}_CPL','1':f'{p}_IN','3':f'{p}_AC'},fp='Button_Switch_THT:SW_Slide_SPDT_Angled_CK_OS102011MA1Q')
    R(f'R{b+1}','910k 1%',95,y0+10,f'{p}_CPL',f'{p}_N','Resistor_SMD:R_1206_3216Metric')
    C(f'C{b+2}','5p6',105,y0+10,f'{p}_CPL',f'{p}_N')
    R(f'R{b+2}','100k 1%',120,y0+10,f'{p}_N','VMID')
    C(f'C{b+3}','47p',130,y0+10,f'{p}_N','VMID')
    place(f'D{b+1}','Device','D','BAS416',145,y0+10,{'1':f'{p}_N','2':'GND'},fp='Diode_SMD:D_SOD-323')
    place(f'D{b+2}','Device','D','BAS416',168,y0+10,{'1':'+3V3A','2':f'{p}_N'},fp='Diode_SMD:D_SOD-323')
    R(f'R{b+3}','1k',185,y0+10,f'{p}_N',f'{p}_P')
    place('U2','Amplifier_Operational','MCP6022','MCP6022',205,y0+10,
          {'3' if n==1 else '5':f'{p}_P','2' if n==1 else '6':f'{p}_FB','1' if n==1 else '7':f'{p}_OUT'},unit=n,fp='Package_SO:SOIC-8_3.9x4.9mm_P1.27mm')
    R(f'R{b+4}','30k 1%',228,y0,f'{p}_OUT',f'{p}_FB')
    R(f'R{b+5}','10k 1%',228,y0+20,f'{p}_FB',f'{p}_GA_R')
    R(f'R{b+6}','2k 1%',240,y0+20,f'{p}_FB',f'{p}_GB_R')
    place(f'U{3+2*n}','74xGxx','74LVC1G66','74LVC1G66',275,y0+5,{'1':f'{p}_GA_R','2':'VMID','4':ga},unit=1,fp='Package_TO_SOT_SMD:SOT-23-5')
    place(f'U{3+2*n}','74xGxx','74LVC1G66','74LVC1G66',160+40*(n-1),125,{'5':'+3V3','3':'GND'},unit=2,fp='Package_TO_SOT_SMD:SOT-23-5')
    place(f'U{4+2*n}','74xGxx','74LVC1G66','74LVC1G66',275,y0+27,{'1':f'{p}_GB_R','2':'VMID','4':gb},unit=1,fp='Package_TO_SOT_SMD:SOT-23-5')
    place(f'U{4+2*n}','74xGxx','74LVC1G66','74LVC1G66',174+40*(n-1),125,{'5':'+3V3','3':'GND'},unit=2,fp='Package_TO_SOT_SMD:SOT-23-5')
    R(f'R{b+7}','100k',300,y0+5,ga,'GND'); R(f'R{b+8}','100k',300,y0+27,gb,'GND')
    R(f'R{b+9}','100',320,y0+10,f'{p}_OUT',f'{p}_ADC')
    C(f'C{b+4}','1n',330,y0+10,f'{p}_ADC','GND')
    C(f'C{b+5}','100n',186+40*(n-1),125,'+3V3','GND')
    note('Messbereich am BNC (ADC 0..3,3 V um 1,65 V):\n  GA=0 GB=0: x1  -> ca. +-16 V\n  GA=1 GB=0: x4  -> ca. +-4 V\n  GA=0 GB=1: x16 -> ca. +-1 V\nC'+str(b+3)+' (47p) beim Abgleich mit Rechteck anpassen.',330,y0-8)

channel(1,165,'CH1_GA','CH1_GB')
channel(2,220,'CH2_GA','CH2_GB')
place('U2','Amplifier_Operational','MCP6022','MCP6022',200,270,{'8':'+3V3A','4':'GND'},unit=3,fp='Package_SO:SOIC-8_3.9x4.9mm_P1.27mm')
C('C10','100n',215,270,'+3V3A','GND')

# ---------------- Bedienung ----------------
text('Bedienung: Taster gegen GND (interne Pull-ups), Drehgeber statt Poti',20,262)
for i,(net,lab) in enumerate([('BTN_MODE','MODE'),('BTN_CH','CH'),('BTN_RUN','RUN/STOP')]):
    place(f'SW{3+i}','Switch','SW_Push',lab,30+i*25,280,{'1':net,'2':'GND'},fp='Button_Switch_SMD:SW_SPST_PTS645')
    C(f'C{11+i}','100n',40+i*25,280,net,'GND')
place('SW6','Device','RotaryEncoder_Switch','Drehgeber EC11',120,280,{'A':'ENC_A','B':'ENC_B','C':'GND','S1':'ENC_SW','S2':'GND'},fp='Rotary_Encoder:RotaryEncoder_Alps_EC11E-Switch_Vertical_H20mm')
C('C14','10n',145,280,'ENC_A','GND'); C('C15','10n',155,280,'ENC_B','GND')
note('PA8/PA9 = TIM1 CH1/CH2 -> Drehgeber per Hardware-Timer zaehlen.',95,290)

out=f'''(kicad_sch (version 20230121) (generator eeschema)
  (uuid {ROOT})
  (paper "A3")
  (title_block (title "Oszilloskop Frontend v2") (date "2026-12-10") (rev "2") (comment 1 "Vorschlag: neues Analogteil, Versorgung ueber Nucleo, Display/Nucleo-Pins unveraendert"))
  (lib_symbols
{chr(10).join(lib_cache.values())}
  )
{chr(10).join(items)}
{chr(10).join(parts)}
  (sheet_instances (path "/" (page "1")))
)
'''
open(sys.argv[1],'w').write(out)
print('ok', len(parts),'units')
