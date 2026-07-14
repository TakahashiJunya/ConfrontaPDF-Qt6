import os

BASE = "resources/poppler-data"
OUT = "resources.qrc"

xml = []
xml.append('<!DOCTYPE RCC>')
xml.append('<RCC version="1.0">')

# 既存リソース
xml.append('  <qresource prefix="/">')
xml.append('    <file alias="icon.png">resources/images/icon.png</file>')
xml.append('    <file alias="left.png">resources/images/left.png</file>')
xml.append('    <file alias="right.png">resources/images/right.png</file>')
xml.append('    <file>confrontapdf_cz.qm</file>')
xml.append('    <file>confrontapdf_de.qm</file>')
xml.append('    <file>confrontapdf_fr.qm</file>')
xml.append('    <file>help.html</file>')
xml.append('  </qresource>')

# Poppler データ
xml.append('  <qresource prefix="/poppler-data">')

for root, dirs, files in os.walk(BASE):
    for f in files:
        path = os.path.join(root, f).replace("\\", "/")
        xml.append(f'    <file>{path}</file>')

xml.append('  </qresource>')
xml.append('</RCC>')

with open(OUT, "w", encoding="utf-8") as fp:
    fp.write("\n".join(xml))

print(f"resources.qrc を生成しました → {OUT}")
