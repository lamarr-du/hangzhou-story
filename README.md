# 杭州 · 一城江湖

一滴水落进西湖。沿着水声，镜头从茶园翻过天目山，穿行于千岛、峡谷与古镇，最终在钱塘江迎上一道潮头。白浪化作体育场的花瓣，城市里的灯光汇成月色，重新映在三潭印月的水面。

![缩略图](缩略图.jpg)

本项目用 C++17 实现 CPU 光栅化，Python 生成中英文字幕、音乐、音效并编排镜头，FFmpeg 负责编码、合片与读回。场景、动作和波形均由程序生成，无外部图片、视频、声音采样或模型。字幕使用 Noto CJK 字体。

项目最初构想的idea详见[《剧本》](idea.md)，本次修订的镜头和测量范围见[《修订记录》](修订记录.md)。

## 成片规格

- 横版 16∶9，1920 × 1080，30 fps，120 秒。另导出 1280 × 720 观看版。
- H.264，BT.709，YUV 4∶2∶0，立体声 AAC，48 kHz。独立乐曲为 16 位立体声 PCM WAV。
- 无旁白。图像采用青绿山水、暖色烟雨与蓝金夜景三组色调，地名和区县在部分镜头左下角显示，章句替代部分地点字幕。完整地名可查《分镜表》。
- 地标、古迹、风俗和江潮采用艺术化几何建模。桥孔数、石塔、玉琮、花瓣屋顶、球形会议中心等用于辨识地点。山川轮廓、建筑间距、航线、人物、玉纹均为创作，不能用于地理测绘、文物鉴定或建筑复原。第 27、28 镜是数字城市想象。

## 运行

首次运行请先阅读《运行说明.txt》。安装依赖后执行 `bash quick-check.sh` 可以验证编译和四镜试渲。

开发环境为 Linux x86-64，使用 GCC 14、Python 3.12、NumPy、SciPy、Pillow、FFmpeg 与 ffprobe。FFmpeg 需支持 libx264 与 AAC。Linux 下，`titles.py` 优先读取 `/usr/share/fonts/opentype/noto/` 中的 Noto Serif CJK Bold 和 Noto Sans CJK Regular（TTC 简体中文索引 2）。Windows 或缺少对应系统字体时使用项目内的 OTF 文件。

首次从 Git 克隆后，在仓库根目录执行 `python download_fonts.py`（Linux 可用 `python3`）。Windows 渲染和所有平台的 `pack.py` 打包都需要这两个文件。

脚本仅使用 Python 标准库，从 [Noto CJK 官方仓库](https://github.com/notofonts/noto-cjk/tree/f8d157532fbfaeda587e826d4cd5b21a49186f7c) 下载约 40 MiB 的字体到 `fonts/sans.otf` 和 `fonts/serif.otf`，并校验 SHA-256。已通过校验的文件无需联网。若已有文件校验失败，请先将其移走再重试。字体许可见 `fonts/OFL.txt`。

在解压后的源码目录中执行下列命令。完整重渲染会覆盖该目录内 work、out 中的同名文件，建议留出至少 3 GB 空间。

```sh
python3 -m pip install -r requirements.txt
bash make-film
```

可只生成一组静帧。下例按秒指定时间点。

```sh
mkdir -p proof work out
python3 titles.py 1920
bash build
python3 test.py 1920 6 26 44.9 51 89.5 99 118
```

修改场景后，在已有完整分镜的同一目录运行。例如只重渲第 7、25 镜并重新合片。

```sh
bash build
python3 shoot.py 7 25
python3 finish.py
```

运行 python3 score.py 可单独重做音乐。执行 bash sample.sh 可生成 960 × 540 的无声运镜样片。全流程的 SIZE 环境变量可以指定宽度，例如 SIZE=3840 bash make-film。该参数用于尝试更高分辨率，交付物只验证了 1080p 母版和 720p 观看版。更换分辨率时请在单独目录运行，避免混用不同尺寸的分镜。不同处理器和软件版本的浮点计算、字体及编码结果可能略有差异。

## 制作结构

| 文件 | 用途 |
|---|---|
| film.cpp | 透视相机、深度缓冲、三角形光栅化、旋转体、分形噪声、天空、水面与倒影、西湖石塔 |
| detail.h、jiangnan.h | 光照插值、曲面、木船、行人、树木、苏堤石拱桥 |
| islands.h | 千岛湖高程、林冠、游船、航迹与尾流间隙检查 |
| culinary.h、porcelain.h | 炒茶手势、炒锅、茶叶、青花碗、双筷与面条 |
| verify_motion.py | 重新采样三个镜头的运动约束 |
| scenes.h | 山地、茶树、手艺、拱桥、街巷、潮水、城市与体育场等镜头 |
| end.h | 时间轴、镜头调度、纸面颗粒、色彩与 RGB 帧输出 |
| titles.py、legend.h | 字体排印、印章、题字、地点字幕和淡入淡出 |
| score.py | 《潮生》60 小节总谱、音色合成、环境声和混音 |
| shoot.py、finish.py | 分镜渲染、拼接、声音封装、逐帧检查、缩略图及轻量版导出 |
| test.py、sample.sh | 快速检查静帧和镜头运动 |

## 声画对应

以每分钟 120 拍为网格，四拍一小节。洞箫感主旋律从 A 音上行至 D、E、升 F，弦乐和铜管在千岛湖延展主题。良渚段压低音区，街巷段用拨弦模仿竹骨与雨滴的节奏。第 79.5 秒留出半秒呼吸，第 80 秒进入潮头主题，88 秒以低鼓强调回头潮，96 秒随大莲花转回 D 大调主旋律。112 秒落下终止和弦，115 秒回到箫声，余音渐隐。

器乐音色用谐波波表、滤波噪声、包络、微小失谐及延时合成。混响使用程序生成的脉冲响应。音乐和效果声分别进入母带处理。out/Undertow.wav 只有音乐，work/full.wav 含水滴、鸟声、雨声、浪声与转场音效。

## 输出

out/Hangzhou.mp4 是母版，out/Hangzhou-720p.mp4 是观看版，执行 `bash export-small.sh` 可以额外生成轻量版 out/Hangzhou-small.mp4，out/Storyboard.jpg 汇集三十个镜头的代表帧。work 中保留分镜视频、字幕蒙版、混音 WAV、拼接清单和逐帧统计。统计每行依次记录帧号、平均亮度、亮度标准差与平均帧间变化量。

另有独立工具 compare.py。若同时保留第一版工程，可执行 `python3 compare.py 第一版工程目录`，读取两版 work 内的分镜并导出左右同步的四镜对比。重建修订版正片不依赖初版文件。

编译后运行 `python3 stills.py` 可从几何场景直接输出四张 3840 × 2160 的无字剧照，保存在 out/Hangzhou-Stills-4K.zip。
