#include "epub_parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <miniz.h>

#define ZIP_CENTRAL_HEADER_SIG 0x02014b50
#define ZIP_END_CENTRAL_SIG 0x06054b50

#pragma pack(push, 1)
typedef struct {
    uint32_t signature;
    uint16_t version_made;
    uint16_t version_needed;
    uint16_t flags;
    uint16_t compression;
    uint16_t mod_time;
    uint16_t mod_date;
    uint32_t crc32;
    uint32_t compressed_size;
    uint32_t uncompressed_size;
    uint16_t filename_len;
    uint16_t extra_len;
    uint16_t comment_len;
    uint16_t disk_start;
    uint16_t internal_attr;
    uint32_t external_attr;
    uint32_t local_header_offset;
} zip_central_dir_entry;

typedef struct {
    uint32_t signature;
    uint16_t disk_num;
    uint16_t central_dir_disk;
    uint16_t entries_this_disk;
    uint16_t total_entries;
    uint32_t central_dir_size;
    uint32_t central_dir_offset;
    uint16_t comment_len;
} zip_end_central_dir;
#pragma pack(pop)

typedef struct {
    char* filename;
    uint32_t compressed_size;
    uint32_t uncompressed_size;
    uint32_t local_header_offset;
    uint16_t compression;
} file_entry;

struct epub_reader_c {
    FILE* fp;
    file_entry* files;
    uint32_t file_count;
};

struct epub_stream_context_c {
    epub_reader_c* reader;
    file_entry* entry;
    tinfl_decompressor inflator;
    uint8_t in_buf[4096];
    uint8_t out_buf[32768];
    size_t in_buf_ofs;
    size_t in_buf_size;
    size_t out_buf_ofs;
    size_t out_buf_avail;
    uint32_t comp_remaining;
    int done;
};

static int find_eocd(FILE* fp, zip_end_central_dir* eocd) {
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    long search_range = (size > 1024) ? 1024 : size;
    fseek(fp, -search_range, SEEK_END);
    uint8_t* buf = (uint8_t*)malloc(search_range);
    if (!buf) return 0;
    fread(buf, 1, search_range, fp);
    for (int i = search_range - 22; i >= 0; i--) {
        if (*(uint32_t*)&buf[i] == ZIP_END_CENTRAL_SIG) {
            memcpy(eocd, &buf[i], sizeof(zip_end_central_dir));
            free(buf);
            return 1;
        }
    }
    free(buf);
    return 0;
}

epub_parser_error epub_open_c(const char* filepath, epub_reader_c** out_reader) {
    FILE* fp = fopen(filepath, "rb");
    if (!fp) return EPUB_ERROR_FILE_NOT_FOUND;
    zip_end_central_dir eocd;
    if (!find_eocd(fp, &eocd)) {
        fclose(fp);
        return EPUB_ERROR_NOT_AN_EPUB;
    }
    epub_reader_c* reader = (epub_reader_c*)calloc(1, sizeof(epub_reader_c));
    reader->fp = fp;
    reader->file_count = eocd.total_entries;
    reader->files = (file_entry*)calloc(reader->file_count, sizeof(file_entry));
    fseek(fp, eocd.central_dir_offset, SEEK_SET);
    for (uint32_t i = 0; i < reader->file_count; i++) {
        zip_central_dir_entry zcde;
        fread(&zcde, sizeof(zcde), 1, fp);
        char* name = (char*)malloc(zcde.filename_len + 1);
        fread(name, 1, zcde.filename_len, fp);
        name[zcde.filename_len] = '\0';
        fseek(fp, zcde.extra_len + zcde.comment_len, SEEK_CUR);
        reader->files[i].filename = name;
        reader->files[i].compressed_size = zcde.compressed_size;
        reader->files[i].uncompressed_size = zcde.uncompressed_size;
        reader->files[i].local_header_offset = zcde.local_header_offset;
        reader->files[i].compression = zcde.compression;
    }
    *out_reader = reader;
    return EPUB_OK;
}

void epub_close_c(epub_reader_c* reader) {
    if (!reader) return;
    if (reader->fp) fclose(reader->fp);
    for (uint32_t i = 0; i < reader->file_count; i++) {
        free(reader->files[i].filename);
    }
    free(reader->files);
    free(reader);
}

uint32_t epub_get_file_count_c(epub_reader_c* reader) {
    return reader ? reader->file_count : 0;
}

const char* epub_get_filename_c(epub_reader_c* reader, uint32_t index) {
    if (!reader || index >= reader->file_count) return NULL;
    return reader->files[index].filename;
}

epub_stream_context_c* epub_stream_open_c(epub_reader_c* reader, const char* filename) {
    file_entry* entry = NULL;
    for (uint32_t i = 0; i < reader->file_count; i++) {
        if (strcmp(reader->files[i].filename, filename) == 0) {
            entry = &reader->files[i];
            break;
        }
    }
    if (!entry) return NULL;
    epub_stream_context_c* ctx = (epub_stream_context_c*)calloc(1, sizeof(epub_stream_context_c));
    ctx->reader = reader;
    ctx->entry = entry;
    ctx->comp_remaining = entry->compressed_size;
    fseek(reader->fp, entry->local_header_offset, SEEK_SET);
    uint32_t sig;
    fread(&sig, 4, 1, reader->fp);
    fseek(reader->fp, 22, SEEK_CUR);
    uint16_t nlen, elen;
    fread(&nlen, 2, 1, reader->fp);
    fread(&elen, 2, 1, reader->fp);
    fseek(reader->fp, nlen + elen, SEEK_CUR);
    tinfl_init(&ctx->inflator);
    return ctx;
}

size_t epub_stream_read_c(epub_stream_context_c* ctx, void* buffer, size_t size) {
    if (ctx->done) return 0;
    size_t total_out = 0;
    while (total_out < size) {
        if (ctx->out_buf_avail > 0) {
            size_t to_copy = (ctx->out_buf_avail < (size - total_out)) ? ctx->out_buf_avail : (size - total_out);
            memcpy((uint8_t*)buffer + total_out, ctx->out_buf + ctx->out_buf_ofs, to_copy);
            ctx->out_buf_ofs += to_copy;
            ctx->out_buf_avail -= to_copy;
            total_out += to_copy;
            if (total_out == size) break;
        }
        if (ctx->in_buf_ofs == ctx->in_buf_size) {
            size_t to_read = (ctx->comp_remaining < sizeof(ctx->in_buf)) ? ctx->comp_remaining : sizeof(ctx->in_buf);
            if (to_read == 0) {
                ctx->done = 1;
                break;
            }
            ctx->in_buf_size = fread(ctx->in_buf, 1, to_read, ctx->reader->fp);
            ctx->in_buf_ofs = 0;
            ctx->comp_remaining -= ctx->in_buf_size;
        }
        size_t in_bytes = ctx->in_buf_size - ctx->in_buf_ofs;
        size_t out_bytes = sizeof(ctx->out_buf);
        tinfl_status status = tinfl_decompress(&ctx->inflator, ctx->in_buf + ctx->in_buf_ofs, &in_bytes, ctx->out_buf, ctx->out_buf, &out_bytes, TINFL_FLAG_HAS_MORE_INPUT);
        ctx->in_buf_ofs += in_bytes;
        ctx->out_buf_ofs = 0;
        ctx->out_buf_avail = out_bytes;
        if (status <= 0) {
            ctx->done = 1;
            break;
        }
    }
    return total_out;
}

void epub_stream_close_c(epub_stream_context_c* ctx) {
    free(ctx);
}
