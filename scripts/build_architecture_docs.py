#!/usr/bin/env python3
"""Erzeugt HTML/PDF aus gemeinsamen Markdown-, JSON- und UML-Quellen.

Der verwendete Markdown-Umfang umfasst Überschriften, Absätze, einfache Listen,
Tabellen, Zitate, Codeblöcke und alleinstehende Bilder. Fachtexte bleiben in
den Dokumentationsquellen; dieser Export enthält keine eigene Ablaufbeschreibung.
"""
import argparse
import html
import json
import os
from pathlib import Path
import re
import subprocess
from xml.sax.saxutils import escape

from check_documentation import digest

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs/architecture"
SOURCES = [
    "docs/DOMAIN_MODEL.md", "docs/USE_CASES.md", "docs/adr/0006-domain-driven-contracts.md",
    "docs/ARCHITECTURE.md", "docs/IMPLEMENTATION_STEPS.md", "docs/SEN_INTEGRATION.md", "docs/SEN_MULTIBUS.md", "docs/MOTION_RUNTIME.md", "docs/QT_PRESENTATION.md", "docs/QML_STUDIO.md", "docs/GLOSSARY.md", "docs/MOTION_CORE.md", "docs/SCALING.md", "docs/WORKFLOWS.md",
    "docs/THREADING.md", "docs/REQUIREMENTS.md", "docs/TEAM_GUIDE.md",
    "docs/REVIEW.md", "docs/adr/0002-qt-plugins-events.md",
    "docs/adr/0003-session-control-event-channels.md", "docs/adr/0004-motion-core.md", "docs/adr/0005-schema-scaling.md", "docs/MIGRATION-0.3.md",
]
VERSION = "0.9.0"
DATE = "10.12.2026"


def blocks(text):
    """Liest den in unseren Quellen verwendeten Markdown-Blockumfang."""
    lines = text.splitlines()
    position = 0
    while position < len(lines):
        line = lines[position]
        if not line.strip():
            position += 1
            continue
        if line.startswith(("~~~", "```")):
            marker = line[:3]
            position += 1
            code = []
            while position < len(lines) and not lines[position].startswith(marker):
                code.append(lines[position])
                position += 1
            if position == len(lines):
                raise ValueError("Nicht geschlossener Codeblock")
            yield "code", "\n".join(code)
        elif line.startswith("#"):
            match = re.fullmatch(r"(#{1,6}) (.+)", line)
            if not match:
                raise ValueError("Unbekannte Überschrift: " + line)
            yield "heading", (len(match[1]), match[2])
        elif line.startswith("|"):
            rows = []
            while position < len(lines) and lines[position].startswith("|"):
                row = [cell.strip() for cell in lines[position].strip().strip("|").split("|")]
                if not all(re.fullmatch(r":?-+:?", cell) for cell in row):
                    rows.append(row)
                position += 1
            if len({len(row) for row in rows}) != 1:
                raise ValueError("Ungleiche Spaltenzahl in Tabelle")
            yield "table", rows
            continue
        elif line.startswith("!["):
            match = re.fullmatch(r"!\[([^]]*)\]\(([^)]+)\)", line)
            if not match:
                raise ValueError("Unbekanntes Bild: " + line)
            yield "image", (match[1], match[2])
        elif line.startswith("> "):
            yield "quote", line[2:]
        elif re.match(r"^(?:- |[0-9]+\. )", line):
            yield "item", line
        else:
            paragraph = [line]
            position += 1
            while position < len(lines) and lines[position].strip():
                if lines[position].startswith(("#", "|", ">", "![", "~~~", "```")):
                    break
                paragraph.append(lines[position])
                position += 1
            yield "paragraph", " ".join(paragraph)
            continue
        position += 1


def section_id(name):
    return "doc-" + Path(name).stem.lower()



def inline(text, pdf=False, source=None):
    value = escape(text) if pdf else html.escape(text)
    value = re.sub(r"\*\*([^*]+)\*\*", r"<b>\1</b>", value)
    value = re.sub(r"`([^`]+)`",
                   r'<font name="Courier">\1</font>' if pdf else r"<code>\1</code>", value)

    def link(match):
        label, target = match.groups()
        if target.startswith(("https://", "http://")):
            return ('<link href="' + target + '">' + label + "</link>") if pdf else (
                '<a href="' + target + '">' + label + "</a>")
        if pdf:
            return label
        resolved = (source.parent / target.split("#")[0]).resolve()
        source_name = resolved.relative_to(ROOT).as_posix()
        if source_name in SOURCES:
            return '<a href="#' + section_id(source_name) + '">' + label + "</a>"
        relative = Path(os.path.relpath(resolved, OUT)).as_posix()
        return '<a href="' + html.escape(relative) + '">' + label + "</a>"
    return re.sub(r"\[([^]]+)\]\(([^)]+)\)", link, value)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--plantuml-jar", type=Path,
                        help="Optional: UML zuerst mit diesem vorhandenen JAR prüfen/rendern")
    parser.add_argument("--java", default="java")
    parser.add_argument("--font-dir", type=Path, required=True,
                        help="Verzeichnis mit Calibri oder DejaVu Sans (nicht im Repository)")
    args = parser.parse_args()
    diagrams = sorted((OUT / "diagrams").glob("*.puml"))
    if args.plantuml_jar:
        base = [args.java, "-Djava.awt.headless=true", "-jar", str(args.plantuml_jar.resolve()),
                "-charset", "UTF-8", "-failfast2"]
        for mode in ["-checkonly", "-tsvg"]:
            subprocess.run(base + [mode] + [str(path) for path in diagrams],
                           cwd=OUT / "diagrams", check=True, timeout=120)
    for path in diagrams:
        if not path.with_suffix(".svg").is_file():
            raise ValueError("SVG fehlt: " + str(path))

    from reportlab.platypus import (
        SimpleDocTemplate, Paragraph, Spacer, PageBreak, Table, TableStyle, Flowable, Preformatted)
    from reportlab.lib import colors
    from reportlab.lib.styles import ParagraphStyle
    from reportlab.lib.pagesizes import A3, landscape
    from reportlab.pdfbase import pdfmetrics
    from reportlab.pdfbase.ttfonts import TTFont
    from reportlab.graphics import renderPDF
    from svglib.svglib import svg2rlg
    from svglib import fonts as svgfonts

    font_names = ["calibri.ttf", "calibrib.ttf", "calibrii.ttf", "calibriz.ttf"]
    if not (args.font_dir / font_names[0]).exists():
        font_names = ["DejaVuSans.ttf", "DejaVuSans-Bold.ttf",
                      "DejaVuSans-Oblique.ttf", "DejaVuSans-BoldOblique.ttf"]
    for name, file in zip(["Doc", "DocBold", "DocItalic", "DocBoldItalic"], font_names):
        pdfmetrics.registerFont(TTFont(name, str(args.font_dir / file)))
    pdfmetrics.registerFontFamily("Doc", normal="Doc", bold="DocBold",
                                  italic="DocItalic", boldItalic="DocBoldItalic")
    # PlantUML-Quellen verwenden Calibri; beim Linux-Export ist DejaVu zulässig.
    for family in ["Calibri", "font-family:Calibri"]:
        for weight, style, name, file in [
            ("normal", "normal", "Doc", font_names[0]),
            ("bold", "normal", "DocBold", font_names[1]),
            ("normal", "italic", "DocItalic", font_names[2]),
            ("bold", "italic", "DocBoldItalic", font_names[3]),
        ]:
            svgfonts.register_font(family, str(args.font_dir / file), weight=weight,
                                   style=style, rlgFontName=name)

    width, height = landscape(A3)
    margin = 42
    content_width = width - 2 * margin
    navy = colors.HexColor("#193B55")
    pale = colors.HexColor("#F1F6FA")
    styles = {
        "title": ParagraphStyle("title", fontName="DocBold", fontSize=28, leading=33, spaceAfter=18),
        "heading": ParagraphStyle("heading", fontName="DocBold", fontSize=20, leading=24,
                                  spaceBefore=14, spaceAfter=10, keepWithNext=True),
        "sub": ParagraphStyle("sub", fontName="DocBold", fontSize=14, leading=18,
                              spaceBefore=12, spaceAfter=8, keepWithNext=True),
        "body": ParagraphStyle("body", fontName="Doc", fontSize=11, leading=15, spaceAfter=8),
        "cell": ParagraphStyle("cell", fontName="Doc", fontSize=10.5, leading=14),
        "thead": ParagraphStyle("thead", fontName="DocBold", fontSize=10.5, leading=14,
                                textColor=colors.white),
        "code": ParagraphStyle("code", fontName="Courier", fontSize=9, leading=12,
                               backColor=pale, spaceAfter=10),
        "quote": ParagraphStyle("quote", fontName="DocItalic", fontSize=12, leading=17,
                              leftIndent=16, rightIndent=16, spaceAfter=12,
                              allowWidows=False, allowOrphans=False),
    }
    for key in ["title", "heading", "sub", "body", "cell", "quote"]:
        styles[key].textColor = navy
    story = []
    html_parts = []
    consumed = set()

    def paragraph(text, style="body"):
        return Paragraph(inline(text, pdf=True), styles[style])

    def add_table(rows):
        if not rows:
            return
        count = len(rows[0])
        fractions = {2: [0.23, 0.77], 3: [0.22, 0.36, 0.42],
                     4: [0.09, 0.30, 0.34, 0.27]}.get(count, [1/count] * count)
        if rows[0][0] in ["ID", "Regel", "Schritt"]:
            fractions = {2:[0.08,0.92],3:[0.08,0.24,0.68],
                         4:[0.07,0.31,0.34,0.28]}.get(count, fractions)
        cells = [[paragraph(value, "thead" if n == 0 else "cell") for value in row]
                 for n, row in enumerate(rows)]
        table = Table(cells, colWidths=[content_width * part for part in fractions],
                      repeatRows=1, hAlign="LEFT")
        table.setStyle(TableStyle([
            ("BACKGROUND",(0,0),(-1,0),navy), ("ROWBACKGROUNDS",(0,1),(-1,-1),[colors.white,pale]),
            ("GRID",(0,0),(-1,-1),0.4,colors.HexColor("#CEDAE3")),
            ("VALIGN",(0,0),(-1,-1),"TOP"), ("LEFTPADDING",(0,0),(-1,-1),8),
            ("RIGHTPADDING",(0,0),(-1,-1),8), ("TOPPADDING",(0,0),(-1,-1),6),
            ("BOTTOMPADDING",(0,0),(-1,-1),6),
        ]))
        story.extend([table, Spacer(1,10)])

    class Svg(Flowable):
        def __init__(self, path, max_height=440):
            super().__init__()
            self.drawing = svg2rlg(str(path))
            if self.drawing is None:
                raise ValueError("SVG nicht lesbar: " + str(path))
            self.factor = min(content_width/self.drawing.width,
                              max_height/self.drawing.height, 1.0)
            self.width = self.drawing.width * self.factor
            self.height = self.drawing.height * self.factor
            self.hAlign = "CENTER"

        def draw(self):
            self.canv.saveState()
            self.canv.scale(self.factor,self.factor)
            renderPDF.draw(self.drawing,self.canv,0,0)
            self.canv.restoreState()

    def image(path, title, max_height=440):
        consumed.update([path, path.with_suffix(".puml")])
        story.extend([Svg(path,max_height),Spacer(1,10)])
        svg = path.read_text(encoding="utf-8")
        svg = svg[svg.index("<svg"):]
        source = path.with_suffix(".puml").read_text(encoding="utf-8")
        return ('<figure><figcaption>' + html.escape(title) + "</figcaption>" + svg
                + "</figure><details><summary>PlantUML-Quelle</summary><pre>"
                + html.escape(source) + "</pre></details>")

    story.append(paragraph("Architektur und Abläufe einer quellenunabhängigen SE-Anwendung","title"))
    story.append(paragraph("Implementierungsstand " + VERSION + " | Zielbild 1.3 | " + DATE))
    story.append(paragraph("Teil A enthält den Fachentwurf: B-01/B-02 sind umgesetzt, weitere Anwendungsfälle bleiben geplant. "
                           "Teil B beschreibt die implementierte technische Grundlage " + VERSION + ". "
                           "Teil C beschreibt geplante Fachbibliotheken, Quellenaggregation und Präsentation. "
                           "Anforderungen und offene Nachweise werden ausdrücklich gekennzeichnet."))
    story.append(paragraph("Lesepfad: Fachmodell, Anwendungsfälle, Architektur, Glossar, Ablauf, Thread-Vertrag, Anforderungen, "
                           "Teameinstieg, Review, Entscheidungen und Migration."))
    story.append(PageBreak())
    html_parts.append("<header><h1>Architektur und Abläufe einer quellenunabhängigen SE-Anwendung</h1>"
                      "<p>Implementierungsstand " + VERSION + " | Zielbild 1.3 | " + DATE
                      + '</p><p><a href="SIM_Architektur_UML.pdf">PDF öffnen</a></p></header>')
    html_parts.append("<nav>" + "".join('<a href="#' + section_id(name) + '">'
                      + html.escape(Path(name).stem) + "</a>" for name in SOURCES) + "</nav>")
    html_parts.append("<h1>Teil A: Fachlicher Arbeitsentwurf</h1>")
    story.append(paragraph("Teil A: Fachlicher Arbeitsentwurf", "title"))
    for name in SOURCES:
        if name == "docs/ARCHITECTURE.md":
            story.append(paragraph("Teil B: Implementierte Grundlage " + VERSION, "title"))
            html_parts.append("<h1>Teil B: Implementierte Grundlage " + VERSION + "</h1>")
        source = ROOT / name
        consumed.add(source)
        html_parts.append('<section id="' + section_id(name) + '">')
        for kind, value in blocks(source.read_text(encoding="utf-8")):
            if kind == "heading":
                level, text = value
                story.append(paragraph(text,"heading" if level == 1 else "sub"))
                html_parts.append("<h" + str(min(level+1,6)) + ">" + inline(text,source=source)
                                  + "</h" + str(min(level+1,6)) + ">")
            elif kind in ["paragraph","item","quote"]:
                story.append(paragraph(value,"quote" if kind == "quote" else "body"))
                tag = "blockquote" if kind == "quote" else "p"
                html_parts.append("<" + tag + ">" + inline(value,source=source) + "</" + tag + ">")
            elif kind == "code":
                story.append(Preformatted(value,styles["code"]))
                html_parts.append("<pre>" + html.escape(value) + "</pre>")
            elif kind == "table":
                add_table(value)
                html_parts.append("<table>" + "".join("<tr>" + "".join(
                    ("<th>" if i == 0 else "<td>") + inline(cell,source=source)
                    + ("</th>" if i == 0 else "</td>") for cell in row) + "</tr>"
                    for i,row in enumerate(value)) + "</table>")
            elif kind == "image":
                title, relative = value
                html_parts.append(image((source.parent/relative).resolve(),title))
        html_parts.append("</section>")
        story.append(PageBreak())

    target = OUT / "target-model.json"
    consumed.add(target)
    model = json.loads(target.read_text(encoding="utf-8"))
    story.append(paragraph("Teil C: Fachliches Zielbild (geplant)","title"))
    story.append(paragraph(model["scope"]))
    story.append(paragraph("Die Sichten 01-12 enthalten noch nicht implementierte Fachverträge. "
                           "Die technische Loader-Entscheidung OD-03 ist inzwischen getroffen. "
                           "Threadrollen dieser Zielsichten sind keine bereits vorhandenen zusätzlichen Threads."))
    story.append(PageBreak())
    html_parts.append("<section><h1>Teil C: Fachliches Zielbild (geplant)</h1><p>"
                      + html.escape(model["scope"]) + "</p></section>")
    for view in model["views"]:
        path = OUT / "diagrams" / (view["id"] + ".svg")
        story.append(paragraph("Zielbild: " + view["title"],"heading"))
        story.append(paragraph(view["intro"]))
        html_parts.append('<section id="' + view["id"] + '"><h2>Zielbild: '
                          + html.escape(view["title"]) + "</h2><p>"
                          + html.escape(view["intro"]) + "</p>")
        html_parts.append(image(path,view["title"],500))
        for note in view["notes"]:
            story.append(paragraph(note))
            html_parts.append("<p>" + html.escape(note) + "</p>")
        html_parts.append("</section>")
        story.append(PageBreak())
    for title, headers, key in [
        ("Geplante Fachbibliotheken",["Bibliothek","Verantwortung","Grenze"],"libraries"),
        ("Geplante Fachverträge",["Vertrag","Inhalt","Semantik"],"contracts"),
        ("Regeln des fachlichen Zielbilds",["ID","Festlegung"],"rules"),
        ("Entscheidungsstand und offene Punkte",["ID","Entscheidung","Klärung"],"decisions"),
        ("Abnahmekriterien für künftige Fachpfade",["ID","Kriterium","Ergebnis"],"acceptance"),
        ("Weitere Umsetzungsschritte",["Schritt","Umfang","Ziel"],"steps"),
    ]:
        story.append(paragraph(title,"heading"))
        add_table([headers] + model[key])
        html_parts.append("<section><h2>" + html.escape(title) + "</h2><table><tr>"
                          + "".join("<th>" + html.escape(x) + "</th>" for x in headers)
                          + "</tr>" + "".join("<tr>" + "".join("<td>" + html.escape(x)
                          + "</td>" for x in row) + "</tr>" for row in model[key]) + "</table></section>")
        story.append(PageBreak())
    story.append(paragraph("Technische Referenzen des Zielbilds","heading"))
    html_parts.append("<section><h2>Technische Referenzen des Zielbilds</h2>")
    for title,url,note in model["references"]:
        story.append(paragraph("[" + title + "](" + url + "): " + note))
        html_parts.append('<p><a href="' + html.escape(url) + '">' + html.escape(title)
                          + "</a>: " + html.escape(note) + "</p>")
    html_parts.append("</section>")

    def footer(canvas,document):
        canvas.saveState()
        canvas.setFont("Doc",9)
        canvas.setFillColor(navy)
        canvas.drawString(margin,height-22,"SE-Anwendung | Architektur und Abläufe | " + VERSION + " | " + DATE)
        canvas.drawString(margin,21,"Teil A: Fachentwurf / Teil B: Implementierung / Teil C: Gesamtziel")
        canvas.drawRightString(width-margin,21,"Seite " + str(document.page))
        canvas.restoreState()

    class Document(SimpleDocTemplate):
        def afterFlowable(self,flowable):
            if isinstance(flowable,Paragraph) and flowable.style.name in ["heading","title"]:
                bookmark = "page-" + str(self.page) + "-" + str(self.seq.nextf("heading"))
                self.canv.bookmarkPage(bookmark)
                self.canv.addOutlineEntry(flowable.getPlainText(),bookmark,0,False)

    pdf_path = OUT / "SIM_Architektur_UML.pdf"
    # Erst vollständig bauen, dann ersetzen: ein fehlgeschlagener Export darf
    # die letzte lesbare PDF nicht teilweise überschreiben.
    pending_pdf = pdf_path.with_suffix(".tmp.pdf")
    Document(str(pending_pdf),pagesize=(width,height),leftMargin=margin,rightMargin=margin,
             topMargin=36,bottomMargin=33,title="SE-Anwendung: Architektur und Abläufe " + VERSION,
             author="",subject="Implementierte Backend-Steuerung und geplantes fachliches Zielbild").build(
                 story,onFirstPage=footer,onLaterPages=footer)
    pending_pdf.replace(pdf_path)
    css = """body{margin:0;background:#edf2f6;color:#193b55;font:16px/1.6 system-ui,Arial,sans-serif}
main{max-width:1450px;margin:auto;padding:32px}section{background:white;margin:24px 0;padding:32px;border-radius:8px}
nav{display:flex;flex-wrap:wrap;gap:14px}a{color:#1f628a}table{border-collapse:collapse;width:100%;font-size:14px}
td,th{border:1px solid #cedae3;padding:10px;text-align:left;vertical-align:top}th{background:#193b55;color:white}
tr:nth-child(even){background:#f1f6fa}pre{white-space:pre-wrap;background:#f1f6fa;padding:18px;font:13px/1.5 monospace}
code{font-size:.92em}figure{margin:20px 0;overflow:auto;text-align:center}svg{width:100%;height:auto;max-height:900px}
blockquote{border-left:4px solid #1f628a;margin:16px 0;padding:12px 20px;background:#f1f6fa}
@media print{body{background:white}main{padding:0}section{break-before:page;border-radius:0}details{display:none}}"""
    html_path = OUT / "SIM_Architektur_UML.html"
    html_path.write_text('<!doctype html><html lang="de"><head><meta charset="utf-8">'
                         '<meta name="viewport" content="width=device-width, initial-scale=1">'
                         '<title>SE-Anwendung: Architektur und Abläufe ' + VERSION + '</title><style>'
                         + css + "</style></head><body><main>\n" + "\n".join(html_parts)
                         + "\n</main></body></html>\n",encoding="utf-8",newline="\n")
    consumed.update([ROOT / "scripts/build_architecture_docs.py", ROOT / "scripts/check_documentation.py",
                     OUT / "diagrams/index.json", OUT / "diagrams/style.iuml"])
    inputs = {path.relative_to(ROOT).as_posix():digest(path)
              for path in sorted(consumed)}
    outputs = {path.name:digest(path)
               for path in [html_path,pdf_path]}
    (OUT / "document-build.json").write_text(json.dumps({
        "version":VERSION,"date":DATE,"inputs":inputs,"outputs":outputs,
        "note":"Quellenbezüge des Exports; Prüfnachweise stehen separat in PRUEFUNG.json."
    },indent=2,ensure_ascii=False)+"\n",encoding="utf-8",newline="\n")
    print("HTML und PDF aus",len(SOURCES),"Markdown-Quellen und",len(diagrams),"UML-Sichten erzeugt.")


if __name__ == "__main__":
    main()
