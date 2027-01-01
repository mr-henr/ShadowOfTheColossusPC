import csv
import io
import json
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from unittest.mock import patch

from tools import texture_coverage as coverage


class TextureCoverageTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.pack = self.write("pack.csv", """file,kind,name,status,kept
"a,1.png",standard,a,indexed,
copy.png,malformed,a,duplicate,"a,1.png"
b.dds,malformed,b,indexed,
c.png,region,c,indexed,
d.png,region,d,indexed,
e.png,standard,color-1-00000013,indexed,
bad.png,,,ignored,
""")
        header = "native_key,pcsx2_name,width,height,psm,levels,result,file,palette\n"
        self.first = self.write("first.csv", header + """1,a,4,4,0,1,load_failed,"a,1.png",0
2,b,4,4,19,1,original,,0
3,sheet,4,4,19,1,replaced,c.png|d.png,0
4,absent,4,4,0,1,no_match,,0
5,color-2-00000013,4,4,19,1,no_match,,0
""")
        self.second = self.write("second.csv", header + """6,a,4,4,0,1,replaced,"a,1.png",0
7,color-1-00000013,4,4,0,1,load_failed,e.png,0
8,color-2-00000013,4,4,19,1,no_match,,0
""")
        self.visual = self.write("validated.csv", """file,verdict,evidence
"a,1.png",ok,frame
b.dds,ok,frame
c.png,wrong,frame
c.png,ok,other
copy.png,ok,frame
e.png,ok,frame
""")

    def write(self, name, data):
        path = self.root / name
        path.write_text(data, encoding="utf-8")
        return path

    def test_reports(self):
        report, details = self.root / "out.json", self.root / "out.csv"
        args = ["coverage", "--pack", self.pack, self.second, self.first, "--validated", self.visual,
                "--json", report, "--csv", details]
        output = io.StringIO()
        with patch("sys.argv", list(map(str, args))), redirect_stdout(output):
            coverage.main()
        summary = json.loads(report.read_text(encoding="utf-8"))
        self.assertEqual(summary["pack"], {
            "images": 7, "valid": {"standard": 2, "malformed": 2, "region": 2},
            "unique": 5, "duplicates": 1, "ignored": 1,
        })
        self.assertEqual(summary["runtime"], {
            "seen": 5, "replaced": 3, "cycle": 0, "cycle_textures": 0, "load_failed": 1, "seen_only": 1,
            "textures": 6, "no_file": 1, "other_palette": 1,
        })
        self.assertEqual(summary["validated"], {"ok": 3, "wrong": ["c.png"]})
        self.assertEqual(summary["proven"], {"files": 1, "total": 5})
        self.assertIn("1/5", output.getvalue())
        self.assertIn("c.png", output.getvalue())
        records = {row["file"]: row for row in coverage.rows(details)}
        self.assertEqual(len(records), 7)
        self.assertEqual(records["a,1.png"]["result"], "replaced")
        self.assertEqual(records["copy.png"]["seen"], "0")
        self.assertEqual(records["b.dds"]["result"], "seen")
        self.assertEqual(records["c.png"]["validated"], "wrong")
        self.assertEqual(records["d.png"]["seen"], "1")

    def test_no_validation(self):
        summary, _ = coverage.coverage(self.pack, [self.first, self.second, self.first])
        self.assertEqual(summary["proven"], {"files": 0, "total": 5})
        self.assertEqual(summary["runtime"]["replaced"], 3)

    def test_cycle(self):
        header = self.first.read_text(encoding="utf-8").splitlines()[0]
        cycle = self.write("cycle.csv", header + '\n7,x-1-14,4,4,20,1,cycle,b.dds,0\n8,x-2-14,4,4,20,1,cycle,"a,1.png",0\n')
        summary, images = coverage.coverage(self.pack, [self.second, cycle])
        self.assertEqual((summary["runtime"]["cycle"], summary["runtime"]["cycle_textures"]), (1, 2))
        self.assertEqual({row["file"]: row["result"] for row in images if row["result"]}["a,1.png"], "replaced")

    def test_map(self):
        header = self.first.read_text(encoding="utf-8").splitlines()[0]
        region = self.write("region.csv", header + "\n9,sheet,4,4,19,1,replaced,c.png,0\n")
        document = coverage.native_map(self.pack, [self.first, self.second, region])
        self.assertEqual(document, {"version": 2, "serial": "SCUS-97472", "alpha": "gs", "textures": {"6": ["a,1.png"]}})
        clash = self.write("clash.csv", self.second.read_text(encoding="utf-8") + "6,b,4,4,0,1,replaced,b.dds,0\n")
        with self.assertRaises(ValueError):
            coverage.native_map(self.pack, [clash])
        with self.assertRaises(ValueError):
            coverage.native_map(self.pack, [region])
        with self.assertRaises(ValueError):
            coverage.coverage(self.pack, [self.write("cut.csv", header + "\n9,sheet,4")])

    def test_empty_pack(self):
        pack = self.write("empty.csv", "file,kind,name,status,kept\n")
        summary, images = coverage.coverage(pack, [self.first])
        self.assertEqual(images, [])
        self.assertEqual(summary["proven"], {"files": 0, "total": 0})


if __name__ == "__main__":
    unittest.main()
