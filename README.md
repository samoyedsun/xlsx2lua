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
- 第一列必须是 key（字段类型 `number|key` 或 `string|key`）。
- 数据行第一列为空时整行跳过；sheet 不足 5 行时没有数据，不会导出。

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
| `number\|key` | 数字 key，不填则整行不导出 |
| `string\|key` | 字符串 key，不填则整行不导出 |
| `number\|nil` | 数字，不填则不导出该字段 |
| `string\|nil` | 字符串，不填则不导出该字段 |
| `table\|nil` | 表，不填则不导出该字段 |
| `nil` | 原样导出（填什么导出什么） |
| `value\|nil` | 值模式：最后一级 key 直接映射到单元格内容，详见下文「value\|nil 值模式」 |

### value|nil 值模式

当一个表需要以「多级 key → 任意 Lua 值」的形式导出时，使用 `value|nil`：

- 可以配置一列或多列 `value|nil`，且必须至少配置一列 key（`number|key` 或 `string|key`）。
- 某一行只有一列 `value` 有值且普通字段都没值时，直接输出该裸值（多列 value 时也适用）。
- 其他情况一律生成子表：各 `value` 列按字段名作为成员，某些列为空则不写该成员；普通字段也作为普通成员。
- 支持一级或多级 key：最后一级 key 直接映射到一个值或子表，多级 key 会逐层嵌套，不会额外包一层 `{}`。
- 单元格内容原样作为 Lua 表达式导出，不做类型判断；所有 `value` 列和普通字段都为空则该行不导出，任意一级 key 为空该行也不导出。
- 同一个 key 路径只出现一行时，该 key 直接对应一个值/子表；出现多行时自动形成列表，每行按顺序作为列表元素。
- 同一路径不能既作为叶子内容又作为其他路径的父节点，否则导出报错。

示例（`key`、`type`、`subType` 三列 key，加一列 `value`）：

| key | type | subType | value |
| --- | --- | --- | --- |
| `number\|key` | `number\|key` | `number\|key` | `value\|nil` |
| 1 | 1 | 23 | 4 |
| 1 | 1 | 34 | `{{name = "文莱1", id=1332}}` |

导出结果：

```lua
[1] = {
    [1] = {
        [23] = 4,
        [34] = {{name = "文莱1", id=1332}},
    },
}
```

同时配置普通字段时，普通字段有值的行会生成子表，`value` 以字段名作为子表成员；重复的 key 自动形成列表：

| key | value | name | level |
| --- | --- | --- | --- |
| `number\|key` | `value\|nil` | `string\|nil` | `number\|nil` |
| 1 | 9 | 宝剑 | 3 |
| 2 | 4 | | |
| 3 | 1 | | |
| 3 | 2 | | |

导出结果：

```lua
local ConstConfig = {
	[1] = {
		value = 9,
		name = [[宝剑]],
		level = 3,
	},
	[2] = 4,
	[3] = {
		1,
		2,
	},
}
```

配置多列 `value|nil` 时，只有一列有值的行仍输出裸值，其余行生成子表：

| key | intValue | strValue | name |
| --- | --- | --- | --- |
| `string\|key` | `value\|nil` | `value\|nil` | `string\|nil` |
| a | 1 | | |
| b | | `{{id=1}}` | |
| c | 3 | 4 | |
| d | 5 | | 宝剑 |

导出结果：

```lua
local ConstConfig = {
	["a"] = 1,
	["b"] = {{id=1}},
	["c"] = {
		intValue = 3,
		strValue = 4,
	},
	["d"] = {
		intValue = 5,
		name = [[宝剑]],
	},
}
```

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
