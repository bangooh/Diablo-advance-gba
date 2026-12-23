import ctypes as C,struct,sys
from pathlib import Path
L=C.CDLL('libLLVM.so.19.1')
def f(name,ret,args):
 x=getattr(L,name);x.restype=ret;x.argtypes=args;return x
P=C.c_void_p; U=C.c_uint; Z=C.c_size_t; S=C.c_char_p; I=C.c_int
for n in ['TargetInfo','Target','TargetMC','AsmPrinter','AsmParser']:getattr(L,'LLVMInitializeARM'+n)()
ctx=f('LLVMContextCreate',P,[])()
mod=f('LLVMModuleCreateWithNameInContext',P,[S,P])(b'patch',ctx)
triple=b'armv4t-none-eabi'
f('LLVMSetTarget',None,[P,S])(mod,triple)
asm=Path(sys.argv[1]).read_bytes();f('LLVMSetModuleInlineAsm2',None,[P,S,Z])(mod,asm,len(asm))
t=P();err=S();assert not f('LLVMGetTargetFromTriple',I,[S,C.POINTER(P),C.POINTER(S)])(triple,C.byref(t),C.byref(err)),err.value
machine=f('LLVMCreateTargetMachine',P,[P,S,S,S,I,I,I])(t,triple,b'arm7tdmi',b'',2,0,0)
buf=P();assert not f('LLVMTargetMachineEmitToMemoryBuffer',I,[P,P,I,C.POINTER(S),C.POINTER(P)])(machine,mod,1,C.byref(err),C.byref(buf)),err.value
start=f('LLVMGetBufferStart',P,[P])(buf);size=f('LLVMGetBufferSize',Z,[P])(buf)
Path(sys.argv[2]).write_bytes(C.string_at(start,size))
