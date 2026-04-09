#!/usr/bin/env python3
import os
import re

def fix_includes_in_file(filepath):
    with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
        content = f.read()
    
    # 检查是否已经包含stddefs.h
    if '#include "ccode/utils/stddefs.h"' in content:
        return False
    
    # 查找标准库头文件包含
    std_includes = []
    lines = content.split('\n')
    
    for i, line in enumerate(lines):
        if line.strip().startswith('#include <'):
            std_includes.append((i, line))
    
    if not std_includes:
        return False
    
    # 替换标准库头文件包含为stddefs.h
    first_std_include_idx = std_includes[0][0]
    
    # 保留第一个标准库头文件的位置，用stddefs.h替换
    lines[first_std_include_idx] = '#include "ccode/utils/stddefs.h"'
    
    # 移除其他标准库头文件
    for idx, _ in std_includes[1:]:
        lines[idx] = ''
    
    new_content = '\n'.join(lines)
    
    # 移除空行
    new_content = re.sub(r'\n\s*\n\s*\n', '\n\n', new_content)
    
    if new_content != content:
        with open(filepath, 'w', encoding='utf-8') as f:
            f.write(new_content)
        return True
    
    return False

def main():
    project_dir = os.path.dirname(os.path.abspath(__file__))
    
    # 查找所有.c文件
    c_files = []
    for root, dirs, files in os.walk(project_dir):
        # 跳过build目录
        if 'build' in root:
            continue
        
        for file in files:
            if file.endswith('.c'):
                c_files.append(os.path.join(root, file))
    
    print(f"找到 {len(c_files)} 个.c文件")
    
    fixed_count = 0
    for c_file in c_files:
        try:
            if fix_includes_in_file(c_file):
                print(f"修复: {os.path.relpath(c_file, project_dir)}")
                fixed_count += 1
        except Exception as e:
            print(f"错误处理 {c_file}: {e}")
    
    print(f"\n修复了 {fixed_count} 个文件")

if __name__ == '__main__':
    main()