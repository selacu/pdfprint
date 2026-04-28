#include "pdfobjects.h"
#include <sstream>

namespace PDFParser {

void PDFArray::print(std::ostream& os) const {
    os << "[";
    for (size_t i = 0; i < elements.size(); ++i) {
        if (i > 0) os << " ";
        elements[i]->print(os);
    }
    os << "]";
}

std::string PDFArray::toString() const {
    std::ostringstream oss;
    print(oss);
    return oss.str();
}

PDFObjectPtr PDFDictionary::get(const std::string& key) const {
    auto it = entries.find(key);
    if (it != entries.end()) {
        return it->second;
    }
    return nullptr;
}

void PDFDictionary::print(std::ostream& os) const {
    os << "<<";
    bool first = true;
    for (const auto& pair : entries) {
        if (!first) os << " ";
        first = false;
        os << "/" << pair.first << " ";
        pair.second->print(os);
    }
    os << ">>";
}

std::string PDFDictionary::toString() const {
    std::ostringstream oss;
    print(oss);
    return oss.str();
}

void PDFStream::print(std::ostream& os) const {
    dict->print(os);
    os << "\nstream\n";
    os << "[stream data of " << data.size() << " bytes]";
    os << "\nendstream";
}

std::string PDFStream::toString() const {
    std::ostringstream oss;
    print(oss);
    return oss.str();
}

} // namespace PDFParser
