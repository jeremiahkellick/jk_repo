#include "jk_lib.h"

// ---- Compiler-specific implementations begin --------------------------------

#if defined(_MSC_VER) && !defined(__clang__)

JK_PUBLIC int64_t jk_count_leading_zeros(uint64_t value) {
    return __lzcnt64(value);
}

JK_PUBLIC float jk_f32_round(float value) {
    return _mm_cvtss_f32(
            _mm_round_ss(_mm_setzero_ps(), _mm_set_ss(value), _MM_FROUND_TO_NEAREST_INT));
}

JK_PUBLIC float jk_f32_floor(float value) {
    return _mm_cvtss_f32(_mm_round_ss(_mm_setzero_ps(), _mm_set_ss(value), _MM_FROUND_FLOOR));
}

JK_PUBLIC float jk_f32_ceil(float value) {
    return _mm_cvtss_f32(_mm_round_ss(_mm_setzero_ps(), _mm_set_ss(value), _MM_FROUND_CEIL));
}

JK_PUBLIC float jk_f32_sqrt(float value) {
    return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(value)));
}

JK_PUBLIC int32_t jk_atomic_add(int32_t volatile *pointer, int32_t value) {
    return _InterlockedExchangeAdd((long volatile *)pointer, value);
}

#elif defined(__GNUC__) || defined(__clang__)

JK_PUBLIC int64_t jk_count_leading_zeros(uint64_t value) {
    if (value == 0) {
        return 64;
    } else {
        return __builtin_clzll(value);
    }
}

JK_PUBLIC float jk_f32_round(float value) {
    return __builtin_roundevenf(value);
}

JK_PUBLIC float jk_f32_floor(float value) {
    return __builtin_floorf(value);
}

JK_PUBLIC float jk_f32_ceil(float value) {
    return __builtin_ceilf(value);
}

JK_PUBLIC float jk_f32_sqrt(float value) {
    return __builtin_sqrtf(value);
}

JK_PUBLIC int32_t jk_atomic_add(int32_t volatile *pointer, int32_t value) {
    return __sync_fetch_and_add(pointer, value);
}

#endif

// ---- Compiler-specific implementations end ----------------------------------

// ---- ISA-specific implementations begin -------------------------------------

#if defined(__x86_64__) || defined(_M_X64)

JK_PUBLIC JkI32x8 jk_i32x8_zero(void) {
    return (JkI32x8){_mm256_setzero_si256()};
}

JK_PUBLIC JkI32x8 jk_i32x8_splat(int32_t value) {
    return (JkI32x8){_mm256_set1_epi32(value)};
}

JK_PUBLIC JkI32x8 jk_i32x8_load(void *pointer) {
    return (JkI32x8){_mm256_loadu_si256(pointer)};
}

JK_PUBLIC void jk_i32x8_store(void *pointer, JkI32x8 x) {
    _mm256_storeu_si256(pointer, x.v);
}

JK_PUBLIC JkI32x8 jk_i32x8_add(JkI32x8 a, JkI32x8 b) {
    return (JkI32x8){_mm256_add_epi32(a.v, b.v)};
}

JK_PUBLIC JkI32x8 jk_i32x8_sub(JkI32x8 a, JkI32x8 b) {
    return (JkI32x8){_mm256_sub_epi32(a.v, b.v)};
}

JK_PUBLIC JkI32x8 jk_i32x8_mul(JkI32x8 a, JkI32x8 b) {
    return (JkI32x8){_mm256_mullo_epi32(a.v, b.v)};
}

JK_PUBLIC JkI32x8 jk_i32x8_min(JkI32x8 a, JkI32x8 b) {
    return (JkI32x8){_mm256_min_epi32(a.v, b.v)};
}

JK_PUBLIC JkI32x8 jk_i32x8_max(JkI32x8 a, JkI32x8 b) {
    return (JkI32x8){_mm256_max_epi32(a.v, b.v)};
}

JK_PUBLIC JkI32x8 jk_i32x8_abs(JkI32x8 x) {
    return (JkI32x8){_mm256_abs_epi32(x.v)};
}

JK_PUBLIC JkI32x8 jk_i32x8_and(JkI32x8 a, JkI32x8 b) {
    return (JkI32x8){_mm256_and_si256(a.v, b.v)};
}

JK_PUBLIC JkI32x8 jk_i32x8_or(JkI32x8 a, JkI32x8 b) {
    return (JkI32x8){_mm256_or_si256(a.v, b.v)};
}

// ~a & b
JK_PUBLIC JkI32x8 jk_i32x8_andnot(JkI32x8 a, JkI32x8 b) {
    return (JkI32x8){_mm256_andnot_si256(a.v, b.v)};
}

JK_PUBLIC JkI32x8 __jk_i32x8_shift_left(JkI32x8 x, int32_t bit_count) {
    return (JkI32x8){_mm256_slli_epi32(x.v, bit_count)};
}

JK_PUBLIC JkI32x8 __jk_i32x8_shift_right_zero_fill(JkI32x8 x, int32_t bit_count) {
    return (JkI32x8){_mm256_srli_epi32(x.v, bit_count)};
}

JK_PUBLIC JkI32x8 __jk_i32x8_shift_right_sign_fill(JkI32x8 x, int32_t bit_count) {
    return (JkI32x8){_mm256_srai_epi32(x.v, bit_count)};
}

JK_PUBLIC JkI32x8 jk_i32x8_equal(JkI32x8 a, JkI32x8 b) {
    return (JkI32x8){_mm256_cmpeq_epi32(a.v, b.v)};
}

JK_PUBLIC JkI32x8 jk_i32x8_less_than(JkI32x8 a, JkI32x8 b) {
    return (JkI32x8){_mm256_cmpgt_epi32(b.v, a.v)};
}

JK_PUBLIC JkI32x8 jk_i32x8_to_mask(JkI32x8 x) {
    return (JkI32x8){_mm256_srai_epi32(x.v, 31)};
}

JK_PUBLIC JkI32x8 jk_i32x8_blend(JkI32x8 false_value, JkI32x8 true_value, JkI32x8 mask) {
    return (JkI32x8){_mm256_blendv_epi8(false_value.v, true_value.v, mask.v)};
}

JK_PUBLIC b32 jk_i32x8_any(JkI32x8 x) {
    return !_mm256_testz_si256(x.v, x.v);
}

JK_PUBLIC b32 jk_i32x8_all(JkI32x8 x) {
    return _mm256_testc_si256(x.v, _mm256_set1_epi32(-1));
}

JK_PUBLIC JkI16x16 jk_i16x16_zero(void) {
    return (JkI16x16){_mm256_setzero_si256()};
}

JK_PUBLIC JkI16x16 jk_i16x16_splat(int16_t value) {
    return (JkI16x16){_mm256_set1_epi16(value)};
}

JK_PUBLIC JkI16x16 jk_i16x16_splat_halves(int16_t lo, int16_t hi) {
    return (JkI16x16){_mm256_set_epi16(
            hi, hi, hi, hi, hi, hi, hi, hi, lo, lo, lo, lo, lo, lo, lo, lo)};
}

JK_PUBLIC JkI16x16 jk_i16x16_splat_low(JkI16x16 x) {
    return (JkI16x16){_mm256_permute2x128_si256(x.v, x.v, 0x00)};
}

JK_PUBLIC JkI16x16 jk_i16x16_splat_high(JkI16x16 x) {
    return (JkI16x16){_mm256_permute2x128_si256(x.v, x.v, 0x11)};
}

JK_PUBLIC JkI16x16 jk_i16x16_zero_high(JkI16x16 x) {
    return (JkI16x16){_mm256_zextsi128_si256(_mm256_castsi256_si128(x.v))};
}

JK_PUBLIC JkI16x16 jk_i16x16_load(void *pointer) {
    return (JkI16x16){_mm256_loadu_si256(pointer)};
}

JK_PUBLIC void jk_i16x16_store(void *pointer, JkI16x16 x) {
    _mm256_storeu_si256(pointer, x.v);
}

JK_PUBLIC JkI16x16 jk_i16x16_add(JkI16x16 a, JkI16x16 b) {
    return (JkI16x16){_mm256_add_epi16(a.v, b.v)};
}

JK_PUBLIC JkI16x16 jk_i16x16_add_sat(JkI16x16 a, JkI16x16 b) {
    return (JkI16x16){_mm256_adds_epi16(a.v, b.v)};
}

JK_PUBLIC JkI16x16 jk_i16x16_sub(JkI16x16 a, JkI16x16 b) {
    return (JkI16x16){_mm256_sub_epi16(a.v, b.v)};
}

JK_PUBLIC JkI16x16 jk_i16x16_sub_sat(JkI16x16 a, JkI16x16 b) {
    return (JkI16x16){_mm256_subs_epi16(a.v, b.v)};
}

JK_PUBLIC JkI16x16 jk_i16x16_mul(JkI16x16 a, JkI16x16 b) {
    return (JkI16x16){_mm256_mullo_epi16(a.v, b.v)};
}

JK_PUBLIC JkI16x16 jk_i16x16_mul_q15(JkI16x16 a, JkI16x16 b) {
    return (JkI16x16){_mm256_mulhrs_epi16(a.v, b.v)};
}

JK_PUBLIC JkI16x16 jk_i16x16_min(JkI16x16 a, JkI16x16 b) {
    return (JkI16x16){_mm256_min_epi16(a.v, b.v)};
}

JK_PUBLIC JkI16x16 jk_i16x16_max(JkI16x16 a, JkI16x16 b) {
    return (JkI16x16){_mm256_max_epi16(a.v, b.v)};
}

JK_PUBLIC JkI16x16 jk_i16x16_abs(JkI16x16 x) {
    return (JkI16x16){_mm256_abs_epi16(x.v)};
}

JK_PUBLIC JkI16x16 jk_i16x16_and(JkI16x16 a, JkI16x16 b) {
    return (JkI16x16){_mm256_and_si256(a.v, b.v)};
}

JK_PUBLIC JkI16x16 jk_i16x16_or(JkI16x16 a, JkI16x16 b) {
    return (JkI16x16){_mm256_or_si256(a.v, b.v)};
}

// ~a & b
JK_PUBLIC JkI16x16 jk_i16x16_andnot(JkI16x16 a, JkI16x16 b) {
    return (JkI16x16){_mm256_andnot_si256(a.v, b.v)};
}

JK_PUBLIC JkI16x16 __jk_i16x16_shift_left(JkI16x16 x, int32_t bit_count) {
    return (JkI16x16){_mm256_slli_epi16(x.v, bit_count)};
}

JK_PUBLIC JkI16x16 __jk_i16x16_shift_right_zero_fill(JkI16x16 x, int32_t bit_count) {
    return (JkI16x16){_mm256_srli_epi16(x.v, bit_count)};
}

JK_PUBLIC JkI16x16 __jk_i16x16_shift_right_sign_fill(JkI16x16 x, int32_t bit_count) {
    return (JkI16x16){_mm256_srai_epi16(x.v, bit_count)};
}

JK_PUBLIC JkI16x16 jk_i16x16_equal(JkI16x16 a, JkI16x16 b) {
    return (JkI16x16){_mm256_cmpeq_epi16(a.v, b.v)};
}

JK_PUBLIC JkI16x16 jk_i16x16_less_than(JkI16x16 a, JkI16x16 b) {
    return (JkI16x16){_mm256_cmpgt_epi16(b.v, a.v)};
}

JK_PUBLIC JkI16x16 jk_i16x16_to_mask(JkI16x16 x) {
    return (JkI16x16){_mm256_srai_epi16(x.v, 15)};
}

JK_PUBLIC JkI16x16 jk_i16x16_blend(JkI16x16 false_value, JkI16x16 true_value, JkI16x16 mask) {
    return (JkI16x16){_mm256_blendv_epi8(false_value.v, true_value.v, mask.v)};
}

JK_PUBLIC b32 jk_i16x16_any(JkI16x16 x) {
    return !_mm256_testz_si256(x.v, x.v);
}

JK_PUBLIC b32 jk_i16x16_all(JkI16x16 x) {
    return _mm256_testc_si256(x.v, _mm256_set1_epi32(-1));
}

JK_PUBLIC JkI16x16 jk_i16x16_from_i32x8_sat(JkI32x8 lo, JkI32x8 hi) {
    __m256i packed = _mm256_packs_epi32(lo.v, hi.v);
    return (JkI16x16){_mm256_permute4x64_epi64(packed, 0xd8)};
}

JK_PUBLIC JkI32x8 jk_i32x8_from_i16x16_lo(JkI16x16 x) {
    return (JkI32x8){_mm256_cvtepi16_epi32(_mm256_castsi256_si128(x.v))};
}

JK_PUBLIC JkI32x8 jk_i32x8_from_i16x16_hi(JkI16x16 x) {
    return (JkI32x8){_mm256_cvtepi16_epi32(_mm256_extracti128_si256(x.v, 1))};
}

JK_PUBLIC JkI16x16 jk_i16x16_from_i32x8_reinterpret(JkI32x8 x) {
    return (JkI16x16){x.v};
}

JK_PUBLIC JkI32x8 jk_i32x8_from_i16x16_reinterpret(JkI16x16 x) {
    return (JkI32x8){x.v};
}

JK_PUBLIC JkF32x8 jk_f32x8_zero(void) {
    return (JkF32x8){_mm256_setzero_ps()};
}

JK_PUBLIC JkF32x8 jk_f32x8_splat(float value) {
    return (JkF32x8){_mm256_set1_ps(value)};
}

JK_PUBLIC JkF32x8 jk_f32x8_load(void *pointer) {
    return (JkF32x8){_mm256_loadu_ps(pointer)};
}

JK_PUBLIC void jk_f32x8_store(void *pointer, JkF32x8 x) {
    _mm256_storeu_ps(pointer, x.v);
}

// Truncates offset
JK_PUBLIC JkF32x8 jk_f32x8_gather(void *pointer, JkI32x8 offsets) {
    return (JkF32x8){_mm256_i32gather_ps(pointer, offsets.v, 4)};
}

JK_PUBLIC JkF32x8 jk_f32x8_add(JkF32x8 a, JkF32x8 b) {
    return (JkF32x8){_mm256_add_ps(a.v, b.v)};
}

JK_PUBLIC JkF32x8 jk_f32x8_sub(JkF32x8 a, JkF32x8 b) {
    return (JkF32x8){_mm256_sub_ps(a.v, b.v)};
}

JK_PUBLIC JkF32x8 jk_f32x8_mul(JkF32x8 a, JkF32x8 b) {
    return (JkF32x8){_mm256_mul_ps(a.v, b.v)};
}

JK_PUBLIC JkF32x8 jk_f32x8_div(JkF32x8 a, JkF32x8 b) {
    return (JkF32x8){_mm256_div_ps(a.v, b.v)};
}

JK_PUBLIC JkF32x8 jk_f32x8_reciprocal_approx(JkF32x8 x) {
    return (JkF32x8){_mm256_rcp_ps(x.v)};
}

JK_PUBLIC JkF32x8 jk_f32x8_floor(JkF32x8 x) {
    return (JkF32x8){_mm256_round_ps(x.v, _MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC)};
}

JK_PUBLIC JkF32x8 jk_f32x8_min(JkF32x8 a, JkF32x8 b) {
    return (JkF32x8){_mm256_min_ps(a.v, b.v)};
}

JK_PUBLIC JkF32x8 jk_f32x8_max(JkF32x8 a, JkF32x8 b) {
    return (JkF32x8){_mm256_max_ps(a.v, b.v)};
}

JK_PUBLIC JkF32x8 jk_f32x8_abs(JkF32x8 x) {
    return (JkF32x8){_mm256_andnot_ps(_mm256_set1_ps(-0.0f), x.v)};
}

JK_PUBLIC JkF32x8 jk_f32x8_and(JkF32x8 a, JkF32x8 b) {
    return (JkF32x8){_mm256_and_ps(a.v, b.v)};
}

JK_PUBLIC JkF32x8 jk_f32x8_or(JkF32x8 a, JkF32x8 b) {
    return (JkF32x8){_mm256_or_ps(a.v, b.v)};
}

// ~a & b
JK_PUBLIC JkF32x8 jk_f32x8_andnot(JkF32x8 a, JkF32x8 b) {
    return (JkF32x8){_mm256_andnot_ps(a.v, b.v)};
}

JK_PUBLIC JkF32x8 jk_f32x8_less_than(JkF32x8 a, JkF32x8 b) {
    return (JkF32x8){_mm256_cmp_ps(a.v, b.v, _CMP_LT_OQ)};
}

JK_PUBLIC JkF32x8 jk_f32x8_to_mask(JkF32x8 x) {
    return x;
}

JK_PUBLIC JkF32x8 jk_f32x8_blend(JkF32x8 false_value, JkF32x8 true_value, JkF32x8 mask) {
    return (JkF32x8){_mm256_blendv_ps(false_value.v, true_value.v, mask.v)};
}

JK_PUBLIC b32 jk_f32x8_any(JkF32x8 x) {
    return !_mm256_testz_ps(x.v, x.v);
}

JK_PUBLIC b32 jk_f32x8_all(JkF32x8 x) {
    return _mm256_testc_ps(x.v, _mm256_castsi256_ps(_mm256_set1_epi32(-1)));
}

JK_PUBLIC JkF32x8 jk_f32x8_from_i32x8(JkI32x8 x) {
    return (JkF32x8){_mm256_cvtepi32_ps(x.v)};
}

JK_PUBLIC JkF32x8 jk_f32x8_from_i32x8_reinterpret(JkI32x8 x) {
    return (JkF32x8){_mm256_castsi256_ps(x.v)};
}

JK_PUBLIC JkI32x8 jk_i32x8_from_f32x8_reinterpret(JkF32x8 x) {
    return (JkI32x8){_mm256_castps_si256(x.v)};
}

JK_PUBLIC JkI32x8 jk_i32x8_from_f32x8_truncate(JkF32x8 x) {
    return (JkI32x8){_mm256_cvttps_epi32(x.v)};
}

JK_PUBLIC double jk_f64_fma(double a, double b, double c) {
    return _mm_cvtsd_f64(_mm_fmadd_sd(_mm_set_sd(a), _mm_set_sd(b), _mm_set_sd(c)));
}

JK_PUBLIC double jk_f64_sqrt(double x) {
    return _mm_cvtsd_f64(_mm_sqrt_sd(_mm_setzero_pd(), _mm_set_sd(x)));
}

#if defined(_MSC_VER) && !defined(__clang__)

JK_PUBLIC uint64_t jk_cpu_timer_get(void) {
    return __rdtsc();
}

#elif defined(__GNUC__) || defined(__clang__)

JK_PUBLIC uint64_t jk_cpu_timer_get(void) {
    return __builtin_ia32_rdtsc();
}

#endif

#elif __arm64__

JK_PUBLIC uint64_t jk_cpu_timer_get(void) {
    uint64_t timebase;
    __asm__ volatile("mrs %0, CNTPCT_EL0" : "=r"(timebase));
    return timebase;
}

JK_PUBLIC JkI32x8 jk_i32x8_zero(void) {
    return (int32x4x2_t){vdupq_n_s32(0), vdupq_n_s32(0)};
}

JK_PUBLIC JkI32x8 jk_i32x8_splat(int32_t value) {
    return (int32x4x2_t){vdupq_n_s32(value), vdupq_n_s32(value)};
}

JK_PUBLIC JkI32x8 jk_i32x8_load(void *pointer) {
    return vld1q_s32_x2(pointer);
}

JK_PUBLIC void jk_i32x8_store(void *pointer, JkI32x8 x) {
    vst1q_s32_x2(pointer, x);
}

JK_PUBLIC JkI32x8 jk_i32x8_add(JkI32x8 a, JkI32x8 b) {
    return (int32x4x2_t){vaddq_s32(a.val[0], b.val[0]), vaddq_s32(a.val[1], b.val[1])};
}

JK_PUBLIC JkI32x8 jk_i32x8_sub(JkI32x8 a, JkI32x8 b) {
    return (int32x4x2_t){vsubq_s32(a.val[0], b.val[0]), vsubq_s32(a.val[1], b.val[1])};
}

JK_PUBLIC JkI32x8 jk_i32x8_mul(JkI32x8 a, JkI32x8 b) {
    return (int32x4x2_t){vmulq_s32(a.val[0], b.val[0]), vmulq_s32(a.val[1], b.val[1])};
}

JK_PUBLIC JkI32x8 jk_i32x8_min(JkI32x8 a, JkI32x8 b) {
    return (int32x4x2_t){vminq_s32(a.val[0], b.val[0]), vminq_s32(a.val[1], b.val[1])};
}

JK_PUBLIC JkI32x8 jk_i32x8_max(JkI32x8 a, JkI32x8 b) {
    return (int32x4x2_t){vmaxq_s32(a.val[0], b.val[0]), vmaxq_s32(a.val[1], b.val[1])};
}

JK_PUBLIC JkI32x8 jk_i32x8_abs(JkI32x8 x) {
    return (int32x4x2_t){vabsq_s32(x.val[0]), vabsq_s32(x.val[1])};
}

JK_PUBLIC JkI32x8 jk_i32x8_and(JkI32x8 a, JkI32x8 b) {
    return (int32x4x2_t){vandq_s32(a.val[0], b.val[0]), vandq_s32(a.val[1], b.val[1])};
}

JK_PUBLIC JkI32x8 jk_i32x8_or(JkI32x8 a, JkI32x8 b) {
    return (int32x4x2_t){vorrq_s32(a.val[0], b.val[0]), vorrq_s32(a.val[1], b.val[1])};
}

// ~a & b
JK_PUBLIC JkI32x8 jk_i32x8_andnot(JkI32x8 a, JkI32x8 b) {
    return (int32x4x2_t){vbicq_s32(b.val[0], a.val[0]), vbicq_s32(b.val[1], a.val[1])};
}

JK_PUBLIC JkI32x8 jk_i32x8_equal(JkI32x8 a, JkI32x8 b) {
    return (int32x4x2_t){
        vreinterpretq_s32_u32(vceqq_s32(a.val[0], b.val[0])),
        vreinterpretq_s32_u32(vceqq_s32(a.val[1], b.val[1])),
    };
}

JK_PUBLIC JkI32x8 jk_i32x8_less_than(JkI32x8 a, JkI32x8 b) {
    return (int32x4x2_t){
        vreinterpretq_s32_u32(vcltq_s32(a.val[0], b.val[0])),
        vreinterpretq_s32_u32(vcltq_s32(a.val[1], b.val[1])),
    };
}

JK_PUBLIC JkI32x8 jk_i32x8_to_mask(JkI32x8 x) {
    return JK_I32X8_SHIFT_RIGHT_SIGN_FILL(x, 31);
}

JK_PUBLIC JkI32x8 jk_i32x8_blend(JkI32x8 false_value, JkI32x8 true_value, JkI32x8 mask) {
    return (int32x4x2_t){
        vbslq_s32(vreinterpretq_u32_s32(mask.val[0]), true_value.val[0], false_value.val[0]),
        vbslq_s32(vreinterpretq_u32_s32(mask.val[1]), true_value.val[1], false_value.val[1]),
    };
}

JK_PUBLIC b32 jk_i32x8_any(JkI32x8 x) {
    return vmaxvq_u32(vreinterpretq_u32_s32(x.val[0]))
            | vmaxvq_u32(vreinterpretq_u32_s32(x.val[1]));
}

JK_PUBLIC b32 jk_i32x8_all(JkI32x8 x) {
    return vminvq_u32(vreinterpretq_u32_s32(x.val[0]))
            && vminvq_u32(vreinterpretq_u32_s32(x.val[1]));
}

JK_PUBLIC JkI16x16 jk_i16x16_zero(void) {
    return (int16x8x2_t){vdupq_n_s16(0), vdupq_n_s16(0)};
}

JK_PUBLIC JkI16x16 jk_i16x16_splat(int16_t value) {
    return (int16x8x2_t){vdupq_n_s16(value), vdupq_n_s16(value)};
}

JK_PUBLIC JkI16x16 jk_i16x16_splat_halves(int16_t lo, int16_t hi) {
    return (int16x8x2_t){vdupq_n_s16(lo), vdupq_n_s16(hi)};
}

JK_PUBLIC JkI16x16 jk_i16x16_splat_low(JkI16x16 x) {
    return (int16x8x2_t){x.val[0], x.val[0]};
}

JK_PUBLIC JkI16x16 jk_i16x16_splat_high(JkI16x16 x) {
    return (int16x8x2_t){x.val[1], x.val[1]};
}

JK_PUBLIC JkI16x16 jk_i16x16_zero_high(JkI16x16 x) {
    return (int16x8x2_t){x.val[0], vdupq_n_s16(0)};
}

JK_PUBLIC JkI16x16 jk_i16x16_load(void *pointer) {
    return vld1q_s16_x2(pointer);
}

JK_PUBLIC void jk_i16x16_store(void *pointer, JkI16x16 x) {
    vst1q_s16_x2(pointer, x);
}

JK_PUBLIC JkI16x16 jk_i16x16_add(JkI16x16 a, JkI16x16 b) {
    return (int16x8x2_t){vaddq_s16(a.val[0], b.val[0]), vaddq_s16(a.val[1], b.val[1])};
}

JK_PUBLIC JkI16x16 jk_i16x16_add_sat(JkI16x16 a, JkI16x16 b) {
    return (int16x8x2_t){vqaddq_s16(a.val[0], b.val[0]), vqaddq_s16(a.val[1], b.val[1])};
}

JK_PUBLIC JkI16x16 jk_i16x16_sub(JkI16x16 a, JkI16x16 b) {
    return (int16x8x2_t){vsubq_s16(a.val[0], b.val[0]), vsubq_s16(a.val[1], b.val[1])};
}

JK_PUBLIC JkI16x16 jk_i16x16_sub_sat(JkI16x16 a, JkI16x16 b) {
    return (int16x8x2_t){vqsubq_s16(a.val[0], b.val[0]), vqsubq_s16(a.val[1], b.val[1])};
}

JK_PUBLIC JkI16x16 jk_i16x16_mul(JkI16x16 a, JkI16x16 b) {
    return (int16x8x2_t){vmulq_s16(a.val[0], b.val[0]), vmulq_s16(a.val[1], b.val[1])};
}

JK_PUBLIC JkI16x16 jk_i16x16_mul_q15(JkI16x16 a, JkI16x16 b) {
    return (int16x8x2_t){vqrdmulhq_s16(a.val[0], b.val[0]), vqrdmulhq_s16(a.val[1], b.val[1])};
}

JK_PUBLIC JkI16x16 jk_i16x16_min(JkI16x16 a, JkI16x16 b) {
    return (int16x8x2_t){vminq_s16(a.val[0], b.val[0]), vminq_s16(a.val[1], b.val[1])};
}

JK_PUBLIC JkI16x16 jk_i16x16_max(JkI16x16 a, JkI16x16 b) {
    return (int16x8x2_t){vmaxq_s16(a.val[0], b.val[0]), vmaxq_s16(a.val[1], b.val[1])};
}

JK_PUBLIC JkI16x16 jk_i16x16_abs(JkI16x16 x) {
    return (int16x8x2_t){vabsq_s16(x.val[0]), vabsq_s16(x.val[1])};
}

JK_PUBLIC JkI16x16 jk_i16x16_and(JkI16x16 a, JkI16x16 b) {
    return (int16x8x2_t){vandq_s16(a.val[0], b.val[0]), vandq_s16(a.val[1], b.val[1])};
}

JK_PUBLIC JkI16x16 jk_i16x16_or(JkI16x16 a, JkI16x16 b) {
    return (int16x8x2_t){vorrq_s16(a.val[0], b.val[0]), vorrq_s16(a.val[1], b.val[1])};
}

// ~a & b
JK_PUBLIC JkI16x16 jk_i16x16_andnot(JkI16x16 a, JkI16x16 b) {
    return (int16x8x2_t){vbicq_s16(b.val[0], a.val[0]), vbicq_s16(b.val[1], a.val[1])};
}

JK_PUBLIC JkI16x16 jk_i16x16_equal(JkI16x16 a, JkI16x16 b) {
    return (int16x8x2_t){
        vreinterpretq_s16_u16(vceqq_s16(a.val[0], b.val[0])),
        vreinterpretq_s16_u16(vceqq_s16(a.val[1], b.val[1])),
    };
}

JK_PUBLIC JkI16x16 jk_i16x16_less_than(JkI16x16 a, JkI16x16 b) {
    return (int16x8x2_t){
        vreinterpretq_s16_u16(vcltq_s16(a.val[0], b.val[0])),
        vreinterpretq_s16_u16(vcltq_s16(a.val[1], b.val[1])),
    };
}

JK_PUBLIC JkI16x16 jk_i16x16_to_mask(JkI16x16 x) {
    return JK_I16X16_SHIFT_RIGHT_SIGN_FILL(x, 15);
}

JK_PUBLIC JkI16x16 jk_i16x16_blend(JkI16x16 false_value, JkI16x16 true_value, JkI16x16 mask) {
    return (int16x8x2_t){
        vbslq_s16(vreinterpretq_u16_s16(mask.val[0]), true_value.val[0], false_value.val[0]),
        vbslq_s16(vreinterpretq_u16_s16(mask.val[1]), true_value.val[1], false_value.val[1]),
    };
}

JK_PUBLIC b32 jk_i16x16_any(JkI16x16 x) {
    return vmaxvq_u16(vreinterpretq_u16_s16(x.val[0]))
            | vmaxvq_u16(vreinterpretq_u16_s16(x.val[1]));
}

JK_PUBLIC b32 jk_i16x16_all(JkI16x16 x) {
    return vminvq_u16(vreinterpretq_u16_s16(x.val[0]))
            && vminvq_u16(vreinterpretq_u16_s16(x.val[1]));
}

JK_PUBLIC JkI16x16 jk_i16x16_from_i32x8_sat(JkI32x8 lo, JkI32x8 hi) {
    int16x8_t lo16 = vcombine_s16(vqmovn_s32(lo.val[0]), vqmovn_s32(lo.val[1]));
    int16x8_t hi16 = vcombine_s16(vqmovn_s32(hi.val[0]), vqmovn_s32(hi.val[1]));
    return (int16x8x2_t){lo16, hi16};
}

JK_PUBLIC JkI32x8 jk_i32x8_from_i16x16_lo(JkI16x16 x) {
    return (int32x4x2_t){vmovl_s16(vget_low_s16(x.val[0])), vmovl_high_s16(x.val[0])};
}

JK_PUBLIC JkI32x8 jk_i32x8_from_i16x16_hi(JkI16x16 x) {
    return (int32x4x2_t){vmovl_s16(vget_low_s16(x.val[1])), vmovl_high_s16(x.val[1])};
}

JK_PUBLIC JkI16x16 jk_i16x16_from_i32x8_reinterpret(JkI32x8 x) {
    return (int16x8x2_t){vreinterpretq_s16_s32(x.val[0]), vreinterpretq_s16_s32(x.val[1])};
}

JK_PUBLIC JkI32x8 jk_i32x8_from_i16x16_reinterpret(JkI16x16 x) {
    return (int32x4x2_t){vreinterpretq_s32_s16(x.val[0]), vreinterpretq_s32_s16(x.val[1])};
}

JK_PUBLIC JkF32x8 jk_f32x8_zero(void) {
    return (float32x4x2_t){vdupq_n_f32(0), vdupq_n_f32(0)};
}

JK_PUBLIC JkF32x8 jk_f32x8_splat(float value) {
    return (float32x4x2_t){vdupq_n_f32(value), vdupq_n_f32(value)};
}

JK_PUBLIC JkF32x8 jk_f32x8_load(void *pointer) {
    return vld1q_f32_x2(pointer);
}

JK_PUBLIC void jk_f32x8_store(void *pointer, JkF32x8 x) {
    vst1q_f32_x2(pointer, x);
}

// Truncates offset
JK_PUBLIC JkF32x8 jk_f32x8_gather(void *pointer, JkI32x8 offsets) {
    float *ptr = pointer;
    float32x4x2_t r;

    r.val[0] = vld1q_lane_f32(ptr + vgetq_lane_s32(offsets.val[0], 0), r.val[0], 0);
    r.val[0] = vld1q_lane_f32(ptr + vgetq_lane_s32(offsets.val[0], 1), r.val[0], 1);
    r.val[0] = vld1q_lane_f32(ptr + vgetq_lane_s32(offsets.val[0], 2), r.val[0], 2);
    r.val[0] = vld1q_lane_f32(ptr + vgetq_lane_s32(offsets.val[0], 3), r.val[0], 3);

    r.val[1] = vld1q_lane_f32(ptr + vgetq_lane_s32(offsets.val[1], 0), r.val[1], 0);
    r.val[1] = vld1q_lane_f32(ptr + vgetq_lane_s32(offsets.val[1], 1), r.val[1], 1);
    r.val[1] = vld1q_lane_f32(ptr + vgetq_lane_s32(offsets.val[1], 2), r.val[1], 2);
    r.val[1] = vld1q_lane_f32(ptr + vgetq_lane_s32(offsets.val[1], 3), r.val[1], 3);

    return r;
}

JK_PUBLIC JkF32x8 jk_f32x8_add(JkF32x8 a, JkF32x8 b) {
    return (float32x4x2_t){vaddq_f32(a.val[0], b.val[0]), vaddq_f32(a.val[1], b.val[1])};
}

JK_PUBLIC JkF32x8 jk_f32x8_sub(JkF32x8 a, JkF32x8 b) {
    return (float32x4x2_t){vsubq_f32(a.val[0], b.val[0]), vsubq_f32(a.val[1], b.val[1])};
}

JK_PUBLIC JkF32x8 jk_f32x8_mul(JkF32x8 a, JkF32x8 b) {
    return (float32x4x2_t){vmulq_f32(a.val[0], b.val[0]), vmulq_f32(a.val[1], b.val[1])};
}

JK_PUBLIC JkF32x8 jk_f32x8_div(JkF32x8 a, JkF32x8 b) {
    return (float32x4x2_t){vdivq_f32(a.val[0], b.val[0]), vdivq_f32(a.val[1], b.val[1])};
}

JK_PUBLIC JkF32x8 jk_f32x8_reciprocal_approx(JkF32x8 x) {
    return (float32x4x2_t){vrecpeq_f32(x.val[0]), vrecpeq_f32(x.val[1])};
}

JK_PUBLIC JkF32x8 jk_f32x8_floor(JkF32x8 x) {
    return (float32x4x2_t){vrndmq_f32(x.val[0]), vrndmq_f32(x.val[1])};
}

JK_PUBLIC JkF32x8 jk_f32x8_min(JkF32x8 a, JkF32x8 b) {
    return (float32x4x2_t){vminnmq_f32(a.val[0], b.val[0]), vminnmq_f32(a.val[1], b.val[1])};
}

JK_PUBLIC JkF32x8 jk_f32x8_max(JkF32x8 a, JkF32x8 b) {
    return (float32x4x2_t){vmaxnmq_f32(a.val[0], b.val[0]), vmaxnmq_f32(a.val[1], b.val[1])};
}

JK_PUBLIC JkF32x8 jk_f32x8_abs(JkF32x8 x) {
    return (float32x4x2_t){vabsq_f32(x.val[0]), vabsq_f32(x.val[1])};
}

JK_PUBLIC JkF32x8 jk_f32x8_and(JkF32x8 a, JkF32x8 b) {
    return jk_f32x8_from_i32x8_reinterpret(
            jk_i32x8_and(jk_i32x8_from_f32x8_reinterpret(a), jk_i32x8_from_f32x8_reinterpret(b)));
}

JK_PUBLIC JkF32x8 jk_f32x8_or(JkF32x8 a, JkF32x8 b) {
    return jk_f32x8_from_i32x8_reinterpret(
            jk_i32x8_or(jk_i32x8_from_f32x8_reinterpret(a), jk_i32x8_from_f32x8_reinterpret(b)));
}

// ~a & b
JK_PUBLIC JkF32x8 jk_f32x8_andnot(JkF32x8 a, JkF32x8 b) {
    return jk_f32x8_from_i32x8_reinterpret(
            jk_i32x8_andnot(jk_i32x8_from_f32x8_reinterpret(a), jk_i32x8_from_f32x8_reinterpret(b)));
}

JK_PUBLIC JkF32x8 jk_f32x8_less_than(JkF32x8 a, JkF32x8 b) {
    return (float32x4x2_t){
        vreinterpretq_f32_u32(vcltq_f32(a.val[0], b.val[0])),
        vreinterpretq_f32_u32(vcltq_f32(a.val[1], b.val[1])),
    };
}

JK_PUBLIC JkF32x8 jk_f32x8_to_mask(JkF32x8 x) {
    return jk_f32x8_from_i32x8_reinterpret(
            JK_I32X8_SHIFT_RIGHT_SIGN_FILL(jk_i32x8_from_f32x8_reinterpret(x), 31));
}

JK_PUBLIC JkF32x8 jk_f32x8_blend(JkF32x8 false_value, JkF32x8 true_value, JkF32x8 mask) {
    return (float32x4x2_t){
        vbslq_f32(vreinterpretq_u32_f32(mask.val[0]), true_value.val[0], false_value.val[0]),
        vbslq_f32(vreinterpretq_u32_f32(mask.val[1]), true_value.val[1], false_value.val[1]),
    };
}

JK_PUBLIC b32 jk_f32x8_any(JkF32x8 x) {
    return vmaxvq_u32(vreinterpretq_u32_f32(x.val[0]))
            | vmaxvq_u32(vreinterpretq_u32_f32(x.val[1]));
}

JK_PUBLIC b32 jk_f32x8_all(JkF32x8 x) {
    return vminvq_u32(vreinterpretq_u32_f32(x.val[0]))
            && vminvq_u32(vreinterpretq_u32_f32(x.val[1]));
}

JK_PUBLIC JkF32x8 jk_f32x8_from_i32x8(JkI32x8 x) {
    return (float32x4x2_t){vcvtq_f32_s32(x.val[0]), vcvtq_f32_s32(x.val[1])};
}

JK_PUBLIC JkF32x8 jk_f32x8_from_i32x8_reinterpret(JkI32x8 x) {
    return (float32x4x2_t){vreinterpretq_f32_s32(x.val[0]), vreinterpretq_f32_s32(x.val[1])};
}

JK_PUBLIC JkI32x8 jk_i32x8_from_f32x8_reinterpret(JkF32x8 x) {
    return (int32x4x2_t){vreinterpretq_s32_f32(x.val[0]), vreinterpretq_s32_f32(x.val[1])};
}

JK_PUBLIC JkI32x8 jk_i32x8_from_f32x8_truncate(JkF32x8 x) {
    return (JkI32x8){vcvtq_s32_f32(x.val[0]), vcvtq_s32_f32(x.val[1])};
}

#endif

// ---- ISA-specific implementations end ---------------------------------------

// ---- Context begin ----------------------------------------------------------

JK_GLOBAL_DEFINE JK_READONLY JkContext jk_context_nil;

JK_GLOBAL_DEFINE JK_THREAD_LOCAL JkContext *jk_context = (JkContext *)&jk_context_nil;

// ---- Context end ------------------------------------------------------------

// ---- Thread management begin ------------------------------------------------

JK_PUBLIC void jk_channel_sync(void) {
    if (jk_context->barrier_wait && jk_context->channel.barrier) {
        jk_context->barrier_wait(jk_context->channel.barrier);
    }
}

JkChannelNarrowState jk_channel_narrow_helper(int64_t channel_index) {
    JkChannelNarrowState state = {
        .run = channel_index == jk_context->channel.index,
        .restore = jk_context->channel,
    };
    if (state.run) {
        jk_context->channel.index = 0;
        jk_context->channel.count = 1;
        jk_context->channel.barrier = 0;
    }
    return state;
}

// ---- Thread management end --------------------------------------------------

// ---- Buffer begin -----------------------------------------------------------

JK_PUBLIC void jk_buffer_zero(JkBuffer buffer) {
    jk_memset(buffer.data, 0, buffer.size);
}

JK_PUBLIC JkBuffer jk_buffer_copy(JkArena *arena, JkBuffer buffer) {
    JkBuffer result = {.size = buffer.size, .data = jk_arena_push(arena, buffer.size)};
    jk_memcpy(result.data, buffer.data, buffer.size);
    return result;
}

JK_PUBLIC void jk_buffer_reverse(JkBuffer buffer) {
    for (int64_t i = 0; i < buffer.size / 2; i++) {
        JK_SWAP(buffer.data[i], buffer.data[buffer.size - 1 - i], uint8_t);
    }
}

JK_PUBLIC JkBuffer jk_buffer_alloc(JkArena *arena, int64_t size) {
    return (JkBuffer){.size = size, .data = jk_arena_push(arena, size)};
}

JK_PUBLIC JkBuffer jk_buffer_alloc_zero(JkArena *arena, int64_t size) {
    return (JkBuffer){.size = size, .data = jk_arena_push_zero(arena, size)};
}

JK_PUBLIC int64_t jk_strlen(char *string) {
    char *pointer = string;
    while (*pointer) {
        pointer++;
    }
    return pointer - string;
}

JK_PUBLIC JkBuffer jk_buffer_from_null_terminated(char *string) {
    if (string) {
        return (JkBuffer){.size = jk_strlen(string), .data = (uint8_t *)string};
    } else {
        return (JkBuffer){0};
    }
}

JK_PUBLIC char *jk_null_terminated_from_buffer(JkArena *arena, JkBuffer buffer) {
    char *result = jk_arena_push(arena, buffer.size + 1);
    if (result) {
        result[buffer.size] = '\0';
        jk_memcpy(result, buffer.data, buffer.size);
    }
    return result;
}

JK_PUBLIC JkBuffer jk_buffer_from_arena(JkArena *arena) {
    return (JkBuffer){.size = arena->pos, .data = arena->memory.data};
}

JK_PUBLIC int32_t jk_buffer_character_get(JkBuffer buffer, int64_t pos) {
    return (0 <= pos && pos < buffer.size) ? buffer.data[pos] : JK_OOB;
}

JK_PUBLIC int32_t jk_buffer_character_next(JkBuffer buffer, int64_t *pos) {
    int32_t c = jk_buffer_character_get(buffer, *pos);
    (*pos)++;
    return c;
}

JK_PUBLIC void jk_buffer_skip_whitespace(JkBuffer buffer, int64_t *cursor) {
    while (jk_is_space(jk_buffer_character_get(buffer, *cursor))) {
        *cursor += 1;
    }
}

JK_PUBLIC b32 jk_is_space_exclude_newlines(int32_t c) {
    switch (c) {
    case ' ':
    case '\t':
    case '\v':
    case '\f':
        return 1;
    default:
        return 0;
    }
}

JK_PUBLIC int32_t jk_buffer_token_character_next(JkBuffer buffer, int64_t *pos) {
    int32_t c;
    do {
        c = jk_buffer_character_next(buffer, pos);
    } while (jk_is_space_exclude_newlines(c));
    return c;
}

JK_PUBLIC uint32_t jk_buffer_bits_peek(JkBuffer buffer, int64_t bit_cursor, int64_t bit_count) {
    JK_DEBUG_ASSERT(0 <= bit_count && bit_count <= 32);
    uint64_t result = 0;

    int64_t byte_index = JK_FLOOR_DIV(bit_cursor, 8);
    int64_t bit_index = JK_MOD(bit_cursor, 8);

    for (int64_t i = 0; i < 8; i++) {
        result >>= 8;
        if (0 <= byte_index && byte_index < buffer.size) {
            result |= (uint64_t)buffer.data[byte_index] << 56;
        }
        byte_index++;
    }

    return (uint32_t)((result >> bit_index) & ((1llu << bit_count) - 1));
}

JK_PUBLIC uint32_t jk_buffer_bits_read(JkBuffer buffer, int64_t *bit_cursor, int64_t bit_count) {
    uint32_t result = jk_buffer_bits_peek(buffer, *bit_cursor, bit_count);
    *bit_cursor += bit_count;
    return result;
}

JK_PUBLIC JkBuffer jk_buffer_null_terminated_next(JkBuffer buffer, int64_t *pos) {
    JkBuffer result = {0};
    if (0 <= *pos && *pos < buffer.size) {
        result.data = buffer.data + *pos;
        while (*pos < buffer.size && buffer.data[*pos]) {
            (*pos)++;
        }
        result.size = (buffer.data + *pos) - result.data;
        (*pos)++;
    }
    return result;
}

JK_PUBLIC b32 jk_string_equal(JkBuffer a, JkBuffer b) {
    if (a.size != b.size) {
        return 0;
    }

    for (int64_t i = 0; i < a.size; i++) {
        if (a.data[i] != b.data[i]) {
            return 0;
        }
    }

    return 1;
}

JK_PUBLIC int32_t jk_buffer_compare(JkBuffer a, JkBuffer b) {
    for (int64_t pos = 0; 1; pos++) {
        int32_t a_char = jk_buffer_character_get(a, pos);
        int32_t b_char = jk_buffer_character_get(b, pos);
        if (a_char < b_char) {
            return -1;
        } else if (a_char > b_char) {
            return 1;
        } else if (a_char == JK_OOB && b_char == JK_OOB) {
            return 0;
        }
    }
}

JK_PUBLIC uint64_t jk_buffer_hash(JkBuffer buffer) {
    uint64_t result = 0;
    int64_t i = 0;
    while (i < buffer.size) {
        JkConversionUnion bits = {0};
        int64_t byte_index = 0;
        while (byte_index < 8 && i < buffer.size) {
            bits.uint8_v[byte_index++] = buffer.data[i++];
        }
        result ^= jk_hash_uint64(bits.uint64_v);
    }
    return result;
}

JK_PUBLIC b32 jk_is_space(int32_t c) {
    return c == ' ' || ('\t' <= c && c <= '\r');
}

JK_PUBLIC b32 jk_char_is_digit(int32_t c) {
    return '0' <= c && c <= '9';
}

JK_PUBLIC b32 jk_char_is_hex_digit(int32_t c) {
    c = jk_char_to_lower(c);
    return jk_char_is_digit(c) || ('a' <= c && c <= 'f');
}

JK_PUBLIC uint8_t jk_char_hex_value(int32_t c) {
    c = jk_char_to_lower(c);
    if ('a' <= c && c <= 'f') {
        return 10 + (c - 'a');
    } else {
        return c - '0';
    }
}

JK_PUBLIC int32_t jk_char_to_lower(int32_t c) {
    if ('A' <= c && c <= 'Z') {
        return c + ('a' - 'A');
    } else {
        return c;
    }
}

JK_PUBLIC b32 jk_string_contains_whitespace(JkBuffer string) {
    for (int64_t i = 0; i < string.size; i++) {
        if (jk_is_space(string.data[i])) {
            return 1;
        }
    }
    return 0;
}

// Returns the index where the search_string appears in the text if found, or -1 if not found
JK_PUBLIC int64_t jk_string_find(JkBuffer text, JkBuffer search_string) {
    for (int64_t i = 0; i <= (int64_t)text.size - (int64_t)search_string.size; i++) {
        b32 match = 1;
        for (int64_t j = 0; j < (int64_t)search_string.size; j++) {
            JK_DEBUG_ASSERT(i + j < (int64_t)text.size);
            JK_DEBUG_ASSERT(j < (int64_t)search_string.size);
            if (text.data[i + j] != search_string.data[j]) {
                match = 0;
                break;
            }
        }
        if (match) {
            return i;
        }
    }

    return -1;
}

JK_PUBLIC JkBuffer jk_string_from_int(JkArena *arena, int64_t value) {
    JkBuffer result;
    result.data = jk_arena_pointer_current(arena);

    b32 negative = value < 0;
    value = JK_ABS(value);
    do {
        uint8_t digit = value % 10;
        uint8_t *c = jk_arena_push(arena, 1);
        if (c) {
            *c = '0' + digit;
        } else {
            return (JkBuffer){0};
        }
        value /= 10;
    } while (value);

    if (negative) {
        uint8_t *c = jk_arena_push(arena, 1);
        if (c) {
            *c = '-';
        } else {
            return (JkBuffer){0};
        }
    }

    result.size = (uint8_t *)jk_arena_pointer_current(arena) - result.data;

    jk_buffer_reverse(result);

    return result;
}

JK_PUBLIC JkBuffer jk_string_from_unsigned(JkArena *arena, uint64_t value, int64_t min_width) {
    JkBuffer result;
    result.data = jk_arena_pointer_current(arena);

    int16_t width_remaining = min_width;
    do {
        uint8_t digit = value % 10;
        uint8_t *c = jk_arena_push(arena, 1);
        if (c) {
            *c = '0' + digit;
        } else {
            return (JkBuffer){0};
        }
        value /= 10;
        width_remaining--;
    } while (0 < width_remaining || value);

    result.size = (uint8_t *)jk_arena_pointer_current(arena) - result.data;

    jk_buffer_reverse(result);

    return result;
}

JK_GLOBAL_DEFINE JK_READONLY uint8_t jk_hex_char[16] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};

JK_PUBLIC JkBuffer jk_string_from_hex(JkArena *arena, uint64_t value, int16_t min_width) {
    JkBuffer result;
    result.data = jk_arena_pointer_current(arena);

    int16_t width_remaining = min_width;
    do {
        uint8_t *c = jk_arena_push(arena, 1);
        if (c) {
            *c = jk_hex_char[value & 0xf];
        } else {
            return (JkBuffer){0};
        }
        value >>= 4;
        width_remaining--;
    } while (0 < width_remaining || value);

    result.size = (uint8_t *)jk_arena_pointer_current(arena) - result.data;

    jk_buffer_reverse(result);

    return result;
}

JK_PUBLIC JkBuffer jk_string_from_binary(JkArena *arena, uint64_t value, int16_t min_width) {
    JkBuffer result;
    result.data = jk_arena_pointer_current(arena);

    int16_t width_remaining = min_width;
    do {
        uint8_t *c = jk_arena_push(arena, 1);
        if (c) {
            *c = '0' + (value & 1);
        } else {
            return (JkBuffer){0};
        }
        value >>= 1;
        width_remaining--;
    } while (0 < width_remaining || value);

    result.size = (uint8_t *)jk_arena_pointer_current(arena) - result.data;

    jk_buffer_reverse(result);

    return result;
}

JK_PUBLIC JkBuffer jk_string_from_f64(JkArena *arena, double value, int64_t decimal_places) {
    JK_DEBUG_ASSERT(0 <= decimal_places && decimal_places <= 8);
    JkFloatUnpacked unpacked = jk_f64_unpack(value);
    if (unpacked.exponent == JK_FLOAT_EXPONENT_SPECIAL) {
        if (unpacked.significand) {
            return jk_buffer_copy(arena, unpacked.sign ? JKS("-nan") : JKS("nan"));
        } else {
            return jk_buffer_copy(arena, unpacked.sign ? JKS("-inf") : JKS("inf"));
        }
    } else {
        int32_t int_shift = JK_MAX(-64, unpacked.exponent);
        if ((int32_t)jk_count_leading_zeros(unpacked.significand) < int_shift) {
            return jk_buffer_copy(arena, unpacked.sign ? JKS("-unprintable") : JKS("unprintable"));
        } else {
            uint64_t integer = jk_signed_shift(unpacked.significand, int_shift);
            JkBuffer sign = unpacked.sign ? JKS("-") : JKS("");
            int32_t frac_shift = JK_CLAMP(unpacked.exponent + 34, -64, 64);
            uint64_t binary_fraction =
                    jk_signed_shift(unpacked.significand, frac_shift) & 0x3ffffffffllu;
            uint64_t decimal_fraction =
                    (binary_fraction * 1000000000llu + 0x200000000llu) / 0x400000000llu;

            if (decimal_places) {
                uint64_t divisor = 10;
                for (int64_t i = 0; i < 8 - decimal_places; i++) {
                    divisor *= 10;
                }
                uint64_t one = 10;
                for (int64_t i = 0; i < decimal_places - 1; i++) {
                    one *= 10;
                }

                uint64_t rounded_fraction = (decimal_fraction + divisor / 2) / divisor;
                if (one <= rounded_fraction) {
                    rounded_fraction -= one;
                    integer += 1;
                }

                return JK_FORMAT(arena,
                        jkfs(sign),
                        jkfu(integer),
                        jkfn("."),
                        jkfuw(rounded_fraction, decimal_places));
            } else {
                if (500000000llu <= decimal_fraction) {
                    integer++;
                }
                return JK_FORMAT(arena, jkfs(sign), jkfu(integer));
            }
        }
    }
}

JK_PUBLIC JkFormatItem jkfc(uint8_t character) {
    return (JkFormatItem){
        .type = JK_FORMAT_ITEM_CHARACTER,
        .unsigned_value = character,
    };
}

// Include a null terminated string in JK_FORMAT
JK_PUBLIC JkFormatItem jkfn(char *null_terminated) {
    return (JkFormatItem){
        .type = JK_FORMAT_ITEM_NULL_TERMINATED,
        .null_terminated = null_terminated,
    };
}

// Include a JkBuffer in JK_FORMAT
JK_PUBLIC JkFormatItem jkfs(JkBuffer string) {
    return (JkFormatItem){.type = JK_FORMAT_ITEM_STRING, .string = string};
}

// Include a signed integer JK_FORMAT
JK_PUBLIC JkFormatItem jkfi(int64_t signed_value) {
    return (JkFormatItem){.type = JK_FORMAT_ITEM_INT, .signed_value = signed_value};
}

// Include an unsigned integer in JK_FORMAT
JK_PUBLIC JkFormatItem jkfu(uint64_t unsigned_value) {
    return (JkFormatItem){.type = JK_FORMAT_ITEM_UNSIGNED, .unsigned_value = unsigned_value};
}

// Include an unsigned integer in JK_FORMAT and supply a width
JK_PUBLIC JkFormatItem jkfuw(uint64_t unsigned_value, int16_t min_width) {
    return (JkFormatItem){
        .type = JK_FORMAT_ITEM_UNSIGNED, .unsigned_value = unsigned_value, .param = min_width};
}

// Include a hexadecimal value in JK_FORMAT
JK_PUBLIC JkFormatItem jkfh(uint64_t hex_value, int16_t min_width) {
    return (JkFormatItem){
        .type = JK_FORMAT_ITEM_HEX, .unsigned_value = hex_value, .param = min_width};
}

// Include a binary value in JK_FORMAT
JK_PUBLIC JkFormatItem jkfb(uint64_t binary_value, int16_t min_width) {
    return (JkFormatItem){
        .type = JK_FORMAT_ITEM_BINARY, .unsigned_value = binary_value, .param = min_width};
}

// Include a floating point value in JK_FORMAT
JK_PUBLIC JkFormatItem jkff(double float_value, int16_t decimal_places) {
    return (JkFormatItem){
        .type = JK_FORMAT_ITEM_FLOAT, .float_value = float_value, .param = decimal_places};
}

// Include a JkVec2 value in JK_FORMAT
JK_PUBLIC JkFormatItem jkfv2(JkVec2 v) {
    return (JkFormatItem){.type = JK_FORMAT_ITEM_VEC2, .vec2_value = v};
}

// Include a JkVec3 value in JK_FORMAT
JK_PUBLIC JkFormatItem jkfv(JkVec3 v) {
    return (JkFormatItem){.type = JK_FORMAT_ITEM_VEC3, .vec3_value = v};
}

// Include a JkVec4 value in JK_FORMAT
JK_PUBLIC JkFormatItem jkfv4(JkVec4 v) {
    return (JkFormatItem){.type = JK_FORMAT_ITEM_VEC4, .vec4_value = v};
}

JK_PUBLIC JkFormatItem jkf_bytes(double byte_count) {
    return (JkFormatItem){.type = JK_FORMAT_ITEM_BYTES, .float_value = byte_count};
}

// JK_FORMAT argument representing a newline
JK_GLOBAL_DEFINE JK_READONLY JkFormatItem jkf_nl = {
    .type = JK_FORMAT_ITEM_STRING, .string = JKSI("\n")};

JK_PUBLIC JkBuffer jk_format(JkArena *arena, JkFormatItemArray items) {
    JkBuffer result;
    result.data = jk_arena_pointer_current(arena);

    for (int64_t i = 0; i < items.count; i++) {
        JkFormatItem *item = items.e + i;
        switch (item->type) {
        case JK_FORMAT_ITEM_CHARACTER: {
            uint8_t *character = jk_arena_push(arena, sizeof(*character));
            *character = (uint8_t)item->unsigned_value;
        } break;

        case JK_FORMAT_ITEM_NULL_TERMINATED: {
            jk_buffer_copy(arena, jk_buffer_from_null_terminated(item->null_terminated));
        } break;

        case JK_FORMAT_ITEM_STRING: {
            jk_buffer_copy(arena, item->string);
        } break;

        case JK_FORMAT_ITEM_INT: {
            jk_string_from_int(arena, item->signed_value);
        } break;

        case JK_FORMAT_ITEM_UNSIGNED: {
            jk_string_from_unsigned(arena, item->unsigned_value, item->param);
        } break;

        case JK_FORMAT_ITEM_HEX: {
            jk_string_from_hex(arena, item->unsigned_value, item->param);
        } break;

        case JK_FORMAT_ITEM_BINARY: {
            jk_string_from_binary(arena, item->unsigned_value, item->param);
        } break;

        case JK_FORMAT_ITEM_FLOAT: {
            jk_string_from_f64(arena, item->float_value, item->param);
        } break;

        case JK_FORMAT_ITEM_VEC2: {
            JK_FORMAT(arena,
                    jkfn("("),
                    jkff(item->vec2_value.x, 6),
                    jkfn(", "),
                    jkff(item->vec2_value.y, 6),
                    jkfn(")"));
        } break;

        case JK_FORMAT_ITEM_VEC3: {
            JK_FORMAT(arena,
                    jkfn("("),
                    jkff(item->vec3_value.x, 6),
                    jkfn(", "),
                    jkff(item->vec3_value.y, 6),
                    jkfn(", "),
                    jkff(item->vec3_value.z, 6),
                    jkfn(")"));
        } break;

        case JK_FORMAT_ITEM_VEC4: {
            JK_FORMAT(arena,
                    jkfn("("),
                    jkff(item->vec4_value.x, 6),
                    jkfn(", "),
                    jkff(item->vec4_value.y, 6),
                    jkfn(", "),
                    jkff(item->vec4_value.z, 6),
                    jkfn(", "),
                    jkff(item->vec4_value.w, 6),
                    jkfn(")"));
        } break;

        case JK_FORMAT_ITEM_BYTES: {
            double byte_count = item->float_value;
            double abs = JK_ABS(byte_count);
            if (abs < 1024.0) {
                JK_FORMAT(arena, jkff(byte_count, 0), jkfn(" bytes"));
            } else if (abs < 1024.0 * 1024.0) {
                JK_FORMAT(arena, jkff(byte_count / 1024.0, 3), jkfn(" KiB"));
            } else if (abs < 1024.0 * 1024.0 * 1024.0) {
                JK_FORMAT(arena, jkff(byte_count / (1024.0 * 1024.0), 3), jkfn(" MiB"));
            } else {
                JK_FORMAT(arena, jkff(byte_count / (1024.0 * 1024.0 * 1024.0), 3), jkfn(" GiB"));
            }
        } break;

        case JK_FORMAT_ITEM_TYPE_COUNT: {
            JK_ASSERT(0 && "Invalid JkFormatItem type");
        } break;
        }
    }

    result.size = (uint8_t *)jk_arena_pointer_current(arena) - result.data;
    return result;
}

JK_PUBLIC JkBuffer jk_path_directory(JkBuffer path) {
    // Truncate path at last component to convert it the containing directory name
    for (int64_t new_size = path.size - 1; 0 <= new_size; new_size--) {
        if (path.data[new_size] == '/' || path.data[new_size] == '\\') {
            path.size = new_size;
            break;
        }
    }
    return path;
}

JK_PUBLIC JkBuffer jk_path_basename(JkBuffer path) {
    JkBuffer result = path;

    // Basename begins at last slash
    for (int64_t i = path.size - 1; 0 <= i; i--) {
        if (path.data[i] == '/' || path.data[i] == '\\') {
            result.size -= i + 1;
            result.data += i + 1;
            break;
        }
    }

    return result;
}

JK_PUBLIC JkBuffer jk_path_stem(JkBuffer path) {
    JkBuffer result = path;
    int64_t dot = -1;

    for (int64_t i = path.size - 1; 0 <= i; i--) {
        if (path.data[i] == '.' && dot == -1) {
            dot = i;
        }
        if (path.data[i] == '/' || path.data[i] == '\\') {
            result.size -= i + 1;
            result.data += i + 1;
            break;
        }
    }

    if (dot != -1) {
        result.size -= result.size - dot;
    }

    return result;
}

JK_PUBLIC JkBuffer jk_path_extension(JkBuffer path) {
    for (int64_t i = path.size - 1; 0 <= i && path.data[i] != '/' && path.data[i] != '\\'; i--) {
        if (path.data[i] == '.') {
            return (JkBuffer){
                .size = path.size - (i + 1),
                .data = path.data + (i + 1),
            };
        }
    }

    return (JkBuffer){0};
}

// ---- Buffer end -------------------------------------------------------------

// ---- Logging begin ----------------------------------------------------------

static JkLogEntry jk_log_sentinel = {0};
static JkLogEntry jk_log_free_list_sentinel = {1};
static JK_READONLY JkLogEntryData jk_log_entry_data_nil;

static JkBuffer jk_log_type_prefixes[JK_LOG_TYPE_COUNT] = {
    JKSI("[NIL??  ]: "),
    JKSI(""),
    JKSI("[WARNING]: "),
    JKSI("[ERROR  ]: "),
    JKSI("[FATAL  ]: "),
};

static b32 jk_log_valid(JkLog *l) {
    return l && l->print;
}

static JkLogEntryData *jk_log_entry_data_raw(JkLog *l, JkLogEntry handle) {
    return l->entries + handle.i;
}

static JkLogEntryData *jk_log_entry_data(JkLogEntry handle) {
    if (jk_log_valid(jk_context->log)) {
        return jk_log_entry_data_raw(jk_context->log, handle);
    } else {
        return &jk_log_entry_data_nil;
    }
}

static int64_t jk_log_list_empty(JkLog *l, JkLogEntry sentinel) {
    return jk_log_entry_equal(jk_log_entry_next(sentinel), sentinel);
}

static void jk_log_list_push(JkLog *l, JkLogEntry sentinel, JkLogEntry entry) {
    JkLogEntryData *sentinel_data = jk_log_entry_data_raw(l, sentinel);
    JkLogEntryData *entry_data = jk_log_entry_data_raw(l, entry);

    jk_log_entry_data_raw(l, sentinel_data->prev)->next = entry;
    entry_data->prev = sentinel_data->prev;
    entry_data->next = sentinel;
    sentinel_data->prev = entry;
}

static void jk_log_list_remove(JkLog *l, JkLogEntry entry) {
    JkLogEntryData *data = jk_log_entry_data_raw(l, entry);
    jk_log_entry_data_raw(l, data->prev)->next = data->next;
    jk_log_entry_data_raw(l, data->next)->prev = data->prev;
}

static uint8_t *jk_log_string_offset_to_ptr(JkLog *l, int64_t offset) {
    return ((uint8_t *)l + l->string_buffer_start) + (offset % l->string_buffer_capacity);
}

JK_PUBLIC JkLog *jk_log_init(void (*print)(JkBuffer message), JkBuffer memory) {
    JkLog *l = 0;

    if (print) {
        int64_t entry_slot_max = (memory.size - JK_SIZEOF(*l)) / (4 * JK_SIZEOF(*l->entries))
                + JK_ARRAY_COUNT(l->entries);
        if (memory.data && 4 <= entry_slot_max) {
            l = (JkLog *)memory.data;
            jk_memset(l, 0, JK_SIZEOF(*l));

            l->print = print;
            l->entry_slot_next = JK_ARRAY_COUNT(l->entries);
            l->entry_slot_max = entry_slot_max;
            int64_t entires_array_offset = (uint8_t *)l->entries - memory.data;
            l->string_buffer_start = entires_array_offset + l->entry_slot_max * sizeof(*l->entries);
            l->string_buffer_capacity = memory.size - l->string_buffer_start;

            JkLogEntryData *sentinel_data = jk_log_entry_data_raw(l, jk_log_sentinel);
            sentinel_data->next = jk_log_sentinel;
            sentinel_data->prev = jk_log_sentinel;

            JkLogEntryData *free_list_sentinel_data =
                    jk_log_entry_data_raw(l, jk_log_free_list_sentinel);
            free_list_sentinel_data->next = jk_log_free_list_sentinel;
            free_list_sentinel_data->prev = jk_log_free_list_sentinel;
        } else {
            print(JKS("[ERROR  ]: The given memory buffer is too small for a log\n"));
        }
    }

    return l;
}

JK_PUBLIC void jk_log(JkLogType type, JkBuffer message) {
    if (!jk_log_valid(jk_context->log)) {
        return;
    }
    JkLog *l = jk_context->log;
    if (l->string_buffer_capacity < message.size) {
        l->print(JKS("[ERROR  ]: Message too large for the log\n"));
        return;
    }

    JkLogEntryData *sentinel_data = jk_log_entry_data_raw(l, jk_log_sentinel);

    // Get an entry slot
    JkLogEntry entry;
    if (!jk_log_list_empty(l, jk_log_free_list_sentinel)) {
        entry = jk_log_entry_data_raw(l, jk_log_free_list_sentinel)->next;
        jk_log_list_remove(l, entry);
    } else if (l->entry_slot_next < l->entry_slot_max) {
        entry.i = l->entry_slot_next++;
    } else { // All full. We'll have to overwrite the oldest log entry
        entry = sentinel_data->next;
        jk_log_list_remove(l, entry);
    }
    JkLogEntryData *data = jk_log_entry_data_raw(l, entry);

    // Fill out the entry
    data->type = type;
    // If the circular buffer would wrap in the middle of the message, advance string_offset_next to
    // prevent that
    int64_t rem = l->string_offset_next % l->string_buffer_capacity;
    if (l->string_buffer_capacity < rem + message.size) {
        l->string_offset_next += l->string_buffer_capacity - rem;
    }
    data->message.size = message.size;
    data->message.offset = l->string_offset_next;
    l->string_offset_next += message.size;
    jk_memcpy(jk_log_string_offset_to_ptr(l, data->message.offset), message.data, message.size);

    // Some number of the oldest log entries might point to messages that were overwritten by this
    // latest one. Let's remove those.
    int64_t largest_valid_offset = l->string_offset_next - l->string_buffer_capacity;
    while (jk_log_entry_data_raw(l, sentinel_data->next)->message.offset < largest_valid_offset
            && !jk_log_entry_equal(sentinel_data->next, jk_log_sentinel)) {
        jk_log_list_remove(l, sentinel_data->next);
    }

    // Append the entry to the end of the log
    jk_log_list_push(l, jk_log_sentinel, entry);

    jk_log_entry_print(entry);
}

JK_PUBLIC void jk_logf(JkLogType type, JkFormatItemArray items) {
    JK_ARENA_SCRATCH(scratch) {
        jk_log(type, jk_format(scratch.arena, items));
    }
}

JK_PUBLIC b32 jk_log_entry_equal(JkLogEntry a, JkLogEntry b) {
    return a.i == b.i;
}

JK_PUBLIC b32 jk_log_entry_valid(JkLogEntry entry) {
    return 2 <= entry.i;
}

JK_PUBLIC JkLogType jk_log_entry_type(JkLogEntry entry) {
    return jk_log_entry_data(entry)->type;
}

JK_PUBLIC JkBuffer jk_log_entry_message(JkLogEntry entry) {
    JkLogEntryData *data = jk_log_entry_data(entry);
    return (JkBuffer){
        .size = data->message.size,
        .data = jk_log_string_offset_to_ptr(jk_context->log, data->message.offset),
    };
}

JK_PUBLIC JkLogEntry jk_log_entry_first(void) {
    return jk_log_entry_next(jk_log_sentinel);
}

JK_PUBLIC JkLogEntry jk_log_entry_next(JkLogEntry entry) {
    return jk_log_entry_data(entry)->next;
}

JK_PUBLIC void jk_log_entry_print(JkLogEntry entry) {
    JkLog *l = jk_context->log;
    JkLogEntryData *data = jk_log_entry_data(entry);
    l->print(jk_log_type_prefixes[data->type]);
    l->print(jk_log_entry_message(entry));
    l->print(JKS("\n"));
}

JK_PUBLIC void jk_log_entry_remove(JkLogEntry entry) {
    if (jk_log_valid(jk_context->log)) {
        jk_log_list_remove(jk_context->log, entry);
        jk_log_list_push(jk_context->log, jk_log_free_list_sentinel, entry);
    }
}

// ---- Logging end ------------------------------------------------------------

// ---- Math begin -------------------------------------------------------------

JK_PUBLIC JkFloatUnpacked jk_f64_unpack(double value) {
    JkFloatUnpacked result;

    uint64_t bits = *(uint64_t *)&value;

    result.sign = (bits >> 63) & 1;
    result.significand = bits & 0xfffffffffffffllu;

    int32_t raw_exponent = (bits >> 52) & 0x7ff;
    if (raw_exponent == 0x7ff) {
        result.exponent = JK_FLOAT_EXPONENT_SPECIAL;
    } else {
        // Subtract the bit-width of the mantissa from the exponent in addition to the usual bias
        // because we want to treat the significand as an unsigned integer instead of fixed-point
        result.exponent = JK_MAX(1, raw_exponent) - 1023 - 52;
        if (raw_exponent) {
            result.significand |= 0x10000000000000llu;
        }
    }

    return result;
}

JK_PUBLIC double jk_f64_pack(JkFloatUnpacked f) {
    uint64_t result = f.sign ? (1llu << 63) : 0;

    if (f.exponent == JK_FLOAT_EXPONENT_SPECIAL) {
        result |= (0x7ffllu << 52) | (f.significand & 0xfffffffffffffllu);
    } else {
        int64_t target_shift = jk_count_leading_zeros(f.significand) - (64 - 53);
        int32_t new_exponent = JK_MAX(1 - 1023 - 52, f.exponent - target_shift);
        if (1023 - 52 < new_exponent) { // Exceeded max exponent, return infinity
            result |= 0x7ff0000000000000;
        } else {
            uint64_t shifted_significand =
                    jk_signed_shift(f.significand, f.exponent - new_exponent);
            result |= shifted_significand & 0xfffffffffffffllu;

            if (shifted_significand & 0x10000000000000llu) {
                result |= (uint64_t)((new_exponent + 1023 + 52) & 0x7ff) << 52;
            }
        }
    }

    return *(double *)&result;
}

JK_PUBLIC double jk_f64_remap(
        double value, double min_from, double max_from, double min_to, double max_to) {
    double delta_from = max_from - min_from;
    double delta_to = max_to - min_to;
    return min_to + delta_to * ((value - min_from) / delta_from);
}

JK_PUBLIC double jk_f64_remap_clamped(
        double value, double min_from, double max_from, double min_to, double max_to) {
    double result = jk_f32_remap(value, min_from, max_from, min_to, max_to);
    return JK_CLAMP(result, min_to, max_to);
}

JK_PUBLIC JkFloatUnpacked jk_f32_unpack(float value) {
    JkFloatUnpacked result;

    uint32_t bits = *(uint32_t *)&value;

    result.sign = (bits >> 31) & 1;
    result.significand = bits & 0x7fffff;

    int32_t raw_exponent = (bits >> 23) & 0xff;
    // Subtract the bit-width of the mantissa from the exponent in addition to the usual bias
    // because we want to treat the significand as an unsigned integer instead of fixed-point
    if (raw_exponent == 0xff) {
        result.exponent = JK_FLOAT_EXPONENT_SPECIAL;
    } else {
        result.exponent = JK_MAX(1, raw_exponent) - 127 - 23;
        if (raw_exponent) {
            result.significand |= 0x800000;
        }
    }

    return result;
}

JK_PUBLIC float jk_f32_pack(JkFloatUnpacked f) {
    uint32_t result = f.sign ? (1 << 31) : 0;

    if (f.exponent == JK_FLOAT_EXPONENT_SPECIAL) {
        result |= (0xff << 23) | (f.significand & 0x7fffff);
    } else {
        int64_t target_shift = jk_count_leading_zeros(f.significand) - (64 - 24);
        int32_t new_exponent = JK_MAX(1 - 127 - 23, f.exponent - target_shift);
        if (127 - 23 < new_exponent) { // Exceeded max exponent, return infinity
            result |= 0x7f800000;
        } else {
            uint64_t shifted_significand =
                    jk_signed_shift_u32(f.significand, f.exponent - new_exponent);
            result |= shifted_significand & 0x7fffff;

            if (shifted_significand & 0x800000) {
                result |= (uint32_t)((new_exponent + 127 + 23) & 0xff) << 23;
            }
        }
    }

    return *(float *)&result;
}

JK_PUBLIC float jk_f32_remainder(float x, float y) {
    return x - y * jk_f32_round(x / y);
}

JK_PUBLIC float jk_f32_sin_core(float x) {
    float result = -0x1.f647bep-11f;
    result = result * x + 0x1.501da2p-7f;
    result = result * x + -0x1.017a88p-9f;
    result = result * x + -0x1.5332bcp-3f;
    result = result * x + -0x1.1624cep-12f;
    result = result * x + 0x1.0001aap+0f;
    result = result * x + -0x1.aaa5e8p-22f;
    return result;
}

JK_PUBLIC float jk_f32_sin(float x) {
    x = jk_f32_remainder(x, 2 * JK_PI);

    b32 positive = 0 <= x;
    if (!positive) {
        x = -x;
    }
    if (JK_PI / 2 < x) {
        x = JK_PI - x;
    }

    float result = jk_f32_sin_core(x);

    if (!positive) {
        result = -result;
    }

    return result;
}

JK_PUBLIC float jk_f32_cos(float x) {
    return jk_f32_sin(x + JK_PI / 2);
}

JK_PUBLIC float jk_f32_tan(float value) {
    return jk_f32_sin(value) / jk_f32_cos(value);
}

JK_PUBLIC float jk_f32_acos_core(float x) {
    float result = -0x1.056a66p+0f;
    result = result * x + 0x1.1fa76cp+1f;
    result = result * x + -0x1.1b0890p+1f;
    result = result * x + 0x1.10ded6p+0f;
    result = result * x + -0x1.53d396p-2f;
    result = result * x + -0x1.d112acp-4f;
    result = result * x + -0x1.14d2a8p-8f;
    result = result * x + -0x1.ffef0cp-1f;
    result = result * x + 0x1.921faap+0f;
    return result;
}

JK_PUBLIC float jk_f32_acos(float x) {
    b32 positive = 0.0f <= x;
    if (!positive) {
        x = -x;
    }
    b32 in_standard_range = x <= (float)JK_INV_SQRT_2;
    if (!in_standard_range) {
        x = jk_f32_sqrt(1.0f - x * x);
    }

    float result = jk_f32_acos_core(x);

    if (!in_standard_range) {
        result = (float)(JK_PI / 2.0) - result;
    }
    if (!positive) {
        result = (float)JK_PI - result;
    }

    return result;
}

JK_PUBLIC float jk_f32_lerp(float a, float b, float t) {
    return (1.0f - t) * a + t * b;
}

JK_PUBLIC float jk_f32_remap(
        float value, float min_from, float max_from, float min_to, float max_to) {
    float delta_from = max_from - min_from;
    float delta_to = max_to - min_to;
    return min_to + delta_to * ((value - min_from) / delta_from);
}

JK_PUBLIC float jk_f32_remap_clamped(
        float value, float min_from, float max_from, float min_to, float max_to) {
    float result = jk_f32_remap(value, min_from, max_from, min_to, max_to);
    return JK_CLAMP(result, min_to, max_to);
}

// ---- Math end ---------------------------------------------------------------

// ---- SIMD begin -------------------------------------------------------------

JK_PUBLIC JkF32x8 jk_f32x8_lerp(JkF32x8 a, JkF32x8 b, JkF32x8 t) {
    return jk_f32x8_add(
            jk_f32x8_mul(jk_f32x8_sub(jk_f32x8_splat(1), t), a), jk_f32x8_mul(t, b));
}

// ---- SIMD end ---------------------------------------------------------------

// ---- Fixed-point begin ------------------------------------------------------

JK_PUBLIC int32_t jk_q16_from_i32(int32_t x) {
    return x << 16;
}

JK_PUBLIC int32_t jk_i32_from_q16_truncate(int32_t x) {
    return (x + (~(x >> 31) & 65535)) >> 16;
}

JK_PUBLIC int32_t jk_i32_from_q16_floor(int32_t x) {
    return x >> 16;
}

JK_PUBLIC int32_t jk_i32_from_q16_ceil(int32_t x) {
    return (x + ((x >> 31) & 65535)) >> 16;
}

JK_PUBLIC int32_t jk_q16_from_f32(float x) {
    JkFloatUnpacked f = jk_f32_unpack(x);
    int32_t value = jk_signed_shift(f.significand, f.exponent + 16);
    return f.sign ? -value : value;
}

JK_PUBLIC float jk_f32_from_q16(int32_t x) {
    return jk_f32_pack((JkFloatUnpacked){
        .sign = x < 0,
        .exponent = -16,
        .significand = JK_ABS((int64_t)x),
    });
}

JK_PUBLIC int32_t jk_q16_mul(int32_t a, int32_t b) {
    return (int32_t)(((int64_t)a * (int64_t)b) >> 16);
}

JK_PUBLIC int32_t jk_q16_div(int32_t numerator, int32_t denominator) {
    return (int32_t)(((int64_t)numerator << 16) / (int64_t)denominator);
}

// ---- Fixed-point end --------------------------------------------------------

// ---- Arena begin ------------------------------------------------------------

JK_PUBLIC void *jk_arena_push(JkArena *arena, int64_t size) {
    JK_DEBUG_ASSERT(0 <= size);
    int64_t new_pos = arena->pos + size;
    if (arena->memory.size < new_pos) {
        if (!(arena->grow && arena->grow(arena, new_pos))) {
            jk_log(JK_LOG_ERROR, JKS("An arena allocation failed"));
            return 0;
        }
    }
    void *address = arena->memory.data + arena->pos;
    arena->pos = new_pos;
    return address;
}

JK_PUBLIC void *jk_arena_push_zero(JkArena *arena, int64_t size) {
    void *address = jk_arena_push(arena, size);
    if (address) {
        jk_memset(address, 0, size);
    }
    return address;
}

JK_PUBLIC JkBuffer jk_arena_push_buffer(JkArena *arena, int64_t size) {
    return (JkBuffer){.size = size, .data = jk_arena_push(arena, size)};
}

JK_PUBLIC JkBuffer jk_arena_push_buffer_zero(JkArena *arena, int64_t size) {
    return (JkBuffer){.size = size, .data = jk_arena_push_zero(arena, size)};
}

JK_PUBLIC void jk_arena_pop(JkArena *arena, int64_t size) {
    JK_DEBUG_ASSERT(0 <= size && size <= arena->pos);
    arena->pos -= size;
}

JK_PUBLIC void *jk_arena_pointer_current(JkArena *arena) {
    return arena->memory.data + arena->pos;
}

JK_PUBLIC JkArenaScope jk_arena_scope_begin(JkArena *arena) {
    return (JkArenaScope){
        .flags = JK_MASK(JK_ARENA_SCOPE_FLAG_DEFER), .arena = arena, .base = arena->pos};
}

JK_PUBLIC void jk_arena_scope_end(JkArenaScope scope) {
    scope.arena->pos = scope.base;
}

JK_PUBLIC JkBuffer jk_buffer_from_arena_scope(JkArenaScope scope) {
    return (JkBuffer){
        .size = scope.arena->pos - scope.base,
        .data = scope.arena->memory.data + scope.base,
    };
}

JK_PUBLIC JkArenaScope jk_arena_scratch_begin(void) {
    return jk_arena_scope_begin(jk_context->scratch_arenas + 0);
}

JK_PUBLIC JkArenaScope jk_arena_scratch_begin_not(JkArena *not_this_arena) {
    if (jk_context->scratch_arenas + 0 == not_this_arena) {
        return jk_arena_scope_begin(jk_context->scratch_arenas + 1);
    } else {
        return jk_arena_scope_begin(jk_context->scratch_arenas + 0);
    }
}

// ---- Arena end --------------------------------------------------------------

// ---- UTF-8 begin ------------------------------------------------------------

JK_PUBLIC JkUtf8Codepoint jk_utf8_codepoint_encode(uint32_t codepoint32) {
    JkUtf8Codepoint result = {0};
    if (codepoint32 < 0x80) {
        result.b[0] = (unsigned char)codepoint32;
    } else if (codepoint32 < 0x800) {
        result.b[0] = (unsigned char)(0xc0 | (codepoint32 >> 6));
        result.b[1] = (unsigned char)(0x80 | (codepoint32 & 0x3f));
    } else if (codepoint32 < 0x10000) {
        result.b[0] = (unsigned char)(0xe0 | (codepoint32 >> 12));
        result.b[1] = (unsigned char)(0x80 | ((codepoint32 >> 6) & 0x3f));
        result.b[2] = (unsigned char)(0x80 | (codepoint32 & 0x3f));
    } else {
        result.b[0] = (unsigned char)(0xf0 | (codepoint32 >> 18));
        result.b[1] = (unsigned char)(0x80 | ((codepoint32 >> 12) & 0x3f));
        result.b[2] = (unsigned char)(0x80 | ((codepoint32 >> 6) & 0x3f));
        result.b[3] = (unsigned char)(0x80 | (codepoint32 & 0x3f));
    }
    return result;
}

JK_PUBLIC int32_t jk_utf8_codepoint_decode(JkUtf8Codepoint codepoint) {
    if ((codepoint.b[0] & 0x80) == 0x0) {
        return codepoint.b[0];
    } else if ((codepoint.b[0] & 0xe0) == 0xc0) {
        return (((int32_t)codepoint.b[0] & 0x1f) << 6) | ((int32_t)codepoint.b[1] & 0x3f);
    } else if ((codepoint.b[0] & 0xf0) == 0xe0) {
        return (((int32_t)codepoint.b[0] & 0xf) << 12) | (((int32_t)codepoint.b[1] & 0x3f) << 6)
                | ((int32_t)codepoint.b[2] & 0x3f);
    } else {
        return (((int32_t)codepoint.b[0] & 0x7) << 18) | (((int32_t)codepoint.b[1] & 0x3f) << 12)
                | (((int32_t)codepoint.b[2] & 0x3f) << 6) | ((int32_t)codepoint.b[3] & 0x3f);
    }
}

JK_PUBLIC b32 jk_utf8_byte_is_continuation(char byte) {
    return (byte & 0xc0) == 0x80;
}

JK_PUBLIC JkUtf8CodepointGetResult jk_utf8_codepoint_get(
        JkBuffer buffer, int64_t *pos, JkUtf8Codepoint *codepoint) {
    *codepoint = (JkUtf8Codepoint){0};
    if (!(0 <= *pos && *pos < buffer.size)) {
        return JK_UTF8_CODEPOINT_GET_EOF;
    }
    if (jk_utf8_byte_is_continuation(buffer.data[*pos])) {
        return JK_UTF8_CODEPOINT_GET_UNEXPECTED_BYTE;
    }
    codepoint->b[0] = buffer.data[(*pos)++];
    for (int32_t i = 1;
            i < 4 && *pos < buffer.size && jk_utf8_byte_is_continuation(buffer.data[*pos]);
            i++) {
        codepoint->b[i] = buffer.data[(*pos)++];
    }
    return JK_UTF8_CODEPOINT_GET_SUCCESS;
}

// ---- UTF-8 end --------------------------------------------------------------

// ---- Quicksort begin --------------------------------------------------------

static void jk_bytes_swap(void *a, void *b, int64_t element_size, void *tmp) {
    jk_memcpy(tmp, a, element_size);
    jk_memcpy(a, b, element_size);
    jk_memcpy(b, tmp, element_size);
}

static void jk_quicksort_internal(JkRandomGeneratorU64 *generator,
        void *array_void,
        int64_t element_count,
        int64_t element_size,
        void *tmp,
        void *data,
        int32_t (*compare)(void *data, void *a, void *b)) {
    JK_DEBUG_ASSERT(0 <= element_size);

    if (element_count < 2) {
        return;
    }

    char *array = array_void;
    char *low = array;
    char *mid = array + element_size;
    char *high = array + (element_count - 1) * element_size;

    // Move random element to start to use as pivot
    char *random_element = array + (jk_random_u64(generator) % element_count) * element_size;
    jk_bytes_swap(array, random_element, element_size, tmp);

    while (mid <= high) {
        // Compare mid with pivot. Pivot is always 1 element before mid.
        int32_t comparison = compare(data, mid, mid - element_size);

        if (comparison < 0) {
            jk_bytes_swap(low, mid, element_size, tmp);
            low += element_size;
            mid += element_size;
        } else if (comparison > 0) {
            jk_bytes_swap(mid, high, element_size, tmp);
            high -= element_size;
        } else {
            mid += element_size;
        }
    }

    int64_t left_count = (int64_t)(low - array) / element_size;
    int64_t right_count = element_count - (int64_t)(mid - array) / element_size;
    jk_quicksort_internal(generator, array, left_count, element_size, tmp, data, compare);
    jk_quicksort_internal(generator, mid, right_count, element_size, tmp, data, compare);
}

/**
 * @brief Sorts elements in the given array.
 *
 * See the definition of quicksort_ints or quicksort_strings for example usage.
 *
 * @param array pointer to the start of the array
 * @param element_count number of elements in the array
 * @param element_size size of a single element in bytes
 * @param tmp pointer to temporary storage the size of a single element
 * @param compare Function used to compare two elements given pointers to them.
 *     Return less than zero if a should come before b, greater than zero if a
 *     should come after b, and zero if they are equal.
 */
JK_PUBLIC void jk_quicksort(void *array_void,
        int64_t element_count,
        int64_t element_size,
        void *tmp,
        void *data,
        int32_t (*compare)(void *data, void *a, void *b)) {
    JkRandomGeneratorU64 generator = jk_random_generator_new_u64(0x9646e4db8d81f399);
    jk_quicksort_internal(&generator, array_void, element_count, element_size, tmp, data, compare);
}

static int32_t jk_int_compare(void *data, void *a, void *b) {
    return *(int32_t *)a - *(int32_t *)b;
}

JK_PUBLIC void jk_quicksort_ints(int32_t *array, int32_t length) {
    int32_t tmp;
    jk_quicksort(array, length, JK_SIZEOF(int32_t), &tmp, 0, jk_int_compare);
}

static int32_t jk_float_compare(void *data, void *a, void *b) {
    float delta = *(float *)a - *(float *)b;
    return delta == 0.0f ? 0 : (delta < 0.0f ? -1 : 1);
}

JK_PUBLIC void jk_quicksort_floats(float *array, int32_t length) {
    float tmp;
    jk_quicksort(array, length, JK_SIZEOF(float), &tmp, 0, jk_float_compare);
}

static int32_t jk_string_compare(void *data, void *a, void *b) {
    uint8_t *a_ptr = *(uint8_t **)a;
    uint8_t *b_ptr = *(uint8_t **)b;
    for (; *a_ptr || *b_ptr; a_ptr++, b_ptr++) {
        if (*a_ptr < *b_ptr) {
            return -1;
        }
        if (*b_ptr < *a_ptr) {
            return 1;
        }
    }
    return 0;
}

JK_PUBLIC void jk_quicksort_strings(char **array, int32_t length) {
    char *tmp;
    jk_quicksort(array, length, JK_SIZEOF(char *), &tmp, 0, jk_string_compare);
}

// ---- Quicksort end ----------------------------------------------------------

// ---- JkIntVec2 begin --------------------------------------------------------

JK_PUBLIC b32 jk_int_vec2_equal(JkIntVec2 a, JkIntVec2 b) {
    return a.x == b.x && a.y == b.y;
}

JK_PUBLIC JkIntVec2 jk_int_vec2_add(JkIntVec2 a, JkIntVec2 b) {
    return (JkIntVec2){.x = a.x + b.x, .y = a.y + b.y};
}

JK_PUBLIC JkIntVec2 jk_int_vec2_sub(JkIntVec2 a, JkIntVec2 b) {
    return (JkIntVec2){.x = a.x - b.x, .y = a.y - b.y};
}

JK_PUBLIC JkIntVec2 jk_int_vec2_mul(int32_t scalar, JkIntVec2 vector) {
    return (JkIntVec2){.x = scalar * vector.x, .y = scalar * vector.y};
}

JK_PUBLIC JkIntVec2 jk_int_vec2_div(int32_t divisor, JkIntVec2 vector) {
    return (JkIntVec2){.x = vector.x / divisor, .y = vector.y / divisor};
}

JK_PUBLIC JkIntVec2 jk_int_vec2_remainder(int32_t divisor, JkIntVec2 vector) {
    return (JkIntVec2){.x = vector.x % divisor, .y = vector.y % divisor};
}

JK_PUBLIC JkIntVec2 jk_int_vec2_from_q16_floor(JkQ16Vec2 v) {
    return (JkIntVec2){.x = jk_i32_from_q16_floor(v.x), .y = jk_i32_from_q16_floor(v.y)};
}

// ---- JkIntVec2 end ----------------------------------------------------------

// ---- JkQ16Vec2 begin --------------------------------------------------------

JK_PUBLIC b32 jk_q16_vec2_equal(JkQ16Vec2 a, JkQ16Vec2 b) {
    return a.x == b.x && a.y == b.y;
}

JK_PUBLIC JkQ16Vec2 jk_q16_vec2_add(JkQ16Vec2 a, JkQ16Vec2 b) {
    return (JkQ16Vec2){.x = a.x + b.x, .y = a.y + b.y};
}

JK_PUBLIC JkQ16Vec2 jk_q16_vec2_sub(JkQ16Vec2 a, JkQ16Vec2 b) {
    return (JkQ16Vec2){.x = a.x - b.x, .y = a.y - b.y};
}

JK_PUBLIC JkQ16Vec2 jk_q16_vec2_mul(int32_t scalar, JkQ16Vec2 vector) {
    return (JkQ16Vec2){.x = jk_q16_mul(scalar, vector.x), .y = jk_q16_mul(scalar, vector.y)};
}

JK_PUBLIC JkQ16Vec2 jk_q16_vec2_div(int32_t divisor, JkQ16Vec2 vector) {
    return (JkQ16Vec2){.x = jk_q16_div(vector.x, divisor), .y = jk_q16_div(vector.y, divisor)};
}

JK_PUBLIC int32_t jk_q16_vec2_cross(JkQ16Vec2 u, JkQ16Vec2 v) {
    return jk_q16_mul(u.x, v.y) - jk_q16_mul(u.y, v.x);
}

JK_PUBLIC JkQ16Vec2 jk_q16_vec2_from_3(JkQ16Vec3 v) {
    return (JkQ16Vec2){.x = v.x, .y = v.y};
}

JK_PUBLIC JkQ16Vec2 jk_q16_vec2_from_i32(JkIntVec2 v) {
    return (JkQ16Vec2){.x = jk_q16_from_i32(v.x), .y = jk_q16_from_i32(v.y)};
}

JK_PUBLIC JkQ16Vec2 jk_q16_vec2_from_f32(JkVec2 v) {
    return (JkQ16Vec2){.x = jk_q16_from_f32(v.x), .y = jk_q16_from_f32(v.y)};
}

JK_PUBLIC JkVec2 jk_vec2_from_q16(JkQ16Vec2 v) {
    return (JkVec2){.x = jk_f32_from_q16(v.x), .y = jk_f32_from_q16(v.y)};
}

// ---- JkQ16Vec2 end ----------------------------------------------------------

// ---- JkQ16Vec3 begin --------------------------------------------------------

JK_PUBLIC b32 jk_q16_vec3_equal(JkQ16Vec3 a, JkQ16Vec3 b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

JK_PUBLIC JkQ16Vec3 jk_q16_vec3_add(JkQ16Vec3 a, JkQ16Vec3 b) {
    return (JkQ16Vec3){.x = a.x + b.x, .y = a.y + b.y, .z = a.z + b.z};
}

JK_PUBLIC JkQ16Vec3 jk_q16_vec3_sub(JkQ16Vec3 a, JkQ16Vec3 b) {
    return (JkQ16Vec3){.x = a.x - b.x, .y = a.y - b.y, .z = a.z - b.z};
}

JK_PUBLIC JkQ16Vec3 jk_q16_vec3_mul(int32_t scalar, JkQ16Vec3 v) {
    return (JkQ16Vec3){
        .x = jk_q16_mul(scalar, v.x), .y = jk_q16_mul(scalar, v.y), .z = jk_q16_mul(scalar, v.z)};
}

JK_PUBLIC JkQ16Vec3 jk_q16_vec3_div(int32_t divisor, JkQ16Vec3 v) {
    return (JkQ16Vec3){
        .x = jk_q16_div(v.x, divisor),
        .y = jk_q16_div(v.y, divisor),
        .z = jk_q16_div(v.z, divisor),
    };
}

JK_PUBLIC int32_t jk_q16_vec3_magnitude_sqr(JkQ16Vec3 v) {
    return jk_q16_mul(v.x, v.x) + jk_q16_mul(v.y, v.y) + jk_q16_mul(v.z, v.z);
}

JK_PUBLIC int32_t jk_q16_vec3_dot(JkQ16Vec3 u, JkQ16Vec3 v) {
    return jk_q16_mul(u.x, v.x) + jk_q16_mul(u.y, v.y) + jk_q16_mul(u.z, v.z);
}

JK_PUBLIC JkQ16Vec3 jk_q16_vec3_cross(JkQ16Vec3 u, JkQ16Vec3 v) {
    return (JkQ16Vec3){
        .x = jk_q16_mul(u.y, v.z) - jk_q16_mul(u.z, v.y),
        .y = jk_q16_mul(u.z, v.x) - jk_q16_mul(u.x, v.z),
        .z = jk_q16_mul(u.x, v.y) - jk_q16_mul(u.y, v.x),
    };
}

JK_PUBLIC JkQ16Vec3 jk_q16_vec3_lerp(JkQ16Vec3 a, JkQ16Vec3 b, int32_t t) {
    return jk_q16_vec3_add(jk_q16_vec3_mul(jk_q16_from_i32(1) - t, a), jk_q16_vec3_mul(t, b));
}

JK_PUBLIC int32_t jk_q16_vec3_distance_sqr(JkQ16Vec3 a, JkQ16Vec3 b) {
    int32_t dx = b.x - a.x;
    int32_t dy = b.y - a.y;
    int32_t dz = b.z - a.z;
    return jk_q16_mul(dx, dx) + jk_q16_mul(dy, dy) + jk_q16_mul(dz, dz);
}

JK_PUBLIC JkQ16Vec3 jk_q16_vec3_from_2(JkQ16Vec2 v, int32_t z) {
    return (JkQ16Vec3){.x = v.x, .y = v.y, .z = z};
}

JK_PUBLIC JkQ16Vec3 jk_q16_vec3_from_f32(JkVec3 v) {
    return (JkQ16Vec3){
        .x = jk_q16_from_f32(v.x), .y = jk_q16_from_f32(v.y), .z = jk_q16_from_f32(v.z)};
}

JK_PUBLIC JkVec3 jk_vec3_from_q16(JkQ16Vec3 v) {
    return (JkVec3){
        .x = jk_f32_from_q16(v.x), .y = jk_f32_from_q16(v.y), .z = jk_f32_from_q16(v.z)};
}

// ---- JkQ16Vec3 end ----------------------------------------------------------

// ---- JkVec2 begin -----------------------------------------------------------

JK_PUBLIC b32 jk_vec2_approx_equal(JkVec2 a, JkVec2 b, float tolerance) {
    return jk_float32_equal(a.x, b.x, tolerance) && jk_float32_equal(a.y, b.y, tolerance);
}

JK_PUBLIC JkVec2 jk_vec2_add(JkVec2 a, JkVec2 b) {
    return (JkVec2){.x = a.x + b.x, .y = a.y + b.y};
}

JK_PUBLIC JkVec2 jk_vec2_sub(JkVec2 a, JkVec2 b) {
    return (JkVec2){.x = a.x - b.x, .y = a.y - b.y};
}

JK_PUBLIC JkVec2 jk_vec2_mul(float scalar, JkVec2 vector) {
    return (JkVec2){.x = scalar * vector.x, .y = scalar * vector.y};
}

JK_PUBLIC JkVec2 jk_vec2_ceil(JkVec2 v) {
    return (JkVec2){jk_f32_ceil(v.x), jk_f32_ceil(v.y)};
}

JK_PUBLIC JkIntVec2 jk_vec2_ceil_i(JkVec2 v) {
    JkVec2 v_ceiled = jk_vec2_ceil(v);
    return (JkIntVec2){(int32_t)v_ceiled.x, (int32_t)v_ceiled.y};
}

JK_PUBLIC float jk_vec2_magnitude_sqr(JkVec2 v) {
    return v.x * v.x + v.y * v.y;
}

JK_PUBLIC float jk_vec2_magnitude(JkVec2 v) {
    return jk_f32_sqrt(jk_vec2_magnitude_sqr(v));
}

JK_PUBLIC JkVec2 jk_vec2_normalized(JkVec2 v) {
    return jk_vec2_mul(1.0f / jk_vec2_magnitude(v), v);
}

JK_PUBLIC float jk_vec2_dot(JkVec2 u, JkVec2 v) {
    return u.x * v.x + u.y * v.y;
}

JK_PUBLIC float jk_vec2_cross(JkVec2 u, JkVec2 v) {
    return u.x * v.y - u.y * v.x;
}

JK_PUBLIC float jk_vec2_angle_between(JkVec2 u, JkVec2 v) {
    float sign = u.x * v.y - u.y * v.x < 0.0f ? -1.0f : 1.0f;
    return sign * jk_f32_acos(jk_vec2_dot(u, v) / (jk_vec2_magnitude(u) * jk_vec2_magnitude(v)));
}

JK_PUBLIC JkVec2 jk_vec2_lerp(JkVec2 a, JkVec2 b, float t) {
    return jk_vec2_add(jk_vec2_mul(1.0f - t, a), jk_vec2_mul(t, b));
}

JK_PUBLIC float jk_vec2_distance_sqr(JkVec2 a, JkVec2 b) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    return dx * dx + dy * dy;
}

JK_PUBLIC JkVec2 jk_vec2_from_i32(JkIntVec2 int_vector) {
    return (JkVec2){(float)int_vector.x, (float)int_vector.y};
}

JK_PUBLIC JkIntVec2 jk_vec2_round(JkVec2 vector) {
    return (JkIntVec2){jk_round(vector.x), jk_round(vector.y)};
}

JK_PUBLIC JkVec2 jk_vec2_from_3(JkVec3 v) {
    return (JkVec2){v.x, v.y};
}

JK_PUBLIC JkVec2 jk_matrix_2x2_multiply_vector(float matrix[2][2], JkVec2 vector) {
    return (JkVec2){
        matrix[0][0] * vector.x + matrix[0][1] * vector.y,
        matrix[1][0] * vector.x + matrix[1][1] * vector.y,
    };
}

// ---- JkVec2 end -------------------------------------------------------------

// ---- JkVec3 begin -----------------------------------------------------------

JK_PUBLIC b32 jk_vec3_equal(JkVec3 a, JkVec3 b, float tolerance) {
    return jk_float32_equal(a.x, b.x, tolerance) && jk_float32_equal(a.y, b.y, tolerance)
            && jk_float32_equal(a.z, b.z, tolerance);
}

JK_PUBLIC JkVec3 jk_vec3_add(JkVec3 a, JkVec3 b) {
    return (JkVec3){.x = a.x + b.x, .y = a.y + b.y, .z = a.z + b.z};
}

JK_PUBLIC JkVec3 jk_vec3_sub(JkVec3 a, JkVec3 b) {
    return (JkVec3){.x = a.x - b.x, .y = a.y - b.y, .z = a.z - b.z};
}

JK_PUBLIC JkVec3 jk_vec3_negate(JkVec3 v) {
    return (JkVec3){.x = -v.x, .y = -v.y, .z = -v.z};
}

JK_PUBLIC JkVec3 jk_vec3_mul(float scalar, JkVec3 vector) {
    return (JkVec3){.x = scalar * vector.x, .y = scalar * vector.y, .z = scalar * vector.z};
}

JK_PUBLIC JkVec3 jk_vec3_hadamard_prod(JkVec3 u, JkVec3 v) {
    return (JkVec3){.x = u.x * v.x, .y = u.y * v.y, .z = u.z * v.z};
}

JK_PUBLIC JkVec3 jk_vec3_ceil(JkVec3 v) {
    return (JkVec3){jk_f32_ceil(v.x), jk_f32_ceil(v.y), jk_f32_ceil(v.z)};
}

JK_PUBLIC float jk_vec3_magnitude_sqr(JkVec3 v) {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

JK_PUBLIC float jk_vec3_magnitude(JkVec3 v) {
    return jk_f32_sqrt(jk_vec3_magnitude_sqr(v));
}

JK_PUBLIC JkVec3 jk_vec3_normalized(JkVec3 v) {
    float mag_sqr = jk_vec3_magnitude_sqr(v);
    if (mag_sqr) {
        return jk_vec3_mul(1.0f / jk_f32_sqrt(mag_sqr), v);
    } else {
        return v;
    }
}

JK_PUBLIC float jk_vec3_dot(JkVec3 u, JkVec3 v) {
    return u.x * v.x + u.y * v.y + u.z * v.z;
}

JK_PUBLIC JkVec3 jk_vec3_cross(JkVec3 u, JkVec3 v) {
    return (JkVec3){
        .x = u.y * v.z - u.z * v.y,
        .y = u.z * v.x - u.x * v.z,
        .z = u.x * v.y - u.y * v.x,
    };
}

JK_PUBLIC float jk_vec3_angle_between(JkVec3 u, JkVec3 v) {
    return jk_f32_acos(jk_vec3_dot(u, v) / (jk_vec3_magnitude(u) * jk_vec3_magnitude(v)));
}

JK_PUBLIC JkVec3 jk_vec3_lerp(JkVec3 a, JkVec3 b, float t) {
    return jk_vec3_add(jk_vec3_mul(1.0f - t, a), jk_vec3_mul(t, b));
}

JK_PUBLIC float jk_vec3_distance_squared(JkVec3 a, JkVec3 b) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float dz = b.z - a.z;
    return dx * dx + dy * dy + dz * dz;
}

JK_PUBLIC JkVec3 jk_vec3_round(JkVec3 vector) {
    return (JkVec3){jk_f32_round(vector.x), jk_f32_round(vector.y)};
}

JK_PUBLIC JkVec3 jk_vec3_from_2(JkVec2 v, float z) {
    return (JkVec3){v.x, v.y, z};
}

// ---- JkVec3 end -------------------------------------------------------------

// ---- JkVec4 begin -----------------------------------------------------------

JK_PUBLIC JkVec4 jk_vec4_add(JkVec4 a, JkVec4 b) {
    return (JkVec4){.x = a.x + b.x, .y = a.y + b.y, .z = a.z + b.z, .w = a.w + b.w};
}

JK_PUBLIC JkVec4 jk_vec4_mul(float scalar, JkVec4 v) {
    return (JkVec4){.x = scalar * v.x, .y = scalar * v.y, .z = scalar * v.z, .w = scalar * v.w};
}

JK_PUBLIC float jk_vec4_magnitude_sqr(JkVec4 v) {
    return v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w;
}

JK_PUBLIC float jk_vec4_magnitude(JkVec4 v) {
    return jk_f32_sqrt(jk_vec4_magnitude_sqr(v));
}

JK_PUBLIC JkVec4 jk_vec4_normalized(JkVec4 v) {
    return jk_vec4_mul(1.0f / jk_vec4_magnitude(v), v);
}

JK_PUBLIC JkVec4 jk_vec4_lerp(JkVec4 a, JkVec4 b, float t) {
    return jk_vec4_add(jk_vec4_mul(1.0f - t, a), jk_vec4_mul(t, b));
}

JK_PUBLIC JkVec4 jk_vec4_from_3(JkVec3 v, float w) {
    return (JkVec4){.x = v.x, .y = v.y, .z = v.z, .w = w};
}

JK_PUBLIC JkVec2 jk_vec2_from_4(JkVec4 v) {
    return (JkVec2){.x = v.x, .y = v.y};
}

JK_PUBLIC JkVec3 jk_vec3_from_4(JkVec4 v) {
    return (JkVec3){.x = v.x, .y = v.y, .z = v.z};
}

JK_PUBLIC JkVec3 jk_vec4_perspective_divide(JkVec4 v) {
    return (JkVec3){.x = v.x / v.w, .y = v.y / v.w, .z = v.z / v.w};
}

// ---- JkVec4 end -------------------------------------------------------------

// ---- JkMat4 begin -----------------------------------------------------------

JK_GLOBAL_DEFINE JK_READONLY JkMat4 jk_mat4_i = {{
    {1, 0, 0, 0},
    {0, 1, 0, 0},
    {0, 0, 1, 0},
    {0, 0, 0, 1},
}};

JK_PUBLIC JkMat4 jk_mat4_transpose(JkMat4 m) {
    JkMat4 result;
    for (int64_t i = 0; i < 4; i++) {
        for (int64_t j = 0; j < 4; j++) {
            result.e[i][j] = m.e[j][i];
        }
    }
    return result;
}

JK_PUBLIC JkMat4 jk_mat4_mul(JkMat4 a, JkMat4 b) {
    JkMat4 result = {0};
    for (int64_t i = 0; i < 4; i++) {
        for (int64_t j = 0; j < 4; j++) {
            for (int64_t k = 0; k < 4; k++) {
                result.e[i][j] += a.e[i][k] * b.e[k][j];
            }
        }
    }
    return result;
}

JK_PUBLIC JkVec3 jk_mat4_mul_point(JkMat4 m, JkVec3 v) {
    JkVec3 result = {0};
    for (int64_t i = 0; i < 3; i++) {
        for (int64_t k = 0; k < 3; k++) {
            result.v[i] += m.e[i][k] * v.v[k];
        }
        result.v[i] += m.e[i][3] * 1;
    }
    return result;
}

JK_PUBLIC JkVec3 jk_mat4_mul_normal(JkMat4 m, JkVec3 v) {
    JkVec3 result = {0};
    for (int64_t i = 0; i < 3; i++) {
        for (int64_t k = 0; k < 3; k++) {
            result.v[i] += m.e[i][k] * v.v[k];
        }
    }
    return result;
}

JK_PUBLIC JkVec4 jk_mat4_mul_vec4(JkMat4 m, JkVec4 v) {
    JkVec4 result = {0};
    for (int64_t i = 0; i < 4; i++) {
        for (int64_t k = 0; k < 4; k++) {
            result.v[i] += m.e[i][k] * v.v[k];
        }
    }
    return result;
}

// clang-format off
JK_PUBLIC JkMat4 jk_mat4_translate(JkVec3 v)
{
    return (JkMat4){{
        {1, 0, 0, v.x},
        {0, 1, 0, v.y},
        {0, 0, 1, v.z},
        {0, 0, 0,   1},
    }};
}

JK_PUBLIC JkMat4 jk_mat4_rotate_x(float a)
{
    return (JkMat4){{
        {1,             0,              0, 0},
        {0, jk_f32_cos(a), -jk_f32_sin(a), 0},
        {0, jk_f32_sin(a),  jk_f32_cos(a), 0},
        {0,             0,              0, 1},
    }};
}

JK_PUBLIC JkMat4 jk_mat4_rotate_y(float a)
{
    return (JkMat4){{
        { jk_f32_cos(a), 0, jk_f32_sin(a), 0},
        {             0, 1,             0, 0},
        {-jk_f32_sin(a), 0, jk_f32_cos(a), 0},
        {             0, 0,             0, 1},
    }};
}

JK_PUBLIC JkMat4 jk_mat4_rotate_z(float a)
{
    return (JkMat4){{
        {jk_f32_cos(a), -jk_f32_sin(a), 0, 0},
        {jk_f32_sin(a),  jk_f32_cos(a), 0, 0},
        {            0,              0, 1, 0},
        {            0,              0, 0, 1},
    }};
}

JK_PUBLIC JkMat4 jk_mat4_scale(JkVec3 v)
{
    return (JkMat4){{
        {v.x,   0,   0, 0},
        {0,   v.y,   0, 0},
        {0,     0, v.z, 0},
        {0,     0,   0, 1},
    }};
}

JK_PUBLIC JkMat4 jk_mat4_perspective(JkIntVec2 dimensions, float fov_radians, float near_clip)
{
    float inv_tan = 1 / jk_f32_tan(fov_radians / 2);
    if (dimensions.x < dimensions.y) {
        float r = (float)dimensions.x / (float)dimensions.y;
        return (JkMat4){{
            {  inv_tan,         0,  0,         0},
            {        0, r*inv_tan,  0,         0},
            {        0,         0,  0, near_clip},
            {        0,         0, -1,         0},
        }};
    } else {
        float r = (float)dimensions.y / (float)dimensions.x;
        return (JkMat4){{
            {r*inv_tan,         0,  0,         0},
            {        0,   inv_tan,  0,         0},
            {        0,         0,  0, near_clip},
            {        0,         0, -1,         0},
        }};
    }
}
// clang-format on

// Conversion matrix from a given source coordinate system to my preferred one,
// x = right, y = forward, z = up (which is right-handed)
JK_PUBLIC JkMat4 jk_mat4_conversion_from(JkCoordinateSystem source) {
    JkMat4 result = {0};
    for (int32_t src_axis = 0; src_axis < 3; src_axis++) {
        int32_t dest_axis = source.direction[src_axis] / 2;
        b32 negative = source.direction[src_axis] % 2;
        result.e[dest_axis][src_axis] += negative ? -1 : 1;
    }
    result.e[3][3] = 1;
    return result;
}

// Conversion matrix from my preferred coordinate system, x = right, y = forward, z = up, to a given
// destination coordinate system
JK_PUBLIC JkMat4 jk_mat4_conversion_to(JkCoordinateSystem dest) {
    JkMat4 result = {0};
    for (int32_t dest_axis = 0; dest_axis < 3; dest_axis++) {
        int32_t src_axis = dest.direction[dest_axis] / 2;
        b32 negative = dest.direction[dest_axis] % 2;
        result.e[dest_axis][src_axis] += negative ? -1 : 1;
    }
    result.e[3][3] = 1;
    return result;
}

JK_PUBLIC JkMat4 jk_mat4_conversion_from_to(JkCoordinateSystem source, JkCoordinateSystem dest) {
    JkMat4 result = {0};
    for (int32_t src_axis = 0; src_axis < 3; src_axis++) {
        int32_t value = 1;
        int32_t src_dir_index = source.direction[src_axis] / 2;
        int32_t dest_axis;
        for (dest_axis = 0; dest_axis < 3; dest_axis++) {
            int32_t dest_dir_index = dest.direction[dest_axis] / 2;
            if (dest_dir_index == src_dir_index) {
                if (source.direction[src_axis] % 2 != dest.direction[dest_axis] % 2) {
                    value = -1;
                }
                break;
            }
        }
        JK_DEBUG_ASSERT(dest_axis < 3);
        result.e[dest_axis][src_axis] += value;
    }
    result.e[3][3] = 1;
    return result;
}

// ---- JkMat4 end -------------------------------------------------------------

// ---- JkQuat begin -----------------------------------------------------------

JkVec4 jk_quat_angle_axis(float angle, JkVec3 axis) {
    JkVec4 result;
    result.w = jk_f32_cos(angle / 2);
    float sin = jk_f32_sin(angle / 2);
    axis = jk_vec3_normalized(axis);
    for (int64_t i = 0; i < 3; i++) {
        result.v[i] = sin * axis.v[i];
    }
    return result;
}

JkVec4 jk_quat_conjugate(JkVec4 q) {
    return (JkVec4){.x = -q.x, .y = -q.y, .z = -q.z, .w = q.w};
}

JkVec4 jk_quat_mul(JkVec4 a, JkVec4 b) {
    return (JkVec4){{
        a.v[0] * b.v[3] + a.v[3] * b.v[0] - a.v[2] * b.v[1] + a.v[1] * b.v[2],
        a.v[1] * b.v[3] + a.v[2] * b.v[0] + a.v[3] * b.v[1] - a.v[0] * b.v[2],
        a.v[2] * b.v[3] - a.v[1] * b.v[0] + a.v[0] * b.v[1] + a.v[3] * b.v[2],
        a.v[3] * b.v[3] - a.v[0] * b.v[0] - a.v[1] * b.v[1] - a.v[2] * b.v[2],
    }};
}

JkVec3 jk_quat_rotate(JkVec4 q, JkVec3 v) {
    float sqr[4];
    for (int64_t i = 0; i < 4; i++) {
        sqr[i] = q.v[i] * q.v[i];
    }
    return (JkVec3){
        v.v[0] * (sqr[3] - sqr[2] - sqr[1] + sqr[0])
                + 2 * v.v[1] * (q.v[0] * q.v[1] - q.v[2] * q.v[3])
                + 2 * v.v[2] * (q.v[0] * q.v[2] + q.v[1] * q.v[3]),
        v.v[1] * (-sqr[2] + sqr[3] - sqr[0] + sqr[1])
                + 2 * v.v[0] * (q.v[0] * q.v[1] + q.v[2] * q.v[3])
                + 2 * v.v[2] * (q.v[1] * q.v[2] - q.v[0] * q.v[3]),
        v.v[2] * (-sqr[1] - sqr[0] + sqr[3] + sqr[2])
                + 2 * v.v[0] * (q.v[0] * q.v[2] - q.v[1] * q.v[3])
                + 2 * v.v[1] * (q.v[0] * q.v[3] + q.v[1] * q.v[2]),
    };
}

JkMat4 jk_mat4_from_quat(JkVec4 q) {
    float sqr[4];
    for (int64_t i = 0; i < 4; i++) {
        sqr[i] = q.v[i] * q.v[i];
    }
    // clang-format off
    return (JkMat4){{
        {(sqr[3] - sqr[2] - sqr[1] + sqr[0]),     2*(q.v[0]*q.v[1] - q.v[2]*q.v[3]),     2*(q.v[0]*q.v[2] + q.v[1]*q.v[3]), 0},
        {  2*(q.v[0]*q.v[1] + q.v[2]*q.v[3]),  (-sqr[2] + sqr[3] - sqr[0] + sqr[1]),     2*(q.v[1]*q.v[2] - q.v[0]*q.v[3]), 0},
        {  2*(q.v[0]*q.v[2] - q.v[1]*q.v[3]),     2*(q.v[0]*q.v[3] + q.v[1]*q.v[2]),  (-sqr[1] - sqr[0] + sqr[3] + sqr[2]), 0},
        {                                  0,                                     0,                                     0, 1},
    }};
    // clang-format on
}

// Only works on pure rotation matrices
JkVec4 jk_quat_from_mat4(JkMat4 m) {
    JkVec4 r;

    r.v[0] = jk_f32_sqrt(JK_ABS(1 + m.e[0][0] - m.e[1][1] - m.e[2][2]));
    r.v[1] = jk_f32_sqrt(JK_ABS(1 - m.e[0][0] + m.e[1][1] - m.e[2][2]));
    r.v[2] = jk_f32_sqrt(JK_ABS(1 - m.e[0][0] - m.e[1][1] + m.e[2][2]));
    r.v[3] = jk_f32_sqrt(JK_ABS(1 + m.e[0][0] + m.e[1][1] + m.e[2][2]));

    float max = -1;
    int64_t max_i = 0;
    for (int64_t i = 0; i < 4; i++) {
        if (max < r.v[i]) {
            max = r.v[i];
            max_i = i;
        }
    }

    r.v[max_i] = max / 2;
    float divisor = 2 * max;

    switch (max_i) {
    case 0: {
        r.v[1] = (m.e[1][0] + m.e[0][1]) / divisor;
        r.v[2] = (m.e[2][0] + m.e[0][2]) / divisor;
        r.v[3] = (m.e[2][1] - m.e[1][2]) / divisor;
    } break;

    case 1: {
        r.v[0] = (m.e[1][0] + m.e[0][1]) / divisor;
        r.v[2] = (m.e[2][1] + m.e[1][2]) / divisor;
        r.v[3] = (m.e[0][2] - m.e[2][0]) / divisor;
    } break;

    case 2: {
        r.v[0] = (m.e[2][0] + m.e[0][2]) / divisor;
        r.v[1] = (m.e[2][1] + m.e[1][2]) / divisor;
        r.v[3] = (m.e[1][0] - m.e[0][1]) / divisor;
    } break;

    case 3: {
        r.v[0] = (m.e[2][1] - m.e[1][2]) / divisor;
        r.v[1] = (m.e[0][2] - m.e[2][0]) / divisor;
        r.v[2] = (m.e[1][0] - m.e[0][1]) / divisor;
    } break;

    default: {
        JK_ASSERT(0);
    } break;
    }

    return jk_vec4_normalized(r);
}

// ---- JkQuat end -------------------------------------------------------------

// ---- JkTransform begin ------------------------------------------------------

JK_PUBLIC JkMat4 jk_mat4_from_transform(JkTransform t) {
    JkMat4 result = jk_mat4_scale(t.scale);
    result = jk_mat4_mul(jk_mat4_from_quat(t.rotation), result);
    result = jk_mat4_mul(jk_mat4_translate(t.translation), result);
    return result;
}

JK_PUBLIC JkMat4 jk_mat4_from_transform_inv(JkTransform t) {
    JkMat4 result = jk_mat4_translate(jk_vec3_mul(-1, t.translation));
    result = jk_mat4_mul(jk_mat4_from_quat(jk_quat_conjugate(t.rotation)), result);
    JkVec3 inv_scale;
    for (int64_t i = 0; i < 3; i++) {
        inv_scale.v[i] = 1 / t.scale.v[i];
    }
    result = jk_mat4_mul(jk_mat4_scale(inv_scale), result);
    return result;
}

// ---- JkTransform end --------------------------------------------------------

// ---- Geometry begin ---------------------------------------------------------

JK_PUBLIC float jk_segment_y_intersection(JkSegment2d segment, float y) {
    float delta_y = segment.p1.y - segment.p0.y;
    JK_ASSERT(delta_y != 0);
    return ((segment.p1.x - segment.p0.x) / delta_y) * (y - segment.p0.y) + segment.p0.x;
}

JK_PUBLIC float jk_segment_x_intersection(JkSegment2d segment, float x) {
    float delta_x = segment.p1.x - segment.p0.x;
    JK_ASSERT(delta_x != 0);
    return ((segment.p1.y - segment.p0.y) / delta_x) * (x - segment.p0.x) + segment.p0.y;
}

JK_PUBLIC JkEdge jk_edge_from_points(JkVec2 a, JkVec2 b) {
    JkEdge edge;
    if (a.y < b.y) {
        edge.segment.p0 = a;
        edge.segment.p1 = b;
        edge.direction = -1.0f;
    } else {
        edge.segment.p0 = b;
        edge.segment.p1 = a;
        edge.direction = 1.0f;
    }
    return edge;
}

JK_PUBLIC JkRect jk_rect(JkVec2 position, JkVec2 dimensions) {
    return (JkRect){position, jk_vec2_add(position, dimensions)};
}

JK_PUBLIC JkIntVec2 jk_int_rect_dimensions(JkIntRect rect) {
    return (JkIntVec2){rect.max.x - rect.min.x, rect.max.y - rect.min.y};
}

JK_PUBLIC b32 jk_int_rect_point_test(JkIntRect rect, JkIntVec2 point) {
    return rect.min.x <= point.x && point.x < rect.max.x && rect.min.y <= point.y
            && point.y < rect.max.y;
}

JK_PUBLIC JkIntRect jk_int_rect_intersect(JkIntRect a, JkIntRect b) {
    return (JkIntRect){
        .min.x = JK_MAX(a.min.x, b.min.x),
        .min.y = JK_MAX(a.min.y, b.min.y),
        .max.x = JK_MIN(a.max.x, b.max.x),
        .max.y = JK_MIN(a.max.y, b.max.y),
    };
}

JK_PUBLIC float jk_distance_to_segment_2d_sqr(JkVec2 p, JkSegment2d s) {
    JkVec2 v01 = jk_vec2_sub(s.e[1], s.e[0]);
    JkVec2 v0p = jk_vec2_sub(p, s.e[0]);
    float dot = jk_vec2_dot(v01, v0p);
    if (dot <= 0) {
        return jk_vec2_magnitude_sqr(v0p);
    }
    float mag = jk_vec2_magnitude_sqr(v01);
    if (mag <= dot) {
        return jk_vec2_distance_sqr(s.e[1], p);
    } else {
        float cross = jk_vec2_cross(v01, v0p);
        return (cross * cross) / mag;
    }
}

JK_PUBLIC b32 jk_segments_intersect_2d(JkSegment2d a, JkSegment2d b) {
    JkVec2 a01 = jk_vec2_sub(a.p1, a.p0);
    JkVec2 b01 = jk_vec2_sub(b.p1, b.p0);
    float ab0 = jk_vec2_cross(a01, jk_vec2_sub(b.p0, a.p0));
    float ab1 = jk_vec2_cross(a01, jk_vec2_sub(b.p1, a.p0));
    float ba0 = jk_vec2_cross(b01, jk_vec2_sub(a.p0, b.p0));
    float ba1 = jk_vec2_cross(b01, jk_vec2_sub(a.p1, b.p0));
    // b's endpoints on opposite sides of a and a's endpoints on opposite sides of b
    // x*y < 0 is terse way to say 'Do x and y have opposite signs?'
    return ab0 * ab1 < 0 && ba0 * ba1 < 0;
}

JK_PUBLIC float jk_segment_to_segment_distance_2d_sqr(JkSegment2d a, JkSegment2d b) {
    if (jk_segments_intersect_2d(a, b)) {
        return 0;
    }
    float r = jk_distance_to_segment_2d_sqr(a.p0, b);
    r = JK_MIN(r, jk_distance_to_segment_2d_sqr(a.p1, b));
    r = JK_MIN(r, jk_distance_to_segment_2d_sqr(b.p0, a));
    r = JK_MIN(r, jk_distance_to_segment_2d_sqr(b.p1, a));
    return r;
}

// Requires cross(b-a, c-a) > 0
JK_PUBLIC b32 jk_point_in_triangle_2d(JkVec2 p, JkVec2 a, JkVec2 b, JkVec2 c) {
    float w0 = jk_vec2_cross(jk_vec2_sub(b, a), jk_vec2_sub(p, a));
    float w1 = jk_vec2_cross(jk_vec2_sub(c, b), jk_vec2_sub(p, b));
    float w2 = jk_vec2_cross(jk_vec2_sub(a, c), jk_vec2_sub(p, c));
    return 0 < w0 && 0 < w1 && 0 < w2;
}

// Requires cross(b-a, c-a) > 0
JK_PUBLIC float jk_segment_to_triangle_distance_2d_sqr(
        JkSegment2d s, JkVec2 a, JkVec2 b, JkVec2 c) {
    if (jk_point_in_triangle_2d(s.p0, a, b, c)) {
        return 0;
    }
    float r = jk_segment_to_segment_distance_2d_sqr(s, (JkSegment2d){a, b});
    r = JK_MIN(r, jk_segment_to_segment_distance_2d_sqr(s, (JkSegment2d){b, c}));
    r = JK_MIN(r, jk_segment_to_segment_distance_2d_sqr(s, (JkSegment2d){c, a}));
    return r;
}

JK_PUBLIC JkVec3 jk_closest_point_on_triangle(JkVec3 p, JkVec3 a, JkVec3 b, JkVec3 c) {
    JkVec3 ap = jk_vec3_sub(p, a);
    JkVec3 bp = jk_vec3_sub(p, b);
    JkVec3 cp = jk_vec3_sub(p, c);

    JkVec3 ab = jk_vec3_sub(b, a);
    JkVec3 bc = jk_vec3_sub(c, b);
    JkVec3 ca = jk_vec3_sub(a, c);

    float dot_ab = jk_vec3_dot(ap, ab);
    float dot_ba = jk_vec3_dot(bp, jk_vec3_negate(ab));
    float dot_bc = jk_vec3_dot(bp, bc);
    float dot_cb = jk_vec3_dot(cp, jk_vec3_negate(bc));
    float dot_ca = jk_vec3_dot(cp, ca);
    float dot_ac = jk_vec3_dot(ap, jk_vec3_negate(ca));

    // If p is in a vertex voronoi region, return that vertex
    if (dot_ab <= 0 && dot_ac <= 0) {
        return a;
    }
    if (dot_ba <= 0 && dot_bc <= 0) {
        return b;
    }
    if (dot_ca <= 0 && dot_cb <= 0) {
        return c;
    }

    // Compute edge weights
    float w_ab = dot_bc * dot_ab + dot_ba * (dot_ac - dot_ab);
    float w_bc = dot_ba * dot_cb - dot_bc * (dot_cb - dot_ca);
    float w_ca = dot_ab * dot_ca + dot_ac * (dot_cb - dot_ca);

    // If p is in an edge voronoi region, project p to that edge
    if (w_ab <= 0 && 0 <= dot_ab && 0 <= dot_ba) {
        float t = dot_ab / (dot_ab + dot_ba);
        return jk_vec3_add(a, jk_vec3_mul(t, ab));
    }
    if (w_bc <= 0 && 0 <= dot_bc && 0 <= dot_cb) {
        float t = dot_bc / (dot_bc + dot_cb);
        return jk_vec3_add(b, jk_vec3_mul(t, bc));
    }
    if (w_ca <= 0 && 0 <= dot_ca && 0 <= dot_ac) {
        float t = dot_ca / (dot_ca + dot_ac);
        return jk_vec3_add(c, jk_vec3_mul(t, ca));
    }

    // If we made it this far, then p is in the triangle voronoi region. Project p to the triangle
    // using barycentric coordinates.

    float bary_a = w_bc / (w_ab + w_bc + w_ca);
    float bary_b = w_ca / (w_ab + w_bc + w_ca);
    float bary_c = 1 - bary_a - bary_b;

    JkVec3 result = jk_vec3_mul(bary_a, a);
    result = jk_vec3_add(result, jk_vec3_mul(bary_b, b));
    result = jk_vec3_add(result, jk_vec3_mul(bary_c, c));

    return result;
}

JK_PUBLIC JkVec3 jk_triangle_normal(JkVec3 v0, JkVec3 v1, JkVec3 v2) {
    return jk_vec3_normalized(jk_vec3_cross(jk_vec3_sub(v1, v0), jk_vec3_sub(v2, v0)));
}

// ---- Geometry end -----------------------------------------------------------

// ---- Random generator begin -------------------------------------------------

// Bob Jenkins's pseudorandom number generator aka JSF64 from
// https://burtleburtle.net/bob/rand/talksmall.html

static uint64_t jk_rotate_left(uint64_t value, int64_t shift) {
    JK_DEBUG_ASSERT(0 <= shift && shift < 64);
    return (value << shift) | (value >> (64 - shift));
}

JK_PUBLIC JkRandomGeneratorU64 jk_random_generator_new_u64(uint64_t seed) {
    JkRandomGeneratorU64 g = {
        g.a = 0xf1ea5eed,
        g.b = seed,
        g.c = seed,
        g.d = seed,
    };

    for (int64_t i = 0; i < 20; i++) {
        jk_random_u64(&g);
    }

    return g;
}

JK_PUBLIC uint64_t jk_random_u64(JkRandomGeneratorU64 *g) {
    uint64_t e = g->a - jk_rotate_left(g->b, 7);
    g->a = g->b ^ jk_rotate_left(g->c, 13);
    g->b = g->c + jk_rotate_left(g->d, 37);
    g->c = g->d + e;
    g->d = e + g->a;
    return g->d;
}

// ---- Random generator end ---------------------------------------------------

// ---- JkKeyboard begin -------------------------------------------------------

JK_PUBLIC void jk_keyboard_clear(JkKeyboard *keyboard) {
    jk_memset(&keyboard->pressed,
            0,
            JK_ARRAY_COUNT(keyboard->pressed) * sizeof(keyboard->pressed[0]));
    jk_memset(&keyboard->released,
            0,
            JK_ARRAY_COUNT(keyboard->released) * sizeof(keyboard->released[0]));
}

JK_PUBLIC b32 jk_key_down(JkKeyboard *keyboard, JkKey key) {
    return (keyboard->down[key / 8] >> (key % 8)) & 1;
}

JK_PUBLIC b32 jk_key_pressed(JkKeyboard *keyboard, JkKey key) {
    return (keyboard->pressed[key / 8] >> (key % 8)) & 1;
}

JK_PUBLIC b32 jk_key_released(JkKeyboard *keyboard, JkKey key) {
    return (keyboard->released[key / 8] >> (key % 8)) & 1;
}

// ---- JkKeyboard end ---------------------------------------------------------

// ---- JkMouse begin ----------------------------------------------------------

JK_PUBLIC void jk_mouse_clear(JkMouse *mouse) {
    mouse->flags &= ~(JK_MASK(JK_MOUSE_LEFT_PRESSED) | JK_MASK(JK_MOUSE_LEFT_RELEASED)
            | JK_MASK(JK_MOUSE_RIGHT_PRESSED) | JK_MASK(JK_MOUSE_RIGHT_RELEASED));
    mouse->delta = (JkVec2){0};
}

// ---- JkMouse end ------------------------------------------------------------

// ---- Profile begin ----------------------------------------------------------

#define JK_PROFILE_MAX_ZONES 1024

typedef struct JkProfile {
    uint64_t start;

    int64_t frame_count;
    int64_t frame_elapsed[JK_PROFILE_FRAME_TYPE_COUNT];

#if !JK_PROFILE_DISABLE
    int64_t zone_count;
    JkProfileZone *zones[JK_PROFILE_MAX_ZONES];
    JkProfileZone *zone_current;
    int64_t zone_depth;
#endif
} JkProfile;

static JkProfile jk_profile;

JK_PUBLIC void jk_profile_frame_begin(void) {
    if (!jk_profile.frame_count) {
        jk_profile.frame_elapsed[JK_PROFILE_FRAME_MIN] = INT64_MAX;
        jk_profile.frame_elapsed[JK_PROFILE_FRAME_MAX] = INT64_MIN;
    }
    jk_profile.frame_count++;
    jk_profile.start = jk_cpu_timer_get();
}

JK_PUBLIC void jk_profile_frame_end(void) {
    int64_t elapsed = jk_cpu_timer_get() - jk_profile.start;

    jk_profile.frame_elapsed[JK_PROFILE_FRAME_TOTAL] += elapsed;

    b32 is_min = elapsed < jk_profile.frame_elapsed[JK_PROFILE_FRAME_MIN];
    if (is_min) {
        jk_profile.frame_elapsed[JK_PROFILE_FRAME_MIN] = elapsed;
    }

    b32 is_max = jk_profile.frame_elapsed[JK_PROFILE_FRAME_MAX] < elapsed;
    if (is_max) {
        jk_profile.frame_elapsed[JK_PROFILE_FRAME_MAX] = elapsed;
    }

#if !JK_PROFILE_DISABLE
    for (int64_t i = 0; i < jk_profile.zone_count; i++) {
        JkProfileZone *zone = jk_profile.zones[i];

        JkProfileZoneFrame current = zone->frames[JK_PROFILE_FRAME_CURRENT];
        zone->frames[JK_PROFILE_FRAME_CURRENT] = (JkProfileZoneFrame){0};

        for (JkProfileMetric metric = 0; metric < JK_PROFILE_METRIC_COUNT; metric++) {
            zone->frames[JK_PROFILE_FRAME_TOTAL].a[metric] += current.a[metric];
        }
        if (is_min) {
            zone->frames[JK_PROFILE_FRAME_MIN] = current;
        }
        if (is_max) {
            zone->frames[JK_PROFILE_FRAME_MAX] = current;
        }
    }
#endif
}

static void jk_profile_report_frame_build(JkArena *arena,
        JkBuffer name,
        JkProfileFrameType frame_index,
        double frequency,
        int64_t frame_count) {
    int64_t total = jk_profile.frame_elapsed[frame_index];
    double total_ms = 1000.0 * (double)total / (frequency * (double)frame_count);
    JK_FORMAT(arena,
            jkfs(name),
            jkfn(": "),
            jkfi(total / frame_count),
            jkfn(" ("),
            jkff(total_ms, 4),
            jkfn("ms)\n"));

#if !JK_PROFILE_DISABLE
    for (int64_t i = 0; i < jk_profile.zone_count; i++) {
        JkProfileZone *zone = jk_profile.zones[i];
        JkProfileZoneFrame *frame = zone->frames + frame_index;
        if (frame->hit_count <= 0) {
            continue;
        }

#if JK_BUILD_MODE == JK_DEBUG_SLOW
        JK_ASSERT(zone->active_count == 0
                && "jk_profile_zone_begin was called without a matching "
                   "jk_profile_zone_end");
#endif

        char *tabs = jk_arena_push(arena, zone->depth);
        for (int64_t j = 0; j < zone->depth; j++) {
            tabs[j] = '\t';
        }

        JK_FORMAT(arena,
                jkfn("\t"),
                jkfs(zone->name),
                jkfn("["),
                jkfi(frame->hit_count / frame_count),
                jkfn("]: "),
                jkfi(frame->elapsed_exclusive / frame_count),
                jkfn(" ("),
                jkff(frame->elapsed_exclusive / (double)total * 100.0, 2),
                jkfn("%"));
        if (frame->elapsed_inclusive != frame->elapsed_exclusive) {
            JK_FORMAT(arena,
                    jkfn(", "),
                    jkff(frame->elapsed_inclusive / (double)total * 100.0, 2),
                    jkfn("% w/ children"));
        }
        char *close_paren = jk_arena_push(arena, 1);
        *close_paren = ')';

        if (frame->byte_count) {
            double seconds = (double)frame->elapsed_inclusive / frequency;
            JK_FORMAT(arena,
                    jkfn(" "),
                    jkf_bytes(frame->byte_count / (double)frame_count),
                    jkfn(" at "),
                    jkf_bytes(frame->byte_count / seconds),
                    jkfn("/s"));
        }

        JK_FORMAT(arena, jkf_nl);
    }
#endif
}

JK_PUBLIC JkBuffer jk_profile_report(JkArena *arena, int64_t frequency) {
    JkBuffer result = {.data = jk_arena_pointer_current(arena)};

    JK_FORMAT(arena, jkf_nl, jkfn("CPU frequency: "), jkfi(frequency), jkf_nl);

    if (jk_profile.frame_count == 0) {
        JK_FORMAT(arena, jkfn("\nNo profile data was captured.\n"));
    } else if (jk_profile.frame_count == 1) {
        jk_profile_report_frame_build(
                arena, JKS("Total time"), JK_PROFILE_FRAME_MIN, (double)frequency, 1);
    } else {
        jk_profile_report_frame_build(
                arena, JKS("Min"), JK_PROFILE_FRAME_MIN, (double)frequency, 1);
        jk_profile_report_frame_build(
                arena, JKS("Max"), JK_PROFILE_FRAME_MAX, (double)frequency, 1);
        jk_profile_report_frame_build(arena,
                JKS("Average"),
                JK_PROFILE_FRAME_TOTAL,
                (double)frequency,
                jk_profile.frame_count);
    }
    result.size = (uint8_t *)jk_arena_pointer_current(arena) - result.data;

    return result;
}

JK_PUBLIC void jk_profile_reset(void) {
    jk_profile.frame_count = 0;
    jk_memset(jk_profile.frame_elapsed, 0, sizeof(jk_profile.frame_elapsed));

#if !JK_PROFILE_DISABLE
    for (int64_t i = 0; i < jk_profile.zone_count; i++) {
        JkProfileZone *zone = jk_profile.zones[i];
        jk_memset(zone->frames, 0, sizeof(zone->frames));
#if JK_BUILD_MODE == JK_DEBUG_SLOW
        zone->active_count = 0;
#endif
    }
    jk_profile.zone_current = 0;
    jk_profile.zone_depth = 0;
#endif
}

#if !JK_PROFILE_DISABLE

JK_PUBLIC void jk_profile_zone_begin(
        JkProfileTiming *timing, JkProfileZone *zone, JkBuffer name, int64_t byte_count) {
    JkProfileZoneFrame *frame = zone->frames + JK_PROFILE_FRAME_CURRENT;

    if (!zone->seen) {
        zone->seen = 1;
        zone->name = name;
        zone->depth = jk_profile.zone_depth;
        frame->byte_count += byte_count; // TODO: Should this really be in the if (!seen) block?
        jk_profile.zones[jk_profile.zone_count++] = zone;
        JK_DEBUG_ASSERT(jk_profile.zone_count <= JK_PROFILE_MAX_ZONES);
    }

    timing->parent = jk_profile.zone_current;
    jk_profile.zone_current = zone;
    jk_profile.zone_depth++;

    timing->saved_elapsed_inclusive = frame->elapsed_inclusive;

#if JK_BUILD_MODE == JK_DEBUG_SLOW
    zone->active_count++;
    timing->zone = zone;
    timing->ended = 0;
#endif

    timing->start = jk_cpu_timer_get();
    return;
}

JK_PUBLIC void jk_profile_zone_end(JkProfileTiming *timing) {
    int64_t elapsed = jk_cpu_timer_get() - timing->start;
    JkProfileZoneFrame *parent_frame = timing->parent->frames + JK_PROFILE_FRAME_CURRENT;
    JkProfileZoneFrame *current_frame = jk_profile.zone_current->frames + JK_PROFILE_FRAME_CURRENT;

#if JK_BUILD_MODE == JK_DEBUG_SLOW
    JK_ASSERT(!timing->ended
            && "jk_profile_zone_end: Called multiple times for a single timing instance");
    timing->ended = 1;
    timing->zone->active_count--;
    JK_ASSERT(timing->zone->active_count >= 0
            && "jk_profile_zone_end: Called more times than "
               "jk_profile_zone_begin for some zone");
    JK_ASSERT(jk_profile.zone_current == timing->zone
            && "jk_profile_zone_end: Must end all child timings before ending their "
               "parent");
#endif

    if (timing->parent) {
        parent_frame->elapsed_exclusive -= elapsed;
    }
    current_frame->elapsed_exclusive += elapsed;
    current_frame->elapsed_inclusive = timing->saved_elapsed_inclusive + elapsed;
    current_frame->hit_count++;

    jk_profile.zone_current = timing->parent;
    jk_profile.zone_depth--;
}

#endif

// ---- Profile end ------------------------------------------------------------

// ---- File formats begin -----------------------------------------------------

JK_PUBLIC b32 jk_riff_chunk_valid(JkRiffChunkMain *chunk_main, JkRiffChunk *chunk) {
    return ((uint8_t *)chunk - (uint8_t *)&chunk_main->form_type) < chunk_main->size;
}

JK_PUBLIC JkRiffChunk *jk_riff_chunk_next(JkRiffChunk *chunk) {
    return (JkRiffChunk *)(chunk->data + ((chunk->size + 1) & ~1));
}

// ---- File formats end -------------------------------------------------------

JK_GLOBAL_DEFINE JK_READONLY JkConversionUnion jk_f64_infinity = {
    .uint64_v = 0x7ff0000000000000llu};
JK_GLOBAL_DEFINE JK_READONLY JkConversionUnion jk_f32_infinity = {.uint32_v = 0x7f800000};

JK_PUBLIC JkColor3 jk_color3_from_4(JkColor color) {
    return (JkColor3){.r = color.r, .g = color.g, .b = color.b};
}

JK_PUBLIC JkColor jk_color4_from_3(JkColor3 color, uint8_t alpha) {
    return (JkColor){.r = color.r, .b = color.b, .g = color.g, .a = alpha};
}

JK_PUBLIC JkColor jk_color_alpha_blend(JkColor foreground, JkColor background, uint8_t alpha) {
    JkColor result = {0, 0, 0, 255};
    for (uint8_t i = 0; i < 3; i++) {
        result.v[i] = ((int32_t)foreground.v[i] * (int32_t)alpha
                              + background.v[i] * (255 - (int32_t)alpha))
                / 255;
    }
    return result;
}

JK_PUBLIC JkColor jk_color_disjoint_over(JkColor fg, JkColor bg) {
    JkColor result;

    if (fg.a == 0) {
        result = bg;
    } else if (fg.a == 255) {
        result = fg;
    } else {
        uint8_t bg_a = JK_MIN(bg.a, 255 - fg.a);
        result.a = fg.a + bg_a;
        for (uint32_t i = 0; i < 3; i++) {
            result.v[i] =
                    (uint8_t)(((uint32_t)fg.v[i] * fg.a + (uint32_t)bg.v[i] * bg_a) / result.a);
        }
    }

    return result;
}

JK_PUBLIC void jk_trap(void) {
#if defined(_MSC_VER) && !defined(__clang__)
    __debugbreak();
#elif defined(__clang__) || defined(__GNUC__)
    __builtin_debugtrap();
#endif
}

JK_NOINLINE JK_PUBLIC void jk_panic(void) {
    jk_trap();
    for (;;) {
    }
}

JK_PUBLIC void jk_assert_failed(char *message, char *file, int64_t line) {
    JK_LOGF(JK_LOG_FATAL,
            jkfn("Assertion failed: "),
            jkfn(message),
            jkfn(", "),
            jkfn(file),
            jkfn(":"),
            jkfu(line),
            jkf_nl);
    jk_panic();
}

JK_PUBLIC void jk_soft_assert_failed(char *message, char *file, int64_t line) {
    JK_LOGF(JK_LOG_WARNING, jkfn(message), jkfn(", "), jkfn(file), jkfn(":"), jkfu(line), jkf_nl);
}

/**
 * Attempt to parse a positive integer
 *
 * @return The parsed integer if successful, -1 if failed
 */
JK_PUBLIC int32_t jk_parse_positive_integer(char *string) {
    int32_t multiplier = 1;
    int32_t result = 0;
    for (int64_t i = jk_strlen(string) - 1; i >= 0; i--) {
        if (jk_char_is_digit(string[i])) {
            result += (string[i] - '0') * multiplier;
            multiplier *= 10;
        } else if (!(string[i] == ',' || string[i] == '\'' || string[i] == '_')) {
            // Error if character is not a digit or one of the permitted separators
            return -1;
        }
    }
    return result;
}

JK_PUBLIC void *jk_memset(void *address, uint8_t value, int64_t size) {
    uint8_t *bytes = address;
    for (int64_t i = 0; i < size; i++) {
        bytes[i] = value;
    }
    return address;
}

JK_PUBLIC void *jk_memcpy(void *dest, void *src, int64_t size) {
    uint8_t *dest_bytes = dest;
    uint8_t *src_bytes = src;
    for (int64_t i = 0; i < size; i++) {
        dest_bytes[i] = src_bytes[i];
    }
    return dest;
}

/**
 * @brief Returns a hash for the given 32 bit value
 *
 * From https://github.com/skeeto/hash-prospector
 */
JK_PUBLIC uint32_t jk_hash_uint32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x21f0aaad;
    x ^= x >> 15;
    x *= 0x735a2d97;
    x ^= x >> 15;
    return x;
}

JK_PUBLIC uint64_t jk_hash_uint64(uint64_t x) {
    uint32_t lo = (uint32_t)x;
    uint32_t hi = (uint32_t)(x >> 32);
    uint32_t lo_hash = jk_hash_uint32(lo);
    uint32_t hi_hash = jk_hash_uint32(hi ^ lo_hash);
    return ((uint64_t)hi_hash << 32) | (lo_hash ^ hi_hash);
}

// clang-format off
JK_GLOBAL_DEFINE JK_READONLY uint8_t jk_bit_reverse_table[256] = {
    0x00, 0x80, 0x40, 0xc0, 0x20, 0xa0, 0x60, 0xe0,
    0x10, 0x90, 0x50, 0xd0, 0x30, 0xb0, 0x70, 0xf0,
    0x08, 0x88, 0x48, 0xc8, 0x28, 0xa8, 0x68, 0xe8,
    0x18, 0x98, 0x58, 0xd8, 0x38, 0xb8, 0x78, 0xf8,
    0x04, 0x84, 0x44, 0xc4, 0x24, 0xa4, 0x64, 0xe4,
    0x14, 0x94, 0x54, 0xd4, 0x34, 0xb4, 0x74, 0xf4,
    0x0c, 0x8c, 0x4c, 0xcc, 0x2c, 0xac, 0x6c, 0xec,
    0x1c, 0x9c, 0x5c, 0xdc, 0x3c, 0xbc, 0x7c, 0xfc,
    0x02, 0x82, 0x42, 0xc2, 0x22, 0xa2, 0x62, 0xe2,
    0x12, 0x92, 0x52, 0xd2, 0x32, 0xb2, 0x72, 0xf2,
    0x0a, 0x8a, 0x4a, 0xca, 0x2a, 0xaa, 0x6a, 0xea,
    0x1a, 0x9a, 0x5a, 0xda, 0x3a, 0xba, 0x7a, 0xfa,
    0x06, 0x86, 0x46, 0xc6, 0x26, 0xa6, 0x66, 0xe6,
    0x16, 0x96, 0x56, 0xd6, 0x36, 0xb6, 0x76, 0xf6,
    0x0e, 0x8e, 0x4e, 0xce, 0x2e, 0xae, 0x6e, 0xee,
    0x1e, 0x9e, 0x5e, 0xde, 0x3e, 0xbe, 0x7e, 0xfe,
    0x01, 0x81, 0x41, 0xc1, 0x21, 0xa1, 0x61, 0xe1,
    0x11, 0x91, 0x51, 0xd1, 0x31, 0xb1, 0x71, 0xf1,
    0x09, 0x89, 0x49, 0xc9, 0x29, 0xa9, 0x69, 0xe9,
    0x19, 0x99, 0x59, 0xd9, 0x39, 0xb9, 0x79, 0xf9,
    0x05, 0x85, 0x45, 0xc5, 0x25, 0xa5, 0x65, 0xe5,
    0x15, 0x95, 0x55, 0xd5, 0x35, 0xb5, 0x75, 0xf5,
    0x0d, 0x8d, 0x4d, 0xcd, 0x2d, 0xad, 0x6d, 0xed,
    0x1d, 0x9d, 0x5d, 0xdd, 0x3d, 0xbd, 0x7d, 0xfd,
    0x03, 0x83, 0x43, 0xc3, 0x23, 0xa3, 0x63, 0xe3,
    0x13, 0x93, 0x53, 0xd3, 0x33, 0xb3, 0x73, 0xf3,
    0x0b, 0x8b, 0x4b, 0xcb, 0x2b, 0xab, 0x6b, 0xeb,
    0x1b, 0x9b, 0x5b, 0xdb, 0x3b, 0xbb, 0x7b, 0xfb,
    0x07, 0x87, 0x47, 0xc7, 0x27, 0xa7, 0x67, 0xe7,
    0x17, 0x97, 0x57, 0xd7, 0x37, 0xb7, 0x77, 0xf7,
    0x0f, 0x8f, 0x4f, 0xcf, 0x2f, 0xaf, 0x6f, 0xef,
    0x1f, 0x9f, 0x5f, 0xdf, 0x3f, 0xbf, 0x7f, 0xff,
};
// clang-format on

JK_PUBLIC uint16_t jk_bit_reverse_u16(uint16_t value) {
    return ((uint16_t)jk_bit_reverse_table[value & 0xff] << 8) | jk_bit_reverse_table[value >> 8];
}

JK_PUBLIC uint64_t jk_signed_shift(uint64_t value, int64_t amount) {
    if (amount < 0) {
        return amount <= -64 ? 0 : value >> -amount;
    } else {
        return 64 <= amount ? 0 : value << amount;
    }
}

JK_PUBLIC uint32_t jk_signed_shift_u32(uint32_t value, int64_t amount) {
    if (amount < 0) {
        return amount <= -32 ? 0 : value >> -amount;
    } else {
        return 32 <= amount ? 0 : value << amount;
    }
}

JK_PUBLIC b32 jk_is_power_of_two(int64_t x) {
    return x && (x & (x - 1)) == 0;
}

// Rounds up to nearest power of 2. Leaves 0 as 0.
JK_PUBLIC int64_t jk_round_up_to_power_of_2(int64_t x) {
    if (x <= 0) {
        return 0;
    } else {
        x--;
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        x |= x >> 32;
        x++;
        return x;
    }
}

// Rounds down to nearest power of 2. Leaves 0 as 0.
JK_PUBLIC int64_t jk_round_down_to_power_of_2(int64_t x) {
    if (x <= 0) {
        return 0;
    } else {
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        x |= x >> 32;
        x -= x >> 1;
        return x;
    }
}

JK_PUBLIC int32_t jk_round(float value) {
    return (int32_t)(value + 0.5f);
}

JK_PUBLIC b32 jk_float32_equal(float a, float b, float tolerance) {
    return JK_ABS(b - a) < tolerance;
}

JK_PUBLIC b32 jk_float64_equal(double a, double b, double tolerance) {
    return JK_ABS(b - a) < tolerance;
}

// ---- raddebugger type views begin -------------------------------------------

#ifndef RADDBG_MARKUP_H

#define raddbg_glue_(a, b) a##b
#define raddbg_glue(a, b) raddbg_glue_(a, b)
#define raddbg_gen_data_id() raddbg_glue(raddbg_data__, __COUNTER__)

#ifdef _WIN32
#pragma section(".raddbg", read, write)
#define raddbg_exe_data __declspec(allocate(".raddbg"))
#define raddbg_type_view(type, ...)               \
    raddbg_exe_data char raddbg_gen_data_id()[] = \
            ("type_view: {type: ```" #type "```, expr: ```" #__VA_ARGS__ "```}")
#else
#define raddbg_type_view(type, ...) \
    struct raddbg_gen_data_id() {   \
        int __unused__;             \
    }
#endif

#endif

raddbg_type_view(JkBuffer, text(data, size = size));
raddbg_type_view(JkBufferArray, array(e, count));
raddbg_type_view(JkFormatItemArray, array(e, count));
raddbg_type_view(JkIntVec2, omit($, v));
raddbg_type_view(JkIntVec2Array, array(e, count));
raddbg_type_view(JkVec2, omit($, v));
raddbg_type_view(JkVec2Array, array(e, count));
raddbg_type_view(JkVec3, omit($, v));
raddbg_type_view(JkVec3Array, array(e, count));
raddbg_type_view(JkEdgeArray, array(e, count));
raddbg_type_view(JkFloatArray, array(e, count));
raddbg_type_view(JkDoubleArray, array(e, count));
raddbg_type_view(JkInt32Array, array(e, count));
raddbg_type_view(JkInt64Array, array(e, count));
raddbg_type_view(JkColor3, omit($, v));
raddbg_type_view(JkColor, omit($, v));

// ---- raddebugger type views end -------------------------------------------
