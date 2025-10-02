# NcmFormatConverter
一个用于转换 NCM 音乐格式的工具，基于 cxxopts、OpenSSL 和 nlohmann-json 库开发。

## 使用方法
### 方法一：文件拖拽
直接将 `.ncm` 文件拖拽到 `NcmFormatConverter.exe` 上，程序会自动在原文件同一目录下生成转换后的文件。

### 方法二：命令行指定
```bash
# 基本用法
.\NcmFormatConverter.exe --file "D:\music.ncm"

# 指定输出路径和文件名
.\NcmFormatConverter.exe --file "D:\music.ncm" --out "E:\output.mp3"

# 使用短选项
.\NcmFormatConverter.exe -f "D:\music.ncm" -o "E:\output.mp3"
```
## 参数说明

| 参数 | 简写 | 必需 | 说明 | 默认值 | 示例 |
|------|------|------|------|--------|------|
| `--file` | `-f` | 是 | 输入的 NCM 文件路径 | 无 | `--file "D:\music.ncm"` |
| `--out` | `-o` | 否 | 输出文件路径和文件名 | 原文件同目录 | `--out "E:\output.mp3"` |
| `--format` | `-t` | 否 | 输出格式(mp3/flac)(目前暂未实现） | mp3 | `--format flac` |
| `--overwrite` | 无 | 否 | 覆盖已存在的输出文件 | false | `--overwrite`|
| `--help` | `-h` | 否 | 显示帮助信息 | 无 | `--help` |

## TODO

- [x] overwrite判断
- [ ] 输出格式选择
- [ ] 批量转换