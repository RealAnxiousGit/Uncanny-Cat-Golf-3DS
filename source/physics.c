// Circle movement against the level's static shapes, following the steps of
// Godot 4's PhysicsServer2D body_test_motion (recovery, cast, rest info), so the
// cat bounces the way it does in the original game.
#include <stddef.h>
#include <string.h>

#include "ucg.h"

#define SAFE_MARGIN 0.08f            // CharacterBody2D.safe_margin default
#define MIN_CONTACT_DEPTH (SAFE_MARGIN * 0.05f)
#define RECOVER_STEPS 4
#define CAST_STEPS 8

static Shape *dyn_shapes;
static int dyn_n;
static int exclude_idx = -1;

void phys_set_dynamic(Shape *shapes, int n) {
    dyn_shapes = shapes;
    dyn_n = n;
}

void phys_set_exclude(int shape_index) { exclude_idx = shape_index; }

static inline int total_shapes(const LevelDef *lv) { return lv->nshapes + dyn_n; }

// shape i, or NULL when it's switched off / excluded
static inline const Shape *shape_at(const LevelDef *lv, int i, uint32_t mask) {
    if (i == exclude_idx) return NULL;
    const Shape *s = i < lv->nshapes ? &lv->shapes[i] : &dyn_shapes[i - lv->nshapes];
    return (s->layers & mask) ? s : NULL;
}

static vec2 closest_on_segment(vec2 p, vec2 a, vec2 b) {
    vec2 ab = v2sub(b, a);
    float l2 = v2len2(ab);
    float t = l2 > 0 ? clampf(v2dot(v2sub(p, a), ab) / l2, 0, 1) : 0;
    return v2add(a, v2mul(ab, t));
}

static bool point_in_poly(const Shape *s, vec2 p) {
    bool in = false;
    for (int i = 0, j = s->n - 1; i < s->n; j = i++) {
        vec2 a = s->pts[i], b = s->pts[j];
        if ((a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x) in = !in;
    }
    return in;
}

// Closest point on the shape's outline to p; *inside tells whether p is inside.
static vec2 closest_point(const Shape *s, vec2 p, bool *inside) {
    if (s->kind == SHAPE_CIRCLE) {
        vec2 d = v2sub(p, s->c);
        float l = v2len(d);
        *inside = l < s->r;
        if (l < 1e-6f) return v2add(s->c, v2(s->r, 0));
        return v2add(s->c, v2mul(d, s->r / l));
    }
    vec2 best = s->pts[0];
    float bd = 1e30f;
    for (int i = 0, j = s->n - 1; i < s->n; j = i++) {
        vec2 c = closest_on_segment(p, s->pts[j], s->pts[i]);
        float d = v2len2(v2sub(p, c));
        if (d < bd) { bd = d; best = c; }
    }
    *inside = point_in_poly(s, p);
    return best;
}

// Signed separation between circle (p, r) and shape: < 0 means overlap.
// Also returns the contact normal (pointing from the shape towards the circle).
static float separation(const Shape *s, vec2 p, float r, vec2 *normal) {
    bool inside;
    vec2 c = closest_point(s, p, &inside);
    vec2 d = v2sub(p, c);
    float l = v2len(d);
    vec2 n = l > 1e-6f ? v2mul(d, 1.0f / l) : v2(0, -1);
    if (inside) {
        n = v2mul(n, -1);
        l = -l;
    }
    if (normal) *normal = n;
    return l - r;
}

static bool seg_seg_intersect(vec2 a, vec2 b, vec2 c, vec2 d) {
    float d1 = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    float d2 = (b.x - a.x) * (d.y - a.y) - (b.y - a.y) * (d.x - a.x);
    float d3 = (d.x - c.x) * (a.y - c.y) - (d.y - c.y) * (a.x - c.x);
    float d4 = (d.x - c.x) * (b.y - c.y) - (d.y - c.y) * (b.x - c.x);
    return ((d1 > 0) != (d2 > 0)) && ((d3 > 0) != (d4 > 0));
}

static float seg_seg_dist2(vec2 a, vec2 b, vec2 c, vec2 d) {
    if (seg_seg_intersect(a, b, c, d)) return 0;
    float m = v2len2(v2sub(a, closest_on_segment(a, c, d)));
    float t = v2len2(v2sub(b, closest_on_segment(b, c, d)));
    if (t < m) m = t;
    t = v2len2(v2sub(c, closest_on_segment(c, a, b)));
    if (t < m) m = t;
    t = v2len2(v2sub(d, closest_on_segment(d, a, b)));
    if (t < m) m = t;
    return m;
}

// Does a circle swept from a to b touch the shape?
static bool sweep_hits(const Shape *s, vec2 a, vec2 b, float r) {
    if (s->kind == SHAPE_CIRCLE) {
        vec2 c = closest_on_segment(s->c, a, b);
        float rr = r + s->r;
        return v2len2(v2sub(c, s->c)) < rr * rr;
    }
    if (separation(s, a, r, NULL) < 0) return true;
    if (point_in_poly(s, b)) return true;
    float r2 = r * r;
    for (int i = 0, j = s->n - 1; i < s->n; j = i++)
        if (seg_seg_dist2(a, b, s->pts[j], s->pts[i]) < r2) return true;
    return false;
}

static bool box_overlap(const Shape *s, float x0, float y0, float x1, float y1) {
    return !(s->x1 < x0 || s->x0 > x1 || s->y1 < y0 || s->y0 > y1);
}

static inline void grid_cell_range(const LevelDef *lv, float x0, float y0, float x1, float y1,
                                   int *cx0, int *cy0, int *cx1, int *cy1) {
    float inv = PHYS_GRID_N / (2.0f * lv->bounds);
    int a = (int)((x0 + lv->bounds) * inv);
    int b = (int)((y0 + lv->bounds) * inv);
    int c = (int)((x1 + lv->bounds) * inv);
    int d = (int)((y1 + lv->bounds) * inv);
    *cx0 = a < 0 ? 0 : (a >= PHYS_GRID_N ? PHYS_GRID_N - 1 : a);
    *cy0 = b < 0 ? 0 : (b >= PHYS_GRID_N ? PHYS_GRID_N - 1 : b);
    *cx1 = c < 0 ? 0 : (c >= PHYS_GRID_N ? PHYS_GRID_N - 1 : c);
    *cy1 = d < 0 ? 0 : (d >= PHYS_GRID_N ? PHYS_GRID_N - 1 : d);
}

// Collect unique static+dynamic shape indices overlapping [x0..x1, y0..y1] into out[].
static int query_shapes(const LevelDef *lv, float x0, float y0, float x1, float y1, uint32_t mask,
                        int *out, int cap) {
    int n = 0;
    if (lv->grid_off && lv->grid_mark && lv->nshapes > 0) {
        uint32_t gen = ++((LevelDef *)lv)->grid_gen;
        if (gen == 0) {
            memset(lv->grid_mark, 0, lv->nshapes * sizeof(uint32_t));
            gen = ++((LevelDef *)lv)->grid_gen;
        }
        int cx0, cy0, cx1, cy1;
        grid_cell_range(lv, x0, y0, x1, y1, &cx0, &cy0, &cx1, &cy1);
        for (int cy = cy0; cy <= cy1; cy++) {
            for (int cx = cx0; cx <= cx1; cx++) {
                int cell = cy * PHYS_GRID_N + cx;
                int s0 = lv->grid_off[cell], s1 = lv->grid_off[cell + 1];
                for (int k = s0; k < s1; k++) {
                    int i = lv->grid_idx[k];
                    if (lv->grid_mark[i] == gen) continue;
                    lv->grid_mark[i] = gen;
                    const Shape *s = shape_at(lv, i, mask);
                    if (s && box_overlap(s, x0, y0, x1, y1) && n < cap) out[n++] = i;
                }
            }
        }
    } else {
        for (int i = 0; i < lv->nshapes && n < cap; i++) {
            const Shape *s = shape_at(lv, i, mask);
            if (s && box_overlap(s, x0, y0, x1, y1)) out[n++] = i;
        }
    }
    for (int i = lv->nshapes; i < total_shapes(lv) && n < cap; i++) {
        const Shape *s = shape_at(lv, i, mask);
        if (s && box_overlap(s, x0, y0, x1, y1)) out[n++] = i;
    }
    return n;
}

Collision phys_move_circle(const LevelDef *lv, vec2 *pos, float r, vec2 motion, uint32_t mask) {
    Collision col = {false, {0, 0}, -1, 1.0f};
    vec2 p = *pos;
    int cand[512];

    // 1. recovery: push out of anything we're sinking into
    float reach = r + SAFE_MARGIN;
    for (int it = 0; it < RECOVER_STEPS; it++) {
        bool any = false;
        vec2 rec = v2(0, 0);
        int nc = query_shapes(lv, p.x - reach, p.y - reach, p.x + reach, p.y + reach, mask, cand, 512);
        for (int ci = 0; ci < nc; ci++) {
            const Shape *s = shape_at(lv, cand[ci], mask);
            vec2 n;
            float depth = -separation(s, v2add(p, rec), reach, &n);
            if (depth > MIN_CONTACT_DEPTH) {
                rec = v2add(rec, v2mul(n, (depth - MIN_CONTACT_DEPTH) * 0.4f));
                any = true;
            }
        }
        p = v2add(p, rec);
        if (!any) break;
    }

    // 2. cast: find how far we can go
    float safe = 1.0f, unsafe = 1.0f;
    int best = -1;
    if (v2len2(motion) > 0) {
        vec2 end = v2add(p, motion);
        float bx0 = fminf(p.x, end.x) - r, by0 = fminf(p.y, end.y) - r;
        float bx1 = fmaxf(p.x, end.x) + r, by1 = fmaxf(p.y, end.y) + r;
        int nc = query_shapes(lv, bx0, by0, bx1, by1, mask, cand, 512);
        for (int ci = 0; ci < nc; ci++) {
            int i = cand[ci];
            const Shape *s = shape_at(lv, i, mask);
            if (!sweep_hits(s, p, end, r)) continue;
            if (separation(s, p, r, NULL) < 0) { // stuck
                safe = unsafe = 0;
                best = i;
                break;
            }
            // godot_space_2d.cpp: a swept test at each step, splitting 0.25/0.75 instead of in half
            // once it keeps landing on the same side
            float lo = 0, hi = 1, coeff = 0.5f;
            for (int k = 0; k < CAST_STEPS; k++) {
                float f = lo + (hi - lo) * coeff;
                // CollisionSolver2D::solve with motion * fraction: the shape swept from the start, so a
                // fast body can't skip over a thin wall between two probes
                if (sweep_hits(s, p, v2add(p, v2mul(motion, f)), r)) {
                    hi = f;
                    coeff = (k == 0 || lo > 0) ? 0.5f : 0.25f;
                } else {
                    lo = f;
                    coeff = (k == 0 || hi < 1) ? 0.5f : 0.75f;
                }
            }
            if (lo < safe) {
                safe = lo;
                unsafe = hi;
                best = i;
            }
        }
    }

    // 3. rest info at the unsafe point: deepest contact (averaging symmetric tied corners)
    if (best >= 0) {
        vec2 at = v2add(p, v2mul(motion, unsafe));
        float deepest = -1e30f;
        vec2 n = v2(0, -1);
        int who = best;
        struct { vec2 n; float d; } rests[16];
        int nr = 0;
        int nc = query_shapes(lv, at.x - reach, at.y - reach, at.x + reach, at.y + reach, mask, cand, 512);
        for (int ci = 0; ci < nc; ci++) {
            int i = cand[ci];
            const Shape *s = shape_at(lv, i, mask);
            vec2 nn;
            float depth = -separation(s, at, reach, &nn);
            if (depth > 0) {
                if (nr < 16) rests[nr].n = nn, rests[nr].d = depth, nr++;
                if (depth > deepest) {
                    deepest = depth;
                    n = nn;
                    who = i;
                }
            }
        }
        if (nr > 1 && deepest > 0 && fabsf(n.x) > 0.05f && fabsf(n.y) > 0.05f) {
            vec2 sum = v2(0, 0);
            for (int k = 0; k < nr; k++)
                if (rests[k].d >= deepest - 1e-4f) sum = v2add(sum, rests[k].n);
            if (v2len2(sum) > 1e-6f) n = v2norm(sum);
        }
        col.hit = true;
        col.normal = n;
        col.shape = who;
        col.travel_frac = safe;
        p = v2add(p, v2mul(motion, safe));
    } else {
        p = v2add(p, motion);
    }
    // CharacterBody2D.move_and_collide (cancel_sliding): a push-out smaller than the safe margin that
    // is sideways to the motion is dropped, so the body only moves along its motion
    vec2 travel = v2sub(p, *pos);
    float ml = v2len(motion);
    vec2 mn = ml > 1e-5f ? v2mul(motion, 1.0f / ml) : v2(0, 0);
    float along = v2dot(travel, mn);
    if (v2len(v2sub(travel, v2mul(mn, along))) < SAFE_MARGIN + 0.001f) p = v2add(*pos, v2mul(mn, along));
    *pos = p;
    return col;
}

bool phys_point_solid(const LevelDef *lv, vec2 p, uint32_t mask) {
    int cand[256];
    int nc = query_shapes(lv, p.x, p.y, p.x, p.y, mask, cand, 256);
    for (int ci = 0; ci < nc; ci++) {
        const Shape *s = shape_at(lv, cand[ci], mask);
        if (s->kind == SHAPE_CIRCLE) {
            if (v2len2(v2sub(p, s->c)) < s->r * s->r) return true;
        } else if (point_in_poly(s, p)) {
            return true;
        }
    }
    return false;
}

bool phys_circle_overlaps(const Shape *s, vec2 p, float r) {
    if (p.x + r < s->x0 || p.x - r > s->x1 || p.y + r < s->y0 || p.y - r > s->y1) return false;
    return separation(s, p, r, NULL) < 0;
}
