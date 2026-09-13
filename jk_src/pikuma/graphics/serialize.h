#include <jk_src/jk_lib/serialize/types.h>

#ifndef JK_SERIALIZE_FUNCTIONS_H

typedef enum Version {
    V0,

    VERSION_COUNT,
} Version;

#define TEXTURE_POW_2 8
#define TEXTURE_SIDE_LENGTH (1 << TEXTURE_POW_2)
#define TEXTURE_PIXEL_COUNT (TEXTURE_SIDE_LENGTH * TEXTURE_SIDE_LENGTH)
#define TEXTURE_MASK (TEXTURE_SIDE_LENGTH - 1)

typedef struct TextureData {
    JkColor e[TEXTURE_PIXEL_COUNT];
} TextureData;

#endif

JK_SERIALIZE_DEF_BEGIN(Face) {
    JK_ADD(V0, int32_t, texture_id);
    JK_ADD_ARRAY(V0, int32_t, 3, v);
    JK_ADD_ARRAY(V0, int32_t, 3, t);
} JK_SERIALIZE_DEF_END(Face);

JK_SERIALIZE_DEF_ARRAY(Face);

JK_SERIALIZE_DEF_BEGIN(ObjectId) {
    JK_ADD(V0, int64_t, i);
}
JK_SERIALIZE_DEF_END(ObjectId);

JK_SERIALIZE_DEF_BEGIN(Object) {
    JK_ADD(V0, uint64_t, flags);
    JK_ADD(V0, ObjectId, parent);
    JK_ADD(V0, JkTransform, transform);
    JK_ADD(V0, JkSlice, vertices);
    JK_ADD(V0, JkSlice, faces);
    JK_ADD(V0, float, repeat_size);
}
JK_SERIALIZE_DEF_END(Object);

JK_SERIALIZE_DEF_ARRAY(Object);

JK_SERIALIZE_LEAF(TextureData);

JK_SERIALIZE_DEF_BEGIN(Texture) {
    JK_ADD(V0, uint8_t, channel_count);
    JK_ADD(V0, JkColor, bg);
    JK_ADD_ARRAY(V0, JkColor, 4, colors);
    JK_ADD(V0, TextureData, data);
} JK_SERIALIZE_DEF_END(Texture);

JK_SERIALIZE_DEF_ARRAY(Texture);

JK_SERIALIZE_DEF_BEGIN(Assets) {
    JK_ADD(V0, JkVec3Array, vertices);
    JK_ADD(V0, JkVec2Array, texcoords);
    JK_ADD(V0, FaceArray, faces);
    JK_ADD(V0, ObjectArray, objects);
    JK_ADD(V0, TextureArray, textures);
} JK_SERIALIZE_DEF_END(Assets);

JK_SERIALIZE_DEF_BEGIN(State) {
    JK_ADD(V0, uint64_t, flags);
    JK_ADD(V0, uint64_t, assets_hash);
    JK_ADD(V0, float, camera_yaw);
    JK_ADD(V0, float, camera_pitch);
    JK_ADD(V0, JkVec3, player_position);
}
JK_SERIALIZE_DEF_END(State);
