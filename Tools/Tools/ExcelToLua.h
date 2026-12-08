#ifndef INCLUDE_EXCELTOLUA_HPP_
#define INCLUDE_EXCELTOLUA_HPP_

#define _CRT_SECURE_NO_WARNINGS

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <optional>
#include <OpenXLSX/OpenXLSX.hpp>
#include "./Utils.h"

enum class OutPutGroupType {
    Invalid = 0,  // 未填写，该列不导出
    Number,
    String,
    Table,
    KeyNumber,
    KeyString,
    Native,
    NumberOrNull,
    StringOrNull,
    TableOrNull,
};

enum class OutPutType {
    Invalid = -1,  // 未填写，该列不导出
    All = 0,       // cs
    Client = 1,    // c
    Server = 2,    // s
};

// 一列（字段）的完整描述：表头四行按列合并后的结果
struct FieldSchema {
    std::string name;                                  // 第4行：字段名
    std::string desc;                                  // 第1行：字段描述
    OutPutGroupType type = OutPutGroupType::Invalid;   // 第2行：字段类型
    OutPutType side = OutPutType::Invalid;             // 第3行：导出方式
    bool arrayKey = false;                             // 类型带 |arr：该表叶子值固定输出数组（仅最后一级 key 有效）
    bool objectValue = false;                          // 类型带 |obj：叶子行固定按字段名生成子表（仅最后一级 key 有效）

    bool isKey() const {
        return type == OutPutGroupType::KeyNumber || type == OutPutGroupType::KeyString;
    }
    bool isNumericKey() const { return type == OutPutGroupType::KeyNumber; }
    // 字段名已填写即表示该列参与导出（类型和导出方式在解析表头时已校验，非法会直接报错）
    bool isConfigured() const {
        return !name.empty();
    }
    // 该字段的导出方式是否覆盖目标端（cs 或与目标端一致）
    bool isExportedTo(OutPutType target) const {
        return side == OutPutType::All || side == target;
    }
};

// 一张表的完整结构：字段描述 + 由字段推导出的 key/value 布局
struct TableSchema {
    std::string tableName;
    std::vector<FieldSchema> fields;
    std::vector<size_t> keyColumnIndices;     // 主键列下标，顺序即建表层级
    std::string errorMsg;                     // parse 失败时的错误信息

    // 该列是否对目标端生效（字段名已填写且导出到该端）
    bool fieldEnabled(size_t index, OutPutType side) const;
    // 整张表能否导出到该端：任意一级主键缺失都会破坏索引结构
    bool exportsTo(OutPutType side) const;
    // 最后一级 key 声明的叶子渲染形态
    bool leafArray() const {
        return !keyColumnIndices.empty() && fields[keyColumnIndices.back()].arrayKey;
    }
    bool leafObject() const {
        return !keyColumnIndices.empty() && fields[keyColumnIndices.back()].objectValue;
    }
    // 解析表头四行并完成校验；配置非法时写入 errorMsg 并返回 false
    bool parse(const std::vector<std::string>& descRow,
        const std::vector<std::string>& typeRow,
        const std::vector<std::string>& sideRow,
        const std::vector<std::string>& nameRow);
};

// 一个lua表的名称与生成内容
struct LuaTableOutput {
    std::string name;
    std::string text;
};

class ExcelToLua {
public:
    ExcelToLua() = default;

    void SetSymbol(bool sendcmd);

    bool Convert(const std::string& excelPath, const std::string& outputPath);

    std::string GetLastError() const { return m_lastError; }

private:
    std::string getTableName(const std::string& sheetName) const;
    bool analyzeExcel(OpenXLSX::XLWorksheet& ws, const std::string& tableName,
        std::vector<LuaTableOutput>& clientTables, std::vector<LuaTableOutput>& serverTables);
    // 把数据行渲染成一段 Lua 表文本并写入 text；主键路径冲突时写入 m_lastError 并返回 false
    bool renderTable(const TableSchema& schema,
        const std::vector<std::vector<std::string>>& rows,
        OutPutType side, std::string& text);
    void writeArrayTable(std::ostream& os, const TableSchema& schema, OutPutType side,
        const std::vector<std::vector<std::string>>& rows) const;
    bool writeKeyedTable(std::ostream& os, const TableSchema& schema, OutPutType side,
        const std::vector<std::vector<std::string>>& rows);

    std::string m_lastError;
    bool m_sendCommand = false;
};

#endif