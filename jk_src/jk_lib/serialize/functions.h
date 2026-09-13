#ifndef JK_SERIALIZE_FUNCTIONS_H
#define JK_SERIALIZE_FUNCTIONS_H

#include <jk_src/jk_lib/jk_lib.h>
#include <jk_src/jk_lib/serialize/types.h>

#undef JK_SERIALIZE_DECL
#undef JK_SERIALIZE_DEF_BEGIN
#undef JK_SERIALIZE_DEF_END
#undef JK_SERIALIZE_LEAF
#undef JK_ADD
#undef JK_ADD_ARRAY
#undef JK_SERIALIZE_DECL_ARRAY
#undef JK_SERIALIZE_DEF_ARRAY

#define JK_SERIALIZE_FUNCTION(type) void jk_serialize_##type(JkSerializer *s, type *d)

#define JK_SERIALIZE_DECL(type) JK_SERIALIZE_FUNCTION(type)

#define JK_SERIALIZE_DEF_BEGIN(type) JK_SERIALIZE_FUNCTION(type)

#define JK_SERIALIZE_DEF_END(type) _Static_assert(1, "require semicolon")

#define JK_SERIALIZE_DECL_ARRAY(element_type, array_type)                \
    JK_SERIALIZE_FUNCTION(array_type) {                                  \
        jk_serialize_int64_t(s, &d->count);                              \
        if (!s->is_writing) {                                            \
            d->e = jk_arena_push(s->arena, d->count * JK_SIZEOF(*d->e)); \
        }                                                                \
        for (int64_t i = 0; i < d->count; i++) {                         \
            jk_serialize_##element_type(s, d->e + i);                    \
        }                                                                \
    }                                                                    \
    _Static_assert(1, "require semicolon")

#define JK_SERIALIZE_DEF_ARRAY(type) JK_SERIALIZE_DECL_ARRAY(type, type##Array)

#define JK_SERIALIZE_LEAF(type)                                       \
    JK_SERIALIZE_FUNCTION(type) {                                     \
        if (s->is_writing) {                                          \
            type *pointer = jk_arena_push(s->arena, JK_SIZEOF(type)); \
            *pointer = *d;                                            \
        } else {                                                      \
            *d = *(type *)s->read_cursor;                             \
            s->read_cursor += JK_SIZEOF(type);                        \
        }                                                             \
    }                                                                 \
    _Static_assert(1, "require semicolon")

#define JK_ADD(version_added, type, field)                                 \
    (version_added <= s->version) ? (jk_serialize_##type(s, &d->field), 1) \
                                  : (jk_memset(&d->field, 0, JK_SIZEOF(d->field)), 0)

#define JK_ADD_ARRAY(version_added, type, count, field)         \
    if (version_added <= s->version) {                          \
        for (int64_t i = 0; i < (count); i++) {                 \
            jk_serialize_##type(s, d->field + i);               \
        }                                                       \
    } else {                                                    \
        jk_memset(&d->field, 0, (count) * JK_SIZEOF(d->field)); \
    }                                                           \
    _Static_assert(1, "require semicolon")

JK_SERIALIZE_LEAF(int64_t);
JK_SERIALIZE_DECL_ARRAY(int64_t, JkInt64Array);
JK_SERIALIZE_LEAF(uint64_t);
JK_SERIALIZE_LEAF(int32_t);
JK_SERIALIZE_LEAF(uint8_t);
JK_SERIALIZE_LEAF(float);
JK_SERIALIZE_DECL_ARRAY(float, JkFloatArray);
JK_SERIALIZE_LEAF(JkVec2);
JK_SERIALIZE_DECL_ARRAY(JkVec2, JkVec2Array);
JK_SERIALIZE_LEAF(JkVec3);
JK_SERIALIZE_DECL_ARRAY(JkVec3, JkVec3Array);
JK_SERIALIZE_LEAF(JkSpan);
JK_SERIALIZE_LEAF(JkSlice);
JK_SERIALIZE_LEAF(JkTransform);
JK_SERIALIZE_LEAF(JkColor);

#endif
