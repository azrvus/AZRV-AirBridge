import pathlib
import sys
import unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'clients/common'))
import airbridge_protocol as p

class ProtocolTests(unittest.TestCase):
    key=bytes(range(32))  # Public deterministic test vector, never a device key.
    def test_all_shapes_and_authentication(self):
        cases=[(p.HELLO,dict(payload=bytes(16))),
               (p.CHALLENGE,dict(session=9,payload=bytes(32))),
               (p.AUDIO,dict(session=9,sequence=42,frames=240,payload=bytes(960))),
               (p.END,dict(session=9,sequence=43)),
               (p.BUSY,dict(payload=bytes(16))),
               (p.ACK,dict(session=9,sequence=42,payload=bytes(16)))]
        for kind,fields in cases:
            wire=p.pack(kind,self.key,**fields)
            self.assertEqual(p.unpack(wire,self.key).kind,kind)
            for index in (0,4,5,8,16,20,23,len(wire)-1):
                bad=bytearray(wire);bad[index]^=1
                with self.assertRaises(ValueError):p.unpack(bytes(bad),self.key)
            with self.assertRaises(ValueError):p.unpack(wire,bytes(32))
            with self.assertRaises(ValueError):p.unpack(wire[:-1],self.key)
    def test_key_separation(self):
        a=p.session_key(self.key,bytes(16),bytes(16))
        b=p.session_key(self.key,bytes(16),bytes([1])*16)
        self.assertNotEqual(a,b)
        wire=p.pack(p.AUDIO,a,session=123,frames=240,payload=bytes(960))
        with self.assertRaises(ValueError):p.unpack(wire,b)
    def test_wire_golden_fields(self):
        wire=p.pack(p.AUDIO,self.key,session=0x0102030405060708,sequence=0x11223344,frames=240,payload=bytes(960))
        self.assertEqual(wire[:24].hex(),'415a41420103000001020304050607081122334400f00000')
        self.assertEqual(len(wire),1000)
    def test_malformed_shapes(self):
        for n in (0,1,16,239,241,65535):
            with self.assertRaises(ValueError):p.pack(p.AUDIO,self.key,session=1,frames=n,payload=bytes(960))
        for n in (0,1,959,961,2000):
            with self.assertRaises(ValueError):p.pack(p.AUDIO,self.key,session=1,frames=240,payload=bytes(n))
if __name__=='__main__':unittest.main()
