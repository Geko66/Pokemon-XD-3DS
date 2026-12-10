/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 XD-3DS contributors
 */
#include "xd_gc_internal.h"
#include "core/xd_binary_reader.h"

#include <stdlib.h>
#include <string.h>

enum { ENTRY_BYTES = 12 };

typedef struct FstWords {
    uint8_t type;
    uint32_t name_offset;
    uint32_t first;
    uint32_t second;
} FstWords;

typedef struct Directory {
    uint32_t index;
    uint32_t end;
} Directory;

_Static_assert(XD_FST_MAX_BYTES <= SIZE_MAX, "FST table must fit size_t");
_Static_assert(XD_FST_MAX_ENTRIES <= SIZE_MAX / sizeof(XdFstEntry), "FST entries must fit size_t");
_Static_assert(XD_FST_MAX_ENTRIES <= SIZE_MAX / sizeof(XdFstEntry *), "FST sort index must fit size_t");
_Static_assert(sizeof(XdFstEntry) <= 128 && sizeof(XdFstEntry *) <= 16,
               "FST storage and its temporary sorting index fit the memory budget");

static bool read_words(XdBinaryReader *reader, FstWords *words)
{
    uint32_t name;
    if (!xd_binary_reader_read_u32_be(reader, &name) ||
        !xd_binary_reader_read_u32_be(reader, &words->first) ||
        !xd_binary_reader_read_u32_be(reader, &words->second)) {
        return false;
    }
    words->type = (uint8_t)(name >> 24);
    words->name_offset = name & UINT32_C(0xffffff);
    return true;
}

static XdGcResult read_count(XdDisc *disc, XdGcRange range, const XdFstLimits *limits,
                             unsigned char root[ENTRY_BYTES], uint32_t *count)
{
    XdGcResult result = xd_gc_from_disc(xd_disc_read_exact(disc, range.offset, ENTRY_BYTES, root, ENTRY_BYTES));
    if (result.code != XD_GC_OK) {
        return result;
    }
    XdBinaryReader reader;
    FstWords words;
    if (!xd_binary_reader_init(&reader, root, ENTRY_BYTES) || !read_words(&reader, &words) ||
        words.type != 1 || words.name_offset != 0 || words.first != 0 ||
        words.second < 1 || words.second > range.size / ENTRY_BYTES) {
        return xd_gc_result(XD_GC_MALFORMED);
    }
    if (words.second > limits->entries) {
        return xd_gc_result(XD_GC_LIMIT_EXCEEDED);
    }
    *count = words.second;
    return xd_gc_result(XD_GC_OK);
}

static XdGcResult read_table(XdDisc *disc, XdGcRange range, unsigned char *table)
{
    size_t size = (size_t)range.size;
    for (size_t offset = 0; offset < size;) {
        size_t length = size - offset;
        if (length > XD_DISC_WINDOW_MAX) {
            length = XD_DISC_WINDOW_MAX;
        }
        XdGcResult result = xd_gc_from_disc(xd_disc_read_exact(
            disc, range.offset + offset, length, table + offset, length));
        if (result.code != XD_GC_OK) {
            return result;
        }
        offset += length;
    }
    return xd_gc_result(XD_GC_OK);
}

static XdGcResult name_entry(XdFstEntry *entry, const unsigned char *names,
                             size_t size, size_t scan_limit)
{
    if (entry->name_offset >= size) {
        return xd_gc_result(XD_GC_MALFORMED);
    }
    size_t remaining = size - entry->name_offset;
    size_t scan = remaining < scan_limit ? remaining : scan_limit;
    const unsigned char *start = names + entry->name_offset;
    const unsigned char *end = memchr(start, 0, scan);
    if (end == NULL) {
        return xd_gc_result(scan < remaining ? XD_GC_LIMIT_EXCEEDED : XD_GC_MALFORMED);
    }
    entry->name = start;
    entry->name_length = (size_t)(end - start);
    return xd_gc_result(XD_GC_OK);
}

static XdGcResult file_entry(XdFstEntry *entry, const FstWords *words, const XdGcLayout *layout)
{
    XdGcRange range = {words->first, words->second};
    if (!xd_gc_fits(range, XD_GC_NOMINAL_SIZE)) {
        return xd_gc_result(XD_GC_MALFORMED);
    }
    for (size_t i = 0; i < layout->protected_count; ++i) {
        if (xd_gc_intersects(range, layout->protected_ranges[i])) {
            return xd_gc_result(XD_GC_AMBIGUOUS_LAYOUT);
        }
    }
    entry->type = XD_FST_FILE;
    entry->offset = range.offset;
    entry->size = range.size;
    entry->coverage = xd_gc_range_coverage(layout, range);
    return xd_gc_result(XD_GC_OK);
}

static XdGcResult parse_entries(XdFst *tree, XdFstCounts *counts, size_t table_size,
                                size_t names_start, const XdGcLayout *layout,
                                const XdFstLimits *limits)
{
    XdBinaryReader reader;
    if (!xd_binary_reader_init(&reader, tree->table, names_start) ||
        !xd_binary_reader_skip(&reader, ENTRY_BYTES)) {
        return xd_gc_result(XD_GC_MALFORMED);
    }
    Directory stack[XD_FST_MAX_DEPTH + 1u] = {{0, counts->entries}};
    size_t levels = 1;
    tree->entries[0] = (XdFstEntry){.type = XD_FST_DIRECTORY, .subtree_end = counts->entries};
    counts->directories = 1;
    for (uint32_t index = 1; index < counts->entries; ++index) {
        /* Root end is strictly greater than all enumerated indexes. */
        while (index == stack[levels - 1].end) {
            --levels;
        }
        Directory parent = stack[levels - 1];
        FstWords words;
        if (!read_words(&reader, &words)) {
            return xd_gc_result(XD_GC_MALFORMED);
        }
        if (words.type > 1) {
            return xd_gc_result(XD_GC_UNSUPPORTED);
        }
        XdFstEntry entry = {.index = index, .parent_index = parent.index, .name_offset = words.name_offset};
        XdGcResult result = name_entry(&entry, tree->table + names_start, table_size - names_start,
                                       limits->name_scan_bytes);
        if (result.code != XD_GC_OK) {
            return result;
        }
        if (words.type == 1) {
            if (words.first != parent.index || words.second <= index || words.second > parent.end) {
                return xd_gc_result(XD_GC_MALFORMED);
            }
            if (levels > limits->directory_depth) {
                return xd_gc_result(XD_GC_LIMIT_EXCEEDED);
            }
            entry.type = XD_FST_DIRECTORY;
            entry.subtree_end = words.second;
            stack[levels++] = (Directory){index, words.second};
            ++counts->directories;
        } else {
            result = file_entry(&entry, &words, layout);
            if (result.code != XD_GC_OK) {
                return result;
            }
            ++counts->files;
        }
        tree->entries[index] = entry;
    }
    return xd_gc_result(XD_GC_OK);
}

static int compare_names(const void *left, const void *right)
{
    const XdFstEntry *a = *(XdFstEntry *const *)left;
    const XdFstEntry *b = *(XdFstEntry *const *)right;
    if (a->parent_index != b->parent_index) {
        return a->parent_index < b->parent_index ? -1 : 1;
    }
    size_t length = a->name_length < b->name_length ? a->name_length : b->name_length;
    int common = memcmp(a->name, b->name, length);
    if (common != 0 || a->name_length == b->name_length) {
        return common;
    }
    return a->name_length < b->name_length ? -1 : 1;
}

static int compare_ranges(const void *left, const void *right)
{
    const XdFstEntry *a = *(XdFstEntry *const *)left;
    const XdFstEntry *b = *(XdFstEntry *const *)right;
    if (a->offset != b->offset) {
        return a->offset < b->offset ? -1 : 1;
    }
    if (a->size != b->size) {
        return a->size < b->size ? -1 : 1;
    }
    return 0;
}

static void mark_ranges(XdFstEntry **order, size_t count)
{
    qsort(order, count, sizeof(*order), compare_ranges);
    uint64_t previous_end = 0;
    for (size_t start = 0; start < count;) {
        size_t next = start + 1;
        while (next < count && compare_ranges(&order[start], &order[next]) == 0) {
            ++next;
        }
        uint64_t begin = order[start]->offset;
        uint64_t end = begin + order[start]->size;
        bool overlap = previous_end > begin || (next < count && order[next]->offset < end);
        for (size_t i = start; i < next; ++i) {
            order[i]->range_alias = next - start > 1;
            order[i]->range_overlap = overlap;
        }
        if (end > previous_end) {
            previous_end = end;
        }
        start = next;
    }
}

static XdGcResult classify_entries(XdFstEntry *entries, uint32_t count)
{
    if (count < 3) {
        return xd_gc_result(XD_GC_OK);
    }
    size_t peers = count - 1;
    XdFstEntry **order = malloc(peers * sizeof(*order));
    if (order == NULL) {
        return xd_gc_result(XD_GC_OUT_OF_MEMORY);
    }
    for (size_t i = 0; i < peers; ++i) {
        order[i] = &entries[i + 1];
    }
    qsort(order, peers, sizeof(*order), compare_names);
    for (size_t i = 1; i < peers; ++i) {
        if (compare_names(&order[i - 1], &order[i]) == 0) {
            order[i - 1]->duplicate_name = true;
            order[i]->duplicate_name = true;
        }
    }
    size_t files = 0;
    for (size_t i = 1; i < count; ++i) {
        if (entries[i].type == XD_FST_FILE && entries[i].size > 0) {
            order[files++] = &entries[i];
        }
    }
    mark_ranges(order, files);
    free(order);
    return xd_gc_result(XD_GC_OK);
}

XdGcResult xd_fst_load(XdFst *tree, XdDisc *disc, XdGcInfo *info,
                     const XdGcLayout *layout, const XdFstLimits *limits)
{
    unsigned char root[ENTRY_BYTES];
    XdFstCounts counts = {0};
    XdGcResult result = read_count(disc, info->fst, limits, root, &counts.entries);
    if (result.code != XD_GC_OK) {
        return result;
    }
    size_t table_size = (size_t)info->fst.size;
    size_t names_start = (size_t)counts.entries * ENTRY_BYTES;
    XdFst local = {.table = malloc(table_size), .entries = malloc(counts.entries * sizeof(*local.entries))};
    if (local.table == NULL || local.entries == NULL) {
        result = xd_gc_result(XD_GC_OUT_OF_MEMORY);
    } else {
        result = read_table(disc, info->fst, local.table);
    }
    if (result.code == XD_GC_OK && memcmp(root, local.table, sizeof(root)) != 0) {
        result = xd_gc_from_disc((XdDiscResult){.code = XD_DISC_SOURCE_ERROR, .source_error = XD_SOURCE_CHANGED});
    }
    if (result.code == XD_GC_OK) {
        result = parse_entries(&local, &counts, table_size, names_start, layout, limits);
    }
    if (result.code == XD_GC_OK) {
        result = classify_entries(local.entries, counts.entries);
    }
    if (result.code == XD_GC_OK) {
        info->counts = counts;
        info->names = (XdGcRange){info->fst.offset + names_start, table_size - names_start};
        *tree = local;
    } else {
        xd_fst_close(&local);
    }
    return result;
}

void xd_fst_close(XdFst *tree)
{
    free(tree->entries);
    free(tree->table);
    *tree = (XdFst){0};
}
