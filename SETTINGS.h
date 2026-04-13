#ifndef SETTINGS_H
#define SETTINGS_H

#include <cmath>
#include <vector>
#include <iostream>
#include <algorithm>

#if _WIN32
#include <gl/glut.h>
#elif __APPLE__
#include <GLUT/glut.h>
#elif __linux__
#include <GL/glut.h>
#endif

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

///////////////////////////////////////////////////////////////////////////
// Resolution
///////////////////////////////////////////////////////////////////////////
static const int SCREEN_WIDTH  = 1024;
static const int SCREEN_HEIGHT = 640;
static const int RENDER_SCALE  = 2;
static const int RENDER_WIDTH  = SCREEN_WIDTH / RENDER_SCALE;
static const int RENDER_HEIGHT = SCREEN_HEIGHT / RENDER_SCALE;

///////////////////////////////////////////////////////////////////////////
// Raymarching
///////////////////////////////////////////////////////////////////////////
static const float MARCH_SIZE     = 0.08f;
static const int   MAX_STEPS      = 256;
static const float MAX_DIST       = 60.0f;
static const float DENSITY_THRESH = 0.001f;

///////////////////////////////////////////////////////////////////////////
// Noise / FBM
///////////////////////////////////////////////////////////////////////////
static const int   FBM_OCTAVES    = 6;
static const float FBM_LACUNARITY = 2.0f;
static const float FBM_GAIN       = 0.5f;

///////////////////////////////////////////////////////////////////////////
// Lighting
///////////////////////////////////////////////////////////////////////////
static const glm::vec3 SUN_DIR       = glm::vec3(0.577f, 0.577f, 0.289f);
static const float     LIGHT_STEP    = 0.5f;
static const glm::vec3 SUN_COLOR     = glm::vec3(0.75f, 0.73f, 0.68f);
static const glm::vec3 AMBIENT_COLOR = glm::vec3(0.28f, 0.32f, 0.45f);
static const glm::vec3 SKY_COLOR_TOP = glm::vec3(0.3f, 0.5f, 0.9f);
static const glm::vec3 SKY_COLOR_BOT = glm::vec3(0.8f, 0.85f, 0.95f);

///////////////////////////////////////////////////////////////////////////
// Camera
///////////////////////////////////////////////////////////////////////////
static const float CAM_FOV     = 60.0f;
static const float CAM_ROT_DEG = 3.0f;

#endif
