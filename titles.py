from PIL import Image, ImageFont, ImageDraw, ImageFilter
from pathlib import Path
import sys

w = int(sys.argv[1])
sc = w / 1920


def s(x):
    return round(x * sc)


rows = """三潭印月|THREE POOLS MIRRORING THE MOON|西湖区
西湖晨曦|WEST LAKE AT DAWN|西湖区
苏堤春晓|SU CAUSEWAY|西湖区
龙井茶园|LONGJING TEA GARDENS|西湖区
龙井炒茶|PAN-FIRED LONGJING|西湖区
天目山|TIANMU MOUNTAIN|临安区
千岛湖|QIANDAO LAKE|淳安县
新安江|XIN’AN RIVER|建德市
富春江小三峡|FUCHUN GORGE|桐庐县
富春山居|ALONG THE FUCHUN RIVER|富阳区
良渚古城遗址|LIANGZHU CITY RUINS|余杭区
良渚玉琮|LIANGZHU JADE CONG|余杭区
塘栖广济桥|GUANGJI BRIDGE · TANGQI|临平区
运河拱宸桥|GONGCHEN BRIDGE|拱墅区
西湖绸伞|WEST LAKE SILK PARASOL|拱墅区
河坊街|HEFANG STREET|上城区
片儿川|PIAN’ERCHUAN NOODLES|上城区
湘湖晚照|XIANG LAKE AT DUSK|萧山区
西兴古镇|XIXING ANCIENT TOWN|滨江区
钱塘江畔|QIANTANG RIVERBANK|钱塘区
钱塘涌潮|QIANTANG TIDAL BORE|钱塘区
追潮|ALONG THE CREST|钱塘区
美女坝回头潮|RETURNING TIDE AT MEINÜ DAM|萧山区
江潮|THE TIDE|钱塘江
杭州奥体中心|HANGZHOU OLYMPIC SPORTS CENTRE|滨江区
钱江新城|QIANJIANG NEW CITY|上城区
滨江高新区|BINJIANG HIGH-TECH ZONE|滨江区
未来之城|A CITY IMAGINED|杭州
钱江两岸|HANGZHOU BY NIGHT|杭州
三潭印月|THREE POOLS MIRRORING THE MOON|西湖区""".splitlines()
Path("work").mkdir(exist_ok=True)
Path("locations.txt").write_text("\n".join(rows) + "\n")


def pic(W, H):
    global img, d
    img = Image.new("RGBA", (s(W), s(H)))
    d = ImageDraw.Draw(img)


ivory = "#fff8e2"
gold = "#ffdf99"


def txt(x, y, string, sz, spacing=0, style="c", color=ivory, center=False):
    file = (
        "/usr/share/fonts/opentype/noto/Noto"
        + ("SerifCJK-Bold" if style == "c" else "SansCJK-Regular")
        + ".ttc"
    )
    local = Path(__file__).resolve().parent / "fonts" / ("serif.otf" if style == "c" else "sans.otf")
    if sys.platform == "win32" or not Path(file).exists():
        font = ImageFont.truetype(str(local), s(sz))
    else:
        font = ImageFont.truetype(file, s(sz), index=2)
    l = sum(font.getlength(i) for i in string) + (len(string) - 1) * s(spacing)
    x = s(x) - l * center * 0.5
    for i in string:
        d.text((round(x), s(y)), i, font=font, anchor="lm", fill=color)
        x += font.getlength(i) + s(spacing)


def stamp(x, y, name="杭州", z=1):
    width = 39 * z
    h = (len(name) * 30 + 13) * z
    d.rounded_rectangle(
        (s(x), s(y), s(x + width), s(y + h)),
        radius=s(4 * z),
        fill="#b43b29",
        outline="#f1a76d",
        width=max(1, s(1.2 * z)),
    )
    for j, c in enumerate(name):
        txt(x + width / 2, y + (19 + 30 * j) * z, c, 26 * z, center=True)


def save(i):
    shadow = Image.new("RGBA", img.size, "#041d25")
    shadow.putalpha(
        img.getchannel("A")
        .filter(ImageFilter.MaxFilter(2 * max(1, s(2)) + 1))
        .filter(ImageFilter.GaussianBlur(s(6)))
    )
    o = Image.alpha_composite(shadow, img)
    Path(f"work/text{i}").write_bytes(
        bytes(f"{o.width} {o.height}\n", "ascii") + o.tobytes()
    )


for i, row in enumerate(rows, 1):
    cn, en, region = row.split("|")
    pic(800, 172)
    stamp(28, 82 - (len(region) * 30 + 13) * 0.5, region)
    txt(88, 59, cn, 49, 8)
    txt(91, 111, en, 18, 3.1, "s", gold)
    save(i)
for i, row in enumerate(
    [
        "山水之间，自有天地",
        "五千年，文明在此生长",
        "千年风雅，寻常人家",
        "潮起钱塘",
        "向未来，奔流不息",
        "中国 · 杭州",
    ],
    31,
):
    pic(1350, 180)
    txt(675, 84, row, 65 if i != 34 else 90, 14, center=True)
    save(i)
pic(1100, 660)
txt(517, 173, "杭州", 207, 42, center=True)
stamp(806, 123, z=1.26)
txt(550, 331, "HANGZHOU", 26, 14, "s", gold, True)
txt(550, 440, "一城江湖", 64, 25, "c", ivory, True)
for x in [206, 753]:
    d.line((s(x), s(445), s(x + 141), s(445)), gold, width=max(1, s(2)))
txt(550, 559, "千年风雅 · 万象杭州", 29, 10, center=True)
save(37)
