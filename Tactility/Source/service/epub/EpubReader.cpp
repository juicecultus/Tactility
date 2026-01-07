#include <Tactility/service/epub/EpubReader.h>
#include "epub_parser.h"
#include "SimpleXmlParser.h"
#include <Tactility/Log.h>
#include <Tactility/StringUtils.h>
#include <map>

namespace tt::service::epub {

static const char* TAG = "EpubReader";

class EpubReaderImpl final : public EpubReader {
    epub_reader_c* reader = nullptr;
    EpubError lastError = EpubError::Ok;
    std::vector<SpineItem> spine;
    std::vector<TocItem> toc;
    std::map<std::string, std::string> metadata;
    std::string contentOpfPath;

public:
    EpubReaderImpl(epub_reader_c* r) : reader(r) {
        parseContainer();
        parseContentOpf();
    }

    ~EpubReaderImpl() {
        if (reader) epub_close_c(reader);
    }

    EpubError getLastError() const override { return lastError; }
    const std::vector<SpineItem>& getSpine() const override { return spine; }
    const std::vector<TocItem>& getToc() const override { return toc; }

    std::string readFile(const std::string& filename) override {
        epub_stream_context_c* stream = epub_stream_open_c(reader, filename.c_str());
        if (!stream) return "";

        std::string result;
        char buffer[4096];
        size_t read_bytes;
        while ((read_bytes = epub_stream_read_c(stream, buffer, sizeof(buffer))) > 0) {
            result.append(buffer, read_bytes);
        }
        epub_stream_close_c(stream);
        return result;
    }

    std::string getMetadata(const std::string& key) override {
        auto it = metadata.find(key);
        return (it != metadata.end()) ? it->second : "";
    }

private:
    void parseContainer() {
        std::string containerXml = readFile("META-INF/container.xml");
        if (containerXml.empty()) return;

        SimpleXmlParser parser;
        if (!parser.openFromMemory(containerXml.c_str(), containerXml.size())) return;

        while (parser.read()) {
            if (parser.getNodeType() == SimpleXmlParser::NodeType::Element && parser.getName() == "rootfile") {
                contentOpfPath = parser.getAttribute("full-path");
                break;
            }
        }
    }

    void parseContentOpf() {
        if (contentOpfPath.empty()) return;
        std::string opfXml = readFile(contentOpfPath);
        if (opfXml.empty()) return;

        SimpleXmlParser parser;
        if (!parser.openFromMemory(opfXml.c_str(), opfXml.size())) return;

        std::map<std::string, std::string> manifest;
        bool inMetadata = false;
        bool inSpine = false;
        bool inManifest = false;
        std::string lastTag;
        std::string tocId;

        while (parser.read()) {
            auto type = parser.getNodeType();
            auto name = parser.getName();

            if (type == SimpleXmlParser::NodeType::Element) {
                lastTag = name;
                if (name == "metadata") inMetadata = true;
                else if (name == "spine") {
                    inSpine = true;
                    tocId = parser.getAttribute("toc");
                }
                else if (name == "manifest") inManifest = true;
                else if (inManifest && name == "item") {
                    std::string id = parser.getAttribute("id");
                    std::string href = parser.getAttribute("href");
                    if (!id.empty() && !href.empty()) {
                        manifest[id] = href;
                    }
                } else if (inSpine && name == "itemref") {
                    std::string idref = parser.getAttribute("idref");
                    if (!idref.empty()) {
                        spine.push_back({idref, ""});
                    }
                }
            } else if (type == SimpleXmlParser::NodeType::EndElement) {
                if (name == "metadata") inMetadata = false;
                else if (name == "spine") inSpine = false;
                else if (name == "manifest") inManifest = false;
                lastTag = "";
            } else if (type == SimpleXmlParser::NodeType::Text && inMetadata) {
                if (lastTag == "dc:title") metadata["title"] = parser.getText();
                else if (lastTag == "dc:creator") metadata["creator"] = parser.getText();
            }
        }

        // Resolve spine hrefs
        std::string baseDir;
        string::getPathParent(contentOpfPath, baseDir);
        for (auto& si : spine) {
            if (manifest.contains(si.idref)) {
                si.href = baseDir.empty() ? manifest[si.idref] : baseDir + "/" + manifest[si.idref];
            }
        }

        // Parse TOC (NCX)
        if (!tocId.empty() && manifest.contains(tocId)) {
            std::string tocPath = baseDir.empty() ? manifest[tocId] : baseDir + "/" + manifest[tocId];
            parseTocNcx(tocPath);
        }
    }

    void parseTocNcx(const std::string& tocPath) {
        std::string ncxXml = readFile(tocPath);
        if (ncxXml.empty()) return;

        SimpleXmlParser parser;
        if (!parser.openFromMemory(ncxXml.c_str(), ncxXml.size())) return;

        bool inNavPoint = false;
        bool inNavLabel = false;
        std::string currentTitle;
        std::string currentHref;

        while (parser.read()) {
            auto type = parser.getNodeType();
            auto name = parser.getName();

            if (type == SimpleXmlParser::NodeType::Element) {
                if (name == "navPoint") {
                    inNavPoint = true;
                    currentTitle = "";
                    currentHref = "";
                } else if (name == "navLabel") {
                    inNavLabel = true;
                } else if (name == "text" && inNavLabel) {
                    // Title is usually in <text> inside <navLabel>
                } else if (name == "content" && inNavPoint) {
                    currentHref = parser.getAttribute("src");
                }
            } else if (type == SimpleXmlParser::NodeType::Text) {
                if (inNavLabel) {
                    currentTitle = parser.getText();
                }
            } else if (type == SimpleXmlParser::NodeType::EndElement) {
                if (name == "navPoint") {
                    if (!currentTitle.empty() && !currentHref.empty()) {
                        // Resolve relative path for TOC
                        std::string baseDir;
                        string::getPathParent(tocPath, baseDir);
                        std::string fullHref = baseDir.empty() ? currentHref : baseDir + "/" + currentHref;
                        // Strip fragment (e.g. #anchor) for simple spine matching
                        size_t hashPos = fullHref.find('#');
                        if (hashPos != std::string::npos) {
                            fullHref = fullHref.substr(0, hashPos);
                        }
                        toc.push_back({currentTitle, fullHref});
                    }
                    inNavPoint = false;
                } else if (name == "navLabel") {
                    inNavLabel = false;
                }
            }
        }
    }
};

std::shared_ptr<EpubReader> EpubReader::open(const std::string& path) {
    epub_reader_c* reader = nullptr;
    if (epub_open_c(path.c_str(), &reader) != EPUB_OK) {
        return nullptr;
    }
    return std::make_shared<EpubReaderImpl>(reader);
}

} // namespace tt::service::epub
