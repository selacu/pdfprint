#include "pdfparser.h"
#include <sstream>
#include <cctype>
#include <algorithm>
#include <stdexcept>
#include <iomanip>

namespace PDFParser {

PDFParser::PDFParser(const std::string& fname) 
    : filename(fname), majorVersion(0), minorVersion(0), xrefOffset(0) {}

PDFParser::~PDFParser() {
    close();
}

bool PDFParser::open() {
    file.open(filename, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    parseHeader();
    xrefOffset = findLastXRefOffset();
    parseXRef();
    parseTrailer();
    
    return true;
}

void PDFParser::close() {
    if (file.is_open()) {
        file.close();
    }
}

void PDFParser::skipWhitespace() {
    while (file) {
        int c = file.peek();
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f') {
            file.get();
        } else if (c == '%') {
            skipComments();
        } else {
            break;
        }
    }
}

void PDFParser::skipComments() {
    while (file) {
        int c = file.get();
        if (c == '\n' || c == '\r') {
            break;
        }
    }
}

int PDFParser::peekChar() {
    skipWhitespace();
    return file.peek();
}

int PDFParser::getChar() {
    return file.get();
}

void PDFParser::ungetChar() {
    file.unget();
}

std::string PDFParser::readLine() {
    std::string line;
    int c;
    while ((c = file.get()) != EOF) {
        if (c == '\n') {
            break;
        }
        if (c == '\r') {
            if (file.peek() == '\n') {
                file.get();
            }
            break;
        }
        line += static_cast<char>(c);
    }
    return line;
}

bool PDFParser::match(const std::string& pattern) {
    skipWhitespace();
    std::streampos pos = file.tellg();
    
    for (char c : pattern) {
        if (file.get() != c) {
            file.seekg(pos);
            return false;
        }
    }
    return true;
}

void PDFParser::expect(const std::string& pattern) {
    if (!match(pattern)) {
        throw std::runtime_error("Expected: " + pattern);
    }
}

int PDFParser::parseInteger() {
    skipWhitespace();
    std::string numStr;
    bool isNegative = false;
    
    int c = peekChar();
    if (c == '-') {
        isNegative = true;
        file.get();
    } else if (c == '+') {
        file.get();
    }
    
    while (file) {
        c = file.peek();
        if (std::isdigit(c)) {
            numStr += static_cast<char>(file.get());
        } else {
            break;
        }
    }
    
    if (numStr.empty()) {
        throw std::runtime_error("Expected integer");
    }
    
    int result = std::stoi(numStr);
    return isNegative ? -result : result;
}

double PDFParser::parseNumber() {
    skipWhitespace();
    std::string numStr;
    bool hasDecimal = false;
    bool isNegative = false;
    
    int c = peekChar();
    if (c == '-') {
        isNegative = true;
        file.get();
    } else if (c == '+') {
        file.get();
    }
    
    while (file) {
        c = file.peek();
        if (std::isdigit(c)) {
            numStr += static_cast<char>(file.get());
        } else if (c == '.' && !hasDecimal) {
            hasDecimal = true;
            numStr += static_cast<char>(file.get());
        } else {
            break;
        }
    }
    
    if (numStr.empty()) {
        throw std::runtime_error("Expected number");
    }
    
    double result = std::stod(numStr);
    return isNegative ? -result : result;
}

std::string PDFParser::parseName() {
    expect("/");
    std::string name;
    
    while (file) {
        int c = file.peek();
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' ||
            c == '/' || c == '(' || c == ')' || c == '<' || c == '>' ||
            c == '[' || c == ']' || c == '{' || c == '}' || c == '%' ||
            c == EOF) {
            break;
        }
        
        if (c == '#') {
            file.get();
            std::string hexStr;
            hexStr += static_cast<char>(file.get());
            hexStr += static_cast<char>(file.get());
            int charCode = std::stoi(hexStr, nullptr, 16);
            name += static_cast<char>(charCode);
        } else {
            name += static_cast<char>(file.get());
        }
    }
    
    return name;
}

std::string PDFParser::parseString() {
    int c = peekChar();
    if (c == '(') {
        file.get();
        std::string str;
        int nesting = 1;
        
        while (file && nesting > 0) {
            c = file.get();
            if (c == '\\') {
                c = file.get();
                switch (c) {
                    case 'n': str += '\n'; break;
                    case 'r': str += '\r'; break;
                    case 't': str += '\t'; break;
                    case 'b': str += '\b'; break;
                    case 'f': str += '\f'; break;
                    case '\\': str += '\\'; break;
                    case '(': str += '('; break;
                    case ')': str += ')'; break;
                    default:
                        if (std::isdigit(c)) {
                            std::string octal;
                            octal += static_cast<char>(c);
                            for (int i = 0; i < 2; ++i) {
                                if (std::isdigit(file.peek())) {
                                    octal += static_cast<char>(file.get());
                                }
                            }
                            int charCode = std::stoi(octal, nullptr, 8);
                            str += static_cast<char>(charCode);
                        } else {
                            str += static_cast<char>(c);
                        }
                        break;
                }
            } else if (c == '(') {
                nesting++;
                str += static_cast<char>(c);
            } else if (c == ')') {
                nesting--;
                if (nesting > 0) {
                    str += static_cast<char>(c);
                }
            } else {
                str += static_cast<char>(c);
            }
        }
        
        return str;
    } else if (c == '<') {
        file.get();
        if (file.peek() == '<') {
            file.unget();
            throw std::runtime_error("Expected string, got dictionary");
        }
        
        std::string hexStr;
        while (file) {
            c = file.get();
            if (c == '>') {
                break;
            }
            if (std::isxdigit(c)) {
                hexStr += static_cast<char>(c);
            }
        }
        
        std::string result;
        for (size_t i = 0; i < hexStr.size(); i += 2) {
            std::string byteStr = hexStr.substr(i, 2);
            int byte = std::stoi(byteStr, nullptr, 16);
            result += static_cast<char>(byte);
        }
        
        return result;
    } else {
        throw std::runtime_error("Expected string");
    }
}

std::shared_ptr<PDFArray> PDFParser::parseArray() {
    expect("[");
    auto array = std::make_shared<PDFArray>();
    
    while (true) {
        skipWhitespace();
        int c = peekChar();
        if (c == ']') {
            file.get();
            break;
        }
        if (c == EOF) {
            throw std::runtime_error("Unexpected end of file in array");
        }
        
        PDFObjectPtr element = parseObject();
        if (element) {
            array->push_back(element);
        }
    }
    
    return array;
}

std::shared_ptr<PDFDictionary> PDFParser::parseDictionary() {
    expect("<<");
    auto dict = std::make_shared<PDFDictionary>();
    
    while (true) {
        skipWhitespace();
        int c = peekChar();
        if (c == '>') {
            file.get();
            if (file.get() != '>') {
                throw std::runtime_error("Expected >>");
            }
            break;
        }
        if (c == EOF) {
            throw std::runtime_error("Unexpected end of file in dictionary");
        }
        
        if (c == '/') {
            std::string key = parseName();
            PDFObjectPtr value = parseObject();
            if (value) {
                dict->set(key, value);
            }
        } else {
            throw std::runtime_error("Expected key in dictionary");
        }
    }
    
    return dict;
}

std::shared_ptr<PDFStream> PDFParser::parseStream(std::shared_ptr<PDFDictionary> dict) {
    expect("stream");
    
    int c = file.get();
    if (c == '\r') {
        if (file.peek() == '\n') {
            file.get();
        }
    } else if (c != '\n') {
        file.unget();
    }
    
    int64_t length = 0;
    if (dict->hasKey("Length")) {
        PDFObjectPtr lenObj = resolveReference(dict->get("Length"));
        if (lenObj && lenObj->getType() == ObjectType::NUMBER) {
            length = static_cast<int64_t>(std::static_pointer_cast<PDFNumber>(lenObj)->getValue());
        }
    }
    
    std::vector<uint8_t> data;
    if (length > 0) {
        data.resize(length);
        file.read(reinterpret_cast<char*>(data.data()), length);
    } else {
        while (file) {
            c = file.peek();
            if (c == 'e') {
                std::streampos pos = file.tellg();
                if (match("endstream")) {
                    break;
                }
                file.seekg(pos);
            }
            data.push_back(static_cast<uint8_t>(file.get()));
        }
    }
    
    expect("endstream");
    
    return std::make_shared<PDFStream>(dict, data);
}

PDFObjectPtr PDFParser::parseObject() {
    skipWhitespace();
    int c = peekChar();
    
    if (c == EOF) {
        return nullptr;
    }
    
    if (c == '-' || c == '+' || std::isdigit(c)) {
        std::streampos pos = file.tellg();
        
        int num1 = parseInteger();
        skipWhitespace();
        if (!std::isdigit(file.peek())) {
            file.seekg(pos);
            double num = parseNumber();
            return std::make_shared<PDFNumber>(num);
        }
        
        int num2 = parseInteger();
        skipWhitespace();
        if (file.peek() == 'R') {
            file.get();
            return std::make_shared<PDFIndirectRef>(num1, num2);
        } else if (file.peek() == 'o') {
            file.seekg(pos);
            int objNum = parseInteger();
            skipWhitespace();
            int genNum = parseInteger();
            expect("obj");
            return parseIndirectObject(objNum, genNum);
        } else {
            file.seekg(pos);
            double num = parseNumber();
            return std::make_shared<PDFNumber>(num);
        }
    }
    
    if (c == '/') {
        return std::make_shared<PDFName>(parseName());
    }
    
    if (c == '(' || c == '<') {
        return std::make_shared<PDFString>(parseString());
    }
    
    if (c == '[') {
        return parseArray();
    }
    
    if (c == '<' && file.peek() == '<') {
        auto dict = parseDictionary();
        skipWhitespace();
        if (match("stream")) {
            return parseStream(dict);
        }
        return dict;
    }
    
    if (c == 't' && match("true")) {
        return std::make_shared<PDFBoolean>(true);
    }
    
    if (c == 'f' && match("false")) {
        return std::make_shared<PDFBoolean>(false);
    }
    
    if (c == 'n' && match("null")) {
        return std::make_shared<PDFNull>();
    }
    
    throw std::runtime_error("Unknown object type");
}

PDFObjectPtr PDFParser::parseIndirectObject(int objNum, int genNum) {
    PDFObjectPtr obj = parseObject();
    skipWhitespace();
    if (match("endobj")) {
        return obj;
    }
    return obj;
}

void PDFParser::parseHeader() {
    file.seekg(0);
    std::string header = readLine();
    
    if (header.substr(0, 5) != "%PDF-") {
        throw std::runtime_error("Not a valid PDF file");
    }
    
    std::string version = header.substr(5);
    size_t dotPos = version.find('.');
    if (dotPos != std::string::npos) {
        majorVersion = std::stoi(version.substr(0, dotPos));
        minorVersion = std::stoi(version.substr(dotPos + 1));
    }
}

int64_t PDFParser::findLastXRefOffset() {
    const int64_t bufferSize = 1024;
    file.seekg(0, std::ios::end);
    int64_t fileSize = file.tellg();
    
    int64_t readPos = std::max(int64_t(0), fileSize - bufferSize);
    std::vector<char> buffer(bufferSize);
    
    file.seekg(readPos);
    file.read(buffer.data(), bufferSize);
    
    std::string content(buffer.begin(), buffer.end());
    size_t startxrefPos = content.rfind("startxref");
    
    if (startxrefPos == std::string::npos) {
        throw std::runtime_error("Cannot find startxref");
    }
    
    size_t offsetPos = startxrefPos + 9;
    while (offsetPos < content.size() && std::isspace(content[offsetPos])) {
        offsetPos++;
    }
    
    int64_t offset = 0;
    while (offsetPos < content.size() && std::isdigit(content[offsetPos])) {
        offset = offset * 10 + (content[offsetPos] - '0');
        offsetPos++;
    }
    
    return offset;
}

void PDFParser::parseXRef() {
    file.seekg(xrefOffset);
    
    if (match("xref")) {
        while (true) {
            skipWhitespace();
            if (match("trailer")) {
                break;
            }
            
            int startObj = parseInteger();
            int count = parseInteger();
            
            for (int i = 0; i < count; ++i) {
                XRefEntry entry;
                entry.objectNumber = startObj + i;
                
                std::string line = readLine();
                std::istringstream iss(line);
                
                int64_t offset;
                int genNum;
                char type;
                
                if (iss >> offset >> genNum >> type) {
                    entry.offset = offset;
                    entry.generationNumber = genNum;
                    entry.inUse = (type == 'n');
                    entry.isCompressed = false;
                    
                    xrefTable[entry.objectNumber] = entry;
                }
            }
        }
    } else {
        file.seekg(xrefOffset);
        PDFObjectPtr xrefObj = parseObject();
        if (xrefObj && xrefObj->getType() == ObjectType::STREAM) {
            auto xrefStream = std::static_pointer_cast<PDFStream>(xrefObj);
            auto dict = xrefStream->getDict();
            
            if (dict->hasKey("W")) {
                auto wArray = std::static_pointer_cast<PDFArray>(resolveReference(dict->get("W")));
                int typeSize = 0, offsetSize = 0, genSize = 0;
                if (wArray->size() >= 1) {
                    typeSize = static_cast<int>(std::static_pointer_cast<PDFNumber>(wArray->at(0))->getValue());
                }
                if (wArray->size() >= 2) {
                    offsetSize = static_cast<int>(std::static_pointer_cast<PDFNumber>(wArray->at(1))->getValue());
                }
                if (wArray->size() >= 3) {
                    genSize = static_cast<int>(std::static_pointer_cast<PDFNumber>(wArray->at(2))->getValue());
                }
                
                std::vector<int> index;
                if (dict->hasKey("Index")) {
                    auto idxArray = std::static_pointer_cast<PDFArray>(resolveReference(dict->get("Index")));
                    for (size_t i = 0; i < idxArray->size(); i += 2) {
                        int start = static_cast<int>(std::static_pointer_cast<PDFNumber>(idxArray->at(i))->getValue());
                        int count = static_cast<int>(std::static_pointer_cast<PDFNumber>(idxArray->at(i + 1))->getValue());
                        for (int j = 0; j < count; ++j) {
                            index.push_back(start + j);
                        }
                    }
                } else if (dict->hasKey("Size")) {
                    int size = static_cast<int>(std::static_pointer_cast<PDFNumber>(resolveReference(dict->get("Size")))->getValue());
                    for (int i = 0; i < size; ++i) {
                        index.push_back(i);
                    }
                }
                
                int entrySize = typeSize + offsetSize + genSize;
                const std::vector<uint8_t>& data = xrefStream->getData();
                
                for (size_t i = 0; i < index.size() && (i + 1) * entrySize <= data.size(); ++i) {
                    XRefEntry entry;
                    entry.objectNumber = index[i];
                    
                    size_t pos = i * entrySize;
                    
                    int type = 0;
                    for (int j = 0; j < typeSize; ++j) {
                        type = (type << 8) | data[pos + j];
                    }
                    pos += typeSize;
                    
                    int64_t offset = 0;
                    for (int j = 0; j < offsetSize; ++j) {
                        offset = (offset << 8) | data[pos + j];
                    }
                    pos += offsetSize;
                    
                    int gen = 0;
                    for (int j = 0; j < genSize; ++j) {
                        gen = (gen << 8) | data[pos + j];
                    }
                    
                    if (type == 0) {
                        entry.inUse = false;
                    } else if (type == 1) {
                        entry.offset = offset;
                        entry.generationNumber = gen;
                        entry.inUse = true;
                    } else if (type == 2) {
                        entry.isCompressed = true;
                        entry.streamObjectNumber = static_cast<int>(offset);
                        entry.index = gen;
                        entry.inUse = true;
                    }
                    
                    xrefTable[entry.objectNumber] = entry;
                }
            }
        }
    }
}

void PDFParser::parseTrailer() {
    if (match("<<")) {
        file.unget();
        file.unget();
        trailer = parseDictionary();
    } else {
        file.seekg(xrefOffset);
        PDFObjectPtr xrefObj = parseObject();
        if (xrefObj && xrefObj->getType() == ObjectType::STREAM) {
            trailer = std::static_pointer_cast<PDFStream>(xrefObj)->getDict();
        }
    }
}

PDFObjectPtr PDFParser::getObject(int objectNumber) {
    auto it = xrefTable.find(objectNumber);
    if (it == xrefTable.end()) {
        return nullptr;
    }
    
    const XRefEntry& entry = it->second;
    if (!entry.inUse) {
        return nullptr;
    }
    
    if (entry.isCompressed) {
        return nullptr;
    }
    
    file.seekg(entry.offset);
    return parseObject();
}

PDFObjectPtr PDFParser::resolveReference(PDFObjectPtr obj) {
    if (!obj) return nullptr;
    
    if (obj->getType() == ObjectType::INDIRECT_REF) {
        auto ref = std::static_pointer_cast<PDFIndirectRef>(obj);
        return getObject(ref->getObjectNumber());
    }
    
    return obj;
}

std::shared_ptr<PDFDictionary> PDFParser::getCatalog() {
    if (!trailer || !trailer->hasKey("Root")) {
        return nullptr;
    }
    
    PDFObjectPtr rootObj = resolveReference(trailer->get("Root"));
    if (rootObj && rootObj->getType() == ObjectType::DICTIONARY) {
        return std::static_pointer_cast<PDFDictionary>(rootObj);
    }
    
    return nullptr;
}

std::shared_ptr<PDFDictionary> PDFParser::getPagesRoot() {
    auto catalog = getCatalog();
    if (!catalog || !catalog->hasKey("Pages")) {
        return nullptr;
    }
    
    PDFObjectPtr pagesObj = resolveReference(catalog->get("Pages"));
    if (pagesObj && pagesObj->getType() == ObjectType::DICTIONARY) {
        return std::static_pointer_cast<PDFDictionary>(pagesObj);
    }
    
    return nullptr;
}

void collectPages(std::shared_ptr<PDFDictionary> node, std::vector<std::shared_ptr<PDFDictionary>>& pages, PDFParser* parser) {
    if (!node) return;
    
    if (node->hasKey("Type")) {
        PDFObjectPtr typeObj = parser->resolveReference(node->get("Type"));
        if (typeObj && typeObj->getType() == ObjectType::NAME) {
            std::string type = std::static_pointer_cast<PDFName>(typeObj)->getValue();
            
            if (type == "Page") {
                pages.push_back(node);
                return;
            }
            
            if (type == "Pages" && node->hasKey("Kids")) {
                PDFObjectPtr kidsObj = parser->resolveReference(node->get("Kids"));
                if (kidsObj && kidsObj->getType() == ObjectType::ARRAY) {
                    auto kidsArray = std::static_pointer_cast<PDFArray>(kidsObj);
                    for (size_t i = 0; i < kidsArray->size(); ++i) {
                        PDFObjectPtr kidObj = parser->resolveReference(kidsArray->at(i));
                        if (kidObj && kidObj->getType() == ObjectType::DICTIONARY) {
                            collectPages(std::static_pointer_cast<PDFDictionary>(kidObj), pages, parser);
                        }
                    }
                }
            }
        }
    }
}

std::vector<std::shared_ptr<PDFDictionary>> PDFParser::getAllPages() {
    std::vector<std::shared_ptr<PDFDictionary>> pages;
    auto pagesRoot = getPagesRoot();
    
    if (pagesRoot) {
        collectPages(pagesRoot, pages, this);
    }
    
    return pages;
}

std::vector<double> PDFParser::getMediaBox(std::shared_ptr<PDFDictionary> page) {
    std::vector<double> result;
    
    if (!page) return result;
    
    std::shared_ptr<PDFDictionary> current = page;
    PDFObjectPtr mediaBoxObj = nullptr;
    
    while (current) {
        if (current->hasKey("MediaBox")) {
            mediaBoxObj = resolveReference(current->get("MediaBox"));
            break;
        }
        
        if (current->hasKey("Parent")) {
            PDFObjectPtr parentObj = resolveReference(current->get("Parent"));
            if (parentObj && parentObj->getType() == ObjectType::DICTIONARY) {
                current = std::static_pointer_cast<PDFDictionary>(parentObj);
            } else {
                break;
            }
        } else {
            break;
        }
    }
    
    if (mediaBoxObj && mediaBoxObj->getType() == ObjectType::ARRAY) {
        auto array = std::static_pointer_cast<PDFArray>(mediaBoxObj);
        for (size_t i = 0; i < array->size(); ++i) {
            PDFObjectPtr elem = resolveReference(array->at(i));
            if (elem && elem->getType() == ObjectType::NUMBER) {
                result.push_back(std::static_pointer_cast<PDFNumber>(elem)->getValue());
            }
        }
    }
    
    return result;
}

std::vector<PDFObjectPtr> PDFParser::getContents(std::shared_ptr<PDFDictionary> page) {
    std::vector<PDFObjectPtr> result;
    
    if (!page || !page->hasKey("Contents")) {
        return result;
    }
    
    PDFObjectPtr contentsObj = resolveReference(page->get("Contents"));
    
    if (!contentsObj) {
        return result;
    }
    
    if (contentsObj->getType() == ObjectType::ARRAY) {
        auto array = std::static_pointer_cast<PDFArray>(contentsObj);
        for (size_t i = 0; i < array->size(); ++i) {
            PDFObjectPtr elem = resolveReference(array->at(i));
            if (elem) {
                result.push_back(elem);
            }
        }
    } else {
        result.push_back(contentsObj);
    }
    
    return result;
}

std::shared_ptr<PDFDictionary> PDFParser::getResources(std::shared_ptr<PDFDictionary> page) {
    if (!page) return nullptr;
    
    std::shared_ptr<PDFDictionary> current = page;
    
    while (current) {
        if (current->hasKey("Resources")) {
            PDFObjectPtr resObj = resolveReference(current->get("Resources"));
            if (resObj && resObj->getType() == ObjectType::DICTIONARY) {
                return std::static_pointer_cast<PDFDictionary>(resObj);
            }
        }
        
        if (current->hasKey("Parent")) {
            PDFObjectPtr parentObj = resolveReference(current->get("Parent"));
            if (parentObj && parentObj->getType() == ObjectType::DICTIONARY) {
                current = std::static_pointer_cast<PDFDictionary>(parentObj);
            } else {
                break;
            }
        } else {
            break;
        }
    }
    
    return nullptr;
}

std::vector<std::string> PDFParser::getFonts(std::shared_ptr<PDFDictionary> resources) {
    std::vector<std::string> result;
    
    if (!resources || !resources->hasKey("Font")) {
        return result;
    }
    
    PDFObjectPtr fontObj = resolveReference(resources->get("Font"));
    if (fontObj && fontObj->getType() == ObjectType::DICTIONARY) {
        auto fontDict = std::static_pointer_cast<PDFDictionary>(fontObj);
        for (const auto& pair : fontDict->getEntries()) {
            result.push_back(pair.first);
        }
    }
    
    return result;
}

std::vector<std::string> PDFParser::getXObjects(std::shared_ptr<PDFDictionary> resources) {
    std::vector<std::string> result;
    
    if (!resources || !resources->hasKey("XObject")) {
        return result;
    }
    
    PDFObjectPtr xobjObj = resolveReference(resources->get("XObject"));
    if (xobjObj && xobjObj->getType() == ObjectType::DICTIONARY) {
        auto xobjDict = std::static_pointer_cast<PDFDictionary>(xobjObj);
        for (const auto& pair : xobjDict->getEntries()) {
            result.push_back(pair.first);
        }
    }
    
    return result;
}

std::vector<uint8_t> PDFParser::decodeStream(std::shared_ptr<PDFStream> stream) {
    if (!stream) return std::vector<uint8_t>();
    
    auto dict = stream->getDict();
    if (!dict->hasKey("Filter")) {
        return stream->getData();
    }
    
    PDFObjectPtr filterObj = resolveReference(dict->get("Filter"));
    if (!filterObj) {
        return stream->getData();
    }
    
    std::vector<std::string> filters;
    if (filterObj->getType() == ObjectType::NAME) {
        filters.push_back(std::static_pointer_cast<PDFName>(filterObj)->getValue());
    } else if (filterObj->getType() == ObjectType::ARRAY) {
        auto filterArray = std::static_pointer_cast<PDFArray>(filterObj);
        for (size_t i = 0; i < filterArray->size(); ++i) {
            PDFObjectPtr elem = resolveReference(filterArray->at(i));
            if (elem && elem->getType() == ObjectType::NAME) {
                filters.push_back(std::static_pointer_cast<PDFName>(elem)->getValue());
            }
        }
    }
    
    std::vector<uint8_t> data = stream->getData();
    
    for (const std::string& filter : filters) {
        if (filter == "FlateDecode") {
            return data;
        }
    }
    
    return data;
}

std::string PDFParser::getContentStreamText(std::shared_ptr<PDFStream> stream) {
    if (!stream) return "";
    
    std::vector<uint8_t> data = decodeStream(stream);
    return getContentStreamText(data);
}

std::string PDFParser::getContentStreamText(const std::vector<uint8_t>& data) {
    std::string result;
    std::istringstream iss(std::string(data.begin(), data.end()));
    
    bool inTextObject = false;
    std::string token;
    
    while (iss) {
        char c;
        iss.get(c);
        
        if (std::isspace(c)) {
            continue;
        }
        
        if (c == '%') {
            while (iss && c != '\n' && c != '\r') {
                iss.get(c);
            }
            continue;
        }
        
        if (c == '/') {
            std::string name;
            while (iss) {
                char nc = iss.peek();
                if (std::isspace(nc) || nc == '/' || nc == '(' || nc == ')' || 
                    nc == '[' || nc == ']' || nc == '<' || nc == '>' || nc == '%' || nc == EOF) {
                    break;
                }
                iss.get(nc);
                name += nc;
            }
            token = "/" + name;
            continue;
        }
        
        if (c == '(') {
            std::string str;
            int nesting = 1;
            
            while (iss && nesting > 0) {
                iss.get(c);
                if (c == '\\') {
                    iss.get(c);
                    switch (c) {
                        case 'n': str += '\n'; break;
                        case 'r': str += '\r'; break;
                        case 't': str += '\t'; break;
                        case 'b': str += '\b'; break;
                        case 'f': str += '\f'; break;
                        case '\\': str += '\\'; break;
                        case '(': str += '('; break;
                        case ')': str += ')'; break;
                        default: str += c; break;
                    }
                } else if (c == '(') {
                    nesting++;
                    str += c;
                } else if (c == ')') {
                    nesting--;
                    if (nesting > 0) {
                        str += c;
                    }
                } else {
                    str += c;
                }
            }
            
            if (inTextObject) {
                result += str;
            }
            continue;
        }
        
        if (c == '<') {
            if (iss.peek() == '<') {
                iss.get();
                int depth = 1;
                while (iss && depth > 0) {
                    iss.get(c);
                    if (c == '<' && iss.peek() == '<') {
                        iss.get();
                        depth++;
                    } else if (c == '>' && iss.peek() == '>') {
                        iss.get();
                        depth--;
                    }
                }
                continue;
            }
            
            std::string hexStr;
            while (iss) {
                iss.get(c);
                if (c == '>') {
                    break;
                }
                if (std::isxdigit(c)) {
                    hexStr += c;
                }
            }
            
            if (inTextObject && hexStr.size() % 2 == 0) {
                std::string str;
                for (size_t i = 0; i < hexStr.size(); i += 2) {
                    std::string byteStr = hexStr.substr(i, 2);
                    int byte = std::stoi(byteStr, nullptr, 16);
                    str += static_cast<char>(byte);
                }
                result += str;
            }
            continue;
        }
        
        if (c == '[') {
            int depth = 1;
            while (iss && depth > 0) {
                iss.get(c);
                if (c == '[') depth++;
                else if (c == ']') depth--;
                else if (c == '(') {
                    int nesting = 1;
                    std::string str;
                    while (iss && nesting > 0) {
                        iss.get(c);
                        if (c == '\\') {
                            iss.get(c);
                            if (c == 'n') str += '\n';
                            else if (c == 'r') str += '\r';
                            else if (c == 't') str += '\t';
                            else if (c == '\\') str += '\\';
                            else if (c == '(') str += '(';
                            else if (c == ')') str += ')';
                            else str += c;
                        } else if (c == '(') {
                            nesting++;
                            str += c;
                        } else if (c == ')') {
                            nesting--;
                            if (nesting > 0) str += c;
                        } else {
                            str += c;
                        }
                    }
                    if (inTextObject) {
                        result += str;
                    }
                }
            }
            continue;
        }
        
        token.clear();
        token += c;
        while (iss) {
            char nc = iss.peek();
            if (std::isspace(nc) || nc == '/' || nc == '(' || nc == ')' || 
                nc == '[' || nc == ']' || nc == '<' || nc == '>' || nc == '%' || nc == EOF) {
                break;
            }
            iss.get(nc);
            token += nc;
        }
        
        if (token == "BT") {
            inTextObject = true;
        } else if (token == "ET") {
            inTextObject = false;
        } else if (token == "Tj" || token == "'" || token == "\"") {
        } else if (token == "TJ") {
        }
    }
    
    return result;
}

std::string PDFParser::extractTextFromPage(std::shared_ptr<PDFDictionary> page) {
    std::string result;
    
    if (!page) return result;
    
    std::vector<PDFObjectPtr> contents = getContents(page);
    
    for (PDFObjectPtr contentObj : contents) {
        if (!contentObj) continue;
        
        if (contentObj->getType() == ObjectType::STREAM) {
            auto stream = std::static_pointer_cast<PDFStream>(contentObj);
            std::string text = getContentStreamText(stream);
            result += text;
        }
    }
    
    return result;
}

} // namespace PDFParser
