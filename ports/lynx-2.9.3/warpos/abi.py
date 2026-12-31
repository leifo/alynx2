import re,sys,pathlib
names='AslRequestTags CreateGadget CreateMenus DrawBevelBox GT_GetGadgetAttrs GT_SetGadgetAttrs GetVisualInfo LayoutMenus NewObject OpenScreenTags OpenWindowTags SetGadgetAttrs fprintf printf sprintf sscanf fscanf scanf snprintf'.split()
# WarpOS vbcc varargs callees read the parameter home area.
# Use tail branches so that the original caller frame remains visible.
if len(sys.argv)==1:
 print('.section .text')
 for k in names:
  if k in ['fscanf','scanf','snprintf']:continue
  print('.globl wos_'+k+'\nwos_'+k+':')
  for r in range(3,11):print(' stw r%d,%d(r1)'%(r,24+(r-3)*4))
  print(' b _'+k)
else:
 p=pathlib.Path(sys.argv[1])
 s=p.read_text('latin1')
 s=re.sub(r'\b(bl|b) _('+'|'.join(names)+r')\b',r'\1 wos_\2',s)
 s=re.sub(r'^\.section _\w+_rw_i,"drw4"', '.section .alynxdata,"drw4"',s,flags=re.M)
 p.write_text(s,'latin1')
