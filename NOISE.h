#ifndef NOISE_H
#define NOISE_H

#include <cstdlib>
#include <cmath>

namespace perlin {
    static int p[256 + 256 + 2];
    static float g3[256 + 256 + 2][3];
    static float g2[256 + 256 + 2][2];
    static float g1[256 + 256 + 2];
    static bool start = true;

    static void normalize2(float v[2]) {
        float s = sqrt(v[0] * v[0] + v[1] * v[1]);
        v[0] = v[0] / s;
        v[1] = v[1] / s;
    }

    static void normalize3(float v[3]) {
        float s = sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        v[0] = v[0] / s;
        v[1] = v[1] / s;
        v[2] = v[2] / s;
    }

    static void init() {
        for (int i = 0; i < 256; i++) {
            p[i] = i;
            g1[i] = static_cast<float>((rand() % (256 + 256)) - 256) / 256;

            for (int j = 0; j < 2; j++)
                g2[i][j] = static_cast<float>((rand() % (256 + 256)) - 256) / 256;
            normalize2(g2[i]);

            for (int j = 0; j < 3; j++)
                g3[i][j] = static_cast<float>((rand() % (256 + 256)) - 256) / 256;
            normalize3(g3[i]);
        }

        for (int i = 255; i > 0; i--) {
            int j = rand() % 256;
            std::swap(p[i], p[j]);
        }

        for (int i = 0; i < 256 + 2; i++) {
            p[256 + i] = p[i];
            g1[256 + i] = g1[i];
            for (int j = 0; j < 2; j++)
                g2[256 + i][j] = g2[i][j];
            for (int j = 0; j < 3; j++)
                g3[256 + i][j] = g3[i][j];
        }
    }

    inline float s_curve(float t) {
        return t * t * (3.0f - 2.0f * t);
    }

    inline float lerp(float t, float a, float b) {
        return a + t * (b - a);
    }

    ///////////////////////////////////////////////////////////////////////////
    // 2D Perlin noise
    ///////////////////////////////////////////////////////////////////////////
    static float noise2(float vec[2]) {
        if (start) { start = false; init(); }

        float t = vec[0] + 0x1000;
        int bx0 = static_cast<int>(t) & 0xff;
        int bx1 = (bx0 + 1) & 0xff;
        float rx0 = t - static_cast<int>(t);
        float rx1 = rx0 - 1.0f;

        t = vec[1] + 0x1000;
        int by0 = static_cast<int>(t) & 0xff;
        int by1 = (by0 + 1) & 0xff;
        float ry0 = t - static_cast<int>(t);
        float ry1 = ry0 - 1.0f;

        int i = p[bx0];
        int j = p[bx1];

        int b00 = p[i + by0];
        int b10 = p[j + by0];
        int b01 = p[i + by1];
        int b11 = p[j + by1];

        float sx = s_curve(rx0);
        float sy = s_curve(ry0);

        float u = rx0 * g2[b00][0] + ry0 * g2[b00][1];
        float v = rx1 * g2[b10][0] + ry0 * g2[b10][1];
        float a = lerp(sx, u, v);

        u = rx0 * g2[b01][0] + ry1 * g2[b01][1];
        v = rx1 * g2[b11][0] + ry1 * g2[b11][1];
        float b = lerp(sx, u, v);

        return lerp(sy, a, b);
    }

    ///////////////////////////////////////////////////////////////////////////
    // 3D Perlin noise
    ///////////////////////////////////////////////////////////////////////////
    static float noise3(float x, float y, float z) {
        if (start) { start = false; init(); }

        // x axis
        float t = x + 0x1000;
        int bx0 = static_cast<int>(t) & 0xff;
        int bx1 = (bx0 + 1) & 0xff;
        float rx0 = t - static_cast<int>(t);
        float rx1 = rx0 - 1.0f;

        // y axis
        t = y + 0x1000;
        int by0 = static_cast<int>(t) & 0xff;
        int by1 = (by0 + 1) & 0xff;
        float ry0 = t - static_cast<int>(t);
        float ry1 = ry0 - 1.0f;

        // z axis
        t = z + 0x1000;
        int bz0 = static_cast<int>(t) & 0xff;
        int bz1 = (bz0 + 1) & 0xff;
        float rz0 = t - static_cast<int>(t);
        float rz1 = rz0 - 1.0f;

        int i = p[bx0];
        int j = p[bx1];

        int b00 = p[i + by0];
        int b10 = p[j + by0];
        int b01 = p[i + by1];
        int b11 = p[j + by1];

        float sx = s_curve(rx0);
        float sy = s_curve(ry0);
        float sz = s_curve(rz0);

        // 8 corners of the unit cube
        float u, v, a, b, c, d;

        u = rx0 * g3[b00 + bz0][0] + ry0 * g3[b00 + bz0][1] + rz0 * g3[b00 + bz0][2];
        v = rx1 * g3[b10 + bz0][0] + ry0 * g3[b10 + bz0][1] + rz0 * g3[b10 + bz0][2];
        a = lerp(sx, u, v);

        u = rx0 * g3[b01 + bz0][0] + ry1 * g3[b01 + bz0][1] + rz0 * g3[b01 + bz0][2];
        v = rx1 * g3[b11 + bz0][0] + ry1 * g3[b11 + bz0][1] + rz0 * g3[b11 + bz0][2];
        b = lerp(sx, u, v);

        c = lerp(sy, a, b);

        u = rx0 * g3[b00 + bz1][0] + ry0 * g3[b00 + bz1][1] + rz1 * g3[b00 + bz1][2];
        v = rx1 * g3[b10 + bz1][0] + ry0 * g3[b10 + bz1][1] + rz1 * g3[b10 + bz1][2];
        a = lerp(sx, u, v);

        u = rx0 * g3[b01 + bz1][0] + ry1 * g3[b01 + bz1][1] + rz1 * g3[b01 + bz1][2];
        v = rx1 * g3[b11 + bz1][0] + ry1 * g3[b11 + bz1][1] + rz1 * g3[b11 + bz1][2];
        b = lerp(sx, u, v);

        d = lerp(sy, a, b);

        return lerp(sz, c, d);
    }

    ///////////////////////////////////////////////////////////////////////////
    // Helper: noise in [0,1] range
    ///////////////////////////////////////////////////////////////////////////
    static float noise3_0_1(float x, float y, float z) {
        return (noise3(x, y, z) + 1.0f) * 0.5f;
    }

    ///////////////////////////////////////////////////////////////////////////
    // Fractal Brownian Motion (3D)
    ///////////////////////////////////////////////////////////////////////////
    static float fbm3(float x, float y, float z, int octaves = 6) {
        float value = 0.0f;
        float amplitude = 0.5f;
        float frequency = 1.0f;

        for (int i = 0; i < octaves; i++) {
            value += amplitude * noise3(x * frequency, y * frequency, z * frequency);
            frequency *= FBM_LACUNARITY;
            amplitude *= FBM_GAIN;
        }
        return value;
    }
}

#endif
