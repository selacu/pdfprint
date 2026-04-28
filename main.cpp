#include <iostream>
#include <iomanip>
#include "pdfparser.h"

using namespace PDFParser;

void printUsage(const char* programName) {
    std::cout << "Usage: " << programName << " <pdf_file>" << std::endl;
    std::cout << "Parses a PDF file and extracts page information and text." << std::endl;
}

void printMediaBox(const std::vector<double>& mediaBox) {
    if (mediaBox.size() >= 4) {
        std::cout << "  MediaBox: [" 
                  << std::fixed << std::setprecision(0) 
                  << mediaBox[0] << ", " << mediaBox[1] << ", " 
                  << mediaBox[2] << ", " << mediaBox[3] << "]" << std::endl;
        std::cout << "  Page Size: " << (mediaBox[2] - mediaBox[0]) << " x " 
                  << (mediaBox[3] - mediaBox[1]) << " points" << std::endl;
    } else {
        std::cout << "  MediaBox: Not found" << std::endl;
    }
}

void printContents(const std::vector<PDFObjectPtr>& contents) {
    std::cout << "  Contents objects: " << contents.size() << std::endl;
    for (size_t i = 0; i < contents.size(); ++i) {
        if (contents[i]) {
            std::cout << "    [" << i << "]: ";
            contents[i]->print(std::cout);
            std::cout << std::endl;
        }
    }
}

void printResources(std::shared_ptr<PDFDictionary> resources, PDFParser& parser) {
    if (!resources) {
        std::cout << "  Resources: Not found" << std::endl;
        return;
    }
    
    std::cout << "  Resources:" << std::endl;
    
    std::vector<std::string> fonts = parser.getFonts(resources);
    if (!fonts.empty()) {
        std::cout << "    Fonts (" << fonts.size() << "):" << std::endl;
        for (const std::string& font : fonts) {
            std::cout << "      - /" << font << std::endl;
        }
    } else {
        std::cout << "    Fonts: None" << std::endl;
    }
    
    std::vector<std::string> xobjects = parser.getXObjects(resources);
    if (!xobjects.empty()) {
        std::cout << "    XObjects (Images, etc.) (" << xobjects.size() << "):" << std::endl;
        for (const std::string& xobj : xobjects) {
            std::cout << "      - /" << xobj << std::endl;
        }
    } else {
        std::cout << "    XObjects: None" << std::endl;
    }
}

std::string getFirstLine(const std::string& text) {
    size_t pos = text.find_first_of("\n\r");
    if (pos == std::string::npos) {
        return text;
    }
    return text.substr(0, pos);
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printUsage(argv[0]);
        return 1;
    }
    
    std::string filename = argv[1];
    
    std::cout << "========================================" << std::endl;
    std::cout << "PDF Parser Demo" << std::endl;
    std::cout << "File: " << filename << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;
    
    try {
        PDFParser parser(filename);
        
        std::cout << "Opening PDF file... ";
        if (!parser.open()) {
            std::cerr << "Failed to open file: " << filename << std::endl;
            return 1;
        }
        std::cout << "Success!" << std::endl;
        std::cout << std::endl;
        
        std::cout << "----- PDF Header -----" << std::endl;
        std::cout << "PDF Version: " << parser.getMajorVersion() << "." << parser.getMinorVersion() << std::endl;
        std::cout << std::endl;
        
        std::cout << "----- Page Tree -----" << std::endl;
        std::vector<std::shared_ptr<PDFDictionary>> pages = parser.getAllPages();
        std::cout << "Total pages: " << pages.size() << std::endl;
        std::cout << std::endl;
        
        if (pages.empty()) {
            std::cerr << "No pages found in PDF." << std::endl;
            return 1;
        }
        
        std::string allText;
        
        for (size_t i = 0; i < pages.size(); ++i) {
            auto page = pages[i];
            
            std::cout << "===== Page " << (i + 1) << " =====" << std::endl;
            std::cout << std::endl;
            
            std::cout << "----- MediaBox -----" << std::endl;
            std::vector<double> mediaBox = parser.getMediaBox(page);
            printMediaBox(mediaBox);
            std::cout << std::endl;
            
            std::cout << "----- Contents -----" << std::endl;
            std::vector<PDFObjectPtr> contents = parser.getContents(page);
            printContents(contents);
            std::cout << std::endl;
            
            std::cout << "----- Resources -----" << std::endl;
            std::shared_ptr<PDFDictionary> resources = parser.getResources(page);
            printResources(resources, parser);
            std::cout << std::endl;
            
            std::cout << "----- Extracted Text -----" << std::endl;
            std::string pageText = parser.extractTextFromPage(page);
            
            if (pageText.empty()) {
                std::cout << "  No text found on this page." << std::endl;
            } else {
                if (allText.empty()) {
                    allText = pageText;
                }
                
                std::cout << "  Text length: " << pageText.size() << " characters" << std::endl;
                std::cout << "  First 100 characters: \"";
                std::string preview = pageText.substr(0, 100);
                for (char c : preview) {
                    if (std::isprint(c)) {
                        std::cout << c;
                    } else {
                        std::cout << ".";
                    }
                }
                if (pageText.size() > 100) {
                    std::cout << "...";
                }
                std::cout << "\"" << std::endl;
            }
            std::cout << std::endl;
        }
        
        std::cout << "========================================" << std::endl;
        std::cout << "First Line of Text in PDF:" << std::endl;
        std::cout << "========================================" << std::endl;
        
        if (!allText.empty()) {
            std::string firstLine = getFirstLine(allText);
            
            if (!firstLine.empty()) {
                std::cout << "\"";
                for (char c : firstLine) {
                    if (std::isprint(c)) {
                        std::cout << c;
                    } else {
                        std::cout << ".";
                    }
                }
                std::cout << "\"" << std::endl;
            } else {
                std::cout << "(First line is empty or contains only whitespace)" << std::endl;
                std::cout << "Raw first 50 characters: \"";
                for (size_t i = 0; i < 50 && i < allText.size(); ++i) {
                    char c = allText[i];
                    if (std::isprint(c)) {
                        std::cout << c;
                    } else {
                        std::cout << "\\x" << std::hex << std::setfill('0') << std::setw(2) 
                                  << static_cast<int>(static_cast<uint8_t>(c)) << std::dec;
                    }
                }
                std::cout << "\"" << std::endl;
            }
        } else {
            std::cout << "No text found in the PDF." << std::endl;
        }
        
        std::cout << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << "Parsing completed successfully!" << std::endl;
        std::cout << "========================================" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
