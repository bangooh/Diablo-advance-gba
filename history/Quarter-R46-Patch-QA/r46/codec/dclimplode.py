"""Small local adapter to the unmodified Mark Adler blast decoder."""
from pathlib import Path
import ctypes,subprocess,sys
_lib=None
class decompressobj:
    def decompress(self,data):
        global _lib
        if _lib is None:
            root=Path(__file__).resolve().parent
            target=root.parent/'build'/'blast.dylib'
            target.parent.mkdir(exist_ok=True)
            if not target.exists():
                subprocess.run(['cc','-O2','-shared','-fPIC',str(root/'blast_bridge.c'),str(root/'vendor/blast/blast.c'),'-o',str(target)],check=True)
            _lib=ctypes.CDLL(str(target))
            _lib.fps_explode.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint,ctypes.POINTER(ctypes.c_uint)]
        output=ctypes.create_string_buffer(16*1024*1024);size=ctypes.c_uint()
        result=_lib.fps_explode(data,len(data),output,len(output),ctypes.byref(size))
        if result:raise ValueError('blast failed: '+str(result))
        return output.raw[:size.value]
