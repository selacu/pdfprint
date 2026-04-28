#ifndef PDFOBJECTS_H
#define PDFOBJECTS_H

#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <memory>
#include <fstream>

namespace PDFParser {

enum class ObjectType {
    NULL_TYPE,
    BOOLEAN,
    NUMBER,
    STRING,
    NAME,
    ARRAY,
    DICTIONARY,
    STREAM,
    INDIRECT_REF
};

class PDFObject {
public:
    virtual ~PDFObject() = default;
    virtual ObjectType getType() const = 0;
    virtual void print(std::ostream& os) const = 0;
    virtual std::string toString() const = 0;
};

using PDFObjectPtr = std::shared_ptr<PDFObject>;

class PDFNull : public PDFObject {
public:
    ObjectType getType() const override { return ObjectType::NULL_TYPE; }
    void print(std::ostream& os) const override { os << "null"; }
    std::string toString() const override { return "null"; }
};

class PDFBoolean : public PDFObject {
    bool value;
public:
    PDFBoolean(bool v) : value(v) {}
    bool getValue() const { return value; }
    ObjectType getType() const override { return ObjectType::BOOLEAN; }
    void print(std::ostream& os) const override { os << (value ? "true" : "false"); }
    std::string toString() const override { return value ? "true" : "false"; }
};

class PDFNumber : public PDFObject {
    double value;
public:
    PDFNumber(double v) : value(v) {}
    double getValue() const { return value; }
    int getIntValue() const { return static_cast<int>(value); }
    ObjectType getType() const override { return ObjectType::NUMBER; }
    void print(std::ostream& os) const override { os << value; }
    std::string toString() const override { return std::to_string(value); }
};

class PDFString : public PDFObject {
    std::string value;
public:
    PDFString(const std::string& v) : value(v) {}
    const std::string& getValue() const { return value; }
    ObjectType getType() const override { return ObjectType::STRING; }
    void print(std::ostream& os) const override { os << "(" << value << ")"; }
    std::string toString() const override { return value; }
};

class PDFName : public PDFObject {
    std::string value;
public:
    PDFName(const std::string& v) : value(v) {}
    const std::string& getValue() const { return value; }
    ObjectType getType() const override { return ObjectType::NAME; }
    void print(std::ostream& os) const override { os << "/" << value; }
    std::string toString() const override { return "/" + value; }
};

class PDFArray : public PDFObject {
    std::vector<PDFObjectPtr> elements;
public:
    PDFArray() = default;
    PDFArray(const std::vector<PDFObjectPtr>& elems) : elements(elems) {}
    
    size_t size() const { return elements.size(); }
    PDFObjectPtr operator[](size_t index) const { return elements[index]; }
    PDFObjectPtr at(size_t index) const { return elements.at(index); }
    void push_back(PDFObjectPtr obj) { elements.push_back(obj); }
    
    ObjectType getType() const override { return ObjectType::ARRAY; }
    void print(std::ostream& os) const override;
    std::string toString() const override;
};

class PDFDictionary : public PDFObject {
    std::map<std::string, PDFObjectPtr> entries;
public:
    PDFDictionary() = default;
    PDFDictionary(const std::map<std::string, PDFObjectPtr>& ents) : entries(ents) {}
    
    bool hasKey(const std::string& key) const { return entries.find(key) != entries.end(); }
    PDFObjectPtr get(const std::string& key) const;
    void set(const std::string& key, PDFObjectPtr value) { entries[key] = value; }
    const std::map<std::string, PDFObjectPtr>& getEntries() const { return entries; }
    
    ObjectType getType() const override { return ObjectType::DICTIONARY; }
    void print(std::ostream& os) const override;
    std::string toString() const override;
};

class PDFStream : public PDFObject {
    std::shared_ptr<PDFDictionary> dict;
    std::vector<uint8_t> data;
public:
    PDFStream(std::shared_ptr<PDFDictionary> d, const std::vector<uint8_t>& dat) 
        : dict(d), data(dat) {}
    
    std::shared_ptr<PDFDictionary> getDict() const { return dict; }
    const std::vector<uint8_t>& getData() const { return data; }
    std::string getStringData() const { return std::string(data.begin(), data.end()); }
    
    ObjectType getType() const override { return ObjectType::STREAM; }
    void print(std::ostream& os) const override;
    std::string toString() const override;
};

class PDFIndirectRef : public PDFObject {
    int objectNumber;
    int generationNumber;
public:
    PDFIndirectRef(int objNum, int genNum) 
        : objectNumber(objNum), generationNumber(genNum) {}
    
    int getObjectNumber() const { return objectNumber; }
    int getGenerationNumber() const { return generationNumber; }
    
    ObjectType getType() const override { return ObjectType::INDIRECT_REF; }
    void print(std::ostream& os) const override { os << objectNumber << " " << generationNumber << " R"; }
    std::string toString() const override { return std::to_string(objectNumber) + " " + std::to_string(generationNumber) + " R"; }
};

struct XRefEntry {
    int objectNumber;
    int64_t offset;
    int generationNumber;
    bool inUse;
    bool isCompressed;
    int streamObjectNumber;
    int index;
    
    XRefEntry() : objectNumber(0), offset(0), generationNumber(0), inUse(false), 
                  isCompressed(false), streamObjectNumber(0), index(0) {}
};

} // namespace PDFParser

#endif // PDFOBJECTS_H
