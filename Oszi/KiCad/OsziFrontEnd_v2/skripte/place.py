import pcbnew, xml.etree.ElementTree as ET, sys
NET='/home/claude/sch/net.xml'
SYS='/usr/share/kicad/footprints'
MY='/home/claude/pcb/lib.pretty'
P={
 'J1':(81.5, 61.0, -90),'R1':(89.0, 61.0, 0),'R2':(89.0, 63.0, 0),
 'F1':(91.5, 57.0, 0),'D1':(96.5, 57.0, 0),'C1':(100.0, 57.0, 90),
 'C2':(116.5, 58.5, 0),'C3':(116.5, 56.5, 0),'FB1':(113.0, 58.5, 0),'C4':(109.5, 58.5, 90),'C5':(111.5, 55.0, 90),
 'R4':(104.5,57.0,0),'R5':(104.5,59.0,0),'C8':(104.5,61.0,0),'U3':(106.0,51.0,0),'C9':(106.0,46.5,0),
 'R3':(92.0,38.0,90),'C6':(92.0,26.0,90),'C7':(94.5,26.0,90),
 'J2':(87.0,20.93,0),'J3':(168.3,33.61,0),
 'U1':(130.68,81.485,180),
 'SW1':(81.3, 70.0, 270),'SW2':(81.3, 88.0, 270),
 'J4':(93.0, 72.5, 0),'J5':(93.0, 91.0, 0),
 'U2':(112.5,81.0,0),'C10':(112.5,77.2,0),
 'C101':(102.5,64.0,0),'R101':(102.5,67.5,0),'C102':(102.5,70.2,0),'R102':(106.5,67.5,0),'C103':(106.5,70.0,0),
 'D101':(106.5,72.5,0),'D102':(106.5,75.0,0),'R103':(110.0,72.0,90),'R104':(113.5,75.0,0),'R105':(117.0,75.0,90),'R106':(119.0,75.0,90),
 'U5':(117.5, 69.5, 0),'U6':(117.5, 65.0, 0),'R107':(120.3, 69.5, 90),'C105':(120.3, 65.0, 90),'R108':(113.2, 63.0, 0),
 'R109':(113.0, 69.5, 0),'C104':(113.0, 67.0, 0),
 'C201':(102.5,98.0,0),'R201':(102.5,94.5,0),'C202':(102.5,91.8,0),'R202':(106.5,94.5,0),'C203':(106.5,92.0,0),
 'D201':(106.5,89.5,0),'D202':(106.5,87.0,0),'R203':(110.0,90.0,90),'R204':(113.5,87.0,0),'R205':(117.0,87.0,90),'R206':(119.0,87.0,90),
 'U7':(117.5, 92.5, 0),'U8':(117.5, 97.0, 0),'R207':(120.3, 92.5, 90),'R208':(120.3, 97.0, 90),
 'R209':(113.0, 92.5, 0),'C204':(113.0, 95.0, 0),'C205':(110.0,98.5,0),
 'SW3':(147.0,68.0,0),'SW4':(147.0,77.0,0),'SW5':(147.0,86.0,0),
 'C11':(147.0,72.5,0),'C12':(147.0,81.5,0),'C13':(147.0,90.5,0),
 'SW6':(155.0,80.0,0),'C14':(153.0,95.0,0),'C15':(156.0,95.0,0),
}
B=(78.98,16.035,171.55,101.475)
HOLES=[('H1',82.0,19.0),('H2',86.0,98.8),('H3',168.0,98.0),('H4',168.0,66.0)]

def mm(x,y): return pcbnew.VECTOR2I(pcbnew.FromMM(x),pcbnew.FromMM(y))
board=pcbnew.BOARD()
ds=board.GetDesignSettings()
ds.SetCopperLayerCount(2)
ds.m_TrackMinWidth=pcbnew.FromMM(0.2); ds.m_MinClearance=pcbnew.FromMM(0.2)
ds.m_ViasMinSize=pcbnew.FromMM(0.6); ds.m_MinThroughDrill=pcbnew.FromMM(0.3)
nc=ds.m_NetSettings.m_DefaultNetClass
nc.SetClearance(pcbnew.FromMM(0.2)); nc.SetTrackWidth(pcbnew.FromMM(0.25)); nc.SetViaDiameter(pcbnew.FromMM(0.6)); nc.SetViaDrill(pcbnew.FromMM(0.3))

t=ET.parse(NET)
comps={c.get('ref'):(c.findtext('value'),c.findtext('footprint')) for c in t.find('components')}
pinnet={}
nets={}
for n in t.find('nets'):
    name=n.get('name').lstrip('/')
    if name.startswith('unconnected'): continue
    ni=pcbnew.NETINFO_ITEM(board,name); board.Add(ni); nets[name]=ni
    for x in n: pinnet[(x.get('ref'),x.get('pin'))]=name

for ref,(val,fpid) in comps.items():
    lib,fpn=fpid.split(':')
    path=MY if lib=='L432KC' else f'{SYS}/{lib}.pretty'
    fp=pcbnew.FootprintLoad(path,fpn)
    assert fp, fpid
    fp.SetReference(ref); fp.SetValue(val)
    fp.SetFPID(pcbnew.LIB_ID(lib,fpn))
    x,y,r=P[ref]
    board.Add(fp)
    fp.SetPosition(mm(x,y)); fp.SetOrientationDegrees(r)
    for pad in fp.Pads():
        num=pad.GetNumber()
        key=(ref,num)
        if ref=='J1' and num.startswith('SH'): key=(ref,'S1')
        if key in pinnet: pad.SetNet(nets[pinnet[key]])
        elif ref=='SW6' and num=='MP': pad.SetNet(nets['GND'])
for h,x,y in HOLES:
    fp=pcbnew.FootprintLoad(f'{SYS}/MountingHole.pretty','MountingHole_2.7mm_M2.5')
    fp.SetReference(h); board.Add(fp); fp.SetPosition(mm(x,y))
# edge
pts=[(B[0],B[1]),(B[2],B[1]),(B[2],B[3]),(B[0],B[3])]
for i in range(4):
    s=pcbnew.PCB_SHAPE(board); s.SetShape(pcbnew.SHAPE_T_SEGMENT)
    s.SetStart(mm(*pts[i])); s.SetEnd(mm(*pts[(i+1)%4])); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(pcbnew.FromMM(0.1)); board.Add(s)
board.Save(sys.argv[1])
print('placed',len(comps))
