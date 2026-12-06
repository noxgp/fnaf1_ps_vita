#ifndef FNAF_PERSPECTIVE_MESH_H
#define FNAF_PERSPECTIVE_MESH_H
enum {
    PERSPECTIVE_SEGMENTS = 32,
    PERSPECTIVE_BAND_HEIGHT = 32,
    PERSPECTIVE_VIEW_HEIGHT = 544,
    PERSPECTIVE_BANDS = PERSPECTIVE_VIEW_HEIGHT / PERSPECTIVE_BAND_HEIGHT,
    PERSPECTIVE_ROW_VERTICES = (PERSPECTIVE_SEGMENTS + 1) * 2,
    PERSPECTIVE_VERTICES = PERSPECTIVE_BANDS * (PERSPECTIVE_ROW_VERTICES + 2) - 2
};
enum { PANORAMA_OFF, PANORAMA_STRONG, PANORAMA_SOFT };
typedef struct {
    float x, y, z, u, v;
} PerspectiveVertex;
static inline float office_height_scale(float x, float half_width, int perspective) {
    if (perspective == PANORAMA_OFF)
        return 1.0f;
    /* Samples of 1 / (1 - (300 / 720) * (1 - cos(angle))), from center to edge.
     * The APK's panorama zoom is 300 source pixels on the 720-pixel scene. */
    static const float scale[] = {
        1.0000000f, 1.0020104f, 1.0080707f, 1.0182693f, 1.0327558f, 1.0517453f,
        1.0755244f, 1.1044586f, 1.1390026f, 1.1797129f, 1.2272635f, 1.2824646f,
        1.3462850f, 1.4198792f, 1.5046170f, 1.6021178f, 1.7142857f
    };
    float cell = (x - 480.0f) * (PERSPECTIVE_SEGMENTS / 2) / half_width;
    if (cell < 0)
        cell = -cell;
    const int edge = PERSPECTIVE_SEGMENTS / 2;
    if (perspective == PANORAMA_SOFT) {
        if (cell >= edge)
            return 1.09f;
        int column = (int)cell;
        const float step = 1.0f / edge;
        float a = column * step, b = a + step;
        return 1.0f + .09f * (a * a + (b * b - a * a) * (cell - column));
    }
    if (cell >= edge)
        return scale[edge];
    const int column = (int)cell;
    return scale[column] + (scale[column + 1] - scale[column]) * (cell - column);
}
unsigned perspective_mesh(PerspectiveVertex *vertices, float x, float y, float width, float height,
                          float half_width, int perspective);
#endif
