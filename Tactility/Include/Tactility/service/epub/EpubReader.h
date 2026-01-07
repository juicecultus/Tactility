#pragma once

#include <string>
#include <vector>
#include <memory>
#include <Tactility/CoreDefines.h>

namespace tt::service::epub {

enum class EpubError {
    Ok,
    FileNotFound,
    NotAnEpub,
    Corrupted,
    OutOfMemory,
    InvalidParam,
    ReadError
};

struct SpineItem {
    std::string idref;
    std::string href;
};

struct TocItem {
    std::string title;
    std::string href;
};

class EpubReader {
public:
    static std::shared_ptr<EpubReader> open(const std::string& path);
    virtual ~EpubReader() = default;

    virtual EpubError getLastError() const = 0;
    virtual const std::vector<SpineItem>& getSpine() const = 0;
    virtual const std::vector<TocItem>& getToc() const = 0;
    
    /**
     * @brief Extract a file from the EPUB to a string
     */
    virtual std::string readFile(const std::string& filename) = 0;

    /**
     * @brief Get metadata (title, creator, etc.)
     */
    virtual std::string getMetadata(const std::string& key) = 0;
};

} // namespace tt::service::epub
