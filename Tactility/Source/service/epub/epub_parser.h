#ifndef EPUB_PARSER_H
#define EPUB_PARSER_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    EPUB_OK = 0,
    EPUB_ERROR_FILE_NOT_FOUND,
    EPUB_ERROR_NOT_AN_EPUB,
    EPUB_ERROR_CORRUPTED,
    EPUB_ERROR_OUT_OF_MEMORY,
    EPUB_ERROR_INVALID_PARAM,
    EPUB_ERROR_DECOMPRESSION_FAILED
} epub_parser_error;

typedef struct epub_reader_c epub_reader_c;
typedef struct epub_stream_context_c epub_stream_context_c;

epub_parser_error epub_open_c(const char* filepath, epub_reader_c** out_reader);
void epub_close_c(epub_reader_c* reader);

uint32_t epub_get_file_count_c(epub_reader_c* reader);
const char* epub_get_filename_c(epub_reader_c* reader, uint32_t index);

epub_stream_context_c* epub_stream_open_c(epub_reader_c* reader, const char* filename);
size_t epub_stream_read_c(epub_stream_context_c* ctx, void* buffer, size_t size);
void epub_stream_close_c(epub_stream_context_c* ctx);

#ifdef __cplusplus
}
#endif

#endif
