#!/usr/bin/env python3
"""
generate_cli_docx.py
Simple script (ASCII-only) to convert the existing markdown file to a DOCX
and to create two simple PNG diagrams using Pillow. The script avoids
non-ASCII text to prevent encoding issues.

Requirements:
  pip install python-docx Pillow

Usage:
  C:/msys64/ucrt64/bin/python3.12.exe generate_cli_docx.py
"""
from pathlib import Path
from docx import Document
from docx.shared import Inches
from PIL import Image, ImageDraw, ImageFont
import textwrap

BASE_DIR = Path(__file__).resolve().parents[1]  # Core/Src/service
MD_FILE = BASE_DIR / 'cli_usart_design.md'
OUT_DOCX = BASE_DIR / 'cli_usart_design.docx'
IMG_DIR = BASE_DIR / 'doc_images'
IMG_DIR.mkdir(parents=True, exist_ok=True)


def create_flow_diagram(path: Path, title: str, boxes: list, arrows: list, size=(900, 420)):
    img = Image.new('RGB', size, color='white')
    d = ImageDraw.Draw(img)
    try:
        font = ImageFont.truetype('arial.ttf', 14)
    except Exception:
        font = ImageFont.load_default()

    # title
    d.text((10, 8), title, fill='black', font=font)

    # box layout
    n = len(boxes)
    margin = 24
    box_w = (size[0] - margin * 2) // max(n, 1) - 20
    box_h = 100
    y = 60
    positions = []
    for i, txt in enumerate(boxes):
        x = margin + i * (box_w + 20)
        positions.append((x, y, x + box_w, y + box_h))
        d.rectangle([x, y, x + box_w, y + box_h], outline='black', width=2)
        lines = textwrap.wrap(txt, width=24)
        ty = y + 8
        for line in lines:
            d.text((x + 8, ty), line, fill='black', font=font)
            ty += 16

    for a in arrows:
        src, dst = a
        if src < 0 or src >= len(positions) or dst < 0 or dst >= len(positions):
            continue
        sx = (positions[src][0] + positions[src][2]) // 2
        sy = positions[src][3]
        dx = (positions[dst][0] + positions[dst][2]) // 2
        dy = positions[dst][1]
        d.line([(sx, sy), (dx, dy)], fill='black', width=2)
        ah = 8
        d.polygon([(dx, dy), (dx - ah, dy - ah), (dx + ah, dy - ah)], fill='black')

    img.save(path)


def main():
    # create diagrams
    flow1 = IMG_DIR / 'isr_dispatch.png'
    create_flow_diagram(
        flow1,
        'ISR: CliUsart_ProceedSymbol (simplified)',
        ['Receive byte', 'Escape state?', 'Control char?', 'Printable char?'],
        [(0, 1), (1, 2), (2, 3)],
    )

    flow2 = IMG_DIR / 'main_loop_flow.png'
    create_flow_diagram(
        flow2,
        'Main-loop: CliUsart_process (simplified)',
        ['Process cmd flag', 'Process delete range', 'Process insert', 'Redraw & Send'],
        [(0, 1), (1, 2), (2, 3)],
    )

    if not MD_FILE.exists():
        print('Markdown file not found:', MD_FILE)
        return

    with MD_FILE.open('r', encoding='utf-8', errors='replace') as f:
        md = f.read()

    lines = md.splitlines()
    doc = Document()
    doc.add_heading('CLI USART Design (generated)', level=1)
    doc.add_paragraph('Auto-generated description and diagrams.')

    for line in lines:
        if line.startswith('# '):
            doc.add_heading(line[2:].strip(), level=1)
        elif line.startswith('## '):
            doc.add_heading(line[3:].strip(), level=2)
        elif line.startswith('- '):
            doc.add_paragraph(line[2:].strip(), style='List Bullet')
        elif line.strip() == '':
            doc.add_paragraph('')
        else:
            wrapped = textwrap.fill(line, width=100)
            doc.add_paragraph(wrapped)

    doc.add_page_break()
    doc.add_heading('Diagrams', level=2)
    doc.add_paragraph('ISR dispatch diagram:')
    doc.add_picture(str(flow1), width=Inches(6))
    doc.add_paragraph('Main-loop flow diagram:')
    doc.add_picture(str(flow2), width=Inches(6))

    doc.save(str(OUT_DOCX))
    print('DOCX created at:', OUT_DOCX)


if __name__ == '__main__':
    main()
