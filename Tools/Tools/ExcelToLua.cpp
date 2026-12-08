#include "ExcelToLua.h"
#include <sstream>
#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <regex>
#include <filesystem>
#include <map>
#include <set>
#include <unordered_set>
#include <utility>
#include <cmath>

namespace fs = std::filesystem;

// 返回 false 表示未填写或无法识别
// 允许在类型末尾追加 |arr（叶子行组固定输出数组）或 |obj（叶子行固定按字段名生成子表），可叠加
static bool parseOutPutGroupType(const std::string& raw, OutPutGroupType& out,
    bool& arrayKey, bool& objectValue) {
    static const std::string arrSuffix = "|arr";
    static const std::string objSuffix = "|obj";
    std::string value = raw;
    arrayKey = false;
    objectValue = false;
    while (true) {
        if (value.size() > arrSuffix.size() &&
            value.compare(value.size() - arrSuffix.size(), arrSuffix.size(), arrSuffix) == 0) {
            value.resize(value.size() - arrSuffix.size());
            arrayKey = true;
            continue;
        }
        if (value.size() > objSuffix.size() &&
            value.compare(value.size() - objSuffix.size(), objSuffix.size(), objSuffix) == 0) {
            value.resize(value.size() - objSuffix.size());
            objectValue = true;
            continue;
        }
        break;
    }

    if (value == "number") { out = OutPutGroupType::Number; return true; }
    if (value == "string") { out = OutPutGroupType::String; return true; }
    if (value == "table") { out = OutPutGroupType::Table; return true; }
    if (value == "number|key") { out = OutPutGroupType::KeyNumber; return true; }
    if (value == "string|key") { out = OutPutGroupType::KeyString; return true; }
    if (value == "number|nil") { out = OutPutGroupType::NumberOrNull; return true; }
    if (value == "string|nil") { out = OutPutGroupType::StringOrNull; return true; }
    if (value == "table|nil") { out = OutPutGroupType::TableOrNull; return true; }
    if (value == "native") { out = OutPutGroupType::Native; return true; }

    return false;
}

// 返回 false 表示未填写或无法识别
static bool parseOutPutType(const std::string& raw, OutPutType& out) {
    const std::string& value = raw;

    if (value == "cs") { out = OutPutType::All; return true; }
    if (value == "c") { out = OutPutType::Client; return true; }
    if (value == "s") { out = OutPutType::Server; return true; }

    return false;
}

static std::string cellToString(OpenXLSX::XLCellValue cellVal) {
    // Error 单元格（#N/A、#DIV/0! 等）按空值处理，避免写出非法 Lua
    if (cellVal.type() == OpenXLSX::XLValueType::Error) {
        return "";
    }
    return cellVal.getString();
}

bool TableSchema::fieldEnabled(size_t index, OutPutType side) const {
    if (index >= fields.size()) {
        return false;
    }
    const FieldSchema& field = fields[index];
    return field.isConfigured() && field.isExportedTo(side);
}

bool TableSchema::exportsTo(OutPutType side) const {
    if (fields.empty()) {
        return false;
    }

    // 没有任何一列导出到该端时不生成该端文件
    bool anyEnabled = false;
    for (size_t index = 0; index < fields.size(); ++index) {
        if (fieldEnabled(index, side)) {
            anyEnabled = true;
            break;
        }
    }
    if (!anyEnabled) {
        return false;
    }

    // 任意一级主键未导出时，整张表都无法形成完整的索引结构。
    for (size_t index : keyColumnIndices) {
        if (!fieldEnabled(index, side)) {
            return false;
        }
    }

    return true;
}

bool TableSchema::parse(const std::vector<std::string>& descRow,
    const std::vector<std::string>& typeRow,
    const std::vector<std::string>& sideRow,
    const std::vector<std::string>& nameRow) {
    auto hasAnyValue = [](const std::vector<std::string>& row) {
        return std::any_of(row.begin(), row.end(),
            [](const std::string& value) { return !value.empty(); });
    };
    if (!hasAnyValue(descRow) || !hasAnyValue(typeRow) || !hasAnyValue(sideRow) || !hasAnyValue(nameRow)) {
        errorMsg = "表头异常 请确定: 第一行应为描述 第二行应为字段类型 第三行应为导出方式 第四行应为字段名";
        return false;
    }

    fields.reserve(nameRow.size());
    for (size_t index = 0; index < nameRow.size(); ++index) {
        FieldSchema field;
        field.name = nameRow[index];
        field.desc = index < descRow.size() ? descRow[index] : "";
        const std::string& rawType = index < typeRow.size() ? typeRow[index] : "";
        const std::string& rawSide = index < sideRow.size() ? sideRow[index] : "";
        // 未填字段名的列不导出，也无需校验类型和导出方式
        if (!field.name.empty()) {
            bool arrayKey = false;
            bool objectValue = false;
            if (!parseOutPutGroupType(rawType, field.type, arrayKey, objectValue)) {
                errorMsg = "第2行字段类型无法识别: " + rawType +
                    "，可用值: number, string, table, number|key, string|key, "
                    "number|key|arr, string|key|arr, number|key|obj, string|key|obj, "
                    "number|key|arr|obj, string|key|arr|obj, "
                    "number|nil, string|nil, table|nil, native";
                return false;
            }
            field.arrayKey = arrayKey;
            field.objectValue = objectValue;
            if (!parseOutPutType(rawSide, field.side)) {
                errorMsg = "第3行导出方式无法识别: " + rawSide +
                    "，可用值: cs, c, s";
                return false;
            }
        }
        fields.push_back(std::move(field));
    }

    for (size_t index = 0; index < fields.size(); ++index) {
        const FieldSchema& field = fields[index];
        if (field.isKey()) {
            keyColumnIndices.push_back(index);
        }
    }

    // |arr / |obj 声明的是叶子行组的输出形态，必须且只能落在最后一级 key 上
    for (size_t index = 0; index < fields.size(); ++index) {
        const FieldSchema& field = fields[index];
        if (!field.arrayKey && !field.objectValue) {
            continue;
        }
        const std::string flag = field.arrayKey && field.objectValue
            ? "|arr|obj" : (field.arrayKey ? "|arr" : "|obj");
        if (!field.isKey()) {
            errorMsg = "字段 " + field.name + " 使用了 " + flag + "，但 " + flag + " 只能用在 key 列上";
            return false;
        }
        if (index != keyColumnIndices.back()) {
            errorMsg = "字段 " + field.name + " 使用了 " + flag + "，但 " + flag + " 只能用在最后一级 key 上";
            return false;
        }
    }

    std::unordered_set<std::string> seenNames;
    for (const FieldSchema& field : fields) {
        if (!field.isConfigured()) {
            continue;
        }
        if (!seenNames.insert(field.name).second) {
            errorMsg = "不能出现重复的导出字段 " + field.name;
            return false;
        }
    }

    return true;
}

static std::string toNumString(const std::string& tableName, const std::string& v, const std::string& field) {
    if (v.empty()) return "0";
    const char* begin = v.c_str();
    char* end = nullptr;
    errno = 0;
    const double dval = std::strtod(begin, &end);
    if (end == begin || errno == ERANGE || *end != '\0') { // 整格必须是一个完整数字：无数字、尾部有多余字符、溢出/下溢时回退原值
        STDERR << "表:" << tableName << ",字段:" << field << ",非法数字:" << v << STDEND;
        return v;
    }
    if (std::floor(dval) == dval) {
        return std::to_string(static_cast<int64_t>(dval));
    }
    std::ostringstream oss;
    oss << dval;
    return oss.str();
}

// 只生成字段的值部分（不含字段名），返回空表示该字段不导出
static std::string formatValue(const TableSchema& schema, OutPutType side,
    const std::vector<std::string>& lineValues, size_t colIndex) {
    if (!schema.fieldEnabled(colIndex, side)) {
        return "";
    }
    const FieldSchema& field = schema.fields[colIndex];
    std::string value = (colIndex < lineValues.size()) ? lineValues[colIndex] : "";
    const OutPutGroupType valueType = field.type;

    if (value.empty()) {
        switch (valueType) {
        case OutPutGroupType::NumberOrNull:
        case OutPutGroupType::StringOrNull:
        case OutPutGroupType::TableOrNull:
        case OutPutGroupType::Native:
            return "";
        case OutPutGroupType::Number:
        case OutPutGroupType::KeyNumber:
            return "0";
        case OutPutGroupType::String:
        case OutPutGroupType::KeyString:
            return "[[]]";
        case OutPutGroupType::Table:
            return "{}";
        default:
            return "";
        }
    }

    if (valueType == OutPutGroupType::Number ||
        valueType == OutPutGroupType::KeyNumber ||
        valueType == OutPutGroupType::NumberOrNull) {
        return toNumString(schema.tableName, value, field.name);
    }
    else if (valueType == OutPutGroupType::String ||
        valueType == OutPutGroupType::KeyString ||
        valueType == OutPutGroupType::StringOrNull) {
        return "[[" + value + "]]";
    }
    else {
        return value;
    }
}

static std::string formatField(const TableSchema& schema, OutPutType side,
    const std::vector<std::string>& lineValues, size_t colIndex) {
    std::string value = formatValue(schema, side, lineValues, colIndex);
    if (value.empty()) {
        return "";
    }
    return schema.fields[colIndex].name + " = " + value + ",";
}

namespace {

// 多级主键树：每一级主键对应一层 Lua Table。
struct KeyNode {
    // 叶子节点的一行内容
    struct ValueEntry {
        std::vector<std::string> fields;   // 子表成员，已格式化好的 Lua 字段
        std::string bareValue;             // 非空表示该行直接输出这个裸值
    };

    std::vector<std::string> order; // 保持首次出现的顺序
    std::map<std::string, KeyNode> children;
    std::vector<ValueEntry> rows;     // 叶子节点的行内容，多条时形成列表
};

// checkNode 用于在向下创建层级前校验当前节点，返回 false 表示路径冲突，此时整体返回 nullptr。
template <typename NodeCheck>
KeyNode* getOrCreateNode(KeyNode& root, const std::vector<std::string>& keyValues, NodeCheck&& checkNode) {
    KeyNode* node = &root;
    for (const auto& keyValue : keyValues) {
        if (!checkNode(*node)) {
            return nullptr;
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

void writeFields(std::ostream& os, const std::vector<std::string>& fields, const std::string& indent) {
    for (const auto& f : fields) {
        os << indent << f << "\n";
    }
}

// 把多行文本的每一行补上缩进，用于把内联表或原始表达式嵌进当前层级
static std::string indentLines(const std::string& text, const std::string& indent) {
    std::string result;
    result.reserve(text.size() + indent.size() * 4);
    for (char c : text) {
        result += c;
        if (c == '\n') {
            result += indent;
        }
    }
    return result;
}

// 单个 key 路径的一行内容：能确定裸值时直接输出，否则生成由各字段组成的子表。
static std::string renderValueEntry(const KeyNode::ValueEntry& entry) {
    if (!entry.bareValue.empty()) {
        return entry.bareValue;
    }
    std::ostringstream os;
    os << "{\n";
    writeFields(os, entry.fields, "\t");
    os << "}";
    return os.str();
}

// 收集一行中所有非主键字段；只有一个字段有值时该值即整行内容，记录为裸值。
// 声明了 |obj 的表在写节点时才决定是否使用裸值，因此这里仍完整收集。
static KeyNode::ValueEntry buildValueEntry(const TableSchema& schema, OutPutType side,
    const std::vector<std::string>& row) {
    KeyNode::ValueEntry entry;
    size_t filledCount = 0;
    size_t soleColIndex = 0;
    for (size_t colIndex = 0; colIndex < schema.fields.size(); ++colIndex) {
        if (schema.fields[colIndex].isKey()) {
            continue;
        }
        std::string field = formatField(schema, side, row, colIndex);
        if (field.empty()) {
            continue;
        }
        entry.fields.push_back(std::move(field));
        ++filledCount;
        soleColIndex = colIndex;
    }
    // |obj 表示叶子行固定按字段名生成子表，即使只有一个字段也不降级为裸值。
    if (filledCount == 1 && !schema.leafObject()) {
        entry.bareValue = formatValue(schema, side, row, soleColIndex);
    }
    return entry;
}

void writeNode(std::ostream& os, const TableSchema& schema, const KeyNode& node,
    size_t level, const std::string& indent) {
    const bool numericKey = schema.fields[schema.keyColumnIndices[level]].isNumericKey();
    // |arr 声明在所有叶子行组上生效，向上归属到父层的行同样固定为数组。
    const bool forceArray = schema.leafArray();

    for (const auto& keyValue : node.order) {
        const auto& child = node.children.at(keyValue);
        const std::string keyLiteral = numericKey
            ? "[" + keyValue + "]"
            : "[\"" + keyValue + "\"]";

        // 深层主键留空时值会向上归属，叶子可能出现在任意层级，因此按节点实际内容判断。
        if (!child.children.empty()) {
            os << indent << keyLiteral << " = {\n";
            writeNode(os, schema, child, level + 1, indent + "\t");
            os << indent << "},\n";
            continue;
        }

        // 只有一个非主键字段有值时输出裸值；声明了 |arr 时始终输出数组。
        if (child.rows.size() == 1 && !forceArray) {
            const auto& entry = child.rows.front();
            if (!entry.bareValue.empty()) {
                os << indent << keyLiteral << " = " << entry.bareValue << ",\n";
            }
            else {
                os << indent << keyLiteral << " = {\n";
                writeFields(os, entry.fields, indent + "\t");
                os << indent << "},\n";
            }
            continue;
        }

        os << indent << keyLiteral << " = {\n";
        // 同一组完整主键出现多行时，沿用原来的数组合并行为。
        for (const auto& entry : child.rows) {
            os << indent << "\t"
                << indentLines(renderValueEntry(entry), indent + "\t") << ",\n";
        }
        os << indent << "},\n";
    }
}

} // namespace

void ExcelToLua::writeArrayTable(std::ostream& os, const TableSchema& schema, OutPutType side,
    const std::vector<std::vector<std::string>>& rows) const {
    for (const auto& row : rows) {
        // 无主键表以第一列为准，空行跳过
        if (row.empty() || row[0].empty()) {
            continue;
        }

        // 唯一有值的字段直接作为数组元素，否则生成子表。
        KeyNode::ValueEntry entry = buildValueEntry(schema, side, row);
        os << "\t" << indentLines(renderValueEntry(entry), "\t") << ",\n";
    }
}

bool ExcelToLua::writeKeyedTable(std::ostream& os, const TableSchema& schema, OutPutType side,
    const std::vector<std::vector<std::string>>& rows) {
    KeyNode root;

    for (size_t rowIndex = 0; rowIndex < rows.size(); ++rowIndex) {
        const std::vector<std::string>& row = rows[rowIndex];
        // 所有主键模式共用同一套路径构建逻辑。
        std::vector<std::string> keyValues;
        keyValues.reserve(schema.keyColumnIndices.size());
        std::string fullKey;
        bool skipRow = false;
        for (size_t level = 0; level < schema.keyColumnIndices.size(); ++level) {
            const size_t keyIndex = schema.keyColumnIndices[level];
            const std::string rawKey = keyIndex < row.size() ? row[keyIndex] : "";
            if (rawKey.empty()) {
                // 第一层主键为空时整行不导出
                if (level == 0) {
                    skipRow = true;
                    break;
                }

                // 深层主键留空时值向上归属，此时更深的 key 不能再有值，否则归属层级不明确
                for (size_t deeper = level + 1; deeper < schema.keyColumnIndices.size(); ++deeper) {
                    const size_t deeperIndex = schema.keyColumnIndices[deeper];
                    if (deeperIndex < row.size() && !row[deeperIndex].empty()) {
                        m_lastError = schema.tableName + " 第" + std::to_string(rowIndex + 5) +
                            "行主键断层: " + schema.fields[keyIndex].name + " 为空但 " +
                            schema.fields[deeperIndex].name + " 有值";
                        return false;
                    }
                }
                break;
            }

            const std::string keyValue = schema.fields[keyIndex].isNumericKey()
                ? toNumString(schema.tableName, rawKey, "主键") : rawKey;
            keyValues.push_back(keyValue);
            if (!fullKey.empty()) {
                fullKey += " -> ";
            }
            fullKey += keyValue;
        }
        if (skipRow) {
            continue;
        }

        // Key 列只负责索引，不重复写入叶子字段。
        KeyNode::ValueEntry entry = buildValueEntry(schema, side, row);
        KeyNode* node = getOrCreateNode(root, keyValues, [](const KeyNode& parent) {
            // 父节点不能已经是叶子行。
            return parent.rows.empty();
        });
        if (node == nullptr) {
            m_lastError = schema.tableName + " 第" + std::to_string(rowIndex + 5) +
                "行主键冲突: 路径 " + fullKey + " 已经有值，不能再用于下级 key";
            return false;
        }
        // 同一路径不能既作为叶子行又作为其他路径的父节点。
        if (!node->children.empty()) {
            m_lastError = schema.tableName + " 第" + std::to_string(rowIndex + 5) +
                "行主键冲突: 路径 " + fullKey + " 已经有下级内容，该行不能再直接存值";
            return false;
        }
        node->rows.push_back(std::move(entry));
    }

    writeNode(os, schema, root, 0, "\t");
    return true;
}

bool ExcelToLua::renderTable(const TableSchema& schema,
    const std::vector<std::vector<std::string>>& rows,
    OutPutType side, std::string& text) {
    std::ostringstream fd;
    fd << "-- " + schema.tableName + "  ";
    for (size_t index = 0; index < schema.fields.size(); ++index) {
        if (schema.fieldEnabled(index, side)) {
            fd << " " + schema.fields[index].name + ":" + schema.fields[index].desc + " ";
        }
    }
    fd << "\n";
    fd << "local " + schema.tableName + " = {\n";

    if (schema.keyColumnIndices.empty()) {
        writeArrayTable(fd, schema, side, rows);
    }
    else {
        if (!writeKeyedTable(fd, schema, side, rows)) {
            return false;
        }
    }

    fd << "}\n";
    text = fd.str();
    return true;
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

bool ExcelToLua::analyzeExcel(OpenXLSX::XLWorksheet& ws, const std::string& tableName,
    std::vector<LuaTableOutput>& clientTables, std::vector<LuaTableOutput>& serverTables) {
    size_t nrows = ws.rowCount();
    if (nrows < 4) {
        m_lastError = tableName + " 表头不足4行，至少需要描述、字段类型、导出方式、字段名四行";
        return false;
    }
    if (nrows == 4) {
        m_lastError = tableName + " 只有表头没有数据行，请在表头下方补充数据";
        return false;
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
    TableSchema schema;
    schema.tableName = tableName;
    if (!schema.parse(getRowValues(1), getRowValues(2), getRowValues(3), getRowValues(4))) {
        m_lastError = tableName + " " + schema.errorMsg;
        return false;
    }

    // 两端都不需要时不读取数据行
    const bool needClient = schema.exportsTo(OutPutType::Client);
    const bool needServer = schema.exportsTo(OutPutType::Server);
    if (!needClient && !needServer) {
        m_lastError = tableName + " 没有任何字段导出到客户端或服务器";
        return false;
    }

    // 原始行只读一份，按端渲染时复用
    std::vector<std::vector<std::string>> rows;
    rows.reserve(nrows - 4);
    for (size_t rowIndex = 5; rowIndex <= nrows; ++rowIndex) {
        rows.push_back(getRowValues(rowIndex));

        if (m_sendCommand) {
            STDCMD << "@progress(" << rowIndex << "," << nrows << ")" << STDEND;
        }
    }

    auto emit = [&](OutPutType side, std::vector<LuaTableOutput>& tables) {
        if (schema.exportsTo(side)) {
            std::string text;
            if (!renderTable(schema, rows, side, text)) {
                return false;
            }
            tables.push_back(LuaTableOutput{ tableName, std::move(text) });
        }
        return true;
    };
    if (needClient) {
        if (!emit(OutPutType::Client, clientTables)) {
            return false;
        }
    }
    if (needServer) {
        if (!emit(OutPutType::Server, serverTables)) {
            return false;
        }
    }
    return true;
}

static bool writeLuaTables(const std::string& filePath, const std::vector<LuaTableOutput>& tables) {
    std::string text;
    for (const auto& table : tables) {
        text += table.text;
        text += "\n";
    }

    // 约定 Excel 中第一张表为根表（倒序导出后位于最后），脚本直接 return 根表。
    if (!tables.empty()) {
        text += "return " + tables.back().name + "\n";
    }

    // 内容统一从 UTF-8 转成 GB2312(GBK) 后写入
    std::string gbkText = Utf8ToGbk(text);
    std::vector<uint8_t> data(gbkText.begin(), gbkText.end());
    if (!WriteFile(filePath, data)) {
        return false;
    }
    return true;
}

bool ExcelToLua::Convert(const std::string& excelPath, const std::string& outputPath) {
    if (m_sendCommand) {
        auto processId = GetProcessId();
        STDCMD << "@processid(" << processId << ")" << STDEND;
    }
    try {
        STDOUT << "打开配置表:" << excelPath << STDEND;

        OpenXLSX::XLDocument doc(excelPath);
        auto workbook = doc.workbook();
        auto sheetNames = workbook.sheetNames();

        // lua文件名优先取Excel文件名括号中的部分，如 B_捕鱼房间(FishRoom).xlsx -> FishRoom.lua
        std::string excelName = GetFilenameWithoutExt(excelPath);
        std::string luaFileName = getTableName(excelName);
        if (luaFileName.empty()) {
            m_lastError = "Excel文件名缺少括号标注的lua文件名: " + excelName;
            return false;
        }
        std::vector<LuaTableOutput> clientTables;
        std::vector<LuaTableOutput> serverTables;
        std::set<std::string> tableNames;

        // 导出顺序与 Excel 中表顺序相反：最前面的表放到脚本最后面。
        for (auto sheetIt = sheetNames.rbegin(); sheetIt != sheetNames.rend(); ++sheetIt) {
            const auto& sheetName = *sheetIt;
            std::string tableName = getTableName(sheetName);
            if (tableName.empty()) {
                continue;
            }
            if (!tableNames.insert(tableName).second) {
                m_lastError = "表名重复: 同一Excel中出现了多个 " + tableName + " 表";
                return false;
            }

            auto ws = workbook.worksheet(sheetName);
            if (!analyzeExcel(ws, tableName, clientTables, serverTables)) {
                return false;
            }
        }

        std::string basePath = outputPath.empty() ? "." : outputPath;
        ensureDir(basePath);
        
        if (!clientTables.empty()) {
            std::string clientPath = basePath + "/client";
            ensureDir(clientPath);
            if (!writeLuaTables(clientPath + "/" + luaFileName + ".lua", clientTables)) {
                m_lastError = "无法打开文件: " + clientPath + "/" + luaFileName + ".lua";
                return false;
            }
        }
        if (!serverTables.empty()) {
            std::string serverPath = basePath + "/server";
            ensureDir(serverPath);
            if (!writeLuaTables(serverPath + "/" + luaFileName + ".lua", serverTables)) {
                m_lastError = "无法打开文件: " + serverPath + "/" + luaFileName + ".lua";
                return false;
            }
        }

        return true;
    }
    catch (const std::exception& e) {
        m_lastError = std::string(e.what());
        return false;
    }
}