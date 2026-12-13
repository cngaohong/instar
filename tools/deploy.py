"""把 GUI 版打成可直接双击运行的分发包，放到项目顶层目录。

用法：
    python tools/deploy.py                 # 部署到工程上一级（工作区顶层）
    python tools/deploy.py --dest D:\\app   # 指定目标目录

只复制运行必需的文件：可执行文件、Qt 运行库、平台插件、地名库、星历数据。
测试程序、构建中间产物、Qt 翻译文件都不复制。
"""
import argparse
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SRC = os.path.join(ROOT, "build-qt", "src", "gui")
EXE_NAME = "instar.exe"

# Qt 运行时要一起带走的插件目录。
PLUGIN_DIRS = ("platforms", "styles", "imageformats", "iconengines",
               "tls", "generic", "networkinformation")


def copy_file(src, dst):
    """复制并返回是否真的写入了文件（大小与时间戳都新则跳过）。"""
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    if os.path.exists(dst) and os.path.getsize(src) == os.path.getsize(dst) \
            and os.path.getmtime(src) <= os.path.getmtime(dst):
        return False
    shutil.copy2(src, dst)
    return True


def main():
    parser = argparse.ArgumentParser(description="部署 Jyotish Studio 分发包")
    parser.add_argument("--dest", default=os.path.dirname(ROOT),
                        help="目标目录，默认是工作区顶层")
    parser.add_argument("--src", default=SRC, help="构建产物目录")
    args = parser.parse_args()

    src = os.path.abspath(args.src)
    dest = os.path.abspath(args.dest)
    exe = os.path.join(src, "instar.exe")
    if not os.path.exists(exe):
        sys.exit("找不到 %s，先编译 GUI 版本" % exe)

    # (源文件, 目标相对路径)
    plan = [(exe, EXE_NAME)]

    for name in sorted(os.listdir(src)):
        if name.lower().endswith(".dll"):
            plan.append((os.path.join(src, name), name))

    for sub in PLUGIN_DIRS:
        path = os.path.join(src, sub)
        if not os.path.isdir(path):
            continue
        for name in os.listdir(path):
            if name.lower().endswith(".dll"):
                plan.append((os.path.join(path, name), os.path.join(sub, name)))

    for name in ("cities.csv", "zone_offsets.csv"):
        path = os.path.join(ROOT, "data", name)
        if os.path.exists(path):
            plan.append((path, os.path.join("data", name)))

    ephe = os.path.join(ROOT, "ephe")
    if os.path.isdir(ephe):
        for name in os.listdir(ephe):
            if name.endswith(".se1"):
                plan.append((os.path.join(ephe, name), os.path.join("ephe", name)))

    os.makedirs(dest, exist_ok=True)
    updated = 0
    total = 0
    for source, relative in plan:
        if copy_file(source, os.path.join(dest, relative)):
            updated += 1
        total += os.path.getsize(source)

    print("部署完成 → %s" % os.path.join(dest, EXE_NAME))
    print("%d 个文件（本次更新 %d 个），共 %.1f MB"
          % (len(plan), updated, total / 1048576.0))


if __name__ == "__main__":
    main()
