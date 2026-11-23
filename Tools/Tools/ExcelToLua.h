#ifndef INCLUDE_EXCELTOLUA_HPP_
#define INCLUDE_EXCELTOLUA_HPP_

#define _CRT_SECURE_NO_WARNINGS

#include <iostream>
#include <fstream>
#include <sstream>
#include <map>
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
    ValueOrNull,
};

enum class OutPutType {
    Invalid = -1,  // 未填写，该列不导出
    All = 0,       // cs
    Client = 1,    // c
    Server = 2,    // s
};

class ConfigWriter {
public:
    ConfigWriter(const std::string& tableName, OutPutType type);

    void open(const std::vector<std::string>& keyNameList,
        const std::vector<std::string>& descList,
        const std::vector<std::string>& outputGroup,
        const std::vector<std::string>& outputType);

    inline bool isNone(const std::string& v) const { return v.empty(); };
    std::string toNumString(const std::string& v, const std::string& field) const;
    void writeLine(const std::vector<std::string>& lineValues);
    // 生成单个lua表的文本，该表不导出时返回空串
    std::string close();

    bool canOutPutTable() const { return m_canOutPutTable; }

private:
    bool canDo(size_t colIndex) const;
    bool canCheck(size_t index) const;
    void initHead();
    void checkHead();
    std::string formatKeyValue(const std::vector<std::string>& lineValues, size_t colIndex) const;
    std::string m_tableName;
    OutPutType m_type;
    bool m_canOutPutTable;
    std::ostringstream m_fd;

    std::vector<std::string> m_keyNameList;
    std::vector<std::string> m_descList;
    std::vector<OutPutGroupType> m_outputGroup;
    std::vector<OutPutType> m_outputType;

    // 多级主键树：每一级主键对应一层 Lua Table。
    struct KeyNode {
        std::vector<std::string> order; // 保持首次出现的顺序
        std::map<std::string, KeyNode> children;
        std::vector<std::vector<std::string>> rows; // 普通字段模式下仅叶子节点使用
        std::optional<std::string> value;      // value|nil 模式下叶子节点的 Lua 表达式
    };
    KeyNode* getOrCreateNode(const std::vector<std::string>& keyValues, bool valueMode, const std::string& fullKey);
    void writeNode(const KeyNode& node, size_t level, const std::string& indent);
    struct KeyColumn {
        size_t index;
        OutPutGroupType type;
    };
    std::vector<KeyColumn> m_keyColumns;
    std::vector<bool> m_isKeyColumn; // 按列缓存主键标记，避免逐行重复查找
    KeyNode m_keyRoot;

    // value|nil 模式：支持单级或多级 Key，最终一级 Key 直接映射到 Lua 值。
    size_t m_valueColumnIndex = static_cast<size_t>(-1);
    // 无主键时的数组行
    std::vector<std::vector<std::string>> m_arrayRows;
};

// 一个lua表的名称与生成内容
struct LuaTableOutput {
    std::string name;
    std::string text;
};

class ExcelToLua {
public:
    ExcelToLua();

    void SetSymbol(bool sendcmd);

    bool Convert(const std::string& excelPath, const std::string& outputPath);

    std::string GetLastError() const { return m_lastError; }

private:
    std::string getTableName(const std::string& sheetName) const;
    void analyzeExcel(OpenXLSX::XLWorksheet& ws, const std::string& tableName,
        std::vector<LuaTableOutput>& clientTables, std::vector<LuaTableOutput>& serverTables);

    std::string m_lastError;
    std::string m_excelPath;
    bool m_sendCommand = false;
};

#endif