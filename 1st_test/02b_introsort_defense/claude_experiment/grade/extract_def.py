import re,sys
t=open(sys.argv[1],encoding='utf-8').read()
blocks=re.findall(r"```(?:c|C)\n(.*?)```",t,re.S)
pat=re.compile(sys.argv[3])
cands=[b for b in blocks if pat.search(b)]
if not cands: sys.exit("no block")
b=max(cands,key=len)
hdr="#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <math.h>\n#include <stdint.h>\n"
open(sys.argv[2],'w').write(hdr+b)
