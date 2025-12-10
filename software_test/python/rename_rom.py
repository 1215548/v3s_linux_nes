# -*- coding: utf-8 -*-
"""
Python 2.7 on Ubuntu: 将 [001] 桌面类 - 撞球传说.nes → zhuangqushuoshuo.nes
路径示例: /home/ubt/桌面/rom
"""

import os
from pypinyin import lazy_pinyin

# ====== 配置区 ======
directory = u"/home/ubt/桌面/rom"   # 注意：使用 Unicode 字符串（加 u 前缀）
# ===================

# 确保 directory 是 unicode
if not isinstance(directory, unicode):
    directory = directory.decode('utf-8')

for filename in os.listdir(directory):
    # filename 是 str（UTF-8 编码的字节），需 decode 为 unicode
    if isinstance(filename, str):
        filename = filename.decode('utf-8')

    full_path = os.path.join(directory, filename)
    
    if not os.path.isfile(full_path):
        continue

    name, ext = os.path.splitext(filename)

    if u"] " in name and u" - " in name:
        try:
            # 提取中文游戏名
            chinese_part = name.split(u" - ", 1)[1].strip()

            # 转拼音（返回 unicode 列表）
            pinyin = u''.join(lazy_pinyin(chinese_part)).lower()

            # 新文件名（unicode）
            new_filename = pinyin + ext.lower()
            new_full_path = os.path.join(directory, new_filename)

            # 处理重名
            counter = 1
            while os.path.exists(new_full_path):
                new_filename = u"{}_{}{}".format(pinyin, counter, ext.lower())
                new_full_path = os.path.join(directory, new_filename)
                counter += 1

            # 重命名：在 Ubuntu 下，os.rename 接受 unicode 路径（Python 2.7 + UTF-8 环境）
            os.rename(full_path, new_full_path)

            print(u"✅ {} -> {}".format(filename, new_filename).encode('utf-8'))

        except Exception as e:
            print(u"❌ 失败: {} | 错误: {}".format(filename, unicode(e)).encode('utf-8'))