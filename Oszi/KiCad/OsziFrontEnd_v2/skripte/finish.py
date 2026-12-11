import pcbnew,re,sys
b=pcbnew.LoadBoard('placed.kicad_pcb')
s=open('board.ses').read()
s=s[s.find('(network_out'):]
def mm(v): return pcbnew.FromMM(v/10000.0)
nets=b.GetNetsByName()
LAY={'F.Cu':pcbnew.F_Cu,'B.Cu':pcbnew.B_Cu}
nt=nv=0
for nm in re.finditer(r'\(net ("?)(.+?)\1\n(.*?)(?=\n      \(net |\n    \)\n)',s,re.S):
    name=nm.group(2); body=nm.group(3)
    net=nets[name]
    for w in re.finditer(r'\(path (\S+) (\d+)\s+([-\d\s]+)\)',body):
        lay=LAY[w.group(1)]; width=int(w.group(2))
        c=list(map(int,w.group(3).split()))
        pts=[(c[i],-c[i+1]) for i in range(0,len(c),2)]
        for (x1,y1),(x2,y2) in zip(pts,pts[1:]):
            if (x1,y1)==(x2,y2): continue
            t=pcbnew.PCB_TRACK(b); t.SetStart(pcbnew.VECTOR2I(mm(x1),mm(y1))); t.SetEnd(pcbnew.VECTOR2I(mm(x2),mm(y2)))
            t.SetWidth(mm(width)); t.SetLayer(lay); t.SetNet(net); b.Add(t); nt+=1
    for v in re.finditer(r'\(via "?[^"\s]+"? (-?\d+) (-?\d+)',body):
        via=pcbnew.PCB_VIA(b); via.SetPosition(pcbnew.VECTOR2I(mm(int(v.group(1))),mm(-int(v.group(2)))))
        via.SetDrill(pcbnew.FromMM(0.3)); via.SetWidth(pcbnew.FromMM(0.6)); via.SetNet(net); b.Add(via); nv+=1
print('tracks',nt,'vias',nv)
# GND zones on both layers
B=(78.98,16.035,171.55,101.475)
for lay in (pcbnew.F_Cu,pcbnew.B_Cu):
    z=pcbnew.ZONE(b); z.SetLayer(lay); z.SetNet(nets['GND'])
    o=z.Outline(); o.NewOutline()
    for x,y in [(B[0],B[1]),(B[2],B[1]),(B[2],B[3]),(B[0],B[3])]: o.Append(pcbnew.FromMM(x),pcbnew.FromMM(y))
    z.SetLocalClearance(pcbnew.FromMM(0.3)); z.SetMinThickness(pcbnew.FromMM(0.25))
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
    z.SetThermalReliefGap(pcbnew.FromMM(0.3)); z.SetThermalReliefSpokeWidth(pcbnew.FromMM(0.4))
    z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
    b.Add(z)
pcbnew.ZONE_FILLER(b).Fill(b.Zones())
# stitching vias for GND where both zones are filled: simple grid, keep only those not near other items
b.Save(sys.argv[1])
# --- Nacharbeit: VBUS A9 an B9 anbinden (Freerouting liess es offen)
b=pcbnew.LoadBoard(sys.argv[1]); nets=b.GetNetsByName(); n=nets['VBUS_IN']
def P(x,y): return pcbnew.VECTOR2I(pcbnew.FromMM(x),pcbnew.FromMM(y))
def tr(a,c,lay,w=0.5):
    t=pcbnew.PCB_TRACK(b); t.SetStart(P(*a)); t.SetEnd(P(*c)); t.SetWidth(pcbnew.FromMM(w)); t.SetLayer(lay); t.SetNet(n); b.Add(t)
def via(a):
    v=pcbnew.PCB_VIA(b); v.SetPosition(P(*a)); v.SetDrill(pcbnew.FromMM(0.3)); v.SetWidth(pcbnew.FromMM(0.6)); v.SetNet(n); b.Add(v)
for t in list(b.GetTracks()):
    if t.GetNetname()=='GND' and t.GetLayer()==pcbnew.B_Cu and abs(pcbnew.ToMM(t.GetStart().x)-86.6)<0.05 and abs(pcbnew.ToMM(t.GetEnd().x)-86.6)<0.05:
        b.Remove(t)   # redundant: B.Cu-GND-Flaeche verbindet die Schirmpins
tr((85.38,62.52),(86.6,62.9),pcbnew.F_Cu,0.3); via((86.6,62.9))
tr((86.6,62.9),(87.62,59.48),pcbnew.B_Cu,0.5); via((87.62,59.48))
pcbnew.ZONE_FILLER(b).Fill(b.Zones())
b.Save(sys.argv[1])
