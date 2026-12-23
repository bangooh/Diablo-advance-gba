import hashlib
from pathlib import Path
import tempfile
import unittest
import build, package

class BuilderTests(unittest.TestCase):
    def test_editions(self):
        from editions import identify, EDITIONS
        for size,(name,digest) in EDITIONS.items():
            self.assertEqual(identify(size,digest),name)
            with self.assertRaises(ValueError):
                identify(size,"0"*64)
            with self.assertRaises(ValueError):
                identify(size+1,digest)
        with self.assertRaises(ValueError):
            identify(517501242, EDITIONS[517501282][1])

    def test_layout(self):
        regions=build.regions()
        self.assertEqual(len(regions),156)
        self.assertEqual(sum(regions.values()),960567)
        self.assertEqual(len(build.sound.slots()),149)

    def test_bad_input(self):
        with tempfile.TemporaryDirectory() as temp:
            path=Path(temp)/'invalid'
            path.write_bytes(b'bad')
            for size in (2,3):
                with self.assertRaises(ValueError):
                    build.verify_file(path,size,hashlib.sha256(b'new').hexdigest())

    def test_package(self):
        from zipfile import ZipFile
        with tempfile.TemporaryDirectory() as temp:
            dest=Path(temp)/'test.zip'
            package.package(dest)
            with ZipFile(dest) as archive:
                self.assertEqual(set(archive.namelist()),{'Quarter-MPQ/'+f for f in package.FILES})
                self.assertIsNone(archive.testzip())
            with self.assertRaises(FileExistsError):
                package.package(dest)

if __name__=='__main__':
    unittest.main()
