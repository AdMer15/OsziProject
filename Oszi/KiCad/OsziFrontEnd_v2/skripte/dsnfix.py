import re,sys
s=open(sys.argv[1]).read()
power=['+3V3','+3V3A','+5V','VBUS_F','VBUS_IN','GND']
hv=['CH1_IN','CH1_AC','CH1_CPL','CH2_IN','CH2_AC','CH2_CPL']
m=re.search(r'\(class kicad_default "" (.*?)\n\s*\(circuit',s,re.S)
names=m.group(1).split()
rest=[n for n in names if n not in power+hv]
def cls(name,nets,w,c): return f'''(class {name} {' '.join(nets)}
      (circuit
        (use_via Via[0-1]_600:300_um)
      )
      (rule
        (width {w})
        (clearance {c})
      )
    )'''
newcls=cls('kicad_default ""',rest,250,200.1)+'\n    '+cls('power',power,500,200.1)+'\n    '+cls('hv',hv,300,500)
a=s.find('(class kicad_default'); d=0
for j in range(a,len(s)):
    if s[j]=='(':d+=1
    elif s[j]==')':
        d-=1
        if d==0:break
open(sys.argv[2],'w').write(s[:a]+newcls+s[j+1:])
