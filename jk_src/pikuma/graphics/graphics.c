#include "graphics.h"

// #jk_build library
// #jk_build export render serialize deserialize
// #jk_build single_translation_unit

// #jk_build dependencies_begin
#include <jk_src/jk_lib/jk_lib.h>
#include <jk_src/jk_shapes/jk_shapes.h>
// #jk_build dependencies_end

#include <jk_src/jk_lib/serialize/functions.h>

#include "serialize.h"

#define NEAR_CLIP 0.125
#define WALK_SPEED 3.0f
#define SPRINT_SPEED 5.25f

#define WINDMILL_SPEED (-JK_PI / 32)

#define Q16_EPSILON (1 << 8)
#define EPSILON 0x1.0p-14
#define SYNTHETIC_OFFSET (1 << 13)

#define NAV_STEP_HEIGHT jk_q16_from_f32(0.60f)
#define NAV_HEIGHT jk_q16_from_f32(1.875f)

static float const nav_density = 0.125f;

static JkColor bg_color = {.r = 0x89, .g = 0xb5, .b = 0xd5, .a = 0xff};

static float const player_radius = 0.25;
static float const player_height = 1.8f;
static float const player_eye_height = 1.4f;
static JkVec3 light_dir = {-1, 2, -1};
static JkVec3 light_normal;
static int32_t rotation_seconds = 8;
static JkVec4 windmill_rotation = {88, 0, 0, 0};

_Alignas(32) static float lane_offsets[2][LANE_COUNT] = {
    {0, 1, 2, 3, 4, 5, 6, 7},
    {0, 0, 0, 0, 0, 0, 0, 0},
};

// ---- Xiaolin Wu's line algorithm begin --------------------------------------

static uint8_t region_code(JkIntVec2 dimensions, JkVec2 v) {
    return ((v.x < 0.0f) << 0) | ((dimensions.x - 1.0f < v.x) << 1) | ((v.y < 0.0f) << 2)
            | ((dimensions.y - 1.0f < v.y) << 3);
}

typedef struct Endpoint {
    uint8_t code;
    JkVec2 *point;
} Endpoint;

static b32 clip_to_draw_region(JkIntVec2 dimensions, JkVec2 *a, JkVec2 *b) {
    Endpoint endpoint_a = {.code = region_code(dimensions, *a), .point = a};
    Endpoint endpoint_b = {.code = region_code(dimensions, *b), .point = b};

    for (;;) {
        if (!(endpoint_a.code | endpoint_b.code)) {
            return 1;
        } else if (endpoint_a.code & endpoint_b.code) {
            return 0;
        } else {
            JkVec2 u = *a;
            JkVec2 v = *b;
            Endpoint *endpoint = endpoint_a.code < endpoint_b.code ? &endpoint_b : &endpoint_a;
            if ((endpoint->code >> 0) & 1) {
                endpoint->point->x = 0.0f;
                endpoint->point->y = u.y + (v.y - u.y) * (0.0f - u.x) / (v.x - u.x);
            } else if ((endpoint->code >> 1) & 1) {
                endpoint->point->x = dimensions.x - 1.0f;
                endpoint->point->y = u.y + (v.y - u.y) * (dimensions.x - 1.0f - u.x) / (v.x - u.x);
            } else if ((endpoint->code >> 2) & 1) {
                endpoint->point->x = u.x + (v.x - u.x) * (0.0f - u.y) / (v.y - u.y);
                endpoint->point->y = 0.0f;
            } else if ((endpoint->code >> 3) & 1) {
                endpoint->point->x = u.x + (v.x - u.x) * (dimensions.y - 1.0f - u.y) / (v.y - u.y);
                endpoint->point->y = dimensions.y - 1.0f;
            }
            endpoint->code = region_code(dimensions, *endpoint->point);
        }
    }
}

static float fpart(float x) {
    return x - jk_f32_floor(x);
}

static float fpart_complement(float x) {
    return 1.0f - fpart(x);
}

static uint8_t color_multiply(uint8_t a, uint8_t b) {
    return ((uint32_t)a * (uint32_t)b) / 255;
}

static void plot(JkColor *draw_buffer, JkColor color, int32_t x, int32_t y, float brightness) {
    int32_t brightness_i = (int32_t)(brightness * 255.0f);
    if (brightness_i > 255) {
        brightness_i = 255;
    }
    draw_buffer[y * DRAW_BUFFER_SIDE_LENGTH + x] = jk_color_alpha_blend(color,
            draw_buffer[y * DRAW_BUFFER_SIDE_LENGTH + x],
            color_multiply(color.a, (uint8_t)brightness_i));
}

static void draw_line(Environment *env, JkColor color, JkVec2 a, JkVec2 b) {
    if (!clip_to_draw_region(env->input.dimensions, &a, &b)) {
        return;
    }

    JkColor *draw_buffer = env->draw_buffer;

    b32 steep = JK_ABS(b.y - a.y) > JK_ABS(b.x - a.x);

    if (steep) {
        JK_SWAP(a.x, a.y, float);
        JK_SWAP(b.x, b.y, float);
    }
    if (a.x > b.x) {
        JK_SWAP(a, b, JkVec2);
    }

    JkVec2 delta = jk_vec2_sub(b, a);

    float gradient;
    if (delta.x) {
        gradient = delta.y / delta.x;
    } else {
        gradient = 1.0f;
    }

    // handle first endpoint
    int32_t x_pixel_1;
    float intery;
    {
        x_pixel_1 = jk_round(a.x);
        float yend = a.y + gradient * (x_pixel_1 - a.x);
        float xcoverage = fpart_complement(a.x + 0.5f);
        int32_t y_pixel_1 = (int32_t)yend;
        if (steep) {
            plot(draw_buffer, color, y_pixel_1, x_pixel_1, fpart_complement(yend) * xcoverage);
            plot(draw_buffer, color, y_pixel_1 + 1, x_pixel_1, fpart(yend) * xcoverage);
        } else {
            plot(draw_buffer, color, x_pixel_1, y_pixel_1, fpart_complement(yend) * xcoverage);
            plot(draw_buffer, color, x_pixel_1, y_pixel_1 + 1, fpart(yend) * xcoverage);
        }
        intery = yend + gradient;
    }

    // handle second endpoint
    int32_t x_pixel_2;
    {
        x_pixel_2 = jk_round(b.x);
        float yend = b.y + gradient * (x_pixel_2 - b.x);
        float xcoverage = fpart(b.x + 0.5f);
        int32_t y_pixel_2 = (int32_t)yend;
        if (steep) {
            plot(draw_buffer, color, y_pixel_2, x_pixel_2, fpart_complement(yend) * xcoverage);
            plot(draw_buffer, color, y_pixel_2 + 1, x_pixel_2, fpart(yend) * xcoverage);
        } else {
            plot(draw_buffer, color, x_pixel_2, y_pixel_2, fpart_complement(yend) * xcoverage);
            plot(draw_buffer, color, x_pixel_2, y_pixel_2 + 1, fpart(yend) * xcoverage);
        }
    }

    if (steep) {
        for (int32_t x = x_pixel_1 + 1; x < x_pixel_2; x++) {
            plot(draw_buffer, color, (int32_t)intery, x, fpart_complement(intery));
            plot(draw_buffer, color, (int32_t)intery + 1, x, fpart(intery));
            intery += gradient;
        }
    } else {
        for (int32_t x = x_pixel_1 + 1; x < x_pixel_2; x++) {
            plot(draw_buffer, color, x, (int32_t)intery, fpart_complement(intery));
            plot(draw_buffer, color, x, (int32_t)intery + 1, fpart(intery));
            intery += gradient;
        }
    }
}

// ---- Xiaolin Wu's line algorithm end ----------------------------------------

typedef struct Q16Triangle {
    JkQ16Vec3 v[3];
} Q16Triangle;

typedef struct TexturedTriangle {
    JkVec3 v[3];
    JkVec2 t[3];
    float light[3];
} TexturedTriangle;

typedef struct TriangleArray {
    int64_t count;
    TexturedTriangle *e;
} TriangleArray;

typedef enum TriangleFlag {
    TRIANGLE_TRIVIAL,
} TriangleFlag;

typedef struct TriangleNode {
    struct TriangleNode *next;
    uint32_t flags;
    int32_t texture_id;
    TexturedTriangle tri;
} TriangleNode;

typedef struct TriangleNodePtrArray {
    int64_t count;
    TriangleNode **e;
} TriangleNodePtrArray;

typedef struct Tile {
    TriangleNode *head;
} Tile;

typedef struct TileArray {
    int64_t count;
    Tile *e;
} TileArray;

typedef struct TexturedVertex {
    JkVec3 v;
    JkVec2 t;
    float light;
} TexturedVertex;

typedef struct TexturedVertexArray {
    int64_t count;
    TexturedVertex *e;
} TexturedVertexArray;

static int32_t triangle_node_ptr_compare(void *data, void *a_ptr, void *b_ptr) {
    TriangleNode *a = *(TriangleNode **)a_ptr;
    TriangleNode *b = *(TriangleNode **)b_ptr;
    float a_z = a->tri.v[0].z + a->tri.v[1].z + a->tri.v[2].z;
    float b_z = b->tri.v[0].z + b->tri.v[1].z + b->tri.v[2].z;
    return a_z < b_z ? 1 : (b_z < a_z) ? -1 : 0;
}

static void quicksort_triangle_node_ptrs(TriangleNodePtrArray array) {
    TriangleNode *tmp;
    jk_quicksort(array.e, array.count, JK_SIZEOF(*array.e), &tmp, 0, triangle_node_ptr_compare);
}

static JkIntRect segment_bounding_box(JkQ16Vec2 v0, JkQ16Vec2 v1, int32_t radius) {
    JkQ16Vec2 min = {.x = JK_MIN(v0.x, v1.x) - radius, .y = JK_MIN(v0.y, v1.y) - radius};
    JkQ16Vec2 max = {.x = JK_MAX(v0.x, v1.x) + radius, .y = JK_MAX(v0.y, v1.y) + radius};
    return (JkIntRect){
        .min = {jk_i32_from_q16_floor(min.x), jk_i32_from_q16_floor(min.y)},
        .max = {jk_i32_from_q16_ceil(max.x) + 1, jk_i32_from_q16_ceil(max.y) + 1},
    };
}

static JkIntRect q16_triangle_bounding_box(Q16Triangle tri) {
    return (JkIntRect){
        .min.x = jk_i32_from_q16_ceil(JK_MIN3(tri.v[0].x, tri.v[1].x, tri.v[2].x)),
        .min.y = jk_i32_from_q16_ceil(JK_MIN3(tri.v[0].y, tri.v[1].y, tri.v[2].y)),
        .max.x = jk_i32_from_q16_floor(JK_MAX3(tri.v[0].x, tri.v[1].x, tri.v[2].x)) + 1,
        .max.y = jk_i32_from_q16_floor(JK_MAX3(tri.v[0].y, tri.v[1].y, tri.v[2].y)) + 1,
    };
}

static JkIntRect triangle_bounding_box(JkVec3 v0, JkVec3 v1, JkVec3 v2) {
    return (JkIntRect){
        .min.x = jk_f32_floor(JK_MIN3(v0.x, v1.x, v2.x)),
        .min.y = jk_f32_floor(JK_MIN3(v0.y, v1.y, v2.y)),
        .max.x = jk_f32_floor(JK_MAX3(v0.x, v1.x, v2.x)) + 1,
        .max.y = jk_f32_floor(JK_MAX3(v0.y, v1.y, v2.y)) + 1,
    };
}

static float parallelogram_area_2d(JkVec2 v0, JkVec2 v1, JkVec2 v2) {
    return jk_vec2_cross(jk_vec2_sub(v1, v0), jk_vec2_sub(v2, v0));
}

typedef struct NavRing NavRing;
typedef struct NavContact NavContact;

typedef enum NavContactFlag {
    NAV_CONTACT_UP,
    NAV_CONTACT_WALKABLE,
    NAV_CONTACT_FLAG_COUNT,
} NavContactFlag;

struct NavContact {
    struct NavContact *next;

    uint32_t flags;
    int32_t z;
    NavRing *rings[4]; // 0 top-left, 1 top-right, 2 bottom-right, 3 bottom-left
};

typedef struct NavContactArray {
    int64_t count;
    NavContact *e;
} NavContactArray;

typedef struct NavContacts {
    NavContact *e[4];
} NavContacts;

typedef enum NavRingFlag {
    NAV_RING_FOUND_EDGE_UP,
    NAV_RING_FOUND_EDGE_RIGHT,
    NAV_RING_FOUND_EDGE_DOWN,
    NAV_RING_FOUND_EDGE_LEFT,
    NAV_RING_ENQUEUED,
    NAV_RING_HAS_CORNER,
    NAV_RING_DRAWN,
    NAV_RING_FLAG_COUNT,
} NavRingFlag;

struct NavRing {
    struct NavRing *neighbors[4]; // 0 up, 1 right, 2 down, 3 left

    NavContact *corners[4]; // 0 top-left, 1 top-right, 2 bottom-right, 3 bottom-left
    JkIntVec2 pos;
    JkQ16Vec3 found_points[4];
    JkQ16Vec3 corner;
    int8_t vertex_count;
    JkVec3 vertices[8];
    uint32_t flags;
};

typedef struct NavRingArray {
    int64_t count;
    NavRing *e;
} NavRingArray;

typedef struct NavPoint {
    JkVec3 p;
    float distance_sqr;
    NavRing *ring;
    int64_t triangle_index;
} NavPoint;

typedef struct NavEdge {
    struct NavEdge *next;
    JkQ16Vec3 v[2];
} NavEdge;

static JK_READONLY NavContact nil_contact;

static JK_READONLY NavRing nil_ring = {
    .flags = JK_MASK(NAV_RING_ENQUEUED) | JK_MASK(NAV_RING_DRAWN),
    .neighbors = {&nil_ring, &nil_ring, &nil_ring, &nil_ring},
    .corners = {&nil_contact, &nil_contact, &nil_contact, &nil_contact},
};
static JK_READONLY NavContact nil_contact = {
    .next = &nil_contact,
    .rings = {&nil_ring, &nil_ring, &nil_ring, &nil_ring},
    .z = INT32_MIN,
};

static b32 nav_contacts_any(NavContacts contacts) {
    b32 result = 0;
    for (int64_t i = 0; i < 4; i++) {
        if (contacts.e[i] != &nil_contact) {
            result = 1;
        }
    }
    return result;
}

static JkIntVec2 nav_corner_offset[4] = {
    {0, 0},
    {1, 0},
    {1, 1},
    {0, 1},
};

static JkQ16Vec2 synthetic_edge_offset[4] = {
    {0, SYNTHETIC_OFFSET},
    {-SYNTHETIC_OFFSET, 0},
    {0, -SYNTHETIC_OFFSET},
    {SYNTHETIC_OFFSET, 0},
};

static JkQ16Vec2 nav_corner_pos(NavRing *ring, int64_t corner_index) {
    JkIntVec2 result_i32 = jk_int_vec2_add(ring->pos, nav_corner_offset[corner_index]);
    return jk_q16_vec2_from_i32(result_i32);
}

static JkVec3 world_from_nav(JkVec2 nav_origin, JkQ16Vec3 v) {
    JkVec2 xy = jk_vec2_mul(
            nav_density, jk_vec2_add(jk_vec2_from_q16(jk_q16_vec2_from_3(v)), nav_origin));
    return jk_vec3_from_2(xy, jk_f32_from_q16(v.z));
}

typedef enum NavInterpolant {
    NAV_BARYCENTRIC_0,
    NAV_BARYCENTRIC_1,
    NAV_BARYCENTRIC_2,
    NAV_Z,
    NAV_INTERPOLANT_COUNT,
} NavInterpolant;

typedef struct NavInterpolants {
    int32_t e[NAV_INTERPOLANT_COUNT];
} NavInterpolants;

typedef struct NavTriangle {
    uint32_t flags;
    JkIntRect bounds;
    NavInterpolants interpolants;
    NavInterpolants deltas[2];
} NavTriangle;

typedef struct NavTriangleArray {
    int64_t count;
    NavTriangle *e;
} NavTriangleArray;

typedef struct NavContext {
    JkArena *arena;
    JkIntVec2 dimensions;
    int32_t player_radius;
    int32_t player_radius_sqr;
    NavTriangleArray triangles;
    NavContact **contacts;
} NavContext;

static void nav_triangle_setup(
        JkArena *arena, JkIntVec2 nav_dimensions, Q16Triangle tri, b32 walkable) {
    NavTriangle *result = jk_arena_push_zero(arena, JK_SIZEOF(*result));

    JK_FLAG_SET(result->flags, NAV_CONTACT_WALKABLE, walkable);

    JkIntRect nav_area_bounds = (JkIntRect){
        .min = {1, 1},
        .max = jk_int_vec2_sub(nav_dimensions, (JkIntVec2){1, 1}),
    };
    result->bounds = jk_int_rect_intersect(nav_area_bounds, q16_triangle_bounding_box(tri));
    if (!(result->bounds.min.x < result->bounds.max.x
                && result->bounds.min.y < result->bounds.max.y)) {
        jk_arena_pop(arena, JK_SIZEOF(*result));
        return;
    }

    JkQ16Vec2 verts_2d[3];
    for (int64_t i = 0; i < 3; i++) {
        verts_2d[i] = jk_q16_vec2_from_3(tri.v[i]);
    }

    int32_t up = jk_q16_vec2_cross(
            jk_q16_vec2_sub(verts_2d[1], verts_2d[0]), jk_q16_vec2_sub(verts_2d[2], verts_2d[0]));
    if (up < 0) {
        JK_SWAP(verts_2d[1], verts_2d[2], JkQ16Vec2);
    } else if (0 < up) {
        JK_FLAG_SET(result->flags, NAV_CONTACT_UP, 1);
    } else {
        jk_arena_pop(arena, JK_SIZEOF(*result));
        return;
    }

    // Initialize interpolants and their deltas
    int32_t barycentric_divisor = 0;
    for (int64_t i = 0; i < 3; i++) {
        int64_t a = (i + 1) % 3;
        int64_t b = (i + 2) % 3;
        int32_t cross = jk_q16_vec2_cross(verts_2d[a], verts_2d[b]);
        barycentric_divisor += cross;
        int32_t x_delta = verts_2d[a].y - verts_2d[b].y;
        int32_t y_delta = verts_2d[b].x - verts_2d[a].x;
        result->deltas[0].e[NAV_BARYCENTRIC_0 + i] = x_delta;
        result->deltas[1].e[NAV_BARYCENTRIC_0 + i] = y_delta;
        b32 top = verts_2d[b].x < verts_2d[a].x && verts_2d[a].y == verts_2d[b].y;
        b32 left = verts_2d[b].y < verts_2d[a].y;
        int32_t bias = (top || left) ? 0 : -1;
        result->interpolants.e[NAV_BARYCENTRIC_0 + i] = cross + bias;
    }
    if (barycentric_divisor == 0) {
        jk_arena_pop(arena, JK_SIZEOF(*result));
        return;
    }
    for (int64_t i = 0; i < 3; i++) {
        for (int64_t axis_index = 0; axis_index < 2; axis_index++) {
            result->deltas[axis_index].e[NAV_Z] += jk_q16_div(
                    jk_q16_mul(result->deltas[axis_index].e[NAV_BARYCENTRIC_0 + i], tri.v[i].z),
                    barycentric_divisor);
        }
        result->interpolants.e[NAV_Z] += jk_q16_mul(
                jk_q16_div(result->interpolants.e[NAV_BARYCENTRIC_0 + i], barycentric_divisor),
                tri.v[i].z);
    }
}

static NavInterpolants nav_triangle_sample(NavTriangle *edge_functions, JkQ16Vec2 pos) {
    NavInterpolants result;
    for (NavInterpolant i = 0; i < NAV_INTERPOLANT_COUNT; i++) {
        result.e[i] = jk_q16_mul(pos.x, edge_functions->deltas[0].e[i])
                + jk_q16_mul(pos.y, edge_functions->deltas[1].e[i])
                + edge_functions->interpolants.e[i];
    }
    return result;
}

static void nav_triangle_generate_contact(
        NavContext *nav, NavContact **head, NavInterpolants *interpolants, uint32_t flags) {
    if (0 <= (interpolants->e[NAV_BARYCENTRIC_0] | interpolants->e[NAV_BARYCENTRIC_1]
                | interpolants->e[NAV_BARYCENTRIC_2])) {
        NavContact *contact = jk_arena_push(nav->arena, JK_SIZEOF(*contact));
        *contact = nil_contact;
        contact->flags = flags;
        contact->z = interpolants->e[NAV_Z];

        NavContact **link = head;
        while (*link && contact->z < (*link)->z) {
            link = &(*link)->next;
        }

        contact->next = *link;
        *link = contact;
    }
}

static void draw_world_segment(Environment *env,
        JkMat4 screen_from_ndc,
        JkMat4 clip_from_world,
        JkColor color,
        JkVec3 a,
        JkVec3 b) {
    JkVec4 clip[2] = {
        jk_mat4_mul_vec4(clip_from_world, jk_vec4_from_3(a, 1)),
        jk_mat4_mul_vec4(clip_from_world, jk_vec4_from_3(b, 1)),
    };
    b32 inside[2];
    for (int64_t i = 0; i < 2; i++) {
        inside[i] = !!(clip[i].z < clip[i].w);
    }
    if (!inside[0]) {
        if (!inside[1]) {
            return;
        }
        JK_SWAP(clip[0], clip[1], JkVec4);
    }
    if (inside[0] != inside[1]) { // Crosses clip plane, add interpolated vertex
        float t = (NEAR_CLIP - clip[0].w) / (clip[1].w - clip[0].w);
        clip[1] = jk_vec4_lerp(clip[0], clip[1], t);
    }
    JkVec2 screen[2];
    for (int64_t i = 0; i < 2; i++) {
        screen[i] = jk_vec2_from_3(
                jk_mat4_mul_point(screen_from_ndc, jk_vec4_perspective_divide(clip[i])));
    }
    draw_line(env, color, screen[0], screen[1]);
}

static void nav_draw_rings(Environment *env,
        JkMat4 screen_from_ndc,
        JkMat4 clip_from_world,
        JkColor nav_color,
        NavRing *ring) {
    if (JK_FLAG_GET(ring->flags, NAV_RING_DRAWN)) {
        return;
    }
    JK_FLAG_SET(ring->flags, NAV_RING_DRAWN, 1);

    for (int64_t i = 2; i < ring->vertex_count; i++) {
        draw_world_segment(env,
                screen_from_ndc,
                clip_from_world,
                nav_color,
                ring->vertices[0],
                ring->vertices[i - 1]);
        draw_world_segment(env,
                screen_from_ndc,
                clip_from_world,
                nav_color,
                ring->vertices[i - 1],
                ring->vertices[i]);
        if (i == ring->vertex_count - 1) {
            draw_world_segment(env,
                    screen_from_ndc,
                    clip_from_world,
                    nav_color,
                    ring->vertices[i],
                    ring->vertices[0]);
        }
    }

    for (int64_t i = 0; i < 4; i++) {
        nav_draw_rings(env, screen_from_ndc, clip_from_world, nav_color, ring->neighbors[i]);
    }
}

static int32_t distance_to_edge_sqr(JkQ16Vec3 p, NavEdge *edge) {
    JkQ16Vec3 v01 = jk_q16_vec3_sub(edge->v[1], edge->v[0]);
    JkQ16Vec3 v0p = jk_q16_vec3_sub(p, edge->v[0]);
    int32_t dot = jk_q16_vec3_dot(v01, v0p);
    if (dot <= 0) {
        return jk_q16_vec3_magnitude_sqr(v0p);
    }
    int32_t mag = jk_q16_vec3_magnitude_sqr(v01);
    if (mag <= dot) {
        return jk_q16_vec3_distance_sqr(edge->v[1], p);
    } else {
        return jk_q16_vec3_magnitude_sqr(v0p) - jk_q16_div(jk_q16_mul(dot, dot), mag);
    }
}

static void nav_remove_invalid_contacts(NavContext *nav,
        NavEdge **nav_edges,
        JkQ16Vec2 pos,
        NavContact **head) {
    int32_t ceiling = INT32_MAX / 2;
    int64_t solid_count = 0;
    NavContact **link = head;
    NavContact *contact;
    while ((contact = *link) != &nil_contact) {
        b32 valid = 1;

        valid = valid && solid_count <= 0;
        valid = valid && (solid_count < 0 || NAV_HEIGHT < ceiling - contact->z);
        if (JK_FLAG_GET(contact->flags, NAV_CONTACT_UP)) {
            solid_count++;
        } else {
            solid_count--;
            ceiling = contact->z - jk_q16_from_f32(0.00048828125f);
            valid = 0;
        }

        if (nav_edges) {
            JkIntVec2 corner_pos = jk_int_vec2_from_q16_floor(pos);
            int32_t index = nav->dimensions.x * corner_pos.y + corner_pos.x;
            for (NavEdge *edge = nav_edges[index]; edge; edge = edge->next) {
                // Remove contacts within player_radius
                JkQ16Vec3 contact_pos = jk_q16_vec3_from_2(pos, contact->z);
                if (distance_to_edge_sqr(contact_pos, edge) < nav->player_radius_sqr) {
                    valid = 0;
                }
            }
        }

        valid = valid && JK_FLAG_GET(contact->flags, NAV_CONTACT_WALKABLE);

        if (valid) {
            link = &contact->next;
        } else {
            *link = contact->next;
        }
    }
}

static int32_t nav_sample(NavContext *nav,
        NavEdge **nav_edges,
        int32_t min_z,
        int32_t max_z,
        JkQ16Vec2 pos) {
    JkArenaScope scope = jk_arena_scope_begin(nav->arena);

    NavContact *head = &nil_contact;
    for (int64_t i = 0; i < nav->triangles.count; i++) {
        NavInterpolants interpolants = nav_triangle_sample(nav->triangles.e + i, pos);
        nav_triangle_generate_contact(nav, &head, &interpolants, nav->triangles.e[i].flags);
    }

    nav_remove_invalid_contacts(nav, nav_edges, pos, &head);

    int32_t result = INT32_MIN;
    for (NavContact *contact = head; contact != &nil_contact; contact = contact->next) {
        if (min_z < contact->z && contact->z <= max_z) {
            result = contact->z;
            break;
        }
    }

    jk_arena_scope_end(scope);
    return result;
}

static JkQ16Vec2 get_midpoint(JkQ16Vec2 a, JkQ16Vec2 b) {
    return (JkQ16Vec2){.x = (a.x + b.x) >> 1, .y = (a.y + b.y) >> 1};
}

static JkQ16Vec3 nav_binary_search(NavContext *nav,
        NavEdge **nav_edges,
        JkQ16Vec3 inside_point,
        JkQ16Vec2 outside_point) {
    int32_t min_z = inside_point.z - (NAV_STEP_HEIGHT >> 1);
    int32_t max_z = inside_point.z + (NAV_STEP_HEIGHT >> 1);

    // Binary search for walkable point closest to outside contact
    for (int64_t i = 0; i < 6; i++) {
        JkQ16Vec2 midpoint = get_midpoint(jk_q16_vec2_from_3(inside_point), outside_point);
        int32_t z = nav_sample(nav, nav_edges, min_z, max_z, midpoint);
        if (z == INT32_MIN) { // miss
            outside_point = midpoint;
        } else { // hit
            inside_point = jk_q16_vec3_from_2(midpoint, z);
        }
    }

    return inside_point;
}

static void nav_add_edge(NavContext *nav,
        JkArena *arena,
        NavEdge **nav_edges,
        JkQ16Vec3 v0,
        JkQ16Vec3 v1) {
    JkIntRect nav_area_bounds = (JkIntRect){.max = nav->dimensions};
    JkIntRect bounds = jk_int_rect_intersect(
            segment_bounding_box(jk_q16_vec2_from_3(v0), jk_q16_vec2_from_3(v1), nav->player_radius),
            nav_area_bounds);
    for (JkIntVec2 pos = {.y = bounds.min.y}; pos.y < bounds.max.y; pos.y++) {
        for (pos.x = bounds.min.x; pos.x < bounds.max.x; pos.x++) {
            int32_t index = nav->dimensions.x * pos.y + pos.x;
            NavEdge *edge = jk_arena_push(arena, JK_SIZEOF(*edge));
            edge->v[0] = v0;
            edge->v[1] = v1;
            edge->next = nav_edges[index];
            nav_edges[index] = edge;

            // Remove contacts within player_radius
            JkQ16Vec2 q16_pos = jk_q16_vec2_from_i32(pos);
            NavContact **link = nav->contacts + index;
            for (NavContact *contact; (contact = *link) != &nil_contact;) {
                JkQ16Vec3 contact_pos = jk_q16_vec3_from_2(q16_pos, contact->z);
                if (distance_to_edge_sqr(contact_pos, edge) < nav->player_radius_sqr) {
                    *link = contact->next;
                } else {
                    link = &contact->next;
                }
            }
        }
    }
}

static void nav_triangle_rasterize(NavContext *nav, NavTriangle *tri) {
    NavInterpolants interpolants_row;
    for (NavInterpolant i = 0; i < NAV_INTERPOLANT_COUNT; i++) {
        interpolants_row.e[i] = tri->bounds.min.x * tri->deltas[0].e[i]
                + tri->bounds.min.y * tri->deltas[1].e[i] + tri->interpolants.e[i];
    }

    for (int32_t y = tri->bounds.min.y; y < tri->bounds.max.y; y++) {
        NavInterpolants interpolants = interpolants_row;
        for (int32_t x = tri->bounds.min.x; x < tri->bounds.max.x; x++) {
            NavContact **head = nav->contacts + (nav->dimensions.x * y + x);
            nav_triangle_generate_contact(nav, head, &interpolants, tri->flags);

            for (int64_t i = 0; i < NAV_INTERPOLANT_COUNT; i++) {
                interpolants.e[i] += tri->deltas[0].e[i];
            }
        }

        for (int64_t i = 0; i < NAV_INTERPOLANT_COUNT; i++) {
            interpolants_row.e[i] += tri->deltas[1].e[i];
        }
    }
}

static NavRingArray nav_find_rings(NavContext *nav) {
    JkArenaScope ring_array_scope = jk_arena_scope_begin(nav->arena);

    for (JkIntVec2 pos = {0}; pos.y < nav->dimensions.y - 1; pos.y++) {
        for (pos.x = 0; pos.x < nav->dimensions.x - 1; pos.x++) {
            NavContacts contacts = {
                nav->contacts[nav->dimensions.x * pos.y + pos.x],
                nav->contacts[nav->dimensions.x * pos.y + (pos.x + 1)],
                nav->contacts[nav->dimensions.x * (pos.y + 1) + (pos.x + 1)],
                nav->contacts[nav->dimensions.x * (pos.y + 1) + pos.x],
            };
            while (nav_contacts_any(contacts)) {
                NavRing ring = nil_ring;
                ring.pos = pos;
                ring.flags = 0;

                int64_t max_index = 0;
                for (int64_t i = 1; i < 4; i++) {
                    if (contacts.e[max_index]->z < contacts.e[i]->z) {
                        max_index = i;
                    }
                }
                int32_t original_min_z = contacts.e[max_index]->z - NAV_STEP_HEIGHT;

                // Potentially expand the min_z a bit to avoid the awkward case where one lower
                // corner barely makes it and the other one barely doesn't
                int32_t min_z = original_min_z;
                for (int64_t i = 0; i < 4; i++) {
                    if (original_min_z < contacts.e[i]->z) {
                        min_z = JK_MIN(min_z, contacts.e[i]->z - (NAV_STEP_HEIGHT >> 2));
                    }
                }

                uint8_t mask = 0;
                for (int64_t i = 0; i < 4; i++) {
                    if (min_z < contacts.e[i]->z) {
                        ring.corners[i] = contacts.e[i];
                        mask |= (1 << i);
                    }
                }

                // If at least one corner is present and it's NOT a diagonal pattern
                if (mask && mask != 0x5 && mask != 0xa) {
                    NavRing *self = jk_arena_push(nav->arena, JK_SIZEOF(*self));
                    *self = ring;

                    for (int64_t i = 0; i < 4; i++) {
                        int64_t prev = JK_MOD(i - 1, 4);
                        int64_t next = JK_MOD(i + 1, 4);
                        int64_t opposite = JK_MOD(i + 2, 4);

                        NavContact *corner = self->corners[i];
                        if (corner != &nil_contact) {
                            corner->rings[opposite] = self;

                            // Find neighbors
                            NavRing *neighbor0 = corner->rings[prev];
                            if (neighbor0 != &nil_ring
                                    && neighbor0->corners[opposite] == self->corners[prev]) {
                                self->neighbors[prev] = neighbor0;
                                neighbor0->neighbors[next] = self;
                            }
                            NavRing *neighbor1 = corner->rings[next];
                            if (neighbor1 != &nil_ring
                                    && neighbor1->corners[opposite] == self->corners[next]) {
                                self->neighbors[i] = neighbor1;
                                neighbor1->neighbors[opposite] = self;
                            }

                            contacts.e[i] = contacts.e[i]->next;
                        }
                    }
                } else {
                    contacts.e[max_index] = contacts.e[max_index]->next;
                }
            }
        }
    }

    NavRingArray result;
    JK_ARRAY_FROM_ARENA_SCOPE(&result, ring_array_scope);
    return result;
}

typedef struct NavRingFindEdgesResult {
    uint8_t is_edge;
    int8_t count;
    JkQ16Vec3 vertices[8];
} NavRingFindEdgesResult;

static void nav_ring_find_edges(NavContext *nav,
        NavEdge **nav_edges,
        NavRing *ring) {
    int64_t segment_count = 0;
    JkQ16Vec3 segments[2][2];
    int64_t first_inside = -1;
    for (int64_t edge_index = 0; edge_index < 4; edge_index++) {
        if (first_inside == -1 && ring->corners[edge_index] != &nil_contact) {
            first_inside = edge_index;
        }

        int64_t next_index = JK_MOD(edge_index + 1, 4);

        int64_t outside_count = 0;
        int64_t inside_index = next_index;
        int64_t outside_index = edge_index;
        if (ring->corners[edge_index] == &nil_contact) {
            outside_count++;
        }
        if (ring->corners[next_index] == &nil_contact) {
            outside_count++;
            JK_SWAP(inside_index, outside_index, int64_t);
        }

        if (outside_count == 1) {
            JkQ16Vec3 inside_point = jk_q16_vec3_from_2(
                    nav_corner_pos(ring, inside_index), ring->corners[inside_index]->z);
            JkQ16Vec2 outside_point = nav_corner_pos(ring, outside_index);

            if (!JK_FLAG_GET(ring->flags, NAV_RING_FOUND_EDGE_UP + edge_index)) {
                ring->found_points[edge_index] = nav_binary_search(nav,
                        nav_edges,
                        inside_point,
                        outside_point);

                JK_FLAG_SET(ring->flags, NAV_RING_FOUND_EDGE_UP + edge_index, 1);

                NavRing *neighbor = ring->neighbors[edge_index];
                if (neighbor != &nil_ring) {
                    int64_t opposite_index = JK_MOD(edge_index + 2, 4);
                    neighbor->found_points[opposite_index] = ring->found_points[edge_index];
                    JK_FLAG_SET(neighbor->flags, NAV_RING_FOUND_EDGE_UP + opposite_index, 1);
                }
            }

            JkQ16Vec3 synthetic_inside = jk_q16_vec3_add(
                    inside_point, jk_q16_vec3_from_2(synthetic_edge_offset[edge_index], 0));
            JkQ16Vec2 synthetic_outisde =
                    jk_q16_vec2_add(outside_point, synthetic_edge_offset[edge_index]);

            JkQ16Vec3 synthetic_point = nav_binary_search(nav,
                    nav_edges,
                    synthetic_inside,
                    synthetic_outisde);

            int64_t segment_index = segment_count++;
            segments[segment_index][0] = ring->found_points[edge_index];
            segments[segment_index][1] = synthetic_point;
        }
    }

    // Find corner
    JK_DEBUG_ASSERT(segment_count == 0 || segment_count == 2);
    if (segment_count == 2) {
        JkQ16Vec3 delta0 = jk_q16_vec3_sub(segments[0][1], segments[0][0]);
        JkQ16Vec3 delta1 = jk_q16_vec3_sub(segments[1][1], segments[1][0]);
        JkQ16Vec3 normal = jk_q16_vec3_cross(delta1, (JkQ16Vec3){0, 0, jk_q16_from_i32(1)});

        int32_t delta0_dot = jk_q16_vec3_dot(normal, delta0);
        if (Q16_EPSILON < JK_ABS(delta0_dot)) {
            JkQ16Vec3 tmp = jk_q16_vec3_sub(segments[0][0], segments[1][0]);
            int32_t p0_dot = jk_q16_vec3_dot(normal, tmp);
            int32_t t = jk_q16_div(-p0_dot, delta0_dot);
            JkQ16Vec3 corner = jk_q16_vec3_lerp(segments[0][0], segments[0][1], t);

            JkQ16Vec2 top_left = nav_corner_pos(ring, 0);
            JkQ16Vec2 bottom_right = nav_corner_pos(ring, 2);
            if (top_left.x <= corner.x && corner.x <= bottom_right.x && top_left.y <= corner.y
                    && corner.y <= bottom_right.y) {
                JK_FLAG_SET(ring->flags, NAV_RING_HAS_CORNER, 1);
                ring->corner = corner;
            }
        }
    }
}

// ---- NavRingQueue begin ------------------------------------------------------------

typedef struct NavRingQueue {
    int64_t mask;
    int64_t start;
    int64_t end;
    NavRing **rings;
} NavRingQueue;

static NavRingQueue q_new(JkArena *arena, int64_t capacity) {
    JK_DEBUG_ASSERT(jk_is_power_of_two(capacity));
    return (NavRingQueue){
        .mask = capacity - 1,
        .rings = jk_arena_push(arena, JK_SIZEOF(NavRing *) * capacity),
    };
}

static void q_enqueue(NavRingQueue *q, NavRing *ring) {
    q->rings[q->end++ & q->mask] = ring;
    JK_FLAG_SET(ring->flags, NAV_RING_ENQUEUED, 1);
}

static NavRing *q_dequeue(NavRingQueue *q) {
    if (q->start < q->end) {
        return q->rings[q->start++ & q->mask];
    } else {
        return 0;
    }
}

// ---- NavRingQueue end --------------------------------------------------------------

typedef enum Interpolant {
    I_EDGE_DIST_0,
    I_EDGE_DIST_1,
    I_EDGE_DIST_2,
    I_Z,
    I_U,
    I_V,
    I_LIGHT,
    INTERPOLANT_COUNT,
} Interpolant;

typedef struct Interpolants {
    JkF32x8 e[INTERPOLANT_COUNT];
} Interpolants;

#define OPAQUE (INT16_MAX - 64)

// Stores 8 colors. Values are fixed-point Q0.15
// e[0]: r0 r1 r2 r3 r4 r5 r6 r7 g0 g1 g2 g3 g4 g5 g6 g7
// e[1]: b0 b1 b2 b3 b4 b5 b6 b7 a0 a1 a2 a3 a4 a5 a6 a7
typedef struct ColorI16x16 {
    JkI16x16 e[2];
} ColorI16x16;

static JkF32x8 channel_extract(JkI32x8 color, int32_t channel_index) {
    switch (channel_index) {
    case 1: {
        color = JK_I32X8_SHIFT_RIGHT_ZERO_FILL(color, 8);
    } break;

    case 2: {
        color = JK_I32X8_SHIFT_RIGHT_ZERO_FILL(color, 16);
    } break;

    case 3: {
        color = JK_I32X8_SHIFT_RIGHT_ZERO_FILL(color, 24);
    } break;

    default: {
    } break;
    }
    return jk_f32x8_from_i32x8(jk_i32x8_and(color, jk_i32x8_splat(0xff)));
}

static JkF32x8 bilerp(JkI32x8 *colors, int32_t channel_index, JkF32x8 xfrac, JkF32x8 yfrac) {
    JkF32x8 colorsf[4];
    for (int64_t i = 0; i < 4; i++) {
        colorsf[i] = channel_extract(colors[i], channel_index);
    }
    JkF32x8 top = jk_f32x8_lerp(colorsf[0], colorsf[1], xfrac);
    JkF32x8 bottom = jk_f32x8_lerp(colorsf[2], colorsf[3], xfrac);
    return jk_f32x8_lerp(top, bottom, yfrac);
}

static int16_t q15_from_u8(uint8_t value) {
    return (value << 7) + value / 2;
}

static ColorI16x16 color_splat(JkColor color) {
    ColorI16x16 result = {{
        jk_i16x16_splat_halves(q15_from_u8(color.v[0]), q15_from_u8(color.v[1])),
        jk_i16x16_splat_halves(q15_from_u8(color.v[2]), INT16_MAX),
    }};
    for (int64_t i = 0; i < 2; i++) {
        result.e[i] = jk_i16x16_mul_q15(result.e[i], jk_i16x16_splat(q15_from_u8(color.a)));
    }
    return result;
}

static ColorI16x16 color_zero(void) {
    ColorI16x16 result;
    for (int64_t i = 0; i < 2; i++) {
        result.e[i] = jk_i16x16_zero();
    }
    return result;
}

static ColorI16x16 color_mul(ColorI16x16 color, JkI16x16 multiplier) {
    ColorI16x16 result;
    for (int64_t i = 0; i < 2; i++) {
        result.e[i] = jk_i16x16_mul_q15(color.e[i], multiplier);
    }
    return result;
}

static ColorI16x16 color_blend(ColorI16x16 false_value, ColorI16x16 true_value, JkI32x8 mask) {
    ColorI16x16 result;
    for (int64_t i = 0; i < 2; i++) {
        result.e[i] = jk_i16x16_blend(false_value.e[i], true_value.e[i],
                jk_i16x16_from_i32x8_sat(mask, mask));
    }
    return result;
}

static void color_cover(ColorI16x16 *fg, ColorI16x16 bg) {
    JkI16x16 complement =
            jk_i16x16_sub(jk_i16x16_splat(INT16_MAX), jk_i16x16_splat_high(fg->e[1]));
    for (int64_t i = 0; i < 2; i++) {
        fg->e[i] = jk_i16x16_add_sat(fg->e[i], jk_i16x16_mul_q15(bg.e[i], complement));
    }
}

static void color_cover_scaled(ColorI16x16 *fg, ColorI16x16 bg, JkI16x16 scale_q15) {
    JkI16x16 complement =
            jk_i16x16_sub(jk_i16x16_splat(INT16_MAX), jk_i16x16_splat_high(fg->e[1]));
    JkI16x16 multiplier = jk_i16x16_mul_q15(complement, scale_q15);
    for (int64_t i = 0; i < 2; i++) {
        fg->e[i] = jk_i16x16_add_sat(fg->e[i], jk_i16x16_mul_q15(bg.e[i], multiplier));
    }
}

static JkI32x8 color_pack(ColorI16x16 color) {
#if defined(__x86_64__) || defined(_M_X64)
    __m256i c01 = _mm256_srai_epi16(color.e[0].v, 7);
    __m256i c23 = _mm256_srai_epi16(color.e[1].v, 7);
    __m256i packed = _mm256_packus_epi16(c01, c23);
    __m128i c02 = _mm256_castsi256_si128(packed);
    __m128i c13 = _mm256_extracti128_si256(packed, 1);
    __m128i p01 = _mm_unpacklo_epi8(c02, c13);
    __m128i p23 = _mm_unpackhi_epi8(c02, c13);
    __m128i px_lo = _mm_unpacklo_epi16(p01, p23);
    __m128i px_hi = _mm_unpackhi_epi16(p01, p23);
    return (JkI32x8){_mm256_inserti128_si256(_mm256_castsi128_si256(px_lo), px_hi, 1)};
#elif defined(__arm64__)
    uint8x16_t c02 =
            vcombine_u8(vqshrun_n_s16(color.e[0].val[0], 7), vqshrun_n_s16(color.e[1].val[0], 7));
    uint8x16_t c13 =
            vcombine_u8(vqshrun_n_s16(color.e[0].val[1], 7), vqshrun_n_s16(color.e[1].val[1], 7));
    uint16x8_t p01 = vreinterpretq_u16_u8(vzip1q_u8(c02, c13));
    uint16x8_t p23 = vreinterpretq_u16_u8(vzip2q_u8(c02, c13));
    return (JkI32x8){
        vreinterpretq_s32_u16(vzip1q_u16(p01, p23)),
        vreinterpretq_s32_u16(vzip2q_u16(p01, p23)),
    };
#endif
}

static b32 bit_get(uint8_t *buf, int64_t index) {
    return (buf[index / 8] >> (index % 8)) & 1;
}

static void bit_set(uint8_t *buf, int64_t index) {
    buf[index / 8] |= 1 << (index % 8);
}

static void triangle_fill(Environment *env,
        TriangleNode *node,
        Texture *texture,
        JkIntRect bounding_box,
        uint8_t *has_depth,
        ColorI16x16 *colors,
        JkF32x8 *zs) {
    TexturedTriangle *tri = &node->tri;

    JkIntRect bounds = jk_int_rect_intersect(
            bounding_box, triangle_bounding_box(tri->v[0], tri->v[1], tri->v[2]));
    if (!(bounds.min.x < bounds.max.x && bounds.min.y < bounds.max.y)) {
        return;
    }
    bounds.min.x &= ~(8 - 1);

    ColorI16x16 bg = color_splat(texture->bg);
    ColorI16x16 tex_color[4];
    for (int64_t i = 0; i < 4; i++) {
        tex_color[i] = color_splat(texture->colors[i]);
    }

    JkVec2 verts_2d[3];
    for (int64_t i = 0; i < 3; i++) {
        verts_2d[i] = jk_vec2_from_3(tri->v[i]);
    }

    Interpolants interpolants_row = {0};
    float d[2][INTERPOLANT_COUNT] = {0};

    JkF32x8 init_pos[2];
    for (int64_t axis_index = 0; axis_index < 2; axis_index++) {
      init_pos[axis_index] = jk_f32x8_add(jk_f32x8_splat(bounds.min.v[axis_index]),
              jk_f32x8_load(lane_offsets[axis_index]));
    }

    JkF32x8 barys[3];
    float dbarys[2][3] = {0};
    float barys_divisor = 0;
    for (int64_t i = 0; i < 3; i++) {
        int64_t a = (i + 1) % 3;
        int64_t b = (i + 2) % 3;
        float edge_length = jk_vec2_magnitude(jk_vec2_sub(verts_2d[b], verts_2d[a]));
        float cross = jk_vec2_cross(verts_2d[a], verts_2d[b]);
        barys_divisor += cross;

        float dx = verts_2d[a].y - verts_2d[b].y;
        float dy = verts_2d[b].x - verts_2d[a].x;
        JkF32x8 dx_wide = jk_f32x8_splat(dx);
        JkF32x8 dy_wide = jk_f32x8_splat(dy);
        JkF32x8 coord = jk_f32x8_add(jk_f32x8_splat(cross), jk_f32x8_mul(dx_wide, init_pos[0]));
        coord = jk_f32x8_add(coord, jk_f32x8_mul(dy_wide, init_pos[1]));
        barys[i] = coord;
        dbarys[0][i] = 8 * dx;
        dbarys[1][i] = dy;

        interpolants_row.e[I_EDGE_DIST_0 + i] =
            jk_f32x8_div(coord, jk_f32x8_splat(edge_length));
        d[0][I_EDGE_DIST_0 + i] = 8 * (dx / edge_length);
        d[1][I_EDGE_DIST_0 + i] = dy / edge_length;
    }

    JkF32x8 barycentric_divisor_wide = jk_f32x8_splat(barys_divisor);
    for (int64_t i = 0; i < 3; i++) {
        for (int64_t axis_index = 0; axis_index < 2; axis_index++) {
            dbarys[axis_index][i] /= barys_divisor;

            d[axis_index][I_Z] += dbarys[axis_index][i] * tri->v[i].z;
            d[axis_index][I_U] += dbarys[axis_index][i] * tri->t[i].x;
            d[axis_index][I_V] += dbarys[axis_index][i] * tri->t[i].y;
            d[axis_index][I_LIGHT] += dbarys[axis_index][i] * tri->light[i];
        }
        barys[i] = jk_f32x8_div(barys[i], barycentric_divisor_wide);
        interpolants_row.e[I_Z] = jk_f32x8_add(interpolants_row.e[I_Z],
                    jk_f32x8_mul(barys[i], jk_f32x8_splat(tri->v[i].z)));
        interpolants_row.e[I_U] = jk_f32x8_add(interpolants_row.e[I_U],
                jk_f32x8_mul(barys[i], jk_f32x8_splat(tri->t[i].x)));
        interpolants_row.e[I_V] = jk_f32x8_add(interpolants_row.e[I_V],
                jk_f32x8_mul(barys[i], jk_f32x8_splat(tri->t[i].y)));
        interpolants_row.e[I_LIGHT] = jk_f32x8_add(interpolants_row.e[I_LIGHT],
                jk_f32x8_mul(barys[i], jk_f32x8_splat(tri->light[i])));
    }

    float inv_deriv_z[2] = {d[0][I_Z] / 8, d[1][I_Z]};
    float inv_deriv[4]; // Usage: inv_deriv[2 * axis + tex_axis]
    inv_deriv[0] = d[0][I_U] / 8; // dU/dx
    inv_deriv[1] = d[0][I_V] / 8; // dV/dx
    inv_deriv[2] = d[1][I_U]; // dU/dy
    inv_deriv[3] = d[1][I_V]; // dV/dy

    for (int32_t y = bounds.min.y; y < bounds.max.y; y++) {
        Interpolants interpolants = interpolants_row;
        for (int32_t x = bounds.min.x; x < bounds.max.x; x += 8) {
            ColorI16x16 color = color_splat((JkColor){0});
            JkF32x8 pixel_z = interpolants.e[I_Z];
            JkF32x8 outside_triangle = jk_f32x8_to_mask(jk_f32x8_or(interpolants.e[I_EDGE_DIST_0],
                    jk_f32x8_or(interpolants.e[I_EDGE_DIST_1], interpolants.e[I_EDGE_DIST_2])));
            if (!jk_f32x8_all(outside_triangle)) {
                int32_t index = (TILE_SIDE_LENGTH / LANE_COUNT) * (y - bounding_box.min.y)
                        + (x - bounding_box.min.x) / LANE_COUNT;
                JkF32x8 in_front = jk_f32x8_less_than(zs[index], interpolants.e[I_Z]);
                JkF32x8 visible = jk_f32x8_andnot(outside_triangle, in_front);
                if (jk_f32x8_any(visible)) {
                    if (texture->channel_count) {
                        JkF32x8 inv_z = jk_f32x8_div(jk_f32x8_splat(1), pixel_z);

                        JkF32x8 uv[2];
                        JkF32x8 frac[2];
                        JkI32x8 coords[2][2];
                        for (int32_t axis = 0; axis < 2; axis++) {
                            uv[axis] = jk_f32x8_sub(
                                    jk_f32x8_mul(interpolants.e[I_U + axis], inv_z),
                                    jk_f32x8_splat(0.5f / TEXTURE_SIDE_LENGTH));

                            JkF32x8 tex = jk_f32x8_mul(
                                    jk_f32x8_splat(TEXTURE_SIDE_LENGTH),
                                    jk_f32x8_sub(uv[axis], jk_f32x8_floor(uv[axis])));
                            frac[axis] = jk_f32x8_sub(tex, jk_f32x8_floor(tex));
                            coords[axis][0] = jk_i32x8_and(jk_i32x8_from_f32x8_truncate(tex),
                                    jk_i32x8_splat(TEXTURE_MASK));
                            coords[axis][1] = jk_i32x8_and(jk_i32x8_add(coords[axis][0],
                                                                  jk_i32x8_splat(1)),
                                    jk_i32x8_splat(TEXTURE_MASK));
                        }

                        JkF32x8 pixel_size = jk_f32x8_splat(0);
                        for (int32_t axis = 0; axis < 2; axis++) {
                            for (int32_t tex_axis = 0; tex_axis < 2; tex_axis++) {
                                JkF32x8 dUV =
                                        jk_f32x8_splat(inv_deriv[2 * axis + tex_axis]);
                                JkF32x8 dZ = jk_f32x8_splat(inv_deriv_z[axis]);
                                JkF32x8 deriv = jk_f32x8_mul(inv_z,
                                        jk_f32x8_sub(dUV, jk_f32x8_mul(uv[tex_axis], dZ)));
                                pixel_size = jk_f32x8_add(pixel_size, jk_f32x8_abs(deriv));
                            }
                        }
                        pixel_size = jk_f32x8_mul(pixel_size, jk_f32x8_splat(0.5));
                        pixel_size = jk_f32x8_min(pixel_size,
                                jk_f32x8_splat(18.4f / TEXTURE_SIDE_LENGTH));

                        JkI32x8 dist[4];
                        for (int32_t row_i = 0; row_i < 2; row_i++) {
                            JkI32x8 row =
                                    JK_I32X8_SHIFT_LEFT(coords[1][row_i], TEXTURE_POW_2);
                            for (int32_t col_i = 0; col_i < 2; col_i++) {
                                dist[2 * row_i + col_i] = jk_i32x8_from_f32x8_reinterpret(
                                        jk_f32x8_gather(texture->data.e,
                                                jk_i32x8_add(row, coords[0][col_i])));
                            }
                        }

                        for (int64_t channel_index = 0; jk_i16x16_any(jk_i16x16_less_than(
                                jk_i16x16_splat_high(color.e[1]), jk_i16x16_splat(OPAQUE)))
                                && channel_index < texture->channel_count; channel_index++) {
                            JkF32x8 distance = bilerp(dist, channel_index, frac[0], frac[1]);
                            JkF32x8 dir = jk_f32x8_sub(
                                    jk_f32x8_mul(jk_f32x8_splat(2.0f / 255), distance),
                                    jk_f32x8_splat(1));
                            JkF32x8 spread_pixels = jk_f32x8_mul(
                                    jk_f32x8_splat((1 << 15) * (SDF_SPREAD / TEXTURE_SIDE_LENGTH)),
                                    jk_f32x8_reciprocal_approx(pixel_size));

                            JkF32x8 coverage_f32 = jk_f32x8_add(jk_f32x8_splat((1 << 15)/2.0),
                                    jk_f32x8_mul(dir, spread_pixels));
                            coverage_f32 = jk_f32x8_max(coverage_f32, jk_f32x8_zero());
                            coverage_f32 = jk_f32x8_min(coverage_f32, jk_f32x8_splat(1 << 15));
                            JkI32x8 coverage_i32 = jk_i32x8_from_f32x8_truncate(coverage_f32);
                            JkI16x16 coverage = jk_i16x16_from_i32x8_sat(coverage_i32, coverage_i32);
                            color_cover_scaled(&color, tex_color[channel_index], coverage);
                        }
                        if (jk_i16x16_any(jk_i16x16_less_than(
                                jk_i16x16_splat_high(color.e[1]), jk_i16x16_splat(OPAQUE)))) {
                            color_cover(&color, bg);
                        }
                        if (texture->bg.a < 255 && jk_f32x8_any(jk_f32x8_less_than(
                                    pixel_color.e[3], jk_f32x8_splat(0.95)))) {
                            JkF32x8 inv = jk_f32x8_reciprocal_approx(pixel_color.e[3]);
                            for (int64_t i = 0; i < 3; i++) {
                                pixel_color.e[i] = jk_f32x8_mul(pixel_color.e[i], inv);
                            }
                        }
                    } else {
                        color = bg;
                    }
                    JkF32x8 light_f32 = jk_f32x8_blend(jk_f32x8_zero(),
                            jk_f32x8_splat(0.05f * (1 << 15)),
                            jk_f32x8_less_than(jk_f32x8_splat(0.65), interpolants.e[I_LIGHT]));
                    light_f32 = jk_f32x8_blend(light_f32,
                            jk_f32x8_splat(-0.08f * (1 << 15)),
                            jk_f32x8_less_than(interpolants.e[I_LIGHT], jk_f32x8_splat(-0.25)));
                    JkI32x8 light_i32 = jk_i32x8_from_f32x8_truncate(light_f32);
                    JkI16x16 light = jk_i16x16_from_i32x8_sat(light_i32, light_i32);
                    color.e[0] =
                            jk_i16x16_add_sat(color.e[0], jk_i16x16_mul_q15(color.e[0], light));
                    color.e[1] = jk_i16x16_add_sat(color.e[1],
                            jk_i16x16_mul_q15(color.e[1], jk_i16x16_zero_high(light)));

                    {
                        JkF32x8 min_edge_dist = jk_f32x8_splat(jk_f32_infinity.f32);
                        for (int64_t i = 0; i < 3; i++) {
                            min_edge_dist =
                                    jk_f32x8_min(min_edge_dist, interpolants.e[I_EDGE_DIST_0 + i]);
                        }
                        JkF32x8 coverage_f32 = jk_f32x8_add(min_edge_dist, jk_f32x8_splat(0.5));
                        coverage_f32 = jk_f32x8_max(coverage_f32, jk_f32x8_zero());
                        coverage_f32 = jk_f32x8_min(coverage_f32, jk_f32x8_splat(1));
                        coverage_f32 = jk_f32x8_mul(coverage_f32, jk_f32x8_splat(INT16_MAX));
                        JkI32x8 coverage = jk_i32x8_from_f32x8_truncate(coverage_f32);
                        color = color_mul(color,
                                jk_i16x16_from_i32x8_sat(coverage, coverage));
                    }

                    JkI32x8 visiblei = jk_i32x8_to_mask(jk_i32x8_from_f32x8_reinterpret(visible));
                    JkI32x8 opaque = jk_i32x8_less_than(
                            jk_i32x8_splat(OPAQUE), jk_i32x8_from_i16x16_hi(color.e[1]));
                    JkI32x8 writeback = jk_i32x8_and(opaque, visiblei);
                    JkI32x8 append = jk_i32x8_andnot(opaque, visiblei);

                    colors[index] = color_blend(colors[index], color, writeback);
                    zs[index] = jk_f32x8_blend(zs[index], interpolants.e[I_Z],
                            jk_f32x8_from_i32x8_reinterpret(writeback));

                    if (jk_i32x8_any(append)) {
                        if (!bit_get(has_depth, index)) {
                            bit_set(has_depth, index);
                            for (int64_t layer = LAYER_COUNT - 1; 1 <= layer; layer--) {
                                int64_t i = GROUP_COUNT * layer + index;
                                colors[i] = color_zero();
                                zs[i] = jk_f32x8_zero();
                            }
                        }
                        ColorI16x16 c = color_blend(color_zero(), color, append);
                        JkF32x8 z = jk_f32x8_blend(jk_f32x8_zero(), interpolants.e[I_Z],
                                jk_f32x8_from_i32x8_reinterpret(append));
                        for (int64_t layer = LAYER_COUNT - 1; 1 <= layer; layer--) {
                            int64_t i = GROUP_COUNT * layer + index;
                            JkI32x8 in_front = jk_i32x8_to_mask(
                                    jk_i32x8_from_f32x8_reinterpret(jk_f32x8_less_than(zs[i], z)));
                            ColorI16x16 c_prev = c;
                            JkF32x8 z_prev = z;
                            c = color_blend(c, colors[i], in_front);
                            z = jk_f32x8_blend(z, zs[i], jk_f32x8_from_i32x8_reinterpret(in_front));
                            colors[i] = color_blend(colors[i], c_prev, in_front);
                            zs[i] = jk_f32x8_blend(zs[i], z_prev,
                                    jk_f32x8_from_i32x8_reinterpret(in_front));
                        }
                        if (jk_i16x16_any(jk_i16x16_less_than(
                                    jk_i16x16_zero(), jk_i16x16_splat_high(c.e[1])))) {
                            colors[index] = color_cover_disjoint();
                        }
                    }
                }
            }

            for (int64_t i = 0; i < INTERPOLANT_COUNT; i++) {
                interpolants.e[i] = jk_f32x8_add(interpolants.e[i], jk_f32x8_splat(d[0][i]));
            }
        }

        for (int64_t i = 0; i < INTERPOLANT_COUNT; i++) {
            interpolants_row.e[i] =
                    jk_f32x8_add(interpolants_row.e[i], jk_f32x8_splat(d[1][i]));
        }
    }
}

static void add_textured_vertex(
        JkArena *arena, JkMat4 screen_from_ndc, JkVec4 v, JkVec2 t, float light) {
    TexturedVertex *new = jk_arena_push(arena, JK_SIZEOF(*new));
    new->v = jk_mat4_mul_point(screen_from_ndc, jk_vec4_perspective_divide(v));
    new->t = jk_vec2_mul(new->v.z, t);
    new->light = light;
}

static JkColor blend_alpha(JkColor foreground, JkColor background, uint8_t alpha) {
    JkColor result = {0, 0, 0, 255};
    for (uint8_t i = 0; i < 3; i++) {
        result.v[i] = ((int32_t)foreground.v[i] * (int32_t)alpha
                              + background.v[i] * (255 - (int32_t)alpha))
                / 255;
    }
    return result;
}

typedef struct TextLayout {
    JkVec2 offset;
    JkVec2 dimensions;
} TextLayout;

static TextLayout text_layout_monospace(Environment *env, JkBuffer text, float scale) {
    TextLayout result = {0};

    result.offset.x = 0;
    result.dimensions.x = env->bake->font.monospace_advance_width * text.size;

    // Layout looks more natural if we weight the descenders less than ascenders when considering
    // font "height". This is probably because we imagine the descenders dipping below the baseline.
    float descent = 0.4 * env->bake->font.descent;

    result.offset.y = -env->bake->font.ascent;
    result.dimensions.y = descent - env->bake->font.ascent;

    result.offset = jk_vec2_mul(scale, result.offset);
    result.dimensions = jk_vec2_mul(scale, result.dimensions);

    return result;
}

static void draw_text(
        JkShapesRenderer *renderer, JkBuffer text, JkVec2 cursor, float scale, JkColor color) {
    for (int64_t i = 0; i < text.size; i++) {
        cursor.x += jk_shapes_draw(
                renderer, text.data[i] + ASCII_TO_SHAPE_OFFSET, cursor, scale, color);
    }
}

static JkMat4 object_compute_world_from_local(ObjectArray objects, ObjectId id) {
    JkMat4 result = jk_mat4_i;
    for (ObjectId parent_id = id; parent_id.i; parent_id = objects.e[parent_id.i].parent) {
        Object *parent = objects.e + parent_id.i;
        result = jk_mat4_mul(jk_mat4_from_transform(parent->transform), result);
    }
    return result;
}

typedef struct ScreenFromWorldResult {
    b32 clipped;
    JkVec3 v;
} ScreenFromWorldResult;

static NavPoint closest_point_on_ring(JkVec3 p, NavRing *ring) {
    NavPoint result = {.distance_sqr = jk_f32_infinity.f32, .ring = ring};
    for (int64_t i = 2; i < ring->vertex_count; i++) {
        JkVec3 candidate = jk_closest_point_on_triangle(
                p, ring->vertices[0], ring->vertices[i - 1], ring->vertices[i]);
        float candidate_distance_sqr = jk_vec3_distance_squared(p, candidate);
        if (candidate_distance_sqr < result.distance_sqr) {
            result.p = candidate;
            result.distance_sqr = candidate_distance_sqr;
            result.triangle_index = i;
        }
    }
    return result;
}

static int64_t recorded_frame_count(Environment *env) {
    return (env->record_arena.pos - JK_SIZEOF(Recording)) / JK_SIZEOF(RecordedFrame);
}

JkBuffer serialize_assets(JkArena *arena, Assets *assets) {
    JkArenaScope data_scope = jk_arena_scope_begin(arena);
    JkSerializer s = {
        .version = VERSION_COUNT - 1,
        .is_writing = 1,
        .arena = arena,
    };
    jk_serialize_uint64_t(&s, &s.version);
    jk_serialize_Assets(&s, assets);
    return jk_buffer_from_arena_scope(data_scope);
}

Assets *deserialize_assets(JkArena *arena, JkBuffer buffer) {
    Assets *out = jk_arena_push_zero(arena, JK_SIZEOF(*out));
    JkSerializer s = {
        .is_writing = 0,
        .read_cursor = buffer.data,
        .arena = arena,
    };
    jk_serialize_uint64_t(&s, &s.version);
    jk_serialize_Assets(&s, out);
    return out;
}

uint8_t *serialize(JkArena *arena, State *state) {
    uint8_t *data = jk_arena_pointer_current(arena);
    JkSerializer s = {
        .version = VERSION_COUNT - 1,
        .is_writing = 1,
        .arena = arena,
    };
    jk_serialize_uint64_t(&s, &s.version);
    jk_serialize_State(&s, state);
    return data;
}

void deserialize(State *state, uint8_t *data) {
    JkSerializer s = {
        .is_writing = 0,
        .read_cursor = data,
    };
    jk_serialize_uint64_t(&s, &s.version);
    jk_serialize_State(&s, state);
}

static int64_t state_store(Environment *env) {
    return serialize(&env->states_arena, &env->state) - env->states_arena.memory.data;
}

static void state_load(Environment *env, int64_t state_offset) {
    deserialize(&env->state, env->states_arena.memory.data + state_offset);
}

void render(JkContext *context, Environment *env) {
    JkColor text_color = {255, 255, 255, 255};

    jk_context = context;

    light_normal = jk_vec3_normalized(light_dir);

    static JkIntRect volatile tiles_rect_shared;
    static TileArray volatile tiles_shared;

    _Alignas(64) static int32_t volatile next_tile_index;

    JkArenaScope scratch0 = {0};
    JkArenaScope scratch1 = {0};
    Input input = {0};
    int64_t frame_id = -1;
    JkProfileTiming timing_rasterize = {0};

    JkMat4 clip_from_world = jk_mat4_i;
    JkMat4 screen_from_ndc = jk_mat4_i;

    NavRingArray nav_rings = {0};
    NavPoint start = {.distance_sqr = jk_f32_infinity.f32};

    TextureArray textures = env->assets->textures;

    Recording *recording = (Recording *)env->record_arena.memory.data;

    JK_CHANNEL_NARROW(0) {
        input = env->input;

        if (env->record_arena.pos <= 0) {
            jk_arena_push_zero(&env->record_arena, JK_SIZEOF(Recording));
        }

        if (jk_key_pressed(&input.keyboard, JK_KEY_F3)) {
            JK_FLAG_SET(env->flags,
                    ENV_FLAG_DEBUG_DISPLAY,
                    !JK_FLAG_GET(env->flags, ENV_FLAG_DEBUG_DISPLAY));
        }

        if (jk_key_pressed(&input.keyboard, JK_KEY_TAB)) {
            JK_FLAG_SET(env->flags, ENV_FLAG_NAV_VIEW, !JK_FLAG_GET(env->flags, ENV_FLAG_NAV_VIEW));
        }

        if (env->record_state.activity == RECORD_STATE_IDLE && recorded_frame_count(env)
                && jk_key_pressed(&input.keyboard, JK_KEY_LEFT)) {
            env->recording_cursor = JK_MAX(0, env->recording_cursor - FPS);
            state_load(env, recording->frames[env->recording_cursor].state_offset);
        }

        b32 jump_to_present = 0;
        b32 preserve_state = 0;

        if (recording->clips[env->record_state.clip_index].end <= env->recording_cursor) {
            if (env->record_state.activity == RECORD_STATE_PLAYING) {
                env->recording_cursor = recording->clips[env->record_state.clip_index].start;
            } else if (env->record_state.activity == RECORD_STATE_PROFILING) {
                JK_ARENA_SCRATCH(log_scratch) {
                    jk_log(JK_LOG_INFO,
                            jk_profile_report(log_scratch.arena, env->estimate_cpu_frequency(100)));
                }
                jump_to_present |= 1;
            }
        }

        b32 shift = jk_key_down(&input.keyboard, JK_KEY_LEFTSHIFT)
                || jk_key_down(&input.keyboard, JK_KEY_RIGHTSHIFT);

        for (int64_t i = 0; i < 10; i++) {
            if (jk_key_pressed(&input.keyboard, i == 0 ? JK_KEY_0 : JK_KEY_1 + i - 1)) {
                if (shift) {
                    env->record_state =
                            (RecordState){.activity = RECORD_STATE_RECORDING, .clip_index = i};
                    recording->clips[i].start = env->recording_cursor;
                    recording->clips[i].end = 0;
                } else {
                    if (env->record_state.activity == RECORD_STATE_RECORDING) {
                        recording->clips[i].end = env->recording_cursor;
                    }
                    if (recording->clips[i].start < recording->clips[i].end) {
                        env->recording_cursor = recording->clips[i].start;
                        if (jk_key_down(&input.keyboard, JK_KEY_LEFTALT)
                                || jk_key_down(&input.keyboard, JK_KEY_RIGHTALT)) {
                            env->record_state = (RecordState){
                                .activity = RECORD_STATE_PROFILING, .clip_index = i};
                        } else {
                            env->record_state = (RecordState){
                                .activity = RECORD_STATE_PLAYING, .clip_index = i};
                        }
                    }
                }
            }
        }

        if (env->recording_cursor < recorded_frame_count(env) - 1
                && jk_key_down(&input.keyboard, JK_KEY_ESC)) {
            jump_to_present |= 1;
            preserve_state |= shift;
        }

        if (jump_to_present) {
            env->record_state = (RecordState){.activity = RECORD_STATE_IDLE};
            if (preserve_state) {
                int64_t state_offset = recording->frames[env->recording_cursor].state_offset;
                RecordedFrame *frame = jk_arena_push(&env->record_arena, JK_SIZEOF(*frame));
                env->recording_cursor = frame - recording->frames;
                frame->flags = JK_MASK(FRAME_DISCONTINUOUS);
                frame->input = env->input;
                frame->state_offset = state_offset;
            } else {
                env->recording_cursor = recorded_frame_count(env) - 1;
                state_load(env, recording->frames[env->recording_cursor].state_offset);
            }
        }

        frame_id = env->recording_cursor++;
        if (frame_id < recorded_frame_count(env)) {
            // We're back in time, playback
            RecordedFrame *frame = recording->frames + frame_id;
            b32 load_clip = frame_id == recording->clips[env->record_state.clip_index].start
                    && (env->record_state.activity == RECORD_STATE_PLAYING
                            || env->record_state.activity == RECORD_STATE_PROFILING);
            if (load_clip && env->record_state.activity == RECORD_STATE_PROFILING) {
                jk_profile_reset();
            }
            if (load_clip || JK_FLAG_GET(frame->flags, FRAME_DISCONTINUOUS)) {
                state_load(env, frame->state_offset);
            }
            input = frame->input;
        } else {
            // We're in the present, record
            RecordedFrame *frame = jk_arena_push(&env->record_arena, JK_SIZEOF(*frame));
            frame->flags = 0;
            frame->input = env->input;
            frame->state_offset = state_store(env);
        }

        JK_DEBUG_ASSERT(
                (env->record_arena.pos - JK_SIZEOF(Recording)) % JK_SIZEOF(RecordedFrame) == 0);

        if (jk_key_pressed(&input.keyboard, JK_KEY_R)) {
            JK_FLAG_SET(env->state.flags, FLAG_INITIALIZED, 0);
        }

        JkVec2Array texcoords = env->assets->texcoords;
        ObjectArray objects = env->assets->objects;

        if (windmill_rotation.x == 88) {
            for (ObjectId object_id = {1}; object_id.i < objects.count; object_id.i++) {
                Object *object = objects.e + object_id.i;
                if (JK_FLAG_GET(object->flags, OBJ_SPIN)) {
                    windmill_rotation = object->transform.rotation;
                }
            }
        }

        if (!JK_FLAG_GET(env->state.flags, FLAG_INITIALIZED)) {
            env->state.flags = JK_MASK(FLAG_INITIALIZED);
            env->state.assets_hash = env->bake->latest_assets_hash;
            env->state.camera_yaw = 5 * JK_PI / 4;
            env->state.camera_pitch = 0;
            env->state.player_position = (JkVec3){0};

            for (ObjectId object_id = {1}; object_id.i < objects.count; object_id.i++) {
                Object *object = objects.e + object_id.i;
                if (JK_FLAG_GET(object->flags, OBJ_SPAWN)) {
                    JkMat4 world_from_local = object_compute_world_from_local(objects, object_id);
                    env->state.player_position = jk_mat4_mul_point(world_from_local, (JkVec3){0});
                }
            }

            jk_profile_reset();
        }

        jk_profile_frame_begin();

        float mouse_sensitivity = 0.4 * DELTA_TIME;
        env->state.camera_yaw +=
                jk_f32_remainder(mouse_sensitivity * -input.mouse.delta.x, 2 * JK_PI);
        env->state.camera_pitch =
                JK_CLAMP(env->state.camera_pitch + mouse_sensitivity * -input.mouse.delta.y,
                        -JK_PI / 2,
                        JK_PI / 2);

        scratch0 = jk_arena_scratch_begin();
        scratch1 = jk_arena_scratch_begin_not(scratch0.arena);

        // ---- Navigation begin ----------------------------------------------
        JK_PROFILE_ZONE_TIME_BEGIN(walk_manifold);

        NavContext nav = {
            .arena = scratch1.arena,
            .dimensions = {15, 15},
            .player_radius = jk_q16_from_f32(player_radius / nav_density),
        };
        nav.player_radius_sqr = jk_q16_mul(nav.player_radius, nav.player_radius);
        if (JK_FLAG_GET(env->flags, ENV_FLAG_NAV_VIEW)
                && JK_FLAG_GET(env->flags, ENV_FLAG_DEBUG_DISPLAY)) {
            nav.dimensions = (JkIntVec2){48, 48};
        }
        JkVec2 nav_origin = jk_vec2_sub(
                jk_vec2_mul(1 / nav_density, jk_vec2_from_3(env->state.player_position)),
                jk_vec2_mul(0.5, jk_vec2_from_i32(nav.dimensions)));
        nav_origin.x = jk_f32_floor(nav_origin.x);
        nav_origin.y = jk_f32_floor(nav_origin.y);

        JkMat4 nav_from_world = jk_mat4_scale((JkVec3){1 / nav_density, 1 / nav_density, 1});
        nav_from_world = jk_mat4_mul(
                jk_mat4_translate(jk_vec3_from_2(jk_vec2_mul(-1, nav_origin), 0)), nav_from_world);

        JkArenaScope build_navmesh_scope = jk_arena_scope_begin(scratch0.arena);

        // Collect navigation triangles
        JkArenaScope nav_triangle_transform_scope = jk_arena_scope_begin(scratch1.arena);

        for (ObjectId object_id = {1}; object_id.i < objects.count; object_id.i++) {
            Object *object = objects.e + object_id.i;

            if (JK_FLAG_GET(object->flags, OBJ_SPIN)) {
                float angle = frame_id * DELTA_TIME * WINDMILL_SPEED;
                object->transform.rotation = jk_quat_mul(windmill_rotation,
                        jk_quat_angle_axis(angle, (JkVec3){1, 0, 0}));
            }

            if (JK_FLAG_GET(object->flags, OBJ_NOCOLLIDE)) {
                continue;
            }

            JkVec3Array vertices = JK_ARRAY_FROM_SLICEI(env->assets->vertices, object->vertices);
            FaceArray faces = JK_ARRAY_FROM_SLICEI(env->assets->faces, object->faces);

            JkMat4 world_from_local = object_compute_world_from_local(objects, object_id);

            JkVec3 *world_vertices =
                    jk_arena_push(scratch1.arena, vertices.count * JK_SIZEOF(*world_vertices));
            for (int64_t i = 0; i < vertices.count; i++) {
                world_vertices[i] = jk_mat4_mul_point(world_from_local, vertices.e[i]);
            }

            JkQ16Vec3 *nav_vertices =
                    jk_arena_push(scratch1.arena, vertices.count * JK_SIZEOF(*nav_vertices));
            for (int64_t i = 0; i < vertices.count; i++) {
                JkVec3 vert_f32 = jk_mat4_mul_point(nav_from_world, world_vertices[i]);
                nav_vertices[i] = jk_q16_vec3_from_f32(vert_f32);
            }

            // Process faces in world space for navigation grid
            for (int64_t face_index = 0; face_index < faces.count; face_index++) {
                Face face = faces.e[face_index];

                JkVec3 normal = jk_triangle_normal(world_vertices[face.v[0]],
                        world_vertices[face.v[1]],
                        world_vertices[face.v[2]]);
                b32 walkable = 0.49f < jk_vec3_dot(normal, (JkVec3){0, 0, 1});

                Q16Triangle triangle = {0};
                for (int64_t i = 0; i < 3; i++) {
                    triangle.v[i] = nav_vertices[face.v[i]];
                }

                nav_triangle_setup(scratch0.arena, nav.dimensions, triangle, walkable);
            }
        }

        jk_arena_scope_end(nav_triangle_transform_scope);

        JK_ARRAY_FROM_ARENA_SCOPE(&nav.triangles, build_navmesh_scope);

        // Rasterize navigation triangles
        nav.contacts = jk_arena_push(
                scratch0.arena, nav.dimensions.x * nav.dimensions.y * JK_SIZEOF(NavContact *));
        for (int64_t i = 0; i < nav.dimensions.x * nav.dimensions.y; i++) {
            nav.contacts[i] = &nil_contact;
        }

        JkArenaScope contacts_scope = jk_arena_scope_begin(scratch0.arena);
        for (int64_t i = 0; i < nav.triangles.count; i++) {
            nav_triangle_rasterize(&nav, nav.triangles.e + i);
        }
        NavContactArray nav_contacts_array;
        JK_ARRAY_FROM_ARENA_SCOPE(&nav_contacts_array, contacts_scope);

        // Remove invalid contacts
        for (int64_t i = 0; i < nav.dimensions.x * nav.dimensions.y; i++) {
            nav_remove_invalid_contacts(&nav, 0, (JkQ16Vec2){0}, nav.contacts + i);
        }

        scratch1.arena->pos = JK_ALIGN_UP(scratch1.arena->pos, 8);
        JkArenaScope pass1_scope = jk_arena_scope_begin(scratch1.arena);
        NavRingArray pass1_rings = nav_find_rings(&nav);

        // Find edges
        NavEdge **nav_edges = jk_arena_push_zero(
                scratch0.arena, nav.dimensions.x * nav.dimensions.y * JK_SIZEOF(NavEdge *));
        for (int64_t ring_index = 0; ring_index < pass1_rings.count; ring_index++) {
            NavRing *ring = pass1_rings.e + ring_index;

            nav_ring_find_edges(&nav, 0, ring);

            int64_t point_count = 0;
            JkQ16Vec3 points[3];
            for (int64_t edge_index = 0; edge_index < 4; edge_index++) {
                if (JK_FLAG_GET(ring->flags, NAV_RING_FOUND_EDGE_UP + edge_index)) {
                    points[point_count++] = ring->found_points[edge_index];
                }
                if (point_count == 1 && JK_FLAG_GET(ring->flags, NAV_RING_HAS_CORNER)) {
                    points[point_count++] = ring->corner;
                }
            }

            for (int64_t i = 1; i < point_count; i++) {
                nav_add_edge(&nav, scratch0.arena, nav_edges, points[i - 1], points[i]);
            }
        }

        jk_arena_scope_end(pass1_scope);

        for (int64_t contact_index = 0; contact_index < nav_contacts_array.count; contact_index++) {
            for (int64_t i = 0; i < 4; i++) {
                nav_contacts_array.e[contact_index].rings[i] = &nil_ring;
            }
        }

        nav_rings = nav_find_rings(&nav);
        for (int64_t ring_index = 0; ring_index < nav_rings.count; ring_index++) {
            NavRing *ring = nav_rings.e + ring_index;

            nav_ring_find_edges(&nav, nav_edges, ring);

            int64_t first_inside = 0;
            while (ring->corners[first_inside] == &nil_contact) {
                first_inside++;
            }

            int64_t pivot = 0;
            JkQ16Vec3 points[JK_ARRAY_COUNT(ring->vertices)];
            for (int64_t i = 0; i < 4; i++) {
                int64_t edge_index = JK_MOD(i + first_inside, 4);

                if (ring->corners[edge_index] != &nil_contact) {
                    points[ring->vertex_count++] = jk_q16_vec3_from_2(
                            jk_q16_vec2_from_i32(
                                    jk_int_vec2_add(ring->pos, nav_corner_offset[edge_index])),
                            ring->corners[edge_index]->z);
                }
                if (JK_FLAG_GET(ring->flags, NAV_RING_FOUND_EDGE_UP + edge_index)) {
                    points[ring->vertex_count++] = ring->found_points[edge_index];
                    if (JK_FLAG_GET(ring->flags, NAV_RING_HAS_CORNER)) {
                        JK_FLAG_SET(ring->flags, NAV_RING_HAS_CORNER, 0);
                        pivot = ring->vertex_count++;
                        points[pivot] = ring->corner;
                    }
                }
            }

            if (pivot == 0 && 4 <= ring->vertex_count
                    && JK_ABS(points[1].z - points[3].z) < JK_ABS(points[0].z - points[2].z)) {
                pivot = 1;
            }

            for (int64_t dest = 0; dest < ring->vertex_count; dest++) {
                int64_t source = JK_MOD(dest + pivot, ring->vertex_count);
                ring->vertices[dest] = world_from_nav(nav_origin, points[source]);
            }
        }

        jk_arena_scope_end(build_navmesh_scope);

        {
            for (int64_t i = 0; i < nav_rings.count; i++) {
                NavRing *ring = nav_rings.e + i;
                NavPoint candidate = closest_point_on_ring(env->state.player_position, ring);
                if (candidate.distance_sqr < start.distance_sqr) {
                    start = candidate;
                }
            }
        }

        JkVec4 yaw_quat = jk_quat_angle_axis(env->state.camera_yaw, (JkVec3){0, 0, 1});

        JkVec3 target = start.p;
        JkVec3 forward = {0};
        if (jk_key_down(&input.keyboard, JK_KEY_W)) {
            forward.y += 1;
        }
        if (jk_key_down(&input.keyboard, JK_KEY_S)) {
            forward.y -= 1;
        }
        if (jk_key_down(&input.keyboard, JK_KEY_A)) {
            forward.x -= 1;
        }
        if (jk_key_down(&input.keyboard, JK_KEY_D)) {
            forward.x += 1;
        }
        forward = jk_quat_rotate(yaw_quat, forward);
        JkVec3 right = {-forward.y, forward.x};

        JkVec3 up;
        {
            JkVec3 a = start.ring->vertices[0];
            JkVec3 b = start.ring->vertices[start.triangle_index - 1];
            JkVec3 c = start.ring->vertices[start.triangle_index];
            up = jk_vec3_cross(jk_vec3_sub(b, a), jk_vec3_sub(c, a));
        }
        if (EPSILON < jk_vec3_magnitude_sqr(up)) {
            up = jk_vec3_normalized(up);
        } else {
            up = (JkVec3){0, 0, 1};
        }

        JkVec3 direction = jk_vec3_cross(right, up);
        if (jk_vec3_magnitude_sqr(direction) < EPSILON) {
            // project the forward vector onto the walk plane
            direction = jk_vec3_sub(
                    forward, jk_vec3_mul(jk_vec3_dot(forward, up) / jk_vec3_magnitude_sqr(up), up));
        }

        float speed = jk_key_down(&input.keyboard, JK_KEY_LEFTSHIFT) ? SPRINT_SPEED : WALK_SPEED;
        if (EPSILON < jk_vec3_magnitude_sqr(direction)) {
            direction = jk_vec3_normalized(direction);
            target = jk_vec3_add(target, jk_vec3_mul(speed * DELTA_TIME, direction));
        }

        // Compute max depth
        float step_size = JK_SQRT_2 * nav_density;
        int64_t max_steps = jk_f32_ceil((WALK_SPEED * DELTA_TIME) / step_size);
        int64_t max_depth = 2 * max_steps + 1;

        JK_ARENA_SCOPE(scratch0.arena) {
            NavPoint destination = {.distance_sqr = jk_f32_infinity.f32};
            NavRingQueue q = q_new(scratch0.arena, 1024);
            q_enqueue(&q, start.ring);
            int64_t depth = 0;
            while (q.start < q.end && depth < max_depth) {
                int64_t depth_end = q.end;
                while (q.start < depth_end) {
                    NavRing *ring = q_dequeue(&q);

                    NavPoint candidate = closest_point_on_ring(target, ring);
                    if (candidate.distance_sqr <= destination.distance_sqr) {
                        destination = candidate;
                    }

                    for (int64_t i = 0; i < 4; i++) {
                        if (!JK_FLAG_GET(ring->neighbors[i]->flags, NAV_RING_ENQUEUED)) {
                            q_enqueue(&q, ring->neighbors[i]);
                        }
                    }
                }
                depth++;
            }
            env->state.player_position = destination.p;
        }

        JK_PROFILE_ZONE_END(walk_manifold);
        // ---- Navigation end ------------------------------------------------

        JK_PROFILE_ZONE_TIME_BEGIN(transform);

        JkTransform camera_transform = {
            .translation =
                    jk_vec3_add(env->state.player_position, (JkVec3){0, 0, player_eye_height}),
            .rotation = jk_quat_mul(
                    yaw_quat, jk_quat_angle_axis(env->state.camera_pitch, (JkVec3){1, 0, 0})),
            .scale = {1, 1, 1},
        };

        clip_from_world = jk_mat4_from_transform_inv(camera_transform);
        clip_from_world = jk_mat4_mul(
                jk_mat4_conversion_to((JkCoordinateSystem){JK_RIGHT, JK_UP, JK_BACKWARD}),
                clip_from_world);
        clip_from_world = jk_mat4_mul(
                jk_mat4_perspective(input.dimensions, JK_PI / 3, NEAR_CLIP), clip_from_world);

        screen_from_ndc = jk_mat4_translate((JkVec3){1, -1, 0});
        screen_from_ndc = jk_mat4_mul(
                jk_mat4_scale((JkVec3){input.dimensions.x / 2.0f, -input.dimensions.y / 2.0f, 1}),
                screen_from_ndc);

        JkIntRect tiles_rect;
        tiles_rect.min = (JkIntVec2){0};
        for (int64_t i = 0; i < 2; i++) {
            tiles_rect.max.v[i] =
                    JK_ALIGN_UP(input.dimensions.v[i], TILE_SIDE_LENGTH) / TILE_SIDE_LENGTH;
        }
        TileArray tiles;
        tiles.count = tiles_rect.max.x * tiles_rect.max.y;
        tiles.e = jk_arena_push_zero(scratch0.arena, JK_SIZEOF(*tiles.e) * tiles.count);

        tiles_rect_shared = tiles_rect;
        tiles_shared = tiles;

        for (ObjectId object_id = {1}; object_id.i < objects.count; object_id.i++) {
            Object *object = objects.e + object_id.i;

            if (JK_FLAG_GET(object->flags, OBJ_HIDE)) {
                continue;
            }

            JkArenaScope object_scope = jk_arena_scope_begin(scratch0.arena);

            JkVec3Array vertices = JK_ARRAY_FROM_SLICEI(env->assets->vertices, object->vertices);
            FaceArray faces = JK_ARRAY_FROM_SLICEI(env->assets->faces, object->faces);

            JkMat4 world_from_local = object_compute_world_from_local(objects, object_id);
            JkMat4 clip_from_local = jk_mat4_mul(clip_from_world, world_from_local);

            JkVec3Array world_vertices;
            JK_ARENA_PUSH_ARRAY(scratch0.arena, world_vertices, vertices.count);
            for (int64_t i = 0; i < world_vertices.count; i++) {
                world_vertices.e[i] = jk_mat4_mul_point(world_from_local, vertices.e[i]);
            }

            // Compute vertex normals
            JkVec3Array normals;
            JK_ARENA_PUSH_ARRAY_ZERO(scratch0.arena, normals, vertices.count);
            for (int64_t face_index = 0; face_index < faces.count; face_index++) {
                Face *face = faces.e + face_index;
                JkVec3 normal = jk_triangle_normal(world_vertices.e[face->v[0]],
                        world_vertices.e[face->v[1]],
                        world_vertices.e[face->v[2]]);
                for (int64_t i = 0; i < 3; i++) {
                    normals.e[face->v[i]] = jk_vec3_add(normals.e[face->v[i]], normal);
                }
            }
            for (int64_t i = 0; i < normals.count; i++) {
                normals.e[i] = jk_vec3_normalized(normals.e[i]);
            }

            JkVec4Array clip_vertices;
            JK_ARENA_PUSH_ARRAY(scratch0.arena, clip_vertices, vertices.count);
            for (int64_t i = 0; i < clip_vertices.count; i++) {
                clip_vertices.e[i] =
                        jk_mat4_mul_vec4(clip_from_local, jk_vec4_from_3(vertices.e[i], 1));
            }

            JkVec3Array local_scale_verts = vertices;
            if (object->repeat_size) {
                JK_ARENA_PUSH_ARRAY(scratch0.arena, local_scale_verts, vertices.count);
                for (int64_t i = 0; i < local_scale_verts.count; i++) {
                    local_scale_verts.e[i] = jk_vec3_mul(1 / object->repeat_size,
                            jk_vec3_hadamard_prod(vertices.e[i], object->transform.scale));
                }
            }

            // Clip and bin faces for later rendering
            for (int64_t face_index = 0; face_index < faces.count; face_index++) {
                JkArenaScope face_scope = jk_arena_scope_begin(scratch0.arena);
                Face face = faces.e[face_index];
                Texture *texture = textures.e + face.texture_id;

                JkVec2 uv[3];
                if (object->repeat_size) {
                    JkVec3 local_points[3];
                    for (int64_t i = 0; i < 3; i++) {
                        local_points[i] = local_scale_verts.e[face.v[i]];
                    }
                    JkVec3 normal =
                            jk_triangle_normal(local_points[0], local_points[1], local_points[2]);

                    // Find which basis plane this face is most in line with
                    int64_t plane_index = 0;
                    float max_coord = JK_ABS(normal.v[0]);
                    for (int64_t i = 1; i < 3; i++) {
                        float coord = JK_ABS(normal.v[i]);
                        if (max_coord < coord) {
                            max_coord = coord;
                            plane_index = i;
                        }
                    }

                    for (int64_t i = 0; i < 3; i++) {
                        switch (plane_index) {
                        case 0: {
                            uv[i] = (JkVec2){local_points[i].y, local_points[i].z};
                        } break;

                        case 1: {
                            uv[i] = (JkVec2){local_points[i].x, local_points[i].z};
                        } break;

                        case 2: {
                            uv[i] = (JkVec2){local_points[i].x, local_points[i].y};
                        } break;

                        default: {
                            JK_ASSERT(0);
                        } break;
                        }
                    }
                } else {
                    for (int64_t i = 0; i < 3; i++) {
                        uv[i] = texcoords.e[face.t[i]];
                    }
                }

                // Calculate lighting
                float light[3];
                if (JK_FLAG_GET(object->flags, OBJ_FLAT)) {
                    JkVec3 normal = jk_triangle_normal(world_vertices.e[face.v[0]],
                            world_vertices.e[face.v[1]],
                            world_vertices.e[face.v[2]]);
                    for (int64_t i = 0; i < 3; i++) {
                        light[i] = -jk_vec3_dot(normal, light_normal);
                    }
                } else {
                    for (int64_t i = 0; i < 3; i++) {
                        light[i] = -jk_vec3_dot(normals.e[face.v[i]], light_normal);
                    }
                }

                // Apply near clipping and projection
                TexturedVertexArray vs = {.e = jk_arena_pointer_current(scratch0.arena)};
                for (int64_t i = 0; i < 3; i++) {
                    int64_t b_i = (i + 1) % 3;
                    JkVec4 a = clip_vertices.e[face.v[i]];
                    JkVec4 b = clip_vertices.e[face.v[b_i]];
                    b32 a_inside = !!(a.z < a.w);
                    b32 b_inside = !!(b.z < b.w);
                    if (a_inside != b_inside) { // Crosses clip plane, add interpolated vertex
                        float t = (NEAR_CLIP - a.w) / (b.w - a.w);
                        add_textured_vertex(scratch0.arena,
                                screen_from_ndc,
                                jk_vec4_lerp(a, b, t),
                                jk_vec2_lerp(uv[i], uv[b_i], t),
                                jk_f32_lerp(light[i], light[b_i], t));
                    }
                    if (b_inside) {
                        add_textured_vertex(
                                scratch0.arena, screen_from_ndc, b, uv[b_i], light[b_i]);
                    }
                }
                vs.count = (TexturedVertex *)jk_arena_pointer_current(scratch0.arena) - vs.e;

                // Triangulate the resulting polygon
                for (int64_t vertex_index = 2; vertex_index < vs.count; vertex_index++) {
                    int64_t indexes[3] = {0, vertex_index, vertex_index - 1};
                    float area = parallelogram_area_2d(
                        jk_vec2_from_3(vs.e[indexes[0]].v),
                        jk_vec2_from_3(vs.e[indexes[1]].v),
                        jk_vec2_from_3(vs.e[indexes[2]].v));
                    if (!(0 < area) && texture->bg.a != 0xff) {
                        JK_SWAP(indexes[1], indexes[2], int64_t);
                        area = -area;
                    }
                    TexturedTriangle tri;
                    for (int64_t i = 0; i < 3; i++) {
                        tri.v[i] = vs.e[indexes[i]].v;
                        tri.t[i] = vs.e[indexes[i]].t;
                        tri.light[i] = vs.e[indexes[i]].light;
                    }
                    JkVec2 coords_2d[3];
                    for (int64_t i = 0; i < 3; i++) {
                        coords_2d[i] = jk_vec2_from_3(tri.v[i]);
                    }
                    if (0 < area) {
                        JkVec3 tile_coords[3];
                        for (int64_t i = 0; i < 3; i++) {
                            tile_coords[i] = jk_vec3_mul(1.0f / TILE_SIDE_LENGTH, tri.v[i]);
                        }
                        JkIntRect coverage = jk_int_rect_intersect(
                                triangle_bounding_box(
                                        tile_coords[0], tile_coords[1], tile_coords[2]),
                                tiles_rect);
                        for (JkIntVec2 tile_pos = coverage.min; tile_pos.y < coverage.max.y;
                                tile_pos.y++) {
                            for (tile_pos.x = coverage.min.x; tile_pos.x < coverage.max.x;
                                    tile_pos.x++) {
                                Tile *tile = tiles.e + (tiles_rect.max.x * tile_pos.y + tile_pos.x);

                                // If there's any edge for which every tile corner is outside the
                                // triangle, we can skip this tile
                                JkVec2 pos =
                                        jk_vec2_mul(TILE_SIDE_LENGTH, jk_vec2_from_i32(tile_pos));
                                JkVec2 corners[4] = {
                                    pos,
                                    jk_vec2_add(pos, (JkVec2){0, TILE_SIDE_LENGTH}),
                                    jk_vec2_add(pos, (JkVec2){TILE_SIDE_LENGTH, 0}),
                                    jk_vec2_add(pos, (JkVec2){TILE_SIDE_LENGTH, TILE_SIDE_LENGTH}),
                                };
                                b32 trivial_reject = 0;
                                uint32_t flags = JK_MASK(TRIANGLE_TRIVIAL);
                                for (int32_t a = 0; !trivial_reject && a < 3; a++) {
                                    int32_t b = (a + 1) % 3;
                                    b32 all_outside = 1;
                                    for (int32_t i = 0; i < 4; i++) {
                                        if (0 < parallelogram_area_2d(
                                                coords_2d[a], coords_2d[b], corners[i])) {
                                            all_outside = 0;
                                        } else {
                                            flags = 0;
                                        }
                                    }
                                    if (all_outside) {
                                        trivial_reject = 1;
                                    }
                                }
                                if (!trivial_reject) {
                                    TriangleNode *new_node =
                                            jk_arena_push(scratch1.arena, JK_SIZEOF(*new_node));
                                    new_node->tri = tri;
                                    new_node->flags = flags;
                                    new_node->texture_id = face.texture_id;
                                    new_node->next = tile->head;
                                    tile->head = new_node;
                                }
                            }
                        }
                    }
                }

                jk_arena_scope_end(face_scope);
            }

            jk_arena_scope_end(object_scope);
        }
        // JK_LOGF(JK_LOG_INFO, jkfn("node_count: "), jkfi(node_count));

        JK_PROFILE_ZONE_END(transform);

        next_tile_index = 0;

        static JkProfileZone zone_rasterize;
        jk_profile_zone_begin(&timing_rasterize, &zone_rasterize, JKS("rasterize"), 0);
    }

    jk_channel_sync();

    ColorI16x16 bg = color_splat(bg_color);

    {
        JkIntRect tiles_rect = tiles_rect_shared;
        TileArray tiles = tiles_shared;
        int32_t tile_index;
        while ((tile_index = jk_atomic_add(&next_tile_index, 1)) < tiles.count) {
            Tile *tile = tiles.e + tile_index;

            float tile_occlude_z = 0;

            JkIntVec2 tile_coord = {tile_index % tiles_rect.max.x, tile_index / tiles_rect.max.x};
            JkIntRect bounding_box;
            for (int64_t i = 0; i < 2; i++) {
                bounding_box.min.v[i] = TILE_SIDE_LENGTH * tile_coord.v[i];
                bounding_box.max.v[i] = bounding_box.min.v[i] + TILE_SIDE_LENGTH;
            }

            JkArenaScope scratch = jk_arena_scratch_begin();
            for (TriangleNode *node = tile->head; node; node = node->next) {
                TriangleNode **slot = jk_arena_push(scratch.arena, JK_SIZEOF(*slot));
                *slot = node;
            }
            TriangleNodePtrArray triangles;
            JK_ARRAY_FROM_ARENA_SCOPE(&triangles, scratch);
            quicksort_triangle_node_ptrs(triangles);

            uint8_t *has_depth = jk_arena_push_zero(scratch.arena, GROUP_COUNT / 8);
            scratch.arena->pos = JK_ALIGN_UP(scratch.arena->pos, 32);
            ColorI16x16 *colors =
                    jk_arena_push(scratch.arena, LAYER_COUNT * GROUP_COUNT * sizeof(*colors));
            scratch.arena->pos = JK_ALIGN_UP(scratch.arena->pos, 32);
            JkF32x8 *zs = jk_arena_push(scratch.arena, LAYER_COUNT * GROUP_COUNT * sizeof(*zs));
            jk_memset(zs, 0, GROUP_COUNT * sizeof(*zs));

            for (int64_t i = 0; i < triangles.count; i++) {
                Texture *texture = textures.e + triangles.e[i]->texture_id;
                float min_z = 1;
                float max_z = 0;
                for (int64_t vert_index = 0; vert_index < 3; vert_index++) {
                    min_z = JK_MIN(min_z, triangles.e[i]->tri.v[vert_index].z);
                    max_z = JK_MAX(max_z, triangles.e[i]->tri.v[vert_index].z);
                }
                if (texture->bg.a == 0xff && JK_FLAG_GET(triangles.e[i]->flags, TRIANGLE_TRIVIAL)) {
                    tile_occlude_z = JK_MAX(tile_occlude_z, min_z);
                }
                if (tile_occlude_z <= max_z) {
                    triangle_fill(env,
                            triangles.e[i], textures.e + triangles.e[i]->texture_id,
                            bounding_box, has_depth, colors, zs);
                }
            }

            jk_arena_scope_end(scratch);
        }
    }

    if (jk_context->channel.index == 0) {
        JK_FLAG_SET(env->flags, ENV_FLAG_RUNNING, !env->shutdown_requested);
    }
    jk_channel_sync();

    JK_CHANNEL_NARROW(0) {
        jk_profile_zone_end(&timing_rasterize);

        jk_profile_frame_end();

        if (jk_key_pressed(&input.keyboard, JK_KEY_P)) {
            JK_ARENA_SCRATCH(log_scratch) {
                jk_log(JK_LOG_INFO,
                        jk_profile_report(log_scratch.arena, env->estimate_cpu_frequency(100)));
            }
        }

        if (JK_FLAG_GET(env->flags, ENV_FLAG_DEBUG_DISPLAY)) {
            JkColor nav_color = {.r = 0xff, .g = 0xff, .b = 0xff, .a = 0xff};
            nav_draw_rings(env, screen_from_ndc, clip_from_world, nav_color, start.ring);

            JkShapesRenderer renderer;
            JkShapeArray shapes = JK_ARRAY_FROM_STATICI(env->bake->font.shapes);
            float pixels_per_unit = JK_MIN(input.dimensions.x, input.dimensions.y) / 64.0f;
            JkVec2 ui_dimensions =
                    jk_vec2_mul(1.0f / pixels_per_unit, jk_vec2_from_i32(input.dimensions));
            jk_shapes_renderer_init(
                    &renderer, pixels_per_unit, env->bake, shapes, scratch0.arena);

            float padding = 0.5f;
            float text_scale = 0.005f;
            JkBuffer frame_id_text = JK_FORMAT(scratch0.arena, jkfu(frame_id));
            TextLayout layout = text_layout_monospace(env, frame_id_text, text_scale);
            JkVec2 top_left = {(ui_dimensions.x - padding) - layout.dimensions.x, padding};
            draw_text(&renderer,
                    frame_id_text,
                    jk_vec2_add(top_left, layout.offset),
                    text_scale,
                    text_color);

            JkShapesDrawCommandArray draw_commands = jk_shapes_draw_commands_get(&renderer);
            JkIntRect screen_rect = {.max = input.dimensions};
            for (int64_t i = 0; i < draw_commands.count; i++) {
                JkShapesDrawCommand *command = draw_commands.e + i;
                JkIntRect rect = jk_int_rect_intersect(screen_rect, command->rect);
                for (JkIntVec2 pos = rect.min; pos.y < rect.max.y; pos.y++) {
                    for (pos.x = rect.min.x; pos.x < rect.max.x; pos.x++) {
                        int32_t index = DRAW_BUFFER_SIDE_LENGTH * pos.y + pos.x;
                        uint8_t alpha = 255;
                        if (command->alpha_map) {
                            JkIntVec2 pos_in_rect = jk_int_vec2_sub(pos, command->rect.min);
                            int32_t width = (command->rect.max.x - command->rect.min.x);
                            alpha = command->alpha_map[pos_in_rect.y * width + pos_in_rect.x];
                        }
                        env->draw_buffer[index] =
                                blend_alpha(command->color, env->draw_buffer[index], alpha);
                    }
                }
            }
        }

        jk_arena_scope_end(scratch0);
        jk_arena_scope_end(scratch1);
    }
}
