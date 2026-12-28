"""Offline API contract checks. No credentials, network or repository writes."""
from unittest import TestCase, main
from unittest.mock import patch
from io import BytesIO
from zipfile import ZipFile
from hashlib import sha256
import mirror as m


class Mirror(TestCase):
    def setUp(self):
        self.tag = 'v1.2.3-preview'
        self.src = dict(tag_name=self.tag, name='测试', body='说明', target_commitish='a'*40,
                        prerelease=True, draft=False)
        self.record = None
        self.uploads = {}
        self.calls = []
        self.data = {m.ZIP:b'archive',m.SUM:b'digest'}

    def get(self, url, missing=False, binary=False):
        if missing:
            return self.record
        if binary:
            return list(self.uploads.values())[int(url.split('/')[-2])]
        return [dict(id=i,name=k,size=len(v)) for i,(k,v) in enumerate(self.uploads.items())]

    def post(self,path,fields,asset=None):
        self.calls.append(path)
        if not asset:
            self.assertEqual(path,'/releases')
            self.assertEqual(fields['prerelease'],'true')
            self.record = dict(self.src,id=17)
        else:
            self.assertEqual(path,'/releases/17/attach_files')
            self.assertNotIn(asset[0],self.uploads)
            self.uploads[asset[0]]=asset[1]

    def sync(self, write=True):
        with patch.object(m,'get',self.get),patch.object(m,'post',self.post),patch.object(m,'log'):
            return m.mirror(self.tag,self.src,self.data,write)

    def test_create_resume_repeat(self):
        self.assertFalse(self.sync(False))
        self.assertFalse(self.calls)
        self.assertTrue(self.sync())
        self.assertEqual(len(self.calls),3)
        self.assertTrue(self.sync())
        self.assertEqual(len(self.calls),3)
        self.uploads.pop(m.SUM)
        self.assertTrue(self.sync())
        self.assertEqual(len(self.calls),4)

    def test_conflict(self):
        self.sync()
        self.uploads[m.ZIP]=b'changed'
        with self.assertRaises(RuntimeError):
            self.sync()
        self.record['prerelease']=False
        with self.assertRaises(RuntimeError):
            self.sync()
        self.assertEqual(len(self.calls),3)

    def test_unexpected_entry(self):
        buf=BytesIO()
        with ZipFile(buf,'w') as z:
            for name in ['JunePromise.exe','SHA256SUMS','extra.ini']:
                z.writestr(name,'test')
        data=buf.getvalue()
        with self.assertRaisesRegex(RuntimeError,'unexpected'):
            m.validate(self.tag,self.src,{m.ZIP:data,m.SUM:(sha256(data).hexdigest()+'  '+m.ZIP).encode()})


if __name__=='__main__':
    main()
