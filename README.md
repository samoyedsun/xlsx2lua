# xlsx2lua

将 Excel 配置表导出为 Lua 文件的工具。一个 Excel 对应一个 Lua 文件，文件内包含该 Excel 中所有表。

## 使用方式

1. 将 Excel 放到 `ConfigDirectory` 目录下，文件名按 `编号_名称(导出文件名).xlsx` 命名，例如 `B_捕鱼房间(FishRoom).xlsx`。括号中的 `FishRoom` 就是导出的 Lua 文件名；文件名不带括号时直接使用整个文件名。
2. 在 `ConfigDirectory` 目录下执行 `ExcelToBytes.bat`，参数为要导出的 Excel：

   ```bat
   .\ExcelToBytes.bat .\B_捕鱼房间(FishRoom).xlsx
   ```

   也可以把 Excel 文件直接拖到 `ExcelToBytes.bat` 上。第二个参数可以指定输出目录，默认为当前目录。
3. 导出结果：

   ```text
   ConfigDirectory/client/FishRoom.lua
   ConfigDirectory/server/FishRoom.lua
   ```

   - 一个 Excel 的所有表都写在同一个文件里，每个表是 `local 表名 = { ... }`，文件末尾返回所有表：

     ```lua
     local config = require("FishRoom")
     -- config.room_gun_level_config、config.catch_fish_pool_ratio_conf ...
     ```

   - `client` 只包含导出到客户端的表，`server` 只包含导出到服务端的表。某一端没有可导出的表时不会生成该文件。
   - 生成的 Lua 文件内容为 GB2312（GBK）编码。

## 表格格式

每个 sheet 的前四行是表头，从第五行开始是数据：

| 行 | 内容 |
| --- | --- |
| 第 1 行 | 字段描述 |
| 第 2 行 | 字段类型（见下表） |
| 第 3 行 | 导出方式（见下表） |
| 第 4 行 | 字段名（不填则该列不导出，不能重复） |
| 第 5 行起 | 数据 |

- 只有名称中带 `(表名)` 的 sheet 才会导出，例如 `任务配置(task_config)` 导出为 `task_config` 表。同一 Excel 内表名不能重复。
- 主键列（`number|key`、`string|key` 或 `string|barekey`）可选，配置多个时按从左到右作为嵌套层级。
- 任意一层主键为空时，优先继承同一上级 key 下该层最近一次出现的主键值（合并单元格取同层首行值）；同一上级 key 下没有可继承值时，按原规则把值向上归属到最近一级非空主键，若其后更深的 key 有值则报错。第一层没有可继承值时会报错并提示行号。
- 无主键的表按数组导出，每行生成由各字段组成的子表，数据行第一列为空时整行跳过；sheet 不足 5 行时没有数据，不会导出。
- 每个叶子行都按字段名生成子表，主键路径必须唯一；同一路径出现多行会报错并提示行号。

### 导出方式（第 3 行）

| 值 | 含义 |
| --- | --- |
| `cs` | 客户端、服务端都导出 |
| `c` | 只导出客户端 |
| `s` | 只导出服务端 |

若所有导出列的导出方式都是 `c`，则只生成客户端文件；都是 `s` 则只生成服务端文件。

### 字段类型（第 2 行）

| 值 | 含义 |
| --- | --- |
| `number` | 数字，不填默认 0 |
| `string` | 字符串，不填默认 `""` |
| `table` | 表，不填默认 `{}` |
| `number\|key` | 数字 key，同一上级 key 下任意一层不填则继承该层最近一次的值，无值可继承时向上归属 |
| `string\|key` | 字符串 key，规则同 `number\|key` |
| `string\|barekey` | 字符串 key，规则同 `string\|key`，导出为裸键（`banana = {...}`），值需为合法 Lua 标识符 |
| `number\|nil` | 数字，不填则不导出该字段 |
| `string\|nil` | 字符串，不填则不导出该字段 |
| `table\|nil` | 表，不填则不导出该字段 |
| `native` | 原样导出（填什么导出什么），不填则不导出该字段 |
| `native\|bareval` | 原样导出；若该行只有这一个字段的源单元格有值，则把 key 直接降级为该裸值。空单元格的 `number`/`string` 默认值不参与判断，也不会在裸值行输出；需自行保证 Lua 语法正确 |

## 目录结构

```text
ConfigDirectory/        Excel 源表与导出工具
    ExcelToBytes.bat    导出脚本
    Tools.exe           导出工具
    client              客户端 Lua 配置
    server              服务端 Lua 配置
Tools/                  Tools.exe 的 C++ 源码（Tools.sln）
```

## 编译

用 Visual Studio 2022 打开 `Tools/Tools.sln`，按 Release x64 编译。依赖 `$(SVR_Header_2D)\sdk\OpenXLSX-0.5.1` 和 `$(SVR_Header_2D)\sdk\boost_1_79_0`（用于 `boost::nowide` 处理 UTF-8 路径）。两个库的编译方式见下文。

### OpenXLSX 0.5.1

下载 `https://github.com/troldal/OpenXLSX/archive/refs/tags/v0.5.1.zip`，解压后执行：

```bat
cd OpenXLSX-0.5.1
mkdir build
cd build
cmake -S ../ -B ./ -G "Visual Studio 17 2022" -A x64 -DCMAKE_INSTALL_PREFIX="E:\install" -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
cmake --install .
```

首次配置会自动从 GitHub 拉取 pugixml、nowide 等依赖，需要能访问网络并使用 Git。

### nowide 11.3.1

下载 `https://github.com/boostorg/nowide/archive/refs/tags/v11.3.1.zip`，解压后执行：

```bat
cd nowide-11.3.1
mkdir build
cd build
cmake -S ../ -B ./ -G "Visual Studio 17 2022" -A x64 -DCMAKE_INSTALL_PREFIX="E:\install" -DCMAKE_BUILD_TYPE=Release -DBOOST_ROOT="%SVR_Header_2D%\sdk\boost_1_79_0" -DBUILD_TESTING=OFF
cmake --build . --config Release
cmake --install .
```

- 该 tag 是带 Boost 目录结构的版本，编译需要 Boost 头文件（`boost/config.hpp`），用 `-DBOOST_ROOT` 指向 `$(SVR_Header_2D)\sdk\boost_1_79_0`。
- 默认 `BUILD_TESTING=ON` 会额外编译依赖 Boost filesystem/system 的测试，加 `-DBUILD_TESTING=OFF` 可跳过。
- 安装结果为头文件 `E:\install\include\boost\nowide` 和静态库 `E:\install\lib\boost_nowide.lib`。
