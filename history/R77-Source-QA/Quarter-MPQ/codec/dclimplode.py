"""Build the vendored blast decoder in a temporary directory."""
import ctypes as C
from pathlib import Path
import tempfile, subprocess, os

def load():
    folder = Path(__file__).resolve().parent
    with tempfile.TemporaryDirectory() as temp:
        dll = Path(temp) / 'blast.so'
        subprocess.run([os.getenv('CC','cc'), '-O2', '-shared', '-fPIC', str(folder/'blast_bridge.c'),
                        str(folder/'vendor/blast/blast.c'), '-o', str(dll)],check=True)
        fn = C.CDLL(str(dll)).fps_explode
        fn.argtypes = [C.c_void_p,C.c_uint,C.c_void_p,C.c_uint,C.POINTER(C.c_uint)]
        return fn

class decompressobj:
    fn = None
    def decompress(self, data):
        if self.fn is None:
            type(self).fn = load()
        output = C.create_string_buffer(65536)
        length = C.c_uint()
        if self.fn(data,len(data),output,len(output),C.byref(length)):
            raise ValueError('Bad MPQ sector')
        return output.raw[:length.value]
