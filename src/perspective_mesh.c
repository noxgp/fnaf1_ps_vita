#include "perspective_mesh.h"
typedef struct {
    float x, u, scale;
} PanoramaColumn;
static PerspectiveVertex point(PanoramaColumn column, float y, float tex_v) {
    return (PerspectiveVertex){column.x, 272 + (y - 272) * column.scale, .5f,
                               column.u, tex_v};
}
/* Keep the room, door and lit patch on the same screen-space mesh. */
unsigned perspective_mesh(PerspectiveVertex *v, float x, float y, float w, float h,
                          float half_width, int profile) {
    float left = 480.0f - half_width, right = 480.0f + half_width;
    float start = x > left ? x : left, end = x + w < right ? x + w : right;
    float top = y > 0 ? y : 0;
    float bottom = y + h < PERSPECTIVE_VIEW_HEIGHT ? y + h : PERSPECTIVE_VIEW_HEIGHT;
    if (start >= end || top >= bottom)
        return 0;
    PanoramaColumn columns[PERSPECTIVE_SEGMENTS + 1];
    unsigned n = 0;
    columns[n++] = (PanoramaColumn){start, (start - x) / w,
                                    office_height_scale(start, half_width, profile)};
    for (int i = 1; i < PERSPECTIVE_SEGMENTS; ++i) {
        float px = left + (right - left) * i / PERSPECTIVE_SEGMENTS;
        if (px > start && px < end)
            columns[n++] = (PanoramaColumn){px, (px - x) / w,
                                            office_height_scale(px, half_width, profile)};
    }
    columns[n++] = (PanoramaColumn){end, (end - x) / w,
                                    office_height_scale(end, half_width, profile)};

    /* Short bands limit the diagonal UV error that kinks long edges. Shared
     * screen-space band boundaries keep layered office sprites aligned. */
    unsigned count = 0;
    for (float row = top; row < bottom;) {
        float next = ((int)row / PERSPECTIVE_BAND_HEIGHT + 1) * PERSPECTIVE_BAND_HEIGHT;
        if (next > bottom)
            next = bottom;
        float v0 = (row - y) / h, v1 = (next - y) / h;
        if (count) {
            v[count] = v[count - 1];
            ++count;
            v[count++] = point(columns[0], row, v0);
        }
        for (unsigned i = 0; i < n; ++i) {
            v[count++] = point(columns[i], row, v0);
            v[count++] = point(columns[i], next, v1);
        }
        row = next;
    }
    return count;
}
