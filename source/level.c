// Reads the level text files written by tools/convert/levels.py.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ucg.h"

static const char *OBJ_NAMES[OBJ_COUNT] = {"player", "goal", "ghost", "coin", "dblock", "keydoor", "key", "skull",
                                               "token", "jumppad", "spawner", "car", "police",
                                               "slot", "slotmachine", "switch", "dog", "doggoal", "ring",
                                               "scoin", "tiles", "lights", "ashbaby",
                                               "portal", "nuke", "fakegoal", "fghost", "prismgate",
                                               "horse", "hgoal", "mine", "bossappear", "metronome",
                                               "coaster", "wizard"};

void shape_update_bbox(Shape *s) {
    if (s->kind == SHAPE_CIRCLE) {
        s->x0 = s->c.x - s->r; s->x1 = s->c.x + s->r;
        s->y0 = s->c.y - s->r; s->y1 = s->c.y + s->r;
        return;
    }
    s->x0 = s->x1 = s->pts[0].x;
    s->y0 = s->y1 = s->pts[0].y;
    for (int i = 1; i < s->n; i++) {
        if (s->pts[i].x < s->x0) s->x0 = s->pts[i].x;
        if (s->pts[i].x > s->x1) s->x1 = s->pts[i].x;
        if (s->pts[i].y < s->y0) s->y0 = s->pts[i].y;
        if (s->pts[i].y > s->y1) s->y1 = s->pts[i].y;
    }
}

bool level_load(LevelDef *lv, const char *path) {
    memset(lv, 0, sizeof(*lv));
    FILE *f = fopen(path, "r");
    if (!f) return false;
    static char line[16384];
    int cap_s = 64, cap_o = 16;
    lv->shapes = calloc(cap_s, sizeof(Shape));
    lv->objs = calloc(cap_o, sizeof(ObjDef));
    lv->shade[0] = lv->shade[1] = lv->shade[2] = lv->shade[3] = 1;
    bool ok = false;
    while (fgets(line, sizeof(line), f)) {
        char key[16] = {0};
        int off = 0;
        if (sscanf(line, "%15s %n", key, &off) < 1) continue;
        char *rest = line + off;
        rest[strcspn(rest, "\r\n")] = 0;
        if (!strcmp(key, "id")) snprintf(lv->id, sizeof(lv->id), "%s", rest);
        else if (!strcmp(key, "author")) snprintf(lv->author, sizeof(lv->author), "%s", rest);
        else if (!strcmp(key, "bounds")) lv->bounds = atoi(rest);
        else if (!strcmp(key, "par")) lv->par = atoi(rest);
        else if (!strcmp(key, "ontime")) lv->on_time = strtof(rest, NULL);
        else if (!strcmp(key, "music")) lv->music = atoi(rest);
        else if (!strcmp(key, "ranks"))
            sscanf(rest, "%d %d %d %d %d %d", &lv->ranks[0], &lv->ranks[1], &lv->ranks[2], &lv->ranks[3],
                   &lv->ranks[4], &lv->ranks[5]);
        else if (!strcmp(key, "shade"))
            sscanf(rest, "%f %f %f %f", &lv->shade[0], &lv->shade[1], &lv->shade[2], &lv->shade[3]);
        else if (!strcmp(key, "flags")) {
            if (strstr(rest, "always_O_B")) lv->flags |= LF_ALWAYS_OB;
            if (strstr(rest, "never_O_B")) lv->flags |= LF_NEVER_OB;
            if (strstr(rest, "mirror_level")) lv->flags |= LF_MIRROR;
            if (strstr(rest, "hideScoring")) lv->flags |= LF_HIDE_SCORING;
            if (strstr(rest, "unskippable")) lv->flags |= LF_UNSKIPPABLE;
            if (strstr(rest, "final_ghost_level")) lv->flags |= LF_FINAL_GHOST;
            if (strstr(rest, "golden_tee")) lv->flags |= LF_GOLDEN_TEE;
            if (strstr(rest, "santa_scroll")) lv->flags |= LF_SANTA_SCROLL;
            if (strstr(rest, "metronome_level")) lv->flags |= LF_METRONOME;
            if (strstr(rest, "switch_bg")) lv->flags |= LF_SWITCH_BG;
        } else if (!strcmp(key, "image")) {
            char which[8] = {0};
            sscanf(rest, "%d %7s", &lv->image_size, which);
            lv->has_over = strchr(which, 'o') != NULL;
        } else if (!strcmp(key, "poly") || !strcmp(key, "circ") || !strcmp(key, "gpoly")) {
            if (lv->nshapes == cap_s) {
                cap_s *= 2;
                lv->shapes = realloc(lv->shapes, cap_s * sizeof(Shape));
            }
            Shape *s = &lv->shapes[lv->nshapes];
            memset(s, 0, sizeof(*s));
            char *p = rest;
            if (key[0] == 'g') s->group = (uint8_t)strtol(p, &p, 10); // gpoly <group> <layers> ...
            s->layers = s->base = (uint32_t)strtoul(p, &p, 10);
            if (key[0] == 'p' || key[0] == 'g') {
                s->kind = SHAPE_POLY;
                s->n = (int)strtol(p, &p, 10);
                if (s->n < 3) continue;
                s->pts = malloc(s->n * sizeof(vec2));
                for (int i = 0; i < s->n; i++) {
                    s->pts[i].x = strtof(p, &p);
                    s->pts[i].y = strtof(p, &p);
                }
            } else {
                s->kind = SHAPE_CIRCLE;
                s->c.x = strtof(p, &p);
                s->c.y = strtof(p, &p);
                s->r = strtof(p, &p);
            }
            shape_update_bbox(s);
            lv->nshapes++;
        } else if (!strcmp(key, "track") && lv->ntracks < MAX_TRACKS) {
            char kind[16] = {0};
            int target = 0, loop = 0, disc = 0, n = 0, used = 0;
            float len = 0;
            if (sscanf(rest, "%15s %d %f %d %d %d%n", kind, &target, &len, &loop, &disc, &n, &used) < 6 || n <= 0)
                continue;
            Track2 *t = &lv->tracks[lv->ntracks];
            t->kind = !strcmp(kind, "wind") ? TRACK_WIND : !strcmp(kind, "goal") ? TRACK_GOAL
                    : !strcmp(kind, "jumppad") ? TRACK_JUMPPAD : !strcmp(kind, "portal") ? TRACK_PORTAL : 0;
            if (!t->kind) continue;
            t->target = target;
            t->n = n;
            t->loop = loop != 0;
            t->discrete = disc != 0;
            t->length = len;
            t->t = malloc(n * sizeof(float));
            t->x = malloc(n * sizeof(float));
            t->y = malloc(n * sizeof(float));
            char *p = rest + used;
            for (int i = 0; i < n; i++) {
                t->t[i] = strtof(p, &p);
                t->x[i] = strtof(p, &p);
                t->y[i] = strtof(p, &p);
            }
            lv->ntracks++;
        } else if (!strcmp(key, "obj")) {
            char name[24] = {0};
            int n = 0;
            ObjDef o;
            memset(&o, 0, sizeof(o));
            if (sscanf(rest, "%23s %f %f %f %f %f%n", name, &o.pos.x, &o.pos.y, &o.rot, &o.sx, &o.sy, &n) < 6) continue;
            o.type = -1;
            for (int i = 0; i < OBJ_COUNT; i++)
                if (!strcmp(name, OBJ_NAMES[i])) o.type = i;
            if (o.type < 0) continue;
            char *p = rest + n;
            while (*p && o.nparams < MAX_PARAMS) {
                while (*p == ' ') p++;
                char *eq = strchr(p, '=');
                if (!eq) break;
                int kl = (int)(eq - p);
                if (kl > 23) kl = 23;
                memcpy(o.pkey[o.nparams], p, kl);
                o.pkey[o.nparams][kl] = 0;
                o.pval[o.nparams] = strtof(eq + 1, &p);
                if (!strcmp(o.pkey[o.nparams], "hidden")) o.hidden = o.pval[o.nparams] != 0;
                o.nparams++;
            }
            if (lv->nobjs == cap_o) {
                cap_o *= 2;
                lv->objs = realloc(lv->objs, cap_o * sizeof(ObjDef));
            }
            lv->objs[lv->nobjs++] = o;
        } else if (!strcmp(key, "zone")) {
            char kind[16] = {0};
            int n = 0;
            if (sscanf(rest, "%15s %n", kind, &n) < 1) continue;
            char *p = rest + n;
            Shape z;
            memset(&z, 0, sizeof(z));
            z.kind = SHAPE_POLY;
            z.layers = !strcmp(kind, "sand") ? ZONE_SAND : !strcmp(kind, "water") ? ZONE_WATER
                     : !strcmp(kind, "police") ? ZONE_POLICE : !strcmp(kind, "lights") ? ZONE_LIGHTS
                     : !strcmp(kind, "ashbaby") ? ZONE_ASHBABY : !strcmp(kind, "bossappear") ? ZONE_BOSSAPPEAR
                     : !strcmp(kind, "coaster") ? ZONE_COASTER : 0;
            z.n = (int)strtol(p, &p, 10);
            if (!z.layers || z.n < 3) continue;
            z.pts = malloc(z.n * sizeof(vec2));
            for (int i = 0; i < z.n; i++) {
                z.pts[i].x = strtof(p, &p);
                z.pts[i].y = strtof(p, &p);
            }
            shape_update_bbox(&z);
            lv->zones = realloc(lv->zones, (lv->nzones + 1) * sizeof(Shape));
            lv->zones[lv->nzones++] = z;
        } else if (!strcmp(key, "dspr")) {
            int i;
            DynSprite d;
            if (sscanf(rest, "%d %d %d %f %f", &i, &d.w, &d.h, &d.ax, &d.ay) == 5 && i >= 0 && i < MAX_DSPR) {
                lv->dspr[i] = d;
                if (i + 1 > lv->ndspr) lv->ndspr = i + 1;
            }
        } else if (!strcmp(key, "end")) {
            ok = true;
        }
    }
    fclose(f);
    if (!ok || lv->bounds <= 0) {
        level_free(lv);
        return false;
    }
    if (lv->nshapes > 0) {
        int ncells = PHYS_GRID_N * PHYS_GRID_N;
        lv->grid_off = calloc(ncells + 1, sizeof(int));
        lv->grid_mark = calloc(lv->nshapes, sizeof(uint32_t));
        float inv = PHYS_GRID_N / (2.0f * lv->bounds);
        for (int i = 0; i < lv->nshapes; i++) {
            const Shape *s = &lv->shapes[i];
            int cx0 = (int)((s->x0 + lv->bounds) * inv), cy0 = (int)((s->y0 + lv->bounds) * inv);
            int cx1 = (int)((s->x1 + lv->bounds) * inv), cy1 = (int)((s->y1 + lv->bounds) * inv);
            if (cx0 < 0) cx0 = 0;
            if (cx0 >= PHYS_GRID_N) cx0 = PHYS_GRID_N - 1;
            if (cy0 < 0) cy0 = 0;
            if (cy0 >= PHYS_GRID_N) cy0 = PHYS_GRID_N - 1;
            if (cx1 < 0) cx1 = 0;
            if (cx1 >= PHYS_GRID_N) cx1 = PHYS_GRID_N - 1;
            if (cy1 < 0) cy1 = 0;
            if (cy1 >= PHYS_GRID_N) cy1 = PHYS_GRID_N - 1;
            for (int cy = cy0; cy <= cy1; cy++)
                for (int cx = cx0; cx <= cx1; cx++) lv->grid_off[cy * PHYS_GRID_N + cx + 1]++;
        }
        for (int c = 1; c <= ncells; c++) lv->grid_off[c] += lv->grid_off[c - 1];
        int tot = lv->grid_off[ncells];
        lv->grid_idx = malloc((tot > 0 ? tot : 1) * sizeof(int));
        int *cur = calloc(ncells, sizeof(int));
        for (int i = 0; i < lv->nshapes; i++) {
            const Shape *s = &lv->shapes[i];
            int cx0 = (int)((s->x0 + lv->bounds) * inv), cy0 = (int)((s->y0 + lv->bounds) * inv);
            int cx1 = (int)((s->x1 + lv->bounds) * inv), cy1 = (int)((s->y1 + lv->bounds) * inv);
            if (cx0 < 0) cx0 = 0;
            if (cx0 >= PHYS_GRID_N) cx0 = PHYS_GRID_N - 1;
            if (cy0 < 0) cy0 = 0;
            if (cy0 >= PHYS_GRID_N) cy0 = PHYS_GRID_N - 1;
            if (cx1 < 0) cx1 = 0;
            if (cx1 >= PHYS_GRID_N) cx1 = PHYS_GRID_N - 1;
            if (cy1 < 0) cy1 = 0;
            if (cy1 >= PHYS_GRID_N) cy1 = PHYS_GRID_N - 1;
            for (int cy = cy0; cy <= cy1; cy++)
                for (int cx = cx0; cx <= cx1; cx++) {
                    int cell = cy * PHYS_GRID_N + cx;
                    lv->grid_idx[lv->grid_off[cell] + cur[cell]++] = i;
                }
        }
        free(cur);
    }
    return true;
}

void level_free(LevelDef *lv) {
    for (int i = 0; i < lv->nshapes; i++) free(lv->shapes[i].pts);
    free(lv->shapes);
    free(lv->grid_off);
    free(lv->grid_idx);
    free(lv->grid_mark);
    for (int i = 0; i < lv->nzones; i++) free(lv->zones[i].pts);
    free(lv->zones);
    free(lv->objs);
    for (int i = 0; i < lv->ntracks; i++) free(lv->tracks[i].t), free(lv->tracks[i].x), free(lv->tracks[i].y);
    memset(lv, 0, sizeof(*lv));
}

float obj_param(const ObjDef *o, const char *key, float def) {
    for (int i = 0; i < o->nparams; i++)
        if (!strcmp(o->pkey[i], key)) return o->pval[i];
    return def;
}
