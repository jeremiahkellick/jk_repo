#ifndef JK_SERIALIZE_TYPES_H
#define JK_SERIALIZE_TYPES_H

#include <jk_src/jk_lib/jk_lib.h>

typedef struct JkSerializer {
    uint64_t version;
    b32 is_writing;
    JkArena *arena;
    uint8_t *read_cursor;
} JkSerializer;

#define JK_SERIALIZE_DECL(type) _Static_assert(1, "require semicolon")

#define JK_SERIALIZE_DEF_BEGIN(type) typedef struct type

#define JK_SERIALIZE_DEF_END(type) type

#define JK_SERIALIZE_DECL_ARRAY(element_type, array_type) _Static_assert(1, "require semicolon")

#define JK_SERIALIZE_DEF_ARRAY(type) \
    typedef struct type##Array {     \
        int64_t count;               \
        type *e;                     \
    } type##Array

#define JK_SERIALIZE_LEAF(type) _Static_assert(1, "require semicolon")

#define JK_ADD(version_added, type, field) type field

#define JK_ADD_ARRAY(version_added, type, count, field) type field[(count)]

#endif
