#include "ExcelToLua.h"
#include <sstream>
#include <algorithm>
#include <regex>
#include <filesystem>
#include <set>
#include <utility>
#include <cmath>
#include <cctype>

namespace fs = std::filesystem;

// 去掉空白并转小写，方便表头里写成 "Number | Nil" 之类的形式
static std::string normalizeToken(const std::string& raw) {
    std::string value;
    value.reserve(raw.size());
    for (unsigned char c : raw) {
        if (std::isspace(c)) {
            continue;
        }
        value += static_cast<char>(std::tolower(c));
    }
    return value;
}

static OutPutGroupType parseOutPutGroupType(const std::string& raw, const std::string& tableName) {
    const std::string value = normalizeToken(raw);
    if (value.empty()) {
        return OutPutGroupType::Invalid;
    }

    if (value == "number") return OutPutGroupType::Number;
    if (value == "string") return OutPutGroupType::String;
    if (value == "table") return OutPutGroupType::Table;
    if (value == "number|key") return OutPutGroupType::KeyNumber;
    if (value == "string|key") return OutPutGroupType::KeyString;
    if (value == "number|nil") return OutPutGroupType::NumberOrNull;
    if (value == "string|nil") return OutPutGroupType::StringOrNull;
    if (value == "table|nil") return OutPutGroupType::TableOrNull;
    if (value == "nil") return OutPutGroupType::Native;
    if (value == "value|nil") return OutPutGroupType::ValueOrNull;

    // 兼容旧版数字类型
    if (value == "0") return OutPutGroupType::Invalid;
    if (value == "1") return OutPutGroupType::Number;
    if (value == "2") return OutPutGroupType::String;
    if (value == "3") return OutPutGroupType::Table;
    if (value == "4") return OutPutGroupType::KeyNumber;
    if (value == "5") return OutPutGroupType::KeyString;
    if (value == "6") return OutPutGroupType::Native;
    if (value == "7") return OutPutGroupType::NumberOrNull;
    if (value == "8") return OutPutGroupType::StringOrNull;
    if (value == "9") return OutPutGroupType::TableOrNull;
    if (value == "10") return OutPutGroupType::ValueOrNull;

    throw std::runtime_error(tableName + " 第2行字段类型无法识别: " + raw +
        "\n可用值: number, string, table, number|key, string|key, "
        "number|nil, string|nil, table|nil, value|nil, nil");
}

// 返回 false 表示未填写（该列不导出）；无法识别时抛异常
static bool parseOutPutType(const std::string& raw, const std::string& tableName, OutPutType& out) {
    const std::string value = normalizeToken(raw);
    if (value.empty()) {
        return false;
    }

    if (value == "cs") { out = OutPutType::All; return true; }
    if (value == "c") { out = OutPutType::Client; return true; }
    if (value == "s") { out = OutPutType::Server; return true; }

    // 兼容旧版数字类型
    if (value == "0") { out = OutPutType::All; return true; }
    if (value == "1") { out = OutPutType::Client; return true; }
    if (value == "2") { out = OutPutType::Server; return true; }

    throw std::runtime_error(tableName + " 第3行导出方式无法识别: " + raw +
        "\n可用值: cs, c, s");
}

static std::string cellToString(OpenXLSX::XLCellValue cellVal) {
    // Error 单元格（#N/A、#DIV/0! 等）按空值处理，避免写出非法 Lua
    if (cellVal.type() == OpenXLSX::XLValueType::Error) {
        return "";
    }
    return cellVal.getString();
}

ConfigWriter::ConfigWriter(const std::string& tableName, OutPutType type)
    : m_tableName(tableName)
    , m_type(type)
    , m_canOutPutTable(true) {
}

bool ConfigWriter::canCheck(size_t index) const {
    if (index >= m_keyNameList.size() || index >= m_outputType.size() || index >= m_outputGroup.size()) {
        return false;
    }
    if (m_keyNameList[index].empty() || m_outputType[index] == OutPutType::Invalid) {
        return false;
    }
    return m_outputGroup[index] != OutPutGroupType::Invalid;
}

bool ConfigWriter::canDo(size_t colIndex) const {
    if (!canCheck(colIndex)) {
        return false;
    }
    return m_outputType[colIndex] == OutPutType::All ||
        m_outputType[colIndex] == m_type;
}

void ConfigWriter::checkHead() {
    m_keyColumns.clear();
    m_isKeyColumn.assign(m_outputGroup.size(), false);
    m_keyRoot = KeyNode();
    m_valueColumnIndex = static_cast<size_t>(-1);
    std::string exceptStr = m_tableName + " 表头异常 请确定:\n第一行应为描述\n第二行应为字段类型\n第三行应为导出方式\n第四行应为字段名";

    if (m_keyNameList.empty() || m_descList.empty() || m_outputType.empty() || m_outputGroup.empty()) {
        throw std::runtime_error(exceptStr);
    }

    for (size_t index = 0; index < m_outputGroup.size(); ++index) {
        if (m_outputGroup[index] == OutPutGroupType::KeyNumber ||
            m_outputGroup[index] == OutPutGroupType::KeyString) {
            m_keyColumns.push_back({ index, m_outputGroup[index] });
            m_isKeyColumn[index] = true;
        }
        else if (m_outputGroup[index] == OutPutGroupType::ValueOrNull) {
            if (m_valueColumnIndex != static_cast<size_t>(-1)) {
                throw std::runtime_error(m_tableName + " 只能配置一个 |value 列");
            }
            m_valueColumnIndex = index;
        }
    }

    // |value 模式允许单级或多级 Key，但必须至少有一个 Key，且不能混用普通字段。
    if (m_valueColumnIndex != static_cast<size_t>(-1)) {
        if (m_keyColumns.empty()) {
            throw std::runtime_error(m_tableName + " 使用 |value 时必须至少配置一个主键列");
        }
        for (size_t index = 0; index < m_outputGroup.size(); ++index) {
            if (m_isKeyColumn[index] || index == m_valueColumnIndex) {
                continue;
            }
            if (canDo(index)) {
                throw std::runtime_error(m_tableName + " 的 |value 模式不能同时配置普通导出字段: " + m_keyNameList[index]);
            }
        }
        if (!canDo(m_valueColumnIndex)) {
            m_canOutPutTable = false;
        }
    }

    for (size_t i = 0; i < m_keyNameList.size() - 1; ++i) {
        for (size_t j = i + 1; j < m_keyNameList.size(); ++j) {
            if (canCheck(i)) {
                if (!m_keyNameList[i].empty() && m_keyNameList[i] == m_keyNameList[j]) {
                    throw std::runtime_error("不能出现重复的导出字段 " + m_keyNameList[i]);
                }
            }
        }
    }

    // 任意一级主键未导出时，整张表都无法形成完整的索引结构。
    for (const auto& keyColumn : m_keyColumns) {
        if (!canDo(keyColumn.index)) {
            m_canOutPutTable = false;
            break;
        }
    }
}

void ConfigWriter::initHead() {
    if (!m_canOutPutTable) {
        return;
    }

    m_fd << "-- " + m_tableName + "  ";
    for (size_t index = 0; index < m_keyNameList.size(); ++index) {
        if (canDo(index)) {
            m_fd << " " + m_keyNameList[index] + ":" + m_descList[index] + " ";
        }
    }
    m_fd << "\n";
    m_fd << "local " + m_tableName + " = {\n";
}

void ConfigWriter::open(const std::vector<std::string>& keyNameList,
    const std::vector<std::string>& descList,
    const std::vector<std::string>& outputGroup,
    const std::vector<std::string>& outputType) {
    m_keyNameList = keyNameList;
    m_descList = descList;
    m_outputGroup.clear();
    m_outputGroup.reserve(outputGroup.size());
    for (const auto& raw : outputGroup) {
        m_outputGroup.push_back(parseOutPutGroupType(raw, m_tableName));
    }
    m_outputType.clear();
    m_outputType.reserve(outputType.size());
    for (const auto& raw : outputType) {
        OutPutType parsed = OutPutType::Invalid;
        parseOutPutType(raw, m_tableName, parsed);
        m_outputType.push_back(parsed);
    }
    checkHead();
    initHead();
}

std::string ConfigWriter::formatKeyValue(const std::vector<std::string>& lineValues, size_t colIndex) const {
    if (!canDo(colIndex)) {
        return "";
    }
    std::string key = m_keyNameList[colIndex];
    std::string value = (colIndex < lineValues.size()) ? lineValues[colIndex] : "";
    OutPutGroupType valueType = m_outputGroup[colIndex];

    if (isNone(value)) {
        if (valueType == OutPutGroupType::NumberOrNull ||
            valueType == OutPutGroupType::StringOrNull ||
            valueType == OutPutGroupType::TableOrNull) {
            return "";
        }
        if (valueType == OutPutGroupType::Number ||
            valueType == OutPutGroupType::KeyNumber) {
            return key + " = 0,";
        }
        if (valueType == OutPutGroupType::String ||
            valueType == OutPutGroupType::KeyString) {
            return key + " = [[]],";
        }
        if (valueType == OutPutGroupType::Table) {
            return key + " = {},";
        }
        if (valueType == OutPutGroupType::Native) {
            return "";
        }
    }

    if (valueType == OutPutGroupType::Number ||
        valueType == OutPutGroupType::KeyNumber ||
        valueType == OutPutGroupType::NumberOrNull) {
        value = toNumString(value, key);
        return key + " = " + value + ",";
    }
    else if (valueType == OutPutGroupType::String ||
        valueType == OutPutGroupType::KeyString ||
        valueType == OutPutGroupType::StringOrNull) {
        return key + " = [[" + value + "]],";
    }
    else {
        return key + " = " + value + ",";
    }
}

std::string ConfigWriter::toNumString(const std::string& v, const std::string& field) const {
    if (v.empty()) return "0";
    try {
        double dval = std::stod(v);
        if (std::floor(dval) == dval) {
            return std::to_string(static_cast<int64_t>(dval));
        }
        std::ostringstream oss;
        oss << dval;
        return oss.str();
    }
    catch (const std::exception& e) {
        STDERR << "表:" << m_tableName << ",字段:" << field << ",非法:" + std::string(e.what()) << STDEND;
        return v;
    }
}

ConfigWriter::KeyNode* ConfigWriter::getOrCreateNode(
    const std::vector<std::string>& keyValues, bool valueMode, const std::string& fullKey) {
    KeyNode* node = &m_keyRoot;
    for (const auto& keyValue : keyValues) {
        if (valueMode && node->value.has_value()) {
            throw std::runtime_error(m_tableName + " Key-Value 模式出现冲突的主键路径: " + fullKey);
        }
        auto it = node->children.find(keyValue);
        if (it == node->children.end()) {
            node->order.push_back(keyValue);
            it = node->children.emplace(keyValue, KeyNode()).first;
        }
        node = &it->second;
    }
    return node;
}

void ConfigWriter::writeLine(const std::vector<std::string>& lineValues) {
    if (!m_canOutPutTable) {
        return;
    }

    if (m_keyColumns.empty()) {
        if (lineValues.empty() || lineValues[0].empty()) {
            return;
        }

        // 无主键：普通数组
        std::vector<std::string> fields;
        fields.reserve(m_keyNameList.size());
        for (size_t colIndex = 0; colIndex < m_keyNameList.size(); ++colIndex) {
            std::string field = formatKeyValue(lineValues, colIndex);
            if (!field.empty()) {
                fields.push_back(std::move(field));
            }
        }
        m_arrayRows.push_back(std::move(fields));
        return;
    }

    // 所有主键模式共用同一套路径构建逻辑。
    std::vector<std::string> keyValues;
    keyValues.reserve(m_keyColumns.size());
    std::string fullKey;
    for (const auto& keyColumn : m_keyColumns) {
        const std::string rawKey = keyColumn.index < lineValues.size()
            ? lineValues[keyColumn.index] : "";
        if (isNone(rawKey)) {
            return; // 任意一级主键为空，该行不导出
        }

        const std::string keyValue = keyColumn.type == OutPutGroupType::KeyNumber
            ? toNumString(rawKey, "主键") : rawKey;
        keyValues.push_back(keyValue);
        if (!fullKey.empty()) {
            fullKey += " -> ";
        }
        fullKey += keyValue;
    }

    const bool valueMode = m_valueColumnIndex != static_cast<size_t>(-1);
    std::string rawValue;
    if (valueMode) {
        rawValue = m_valueColumnIndex < lineValues.size()
            ? lineValues[m_valueColumnIndex] : "";
        // value|nil：单元格内容作为 Lua 表达式原样导出；为空则跳过该行。
        if (isNone(rawValue)) {
            return;
        }
    }

    KeyNode* node = getOrCreateNode(keyValues, valueMode, fullKey);
    if (valueMode) {
        // 同一路径不能重复赋值，也不能同时作为其他路径的父节点。
        if (node->value.has_value() || !node->children.empty()) {
            throw std::runtime_error(m_tableName + " Key-Value 模式出现重复或冲突的主键路径: " + fullKey);
        }
        node->value = std::move(rawValue);
        return;
    }

    // 普通字段模式：Key 列只负责索引，不重复写入叶子字段。
    std::vector<std::string> fields;
    fields.reserve(m_keyNameList.size());
    for (size_t colIndex = 0; colIndex < m_keyNameList.size(); ++colIndex) {
        if (colIndex < m_isKeyColumn.size() && m_isKeyColumn[colIndex]) {
            continue;
        }

        std::string field = formatKeyValue(lineValues, colIndex);
        if (!field.empty()) {
            fields.push_back(std::move(field));
        }
    }
    node->rows.push_back(std::move(fields));
}

static void writeFields(std::ostream& os, const std::vector<std::string>& fields, const char* indent) {
    for (const auto& f : fields) {
        os << indent << f << "\n";
    }
}

void ConfigWriter::writeNode(const KeyNode& node, size_t level, const std::string& indent) {
    const bool valueMode = m_valueColumnIndex != static_cast<size_t>(-1);
    const auto& keyColumn = m_keyColumns[level];

    for (const auto& keyValue : node.order) {
        const auto& child = node.children.at(keyValue);
        const std::string keyLiteral = keyColumn.type == OutPutGroupType::KeyNumber
            ? "[" + keyValue + "]"
            : "[\"" + keyValue + "\"]";

        if (level + 1 < m_keyColumns.size()) {
            m_fd << indent << keyLiteral << " = {\n";
            writeNode(child, level + 1, indent + "\t");
            m_fd << indent << "},\n";
            continue;
        }

        if (valueMode) {
            if (child.value.has_value()) {
                // Value 是原始 Lua 表达式，不添加引号或额外 Table。
                m_fd << indent << keyLiteral << " = " << *child.value << ",\n";
            }
            continue;
        }

        m_fd << indent << keyLiteral << " = {\n";
        if (child.rows.size() == 1) {
            writeFields(m_fd, child.rows.front(), (indent + "\t").c_str());
        }
        else {
            // 同一组完整主键出现多行时，沿用原来的数组合并行为。
            for (const auto& row : child.rows) {
                m_fd << indent << "\t{\n";
                writeFields(m_fd, row, (indent + "\t\t").c_str());
                m_fd << indent << "\t},\n";
            }
        }
        m_fd << indent << "},\n";
    }
}

std::string ConfigWriter::close() {
    if (!m_canOutPutTable) {
        return "";
    }

    if (!m_keyColumns.empty()) {
        writeNode(m_keyRoot, 0, "\t");
    }
    else {
        // 无主键：普通数组
        for (const auto& row : m_arrayRows) {
            m_fd << "\t{\n";
            writeFields(m_fd, row, "\t\t");
            m_fd << "\t},\n";
        }
    }

    m_fd << "}\n";
    return m_fd.str();
}

ExcelToLua::ExcelToLua() {
}

void ExcelToLua::SetSymbol(bool sendcmd) {
    m_sendCommand = sendcmd;
}

std::string ExcelToLua::getTableName(const std::string& sheetName) const {
    std::regex pattern("\\((.*?)\\)");
    std::smatch match;
    if (std::regex_search(sheetName, match, pattern)) {
        std::string result = match[1].str();
        std::string cleaned;
        for (char c : result) {
            if (c != '[' && c != ']' && c != '(' && c != ')') {
                cleaned += c;
            }
        }
        return cleaned;
    }
    return "";
}

static void ensureDir(const std::string& path) {
    fs::path dirPath = fs::u8path(path);
    if (!fs::exists(dirPath)) {
        fs::create_directories(dirPath);
    }
}

void ExcelToLua::analyzeExcel(OpenXLSX::XLWorksheet& ws, const std::string& tableName,
    std::vector<LuaTableOutput>& clientTables, std::vector<LuaTableOutput>& serverTables) {
    size_t nrows = ws.rowCount();
    if (nrows <= 4) {
        STDOUT << "表少于4行无法导出" << STDEND;
        return;
    }

    size_t ncols = ws.columnCount();

    auto getRowValues = [&](size_t rowIndex) -> std::vector<std::string> {
        std::vector<std::string> values;
        values.reserve(ncols);
        auto row = ws.row(rowIndex);
        for (size_t col = 1; col <= ncols; ++col) {
            auto cell = row.findCell(col);
            if (cell) {
                values.push_back(cellToString(cell.value()));
            }
            else {
                values.push_back("");
            }
        }
        return values;
        };

    // 表头顺序: 第1行描述、第2行字段类型、第3行导出方式、第4行字段名
    std::vector<std::string> descList = getRowValues(1);
    std::vector<std::string> outputGroup = getRowValues(2);
    std::vector<std::string> outputType = getRowValues(3);
    std::vector<std::string> keyNameList = getRowValues(4);

    size_t totalGroup = 0;
    size_t clientOnlyGroup = 0;
    size_t serverOnlyGroup = 0;
    for (size_t index = 0; index < outputGroup.size(); ++index) {
        if (keyNameList[index].empty() || outputType[index].empty() || outputGroup[index].empty()) {
            continue;
        }
        OutPutType outType = OutPutType::Invalid;
        if (!parseOutPutType(outputType[index], tableName, outType)) {
            continue;
        }
        ++totalGroup;
        if (outType == OutPutType::Client) {
            ++clientOnlyGroup;
        }
        else if (outType == OutPutType::Server) {
            ++serverOnlyGroup;
        }
    }

    // 没有可导出的列时不生成任何文件
    bool justClient = totalGroup == 0 || clientOnlyGroup == totalGroup;
    bool justServer = totalGroup == 0 || serverOnlyGroup == totalGroup;

    // 客户端、服务端共用一次行遍历，避免重复读取以及进度重复上报
    std::vector<std::pair<OutPutType, ConfigWriter>> writers;
    writers.reserve(2);
    if (!justServer) {
        writers.emplace_back(OutPutType::Client, ConfigWriter(tableName, OutPutType::Client));
    }
    if (!justClient) {
        writers.emplace_back(OutPutType::Server, ConfigWriter(tableName, OutPutType::Server));
    }

    for (auto& writer : writers) {
        writer.second.open(keyNameList, descList, outputGroup, outputType);
    }

    for (size_t rowIndex = 5; rowIndex <= nrows; ++rowIndex) {
        std::vector<std::string> lineValues = getRowValues(rowIndex);
        for (auto& writer : writers) {
            writer.second.writeLine(lineValues);
        }

        if (m_sendCommand) {
            STDCMD << "@progress(" << rowIndex << "," << nrows << ")" << STDEND;
        }
    }

    for (auto& writer : writers) {
        std::string text = writer.second.close();
        if (text.empty()) {
            continue;
        }

        LuaTableOutput table{ tableName, std::move(text) };
        if (writer.first == OutPutType::Server) {
            serverTables.push_back(std::move(table));
        }
        else {
            clientTables.push_back(std::move(table));
        }
    }
}

static void writeLuaTables(const std::string& filePath, const std::vector<LuaTableOutput>& tables) {
    std::string text;
    for (const auto& table : tables) {
        text += table.text;
        text += "\n";
    }

    text += "return {\n";
    for (const auto& table : tables) {
        text += "\t" + table.name + " = " + table.name + ",\n";
    }
    text += "}\n";

    // 内容统一从 UTF-8 转成 GB2312(GBK) 后写入
    std::string gbkText = Utf8ToGbk(text);
    std::vector<uint8_t> data(gbkText.begin(), gbkText.end());
    if (!WriteFile(filePath, data)) {
        throw std::runtime_error("无法打开文件: " + filePath);
    }
}

bool ExcelToLua::Convert(const std::string& excelPath, const std::string& outputPath) {
    if (m_sendCommand) {
        auto processId = GetProcessId();
        STDCMD << "@processid(" << processId << ")" << STDEND;
    }
    try {
        STDOUT << "打开配置表:" << excelPath << STDEND;

        std::string basePath = outputPath.empty() ? "." : outputPath;
        std::string clientPath = basePath + "/client";
        std::string serverPath = basePath + "/server";

        ensureDir(basePath);
        ensureDir(clientPath);
        ensureDir(serverPath);

        OpenXLSX::XLDocument doc(excelPath);
        auto workbook = doc.workbook();
        auto sheetNames = workbook.sheetNames();

        // lua文件名优先取Excel文件名括号中的部分，如 B_捕鱼房间(FishRoom).xlsx -> FishRoom.lua
        std::string excelName = GetFilenameWithoutExt(excelPath);
        std::string luaFileName = getTableName(excelName);
        if (luaFileName.empty()) {
            luaFileName = excelName;
        }
        std::vector<LuaTableOutput> clientTables;
        std::vector<LuaTableOutput> serverTables;
        std::set<std::string> tableNames;

        for (const auto& sheetName : sheetNames) {
            std::string tableName = getTableName(sheetName);
            if (tableName.empty()) {
                continue;
            }
            if (!tableNames.insert(tableName).second) {
                throw std::runtime_error("表名重复: 同一Excel中出现了多个 " + tableName + " 表");
            }

            auto ws = workbook.worksheet(sheetName);
            analyzeExcel(ws, tableName, clientTables, serverTables);
        }

        if (!clientTables.empty()) {
            writeLuaTables(clientPath + "/" + luaFileName + ".lua", clientTables);
        }
        if (!serverTables.empty()) {
            writeLuaTables(serverPath + "/" + luaFileName + ".lua", serverTables);
        }

        return true;
    }
    catch (const std::exception& e) {
        m_lastError = std::string(e.what());
        return false;
    }
}