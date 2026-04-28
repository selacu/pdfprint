#ifndef PDFPARSER_H
#define PDFPARSER_H

#include "pdfobjects.h"
#include <fstream>
#include <string>
#include <map>
#include <vector>
#include <memory>

namespace PDFParser {

class PDFParser {
private:
    std::ifstream file;
    std::string filename;
    int majorVersion;
    int minorVersion;
    std::map<int, XRefEntry> xrefTable;
    std::shared_ptr<PDFDictionary> trailer;
    int64_t xrefOffset;
    
    void skipWhitespace();
    void skipComments();
    int peekChar();
    int getChar();
    void ungetChar();
    
    std::string readLine();
    bool match(const std::string& pattern);
    void expect(const std::string& pattern);
    
    int parseInteger();
    double parseNumber();
    std::string parseName();
    std::string parseString();
    std::shared_ptr<PDFArray> parseArray();
    std::shared_ptr<PDFDictionary> parseDictionary();
    std::shared_ptr<PDFStream> parseStream(std::shared_ptr<PDFDictionary> dict);
    
    PDFObjectPtr parseObject();
    PDFObjectPtr parseIndirectObject(int objNum, int genNum);
    
    void parseHeader();
    void parseXRef();
    void parseTrailer();
    
    int64_t findLastXRefOffset();
    
    std::vector<uint8_t> decodeStream(std::shared_ptr<PDFStream> stream);
    
public:
    PDFParser(const std::string& filename);
    ~PDFParser();
    
    bool open();
    void close();
    
    int getMajorVersion() const { return majorVersion; }
    int getMinorVersion() const { return minorVersion; }
    
    PDFObjectPtr getObject(int objectNumber);
    PDFObjectPtr resolveReference(PDFObjectPtr obj);
    
    std::shared_ptr<PDFDictionary> getCatalog();
    std::shared_ptr<PDFDictionary> getPagesRoot();
    std::vector<std::shared_ptr<PDFDictionary>> getAllPages();
    
    std::vector<double> getMediaBox(std::shared_ptr<PDFDictionary> page);
    std::vector<PDFObjectPtr> getContents(std::shared_ptr<PDFDictionary> page);
    std::shared_ptr<PDFDictionary> getResources(std::shared_ptr<PDFDictionary> page);
    
    std::vector<std::string> getFonts(std::shared_ptr<PDFDictionary> resources);
    std::vector<std::string> getXObjects(std::shared_ptr<PDFDictionary> resources);
    
    std::string getContentStreamText(std::shared_ptr<PDFStream> stream);
    std::string getContentStreamText(const std::vector<uint8_t>& data);
    std::string extractTextFromPage(std::shared_ptr<PDFDictionary> page);
};

} // namespace PDFParser

#endif // PDFPARSER_H
