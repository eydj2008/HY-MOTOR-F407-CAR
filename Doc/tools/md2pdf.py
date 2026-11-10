# -*- coding: utf-8 -*-
"""Doc/*.md -> 同名 PDF（Markdown -> 带样式 HTML -> Edge 无头打印）。

用法:
    python Doc/tools/md2pdf.py                    # 转换 Doc/Motorf_3阶算法对比说明.md
    python Doc/tools/md2pdf.py 其他文档.md        # 转换指定文件

依赖: 仅 Python 标准库 + 本机 Microsoft Edge。
Mermaid 代码块在 PDF 中会用等价的 ASCII 流程图替代（PDF 无法渲染 mermaid）。
"""
import html
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
DOC = os.path.dirname(HERE)
DEFAULT_MD = os.path.join(DOC, "Motorf_3阶算法对比说明.md")

EDGE_CANDIDATES = [
    r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
    r"C:\Program Files\Microsoft\Edge\Application\msedge.exe",
]

FLOW_ART = [
    r"""
  DMX / RXDData[]
        |
        v
  TestMotorFucn()          <-- 任务上下文
        |
        v
  ControlData / VMaxControl
        |
        v
  TIM1 每 300us 中断
        |
        v
 +-----------------------------------+
 |  够不够减速 ?                     |   <-- 反应式判断
 |  s32PosBrake  vs  userPosGap      |
 +-----------------------------------+
        |  够                 | 不够
        v                     v
  acc += J*dt            切 jerk 段 / 反转标志
  v   += acc*dt                 |
  pos += v*dt                   |
        +-----------+-----------+
                    v
          VRpsTosinadd()  变细分 sinadd
                    v
            查正弦表 -> PWM
""",
    r"""
  SetTarget()   只投递请求
        |
        v
  ControlLoop()   1ms
        |
        v
  ConsumeRequests  (临界区保护)
        |
        v
  Jerk7_Plan()   一次算完整条轨迹
        |
        v
  SolvePeakVel   二分求峰值速度 vp
        |
        v
  段表 seg0..seg7  (Tj / Ta / Tv 已确定)
        |
        v
  Planner_Update  查段 + 三次多项式
        |
        v
  PID + 前馈  ->  Motor_OutputCallback
""",
]

CSS = """
@page { size: A4; margin: 16mm 14mm 16mm 14mm; }
* { box-sizing: border-box; }
body {
  font-family: "Microsoft YaHei", "Segoe UI", "Emoji", sans-serif;
  font-size: 10.2pt; line-height: 1.62; color: #1f2933; margin: 0;
  -webkit-print-color-adjust: exact; print-color-adjust: exact;
}
h1 { font-size: 21pt; color: #fff; background: #2b6cb0;
     padding: 10px 14px; margin: 0 0 14px 0; border-radius: 4px; letter-spacing: 1px; }
h2 { font-size: 14.5pt; color: #1a4971; border-left: 6px solid #2b6cb0;
     padding: 2px 0 2px 10px; margin: 20px 0 10px 0; page-break-after: avoid; }
h3 { font-size: 11.8pt; color: #2c5282; margin: 14px 0 6px 0; page-break-after: avoid; }
p { margin: 6px 0; }
hr { border: none; border-top: 1px solid #cbd5e0; margin: 14px 0; }
blockquote { background: #ebf8ff; border-left: 4px solid #3182ce; margin: 8px 0;
             padding: 8px 12px; color: #1a365d; border-radius: 3px; page-break-inside: avoid; }
blockquote p { margin: 3px 0; }
code { background: #edf2f7; color: #c7254e; padding: 1px 4px; border-radius: 3px;
       font-family: Consolas, "Courier New", monospace; font-size: 9pt; }
pre { background: #f7fafc; border: 1px solid #dde3ea; border-left: 4px solid #2b6cb0;
      padding: 8px 10px; margin: 8px 0; border-radius: 3px;
      font-family: Consolas, "Courier New", monospace; font-size: 8.4pt;
      line-height: 1.45; white-space: pre-wrap; word-break: break-all; page-break-inside: avoid; }
pre.flow { background: #f0f7ff; border-left-color: #3182ce; font-size: 8.2pt; }
pre code { background: none; color: inherit; padding: 0; font-size: inherit; }
table { border-collapse: collapse; width: 100%; margin: 8px 0; font-size: 8.8pt; page-break-inside: avoid; }
th { background: #2b6cb0; color: #fff; font-weight: 600; border: 1px solid #2b6cb0;
     padding: 5px 6px; text-align: left; }
td { border: 1px solid #cbd5e0; padding: 4px 6px; vertical-align: top; }
tr:nth-child(even) td { background: #f7fafc; }
ul, ol { margin: 6px 0; padding-left: 22px; }
li { margin: 3px 0; }
strong { color: #1a202c; }
"""


def esc(text):
    text = text.replace("<br>", "\x00BR\x00")
    text = html.escape(text, quote=False)
    return text.replace("\x00BR\x00", "<br>")


def inline(text):
    parts = re.split(r"(`[^`]+`)", text)
    out = []
    for p in parts:
        if len(p) > 2 and p.startswith("`") and p.endswith("`"):
            out.append("<code>" + html.escape(p[1:-1], quote=False) + "</code>")
        else:
            t = esc(p)
            t = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", t)
            t = re.sub(r"(?<![\*\w])\*([^\*\n]+)\*(?!\*)", r"<em>\1</em>", t)
            out.append(t)
    return "".join(out)


def split_row(row):
    row = row.strip()
    if row.startswith("|"):
        row = row[1:]
    if row.endswith("|"):
        row = row[:-1]
    return [c.strip() for c in row.split("|")]


def md_to_html(md_path):
    with open(md_path, "r", encoding="utf-8") as f:
        lines = f.read().splitlines()

    body, i, n = [], 0, len(lines)
    in_code, code_buf, code_cls, flow_idx = False, [], "", 0

    while i < n:
        raw = lines[i]
        s = raw.strip()

        if s.startswith("```"):
            if not in_code:
                in_code, code_buf = True, []
                code_cls = "flow" if s[3:].strip() == "mermaid" else ""
            else:
                in_code = False
                if code_cls == "flow":
                    art = FLOW_ART[flow_idx] if flow_idx < len(FLOW_ART) else ""
                    flow_idx += 1
                    body.append('<pre class="flow">' + html.escape(art.strip("\n")) + "</pre>")
                else:
                    body.append('<pre class="' + code_cls + '"><code>'
                                + html.escape("\n".join(code_buf)) + "</code></pre>")
                code_buf, code_cls = [], ""
            i += 1
            continue

        if in_code:
            code_buf.append(raw)
            i += 1
            continue

        if not s:
            i += 1
            continue

        if s == "---":
            body.append("<hr/>")
            i += 1
            continue

        m = re.match(r"^(#{1,6})\s+(.*)$", s)
        if m:
            lv = len(m.group(1))
            body.append(f"<h{lv}>{inline(m.group(2).strip())}</h{lv}>")
            i += 1
            continue

        if s.startswith("|") and i + 1 < n and re.match(r"^\|[\s:\-\|]+\|$", lines[i + 1].strip()):
            header = split_row(s)
            i += 2
            rows = []
            while i < n and lines[i].strip().startswith("|"):
                rows.append(split_row(lines[i].strip()))
                i += 1
            t = ["<table><thead><tr>"]
            t += ["<th>" + inline(h) + "</th>" for h in header]
            t.append("</tr></thead><tbody>")
            for r in rows:
                t.append("<tr>" + "".join("<td>" + inline(c) + "</td>" for c in r) + "</tr>")
            t.append("</tbody></table>")
            body.append("".join(t))
            continue

        if s.startswith(">"):
            buf = []
            while i < n and lines[i].strip().startswith(">"):
                buf.append(re.sub(r"^\s*>\s?", "", lines[i]))
                i += 1
            body.append("<blockquote>"
                        + "".join("<p>" + inline(b) + "</p>" for b in buf if b.strip())
                        + "</blockquote>")
            continue

        if re.match(r"^\d+\.\s+", s):
            items = []
            while i < n:
                cs = lines[i].strip()
                m2 = re.match(r"^\d+\.\s+(.*)$", cs)
                if m2:
                    items.append(m2.group(1))
                    i += 1
                elif cs and items and lines[i].startswith("   "):
                    items[-1] += " " + cs
                    i += 1
                else:
                    break
            body.append("<ol>" + "".join("<li>" + inline(x) + "</li>" for x in items) + "</ol>")
            continue

        if re.match(r"^[-*]\s+", s):
            items = []
            while i < n:
                cs = lines[i].strip()
                m2 = re.match(r"^[-*]\s+(.*)$", cs)
                if m2:
                    items.append(m2.group(1))
                    i += 1
                elif cs and items and (lines[i].startswith("  ") or lines[i].startswith("\t")):
                    items[-1] += " " + cs
                    i += 1
                else:
                    break
            body.append("<ul>" + "".join("<li>" + inline(x) + "</li>" for x in items) + "</ul>")
            continue

        buf = [s]
        i += 1
        while i < n:
            ns = lines[i].strip()
            if (not ns or ns.startswith(("```", "#", ">", "|")) or ns == "---"
                    or re.match(r"^[-*]\s+", ns) or re.match(r"^\d+\.\s+", ns)):
                break
            buf.append(ns)
            i += 1
        body.append("<p>" + inline(" ".join(buf)) + "</p>")

    title = os.path.splitext(os.path.basename(md_path))[0]
    return ("<!DOCTYPE html><html lang=\"zh-CN\"><head><meta charset=\"utf-8\"/>"
            f"<title>{html.escape(title)}</title><style>{CSS}</style></head><body>"
            + "\n".join(body) + "</body></html>")


def find_edge():
    for p in EDGE_CANDIDATES:
        if os.path.exists(p):
            return p
    return None


def main():
    md = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_MD
    if not os.path.exists(md):
        print("找不到输入文件:", md)
        return 1

    doc = os.path.dirname(os.path.abspath(md))
    base = os.path.splitext(os.path.basename(md))[0]
    tmp_html = os.path.join(doc, "_tmp_md.html")
    tmp_pdf = os.path.join(doc, "_tmp_out.pdf")
    final_pdf = os.path.join(doc, base + ".pdf")
    profile = os.path.join(doc, "_edge_profile")

    with open(tmp_html, "w", encoding="utf-8") as f:
        f.write(md_to_html(md))
    print("HTML  ->", tmp_html)

    edge = find_edge()
    if not edge:
        print("未找到 Microsoft Edge，无法打印 PDF")
        return 2

    if os.path.exists(tmp_pdf):
        os.remove(tmp_pdf)

    subprocess.run([edge, "--headless=new", "--disable-gpu", "--no-first-run",
                    "--no-pdf-header-footer", f"--user-data-dir={profile}",
                    f"--print-to-pdf={tmp_pdf}",
                    "file:///" + tmp_html.replace("\\", "/")],
                   check=False, timeout=180)

    for _ in range(40):
        if os.path.exists(tmp_pdf) and os.path.getsize(tmp_pdf) > 1024:
            break
        time.sleep(0.5)
    else:
        print("PDF 生成失败")
        return 3

    if os.path.exists(final_pdf):
        os.remove(final_pdf)
    os.replace(tmp_pdf, final_pdf)
    print("PDF   ->", final_pdf, os.path.getsize(final_pdf), "bytes")

    for p in (tmp_html,):
        try:
            os.remove(p)
        except OSError:
            pass
    for root, dirs, files in os.walk(profile, topdown=False):
        for name in files:
            try:
                os.remove(os.path.join(root, name))
            except OSError:
                pass
        for name in dirs:
            try:
                os.rmdir(os.path.join(root, name))
            except OSError:
                pass
    try:
        os.rmdir(profile)
    except OSError:
        pass
    return 0


if __name__ == "__main__":
    sys.exit(main())
